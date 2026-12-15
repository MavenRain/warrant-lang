/* The memory fragment has its own inventory, grammar, assumptions
   and receipt. Use the same bounded C phases and trusted kernel. */
#include <string.h>
#include "mem/mem.h"

CToken *mem_at(Memory *m) {
  return &m->c.tokens[m->c.pos];
}

int mem_is(Memory *m, const char *word) {
  return !strcmp(mem_at(m)->word,word);
}

void mem_fail(Memory *m, CToken *at, const char *code, const char *why) {
  char detail[256];
  snprintf(detail,sizeof detail,"bytes=%u:%u %s",at->start,at->end,why);
  c_fail(m->c.k,at->line,at->col,code,detail);
}

/* Expect a nonempty production of single, space-delimited tokens.
   These strings live in the importer. No user text is scanned as code. */
CToken *mem_take(Memory *m, const char *words) {
  CToken *start=mem_at(m);
  while (*words) {
    size_t n=strcspn(words," ");
    CToken *t=mem_at(m);
    if (!n || strlen(t->word)!=n || memcmp(t->word,words,n)) {
      char reason[120];
      snprintf(reason,sizeof reason,"expected %.*s, found %.60s",(int)n,words,
               *t->word ? t->word : "end of file");
      mem_fail(m,t,"C_MEMORY",reason);
    }
    m->c.pos++;
    words+=n;
    if (*words) words++;
  }
  return start;
}

void mem_begin(Memory *m, const char *result, const char *name) {
  CUnit *u=&m->c;
  if (u->nfunctions==C_FUNCS) refuse(u->k,"CHECK_LIMIT","memory functions");
  CToken *at=mem_take(m,result);
  CToken *id=mem_take(m,name);
  for (unsigned i=0;i<u->nfunctions;i++)
    if (!strcmp(u->functions[i].name->word,name))
      mem_fail(m,id,"C_BINDING","duplicate function");
  CFunction *f=&u->functions[u->nfunctions++];
  f->name=id;
  f->first=at->start;
  mem_take(m,"(");
  c_print(&u->evidence,"function %u %s result=%s at=%u:%u\n",
          u->nfunctions,name,result,id->line,id->col);
}

void mem_arg(Memory *m, const char *type, const char *name) {
  CFunction *f=&m->c.functions[m->c.nfunctions-1];
  if (f->nargs==C_ARGS) refuse(m->c.k,"CHECK_LIMIT","memory parameters");
  if (f->nargs) mem_take(m,",");
  mem_take(m,type);
  CToken *at=mem_take(m,name);
  f->params[f->nargs++]=at;
  c_print(&m->c.evidence,"parameter %u %s type=%s at=%u:%u\n",f->nargs,name,
          type,at->line,at->col);
}

void mem_require(Memory *m, const char *what) {
  const char *spec=m->request->spec;
  if (!spec || strncmp(spec,m->specification.text,m->specification.len))
    mem_fail(m,mem_at(m),what,"missing or mismatched memory contract");
}

static void library(Memory *m) {
  CUnit *u=&m->c;
  c_terms(u);
  c_module(u,"proofs/m2/unsigned.lang");
  c_module(u,"proofs/m2/comparison.lang");
  c_module(u,"proofs/m3/carry.lang");
  c_module(u,"proofs/m3/split.lang");
  c_module(u,"proofs/m3/advance.lang");
  c_module(u,"proofs/m3/bounds.lang");
  c_module(u,"proofs/m3/tick.lang");
  c_module(u,"proofs/m4/objects.lang");
  c_module(u,"proofs/m4/slots.lang");
}

static void blocks(CUnit *u) {
  c_module(u,"proofs/m4/views.lang");
  c_module(u,"proofs/m4/quad-law.lang");
  c_module(u,"proofs/m4/masks.lang");
  c_module(u,"proofs/m4/access-law.lang");
  c_module(u,"proofs/m4/mask-law.lang");
  c_module(u,"proofs/m4/limit.lang");
  c_module(u,"proofs/m4/constants.lang");
  c_module(u,"proofs/m4/lift.lang");
  c_module(u,"proofs/m4/literals-law.lang");
  c_module(u,"proofs/m4/neutral-law.lang");
  c_module(u,"proofs/m4/index.lang");
  c_module(u,"proofs/m4/index-law.lang");
  c_module(u,"proofs/m4/inhabited.lang");
  c_module(u,"proofs/m4/input.lang");
  c_module(u,"proofs/m4/admit.lang");
}

void mem_execution(Memory *m) {
  CUnit *u=&m->c;
  c_module(u,"proofs/m3/execution.lang");
  c_module(u,"proofs/m3/gap.lang");
  c_module(u,"proofs/m3/measure.lang");
  c_module(u,"proofs/m3/count.lang");
  c_module(u,"proofs/m3/natural.lang");
  c_module(u,"proofs/m3/predecessor.lang");
  c_module(u,"proofs/m3/well-founded.lang");
  c_module(u,"proofs/m3/access.lang");
}

void mem_scan(Memory *m) {
  CUnit *u=&m->c;
  c_module(u,"proofs/m3/prefix.lang");
  mem_execution(m);
  c_module(u,"proofs/m4/scan.lang");
}

int mem_service(const char *name) {
  return !strcmp(name,"reserve_words") || !strcmp(name,"release_words");
}

static void contract(Memory *m) {
  Replay *r=m->request;
  CText *s=&m->contract;
  c_print(s,"P darwin-arm64-c11 %s memory-1 %s\n"
          "H typed inputs and listed premises, only initialized reads\n",
          r->profile,r->semantics);
  if (m->kind==M_CLIENT) {
    c_print(s,"E sequential wrapper contract, both calls return, no hidden access to caller memory\n"
            "reserve null unchanged or fresh live exclusive n words, aligned 8, raw\n"
            "issued identities include live inputs, no reuse on address recycling\n"
            "release live exclusive base, retire once, preserve disjoint allocations\n"
            "O status only, no escaping handle, source and frame unchanged\n"
            "input zero64 or max64, failure at one64 or success with exampleHistory\n");
    if (r->name && !strcmp(r->name,"clientSuccess"))
      c_print(s,"input clientExample with frame at exampleSrc\n");
  } else {
    c_print(s,"E sequential invocation, no external calls\n"
            "O returned values, visible fields and live frame, padding excluded\n");
    if (m->kind==M_LOCAL) c_print(s,"input x=zero64\n");
    else if (m->kind==M_END)
      c_print(s,"input nullWord at zero64 or baseAt (pair zero64 zero64) one64\n");
    else if (m->kind==M_SUM || m->kind==M_COPY)
      c_print(s,"input null at zero64 or exampleHeap with exampleSrc and exampleDst at one64\n");
    else c_print(s,"input exampleBlock and exampleFrame, index zero64, length zero64 or four64\n");
  }
  c_print(s,"exclude volatile, concurrent access and timing\n%s",m->specification.text);
}

Memory *mem_import(Kernel *k, Replay *r) {
  for (const unsigned char *p=(const unsigned char *)k->file; *p; p++)
    if (*p<' ' || *p>126) refuse(k,"C_FILE","printable ASCII source path required");
  if (k->source_len>C_BYTES) refuse(k,"CHECK_LIMIT","C unit exceeds 32768 bytes");
  Memory *m=allocate(k,sizeof *m);
  CUnit *u=&m->c;
  m->request=r;
  u->k=k;
  u->raw=k->source;
  u->length=k->source_len;
  c_hash(k,u->raw,u->length,u->hash);
  c_buffer(&u->evidence,k,C_TEXT);
  c_buffer(&m->contract,k,C_TEXT);
  c_buffer(&m->specification,k,C_BYTES);
  c_buffer(&m->code,k,C_TEXT);
  c_print(&u->evidence,"memory-translation 1\nprofile darwin-arm64-c11 %s\n",r->profile);
  c_print(&u->evidence,"source %lu:%s %s %lu\n%s\n",
          (unsigned long)strlen(k->file),k->file,u->hash,(unsigned long)u->length,u->raw);
  library(m);
  mem_layout(m);
  c_lex(u);
  if (r->spec) {
    for (const unsigned char *p=(const unsigned char *)r->spec_file; *p; p++)
      if (*p<' ' || *p>126) refuse(k,"C_FILE","printable ASCII sidecar path required");
    c_print(&u->evidence,"sidecar %lu:%s %s\n",
            (unsigned long)strlen(r->spec_file),r->spec_file,r->spec_hash);
    c_print(&m->specification,"source %s\n",u->hash);
    mem_require(m,"C_SPEC_BINDING");
  }
  if (mem_is(m,"union")) mem_fail(m,mem_at(m),"C_UNION","unions excluded");
  if (mem_is(m,"struct")) {
    blocks(u);
    mem_block(m);
  } else if (mem_is(m,"uint64_t") && !strncmp(u->tokens[1].word,"local_",6)) {
    blocks(u);
    mem_locals(m);
  } else {
    if (mem_is(m,"uint64_t") && !strcmp(u->tokens[1].word,"sum_words")) blocks(u);
    mem_heap(m);
  }
  if (u->pos!=u->ntokens || !u->nfunctions || m->depth)
    mem_fail(m,mem_at(m),"C_MEMORY","incomplete unit or trailing tokens");
  if (strcmp(r->spec ? r->spec : "",m->specification.text))
    refuse(k,"C_MEMORY_SPEC","incomplete or surplus annotation");
  c_profile(u);
  c_bind(u);
  for (unsigned i=0;i<u->nfunctions;i++) {
    CFunction *f=&u->functions[i];
    int service=mem_service(f->name->word);
    c_print(&u->evidence,"%s %s bytes=%u:%u\n",service ? "declaration" : "definition",
            f->name->word,f->first,f->end);
  }
  c_print(&u->evidence,"annotations %s\n%s",r->spec ? r->spec_hash : "none",
          m->specification.text);
  c_hash(k,u->terms.text,u->terms.len,u->library);
  c_print(&u->scratch,"memory-1 %s %s %s\n",r->profile,r->m1_rules,u->library);
  c_hash(k,u->scratch.text,u->scratch.len,r->semantics);
  contract(m);
  c_print(&u->terms,"%s",m->code.text);
  if (r->name) {
    mem_claim(m);
    c_print(&m->contract,"claim %s\n",r->name);
  }
  c_hash(k,u->evidence.text,u->evidence.len,r->binding);
  r->translation=u->evidence.text;
  r->contract=m->contract.text;
  k->source=u->terms.text;
  k->source_len=u->terms.len;
  return m;
}
