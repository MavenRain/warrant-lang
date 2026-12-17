/* Tool discovery and argument checking use the same field table. */
#include <string.h>
#include "agent/rpc.h"

enum {
  CLAIM=1, SOURCE=2, PROFILE=4, GOAL=8, PROOF=16, RECORD=32, INCLUDE=64,
  PINS=CLAIM|SOURCE|PROFILE|GOAL
};
typedef struct {
  const char *name, *description;
  unsigned required, optional;
} Tool;

static const Tool tools[]={
  {"lookup","Check and return local pins and the type of carryLaw or zeroWitness.",CLAIM,0},
  {"check_proof","Check one complete def carryLaw declaration. Supply source, profile and "
                 "goal SHA-256 values. Set include_record for the offline evidence.",
                 PINS|PROOF,INCLUDE},
  {"replay","Replay complete local evidence with zero search. Include the same proof "
            "text for a proposal record.",PINS|RECORD,PROOF},
  {"explain","Check the proposed proof or replay the record. Return the first unmet "
             "obligation, its span and a repair hint. Supply proof, record or both.",
             PINS,PROOF|RECORD}
};

static const char *const names[]={
  "claim","source","profile","goal","proof","record","include_record"
};

static void schema(unsigned field, const Tool *t) {
  if (field==CLAIM) {
    fputs(t->required&PROOF
          ? "{\"type\":\"string\",\"enum\":[\"carryLaw\"]}"
          : "{\"type\":\"string\",\"enum\":[\"carryLaw\",\"zeroWitness\"]}",stdout);
  } else if (field==INCLUDE) fputs("{\"type\":\"boolean\"}",stdout);
  else if (field==PROOF || field==RECORD)
    printf("{\"type\":\"string\",\"maxLength\":%d,\"description\":\"%s\"}",
           field==PROOF ? PROOF_LIMIT : AGENT_RECORD_LIMIT,
           field==PROOF ? "UTF-8 declaration, at most 32768 bytes, only for carryLaw."
                        : "Complete UTF-8 replay record, at most 524288 bytes.");
  else fputs("{\"type\":\"string\",\"pattern\":\"^[0-9a-f]{64}$\"}",stdout);
}

void list_tools(const Json *id) {
  reply_begin(id);
  fputs(",\"result\":{\"tools\":[",stdout);
  for (size_t i=0;i<sizeof tools/sizeof *tools;i++) {
    const Tool *t=tools+i;
    if (i) putchar(',');
    fputs("{\"name\":",stdout);
    json_string(t->name);
    fputs(",\"description\":",stdout);
    json_string(t->description);
    fputs(",\"annotations\":{\"readOnlyHint\":true,\"openWorldHint\":false},"
          "\"inputSchema\":{\"type\":\"object\",\"additionalProperties\":false,"
          "\"properties\":{",stdout);
    for (size_t j=0;j<sizeof names/sizeof *names;j++) {
      unsigned bit=1u<<j;
      if (!((t->required|t->optional)&bit)) continue;
      if (j) putchar(',');
      json_string(names[j]);
      putchar(':');
      schema(bit,t);
    }
    fputs("},\"required\":[",stdout);
    for (size_t j=0;j<sizeof names/sizeof *names;j++) if (t->required&(1u<<j)) {
      if (j) putchar(',');
      json_string(names[j]);
    }
    putchar(']');
    if (t->required==PINS)
      fputs(",\"anyOf\":[{\"required\":[\"proof\"]},{\"required\":[\"record\"]}]",stdout);
    fputs("}}",stdout);
  }
  puts("]}}");
}

static int arguments(const Tool *t, const Json *args, AgentRequest *a, int *include) {
  if (!args || args->kind!=OBJECT) return 0;
  unsigned have=0;
  for (const Json *v=args->first;v;v=v->next) {
    size_t j=0;
    while (j<sizeof names/sizeof *names && strcmp(names[j],v->key)) ++j;
    unsigned bit=1u<<j;
    if (!(bit&(t->required|t->optional))) return 0;
    have|=bit;
    if (bit==INCLUDE) {
      if (v->kind!=BOOL_TRUE && v->kind!=BOOL_FALSE) return 0;
      *include=v->kind==BOOL_TRUE;
      continue;
    }
    if (v->kind!=STRING) return 0;
    if (bit==CLAIM) a->claim=local_claim(v->text);
    else if (bit==PROOF) {
      if (v->len>PROOF_LIMIT) return 0;
      a->proof=v->text;
    } else if (bit==RECORD) {
      if (v->len>AGENT_RECORD_LIMIT) return 0;
      a->record=v->text;
    } else {
      if (v->len!=64 || strspn(v->text,"0123456789abcdef")!=64) return 0;
      if (bit==GOAL) a->goal=v->text;
      if (bit==SOURCE) a->source=v->text;
      if (bit==PROFILE) a->profile=v->text;
    }
  }
  if (!a->claim || (have&t->required)!=t->required) return 0;
  if (a->proof && strcmp(a->claim->name,"carryLaw")) return 0;
  if (t->required==CLAIM) {
    a->lookup=1;
    a->source=a->claim->source;
    a->profile=a->claim->profile;
    a->goal=a->claim->goal;
  } else if (!a->proof && !a->record) return 0;
  return 1;
}

static void result(const Json *id, const AgentRequest *a, int include,
                   const Kernel *k, const Replay *r, int rc) {
  int lookup=a->lookup;
  int failed=k->diag.set || !a->identity[0] || (rc && !r->counterexample);
  const char *status=failed ? failure_status(k) : lookup ? "FOUND" :
                     r->counterexample ? "REFUTED" : "PROVED";
  char summary[1024];
  if (failed) {
    const char *code=k->diag.set ? k->diag.code : "CHECK_INTERNAL";
    snprintf(summary,sizeof summary,"%s %s: %s\n%s",status,code,k->diag.msg,
             diagnostic_hint(code));
  } else if (lookup)
    snprintf(summary,sizeof summary,"%s source=%s profile=%s goal=%s\ndef %s : %s",
             a->claim->name,r->source,r->profile,r->expected,a->claim->name,a->type);
  else snprintf(summary,sizeof summary,"%s",a->identity);

  reply_begin(id);
  printf(",\"result\":{\"isError\":%s,\"content\":[{\"type\":\"text\",\"text\":",
         failed || (!lookup && rc) ? "true" : "false");
  json_string(summary);
  fputs("}],\"structuredContent\":{\"verdict\":",stdout);
  json_string(status);
  fputs(",\"claim\":",stdout);
  json_string(a->claim->name);
  fputs(",\"search\":0,\"diagnostics\":",stdout);
  diagnostics(k);
  if (!failed) {
    printf(",\"file\":\"%s\",\"source\":\"%s\",\"profile\":\"%s\",\"goal\":\"%s\"",
           a->claim->file,r->source,r->profile,r->expected);
    if (lookup) {
      fputs(",\"type\":",stdout);
      json_string(a->type);
      fputs(",\"pin\":",stdout);
      json_string(a->claim->pin);
    } else {
      fputs(",\"identity\":",stdout);
      json_string(a->identity);
    }
    if (include && r->saved) {
      fputs(",\"record\":",stdout);
      json_string(r->saved);
    }
  }
  puts("}}}");
}

int call_tool(const Json *id, const Json *params) {
  static const char *const keys[]={"name","arguments","_meta",NULL};
  const char *name=string_value(property(params,"name"));
  if (!name || !only_keys(params,keys)) return 0;
  for (size_t i=0;i<sizeof tools/sizeof *tools;i++) if (!strcmp(name,tools[i].name)) {
    AgentRequest a={0};
    int include=0;
    if (!arguments(tools+i,property(params,"arguments"),&a,&include)) return 0;
    Kernel k={0};
    Replay r={0};
    int rc=local_run(&k,&r,&a);
    result(id,&a,include,&k,&r,rc);
    arena_release(&k.arena);
    return 1;
  }
  return 0;
}
