/* Fixed productions over the M1 lexer. Keep the submitted program as data. */
#include <string.h>
#include "trace/trace.h"

CToken *trace_at(EffectUnit *t) { return &t->c.tokens[t->c.pos]; }
int trace_is(EffectUnit *t, const char *word) { return !strcmp(trace_at(t)->word,word); }

void trace_fail(EffectUnit *t, const CToken *at, const char *code, const char *why) {
  char detail[256];
  snprintf(detail,sizeof detail,"bytes=%u:%u %s",at->start,at->end,why);
  c_fail(t->c.k,at->line,at->col,code,detail);
}

CToken *trace_take(EffectUnit *t, const char *words) {
  CToken *first=trace_at(t);
  while (*words) {
    CToken *at=trace_at(t);
    size_t n=strcspn(words," ");
    if (!n || strlen(at->word)!=n || memcmp(at->word,words,n)) {
      char detail[144];
      snprintf(detail,sizeof detail,"expected %.*s, found %.63s",(int)n,words,
               *at->word ? at->word : "end of file");
      trace_fail(t,at,"C_SYNTAX",detail);
    }
    ++t->c.pos;
    words+=n;
    if (*words) ++words;
  }
  return first;
}

void trace_begin(EffectUnit *t, const char *result, const char *name) {
  CUnit *u=&t->c;
  if (u->nfunctions==C_FUNCS) refuse(u->k,"CHECK_LIMIT","function limit");
  CToken *first=trace_take(t,result);
  CToken *id=trace_take(t,name);
  for (unsigned i=0;i<u->nfunctions;i++)
    if (!strcmp(u->functions[i].name->word,name))
      trace_fail(t,id,"C_BINDING","duplicate function");
  CFunction *f=&u->functions[u->nfunctions++];
  f->name=id;
  f->first=first->start;
  trace_take(t,"(");
  c_print(&u->evidence,"function %u %s result=%s at=%u:%u\n",
          u->nfunctions,name,result,id->line,id->col);
}

void trace_arg(EffectUnit *t, const char *type, const char *name) {
  CFunction *f=&t->c.functions[t->c.nfunctions-1];
  if (f->nargs==C_ARGS) refuse(t->c.k,"CHECK_LIMIT","parameter limit");
  if (f->nargs) trace_take(t,",");
  trace_take(t,type);
  CToken *id=trace_take(t,name);
  f->params[f->nargs++]=id;
  c_print(&t->c.evidence,"parameter %u %s type=%s at=%u:%u\n",
          f->nargs,name,type,id->line,id->col);
}

void trace_end(EffectUnit *t, const char *token) {
  CFunction *f=&t->c.functions[t->c.nfunctions-1];
  f->end=trace_take(t,token)->end;
  c_print(&t->c.evidence,"%s %s bytes=%u:%u\n",
          !strcmp(token,";") ? "declaration" : "definition",f->name->word,f->first,f->end);
}

static void printable(Kernel *k, const char *s) {
  for (;*s;s++) if (*s<' ' || *s>126)
    refuse(k,"C_FILE","printable ASCII paths required");
}

EffectUnit *trace_open(Kernel *k, Replay *r, const char *family) {
  printable(k,k->file);
  if (k->source_len>C_BYTES) refuse(k,"CHECK_LIMIT","C unit exceeds 32768 bytes");
  EffectUnit *t=allocate(k,sizeof *t);
  t->request=r;
  t->family=family;
  CUnit *u=&t->c;
  u->k=k;
  u->raw=k->source;
  u->length=k->source_len;
  c_hash(k,u->raw,u->length,u->hash);
  c_buffer(&u->evidence,k,C_TEXT);
  c_buffer(&u->terms,k,C_TEXT);
  c_buffer(&u->scratch,k,C_BYTES);
  c_buffer(&t->contract,k,C_TEXT);
  c_buffer(&t->code,k,C_TEXT);
  c_print(&u->evidence,"%s-translation 1\nprofile darwin-arm64-c11 %s\n",family,r->profile);
  c_print(&u->evidence,"source %lu:%s %s %lu\n%s\n",
          (unsigned long)strlen(k->file),k->file,u->hash,(unsigned long)u->length,u->raw);
  c_lex(u);
  if (r->spec) {
    printable(k,r->spec_file);
    c_print(&u->evidence,"sidecar %lu:%s %s\n",
            (unsigned long)strlen(r->spec_file),r->spec_file,r->spec_hash);
    char line[74];
    snprintf(line,sizeof line,"source %s\n",u->hash);
    if (strncmp(r->spec,line,strlen(line)))
      trace_fail(t,trace_at(t),"C_SPEC_BINDING","mismatched source hash");
    t->annotations=r->spec+strlen(line);
  }
  return t;
}

void trace_library(EffectUnit *t) {
  static const char *const paths[]={
    "test/kernel/adder.lang","proofs/m1/words.lang","proofs/m1/compare.lang",
    "proofs/m1/decode.lang","proofs/m1/prefix.lang","proofs/m1/arithmetic.lang",
    "proofs/m1/radix.lang","proofs/m1/values.lang","proofs/r3/tree.lang",
    "proofs/m6/observer.lang","proofs/m6/observer-law.lang",
    "proofs/m6/commands.lang","proofs/m6/commands-law.lang",
    "proofs/m6/compare.lang","proofs/m6/compare-law.lang",
    "proofs/m6/progress.lang","proofs/m6/progress-law.lang"
  };
  for (unsigned i=0;i<sizeof paths/sizeof paths[0];i++) c_module(&t->c,paths[i]);
}

void trace_bind(EffectUnit *t, const char *spec) {
  CUnit *u=&t->c;
  Replay *r=t->request;
  if (u->pos!=u->ntokens || !u->nfunctions)
    trace_fail(t,trace_at(t),"C_SYNTAX","incomplete unit or trailing tokens");
  if (spec && !r->spec)
    trace_fail(t,trace_at(t),"TRACE_CONTRACT","provide the external contract");
  if (r->spec && (!spec || strcmp(t->annotations,spec)))
    trace_fail(t,trace_at(t),"C_SPEC","mismatched or surplus annotations");
  c_profile(u);
  c_bind(u);
  c_print(&u->evidence,"annotations %s\n%s",r->spec ? r->spec_hash : "none",
          r->spec ? r->spec : "");
  c_hash(u->k,u->terms.text,u->terms.len,u->library);
  c_print(&u->scratch,"%s-1 %s %s %s\n",t->family,r->profile,r->m1_rules,u->library);
  c_hash(u->k,u->scratch.text,u->scratch.len,r->semantics);
  c_print(&t->contract,"P darwin-arm64-c11 %s %s-1 %s\n",r->profile,t->family,r->semantics);
  c_print(&u->terms,"%s",t->code.text);
}

void trace_close(EffectUnit *t) {
  CUnit *u=&t->c;
  Replay *r=t->request;
  if (r->spec) c_print(&t->contract,"%s",r->spec);
  if (r->name) c_print(&t->contract,"claim %s\n",r->name);
  c_hash(u->k,u->evidence.text,u->evidence.len,r->binding);
  r->translation=u->evidence.text;
  r->contract=t->contract.text;
  u->k->source=u->terms.text;
  u->k->source_len=u->terms.len;
}
