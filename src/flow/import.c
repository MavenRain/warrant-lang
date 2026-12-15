/* Source, derivation and independent statement remain separate until
   certification. Replay comes through the same parser and checker. */
#include <string.h>
#include "flow/flow.h"

void flow_fail(Flow *f, CToken *at, const char *code, const char *reason) {
  char why[256];
  snprintf(why,sizeof why,"bytes=%u:%u %s",at->start,at->end,reason);
  c_fail(f->c.k,at->line,at->col,code,why);
}

static unsigned child(Stmt *s) { return s ? s->id : 0; }

static void describe_node(Flow *f, CExpr *x) {
  static const char *const ops[]={
    "argument","literal","group","cast","promote","usual","truth","return",
    "add","subtract","lt","gt","le","ge","eq","ne","conditional"
  };
  static const char *const special[]={"","load","and","or","not",
                                      "divide","remainder","shift-left","shift-right","call"};
  CText *s=&f->c.evidence;
  Detail *d=&f->extra[x->id];
  const char *op=d->conversion ? d->conversion :
    d->kind==ORDINARY ? ops[x->op] : special[d->kind];
  c_print(s,"node %u %s %s width=%u site=%u:%u bytes=%u:%u range=%llu..%llu",
    x->id,op,c_type(x->type),c_width(x->type),x->site->line,x->site->col,
    x->begin,x->end,(unsigned long long)x->lo,(unsigned long long)x->hi);
  if (d->kind==LOAD) c_print(s," slot=%u",d->slot);
  if (d->kind==FLOW_CALL) {
    Routine *to=&f->routine[d->callee];
    c_print(s," callee=%u sha256=%s",d->callee,to->hash);
    for (unsigned i=0;i<to->signature->nargs;i++) c_print(s," arg%u=#%u",i,d->args[i]->id);
  }
  if (x->op==C_LITERAL) c_print(s," value=%llu",(unsigned long long)x->value);
  if (x->a) c_print(s," from=%s #%u",c_type(x->a->type),x->a->id);
  if (x->b) c_print(s," #%u",x->b->id);
  if (x->c) c_print(s," #%u",x->c->id);
  c_print(s,"\n");
}

void flow_describe(Flow *f) {
  CUnit *u=&f->c;
  CText *s=&u->evidence;
  static const char *const kinds[]={"block","declare","assign","if","return","while"};
  for (unsigned i=0;i<u->nfunctions;i++) {
    Routine *r=&f->routine[i];
    CFunction *fn=r->signature;
    c_print(s,"definition %u %s %s %s bytes=%u:%u entry=%u sha256=%s\n",
      i,fn->name->word,fn->local ? "static" : "external",c_type(fn->result),
      fn->first,fn->end,r->body->id,r->hash);
    for (unsigned j=0;j<r->count;j++) {
      Slot v=r->slots[j];
      CToken *t=v.at;
      c_print(s,"slot %u %s %s %s scope=%u site=%u:%u bytes=%u:%u\n",
        j,j<fn->nargs ? "parameter" : "local",t->word,c_type(v.type),
        v.scope,t->line,t->col,t->start,t->end);
    }
    for (unsigned j=r->first_node;j<r->end_node;j++) describe_node(f,&u->nodes[j]);
  }
  for (unsigned j=0;j<f->nstmts;j++) {
    Stmt *st=&f->stmts[j];
    c_print(s,"stmt %u %s scope=%u site=%u:%u bytes=%u:%u expr=%u yes=%u no=%u next=%u",
      st->id,kinds[st->kind],st->scope,st->at->line,st->at->col,
      st->at->start,st->end->end,st->expr ? st->expr->id : 0,
      child(st->yes),child(st->no),child(st->next));
    if (st->kind==DECLARE || st->kind==ASSIGN) c_print(s," slot=%u",st->slot);
    c_print(s,"\n");
  }
}

static void pair_signature(Flow *f, unsigned i, const char *name) {
  CUnit *u=&f->c;
  if (i>=u->nfunctions) refuse(u->k,"C_SIGNATURE",name);
  CFunction *fn=&u->functions[i];
  if (strcmp(fn->name->word,name) || fn->nargs!=2 || f->routine[i].spec.pre.line ||
      fn->result!=U64 || fn->types[0]!=U64 || fn->types[1]!=U64)
    flow_fail(f,fn->name,"C_SIGNATURE",name);
}

/* Exact division and the loop share the checked arithmetic of word
   successors. Neither uses a machine loop or a bounded argument grid. */
static void word_steps(CUnit *u) {
  c_module(u,"proofs/m3/carry.lang");
  c_module(u,"proofs/m3/split.lang");
  c_module(u,"proofs/m3/advance.lang");
  c_module(u,"proofs/m3/bounds.lang");
  c_module(u,"proofs/m3/tick.lang");
}

static void word_induction(CUnit *u) {
  c_module(u,"proofs/m3/count.lang");
  c_module(u,"proofs/m3/natural.lang");
}

static void select_claim(Flow *f, Replay *r) {
  CUnit *u=&f->c;
  if (f->routine[0].loop.head) {
    static const char *const names[]={
      "sumPartial","sumTerminates","sumExecution","sumLaw","sumEmpty","largestBound",
      "rankExact0","rankDrops0"
    };
    unsigned i=0;
    while (i<sizeof names/sizeof *names && strcmp(names[i],r->name)) ++i;
    if (i==sizeof names/sizeof *names) refuse(u->k,"C_CLAIM","unknown loop statement");
    Loop *l=&f->routine[0].loop;
    if (i && !l->variant.line)
      flow_fail(f,l->head->at,"FLOW_DESCENT","total claim requires a checked variant");
  } else if (!strcmp(r->name,"blockLaw")) {
    pair_signature(f,0,"scoped");
    pair_signature(f,1,"early");
    c_module(u,"proofs/m2/blocks.lang");
  } else if (!strcmp(r->name,"shortLaw")) {
    pair_signature(f,0,"nl_mod");
    pair_signature(f,1,"both");
    pair_signature(f,2,"either");
    pair_signature(f,3,"shift");
    c_module(u,"proofs/m2/short.lang");
  } else if (!strcmp(r->name,"compoundLaw")) {
    pair_signature(f,0,"restricted");
    pair_signature(f,1,"demorgan");
    c_module(u,"proofs/m2/compound.lang");
  } else if (!strcmp(r->name,"divideLaw") || !strcmp(r->name,"divideEquivalent") ||
             !strcmp(r->name,"divideZero") || !strcmp(r->name,"divideNonzero") ||
             !strcmp(r->name,"divideSmall") || !strcmp(r->name,"divideEuclidean")) {
    pair_signature(f,0,"divide");
    pair_signature(f,1,"nl_div");
    c_module(u,"proofs/m2/divide.lang");
    if (!strcmp(r->name,"divideEuclidean")) {
      word_steps(u);
      word_induction(u);
      c_module(u,"proofs/m2/counters.lang");
      c_module(u,"proofs/m2/tally.lang");
      c_module(u,"proofs/m2/reconstruct.lang");
      c_module(u,"proofs/m2/euclidean.lang");
    }
  } else if (!strcmp(r->name,"callLaw")) {
    pair_signature(f,1,"wrapper");
    pair_signature(f,2,"outer");
    CFunction *ratio=&u->functions[0];
    if (!f->routine[0].spec.pre.line || !f->routine[0].spec.post.line ||
        strcmp(ratio->name->word,"ratio") || ratio->nargs!=2 ||
        ratio->result!=U64 || ratio->types[0]!=U64 || ratio->types[1]!=U64)
      refuse(u->k,"C_SIGNATURE","ratio contract");
    c_module(u,"proofs/m2/calls.lang");
  } else if (!strcmp(r->name,"argsLaw")) {
    pair_signature(f,2,"many");
    CFunction *small=&u->functions[0], *join=&u->functions[1];
    if (!f->routine[0].spec.pre.line || f->routine[1].spec.pre.line ||
        strcmp(small->name->word,"small") || small->nargs!=2 ||
        small->result!=U32 || small->types[0]!=U32 || small->types[1]!=U32 ||
        strcmp(join->name->word,"join3") || join->nargs!=3 ||
        join->result!=U64 || join->types[0]!=U64 || join->types[1]!=U32 || join->types[2]!=U8)
      refuse(u->k,"C_SIGNATURE","small or join3");
    c_module(u,"proofs/m2/arguments.lang");
  } else if (!strcmp(r->name,"wideLaw")) {
    CFunction *fn=&u->functions[0];
    if (strcmp(fn->name->word,"widened") || fn->nargs!=2 || fn->result!=U64 ||
        fn->types[0]!=U64 || fn->types[1]!=U32 || f->routine[0].spec.pre.line)
      flow_fail(f,fn->name,"C_SIGNATURE","widened");
    c_module(u,"proofs/m2/wide.lang");
  } else if (!strcmp(r->name,"mixedLaw")) {
    pair_signature(f,0,"byte_div");
    pair_signature(f,1,"half_mod");
    pair_signature(f,2,"shift_low");
    pair_signature(f,3,"shift_word");
    c_module(u,"proofs/m2/promotions.lang");
  } else refuse(u->k,"C_CLAIM","unknown flow statement");
  c_print(&f->contract,"claim %s\n",r->name);
}

Flow *flow_import(Kernel *k, Replay *r) {
  for (const unsigned char *p=(const unsigned char *)k->file; *p; ++p)
    if (*p<' ' || *p>126) refuse(k,"C_FILE","printable ASCII source path required");
  if (k->source_len>C_BYTES) refuse(k,"CHECK_LIMIT","C unit exceeds 32768 bytes");
  Flow *f=allocate(k,sizeof *f);
  CUnit *u=&f->c;
  u->k=k;
  u->raw=k->source;
  u->length=k->source_len;
  c_hash(k,u->raw,u->length,u->hash);
  c_buffer(&u->evidence,k,C_TEXT);
  c_buffer(&f->contract,k,C_TEXT);
  c_print(&u->evidence,"flow-translation 1\nprofile darwin-arm64-c11 %s\n",r->profile);
  c_print(&u->evidence,"source %lu:%s %s %lu\n%s\n",
      (unsigned long)strlen(k->file),k->file,u->hash,(unsigned long)u->length,u->raw);
  /* Load the pinned M1 library before populating the function table.
     No M1 function or theorem is imported by doing this. */
  c_terms(u);
  c_module(u,"proofs/m2/sequence.lang");
  c_module(u,"proofs/m2/order.lang");
  c_module(u,"proofs/m2/guards.lang");
  c_module(u,"proofs/m2/unsigned.lang");
  c_module(u,"proofs/m2/partial.lang");
  c_module(u,"proofs/m2/nonzero.lang");
  c_module(u,"proofs/m2/comparison.lang");
  flow_parse(f);
  flow_contracts(f,r);
  for (unsigned i=0;i<u->nfunctions;i++) {
    if (!f->routine[i].loop.head) continue;
    loop_check(f,&f->routine[i]);
    word_steps(u);
    c_module(u,"proofs/m3/prefix.lang");
    c_module(u,"proofs/m3/execution.lang");
    if (f->routine[i].loop.variant.line) {
      c_module(u,"proofs/m3/gap.lang");
      c_module(u,"proofs/m3/measure.lang");
      word_induction(u);
      c_module(u,"proofs/m3/predecessor.lang");
      c_module(u,"proofs/m3/well-founded.lang");
      c_module(u,"proofs/m3/access.lang");
    }
  }
  c_hash(k,u->terms.text,u->terms.len,u->library);
  flow_describe(f);
  const char *sem=flow_text(f,"flow-1 %s %s %s\n",r->profile,r->m1_rules,u->library);
  c_hash(k,sem,strlen(sem),r->semantics);
  c_print(&f->contract,"P darwin-arm64-c11 %s flow-1 %s\n"
    "H declared unsigned tuples subject to listed premises, no initial memory\n"
    "E closed, no external events, all effect-free operand orders\n"
    "O returned word, no externally visible writes, timing excluded\n",r->profile,r->semantics);
  for (unsigned i=0;i<u->nfunctions;i++) {
    if (f->routine[i].loop.head) loop_compile(f,&f->routine[i]);
    else flow_compile(f,i);
  }
  if (r->name) select_claim(f,r);
  c_hash(k,u->evidence.text,u->evidence.len,r->binding);
  r->contract=f->contract.text;
  r->translation=u->evidence.text;
  k->source=u->terms.text;
  k->source_len=u->terms.len;
  return f;
}
