/* The caller supplies the goal. The record supplies no names, terms,
   compiler options or proof search hints. */
#include <string.h>
#include "m1/m1.h"

static CFunction *require_pair(CUnit *u, const char *name, CType type) {
  Kernel *k=u->k;
  k->site=NULL;
  k->name=name;
  for (unsigned i=0;i<u->nfunctions;i++) {
    CFunction *f=&u->functions[i];
    if (strcmp(f->name->word,name)) continue;
    if (f->nargs!=2 || f->result!=type || f->types[0]!=type || f->types[1]!=type)
      c_fail(k,f->name->line,f->name->col,"C_SIGNATURE","need two matching unsigned arguments and result");
    k->name=NULL;
    return f;
  }
  refuse(k,"C_SIGNATURE","required C definition is missing");
  return NULL;
}

void c_claim(CUnit *u, Replay *r) {
  static const char *const carry[]={
    "carryLaw","canonicalFlags","carryEquivalent","boundaryLaw"
  };
  Kernel *k=u->k;
  CText contract, semantics;
  c_buffer(&contract,k,8192);
  c_buffer(&semantics,k,512);
  c_print(&semantics,"M1-1 %s %s %s\n",r->profile,r->m1_rules,u->library);
  c_hash(k,semantics.text,semantics.len,r->semantics);
  c_print(&contract,
    "P darwin-arm64-c11 %s M1-1 %s\n"
    "H all tuples of the declared unsigned types, no starting memory\n"
    "E closed expressions, no calls or external actions, all operand orders\n"
    "O returned word, no memory change or events\n",r->profile,r->semantics);
  for (unsigned i=0;i<u->nfunctions;i++) {
    CFunction *f=&u->functions[i];
    uint64_t zeros[C_ARGS]={0};
    c_print(&contract,"inhabited %s zero-tuple arity=%u returns=%llu\n",
            f->name->word,f->nargs,(unsigned long long)c_result(u,f,zeros));
  }
  int pair=0;
  for (size_t i=0;i<sizeof carry/sizeof carry[0];i++)
    if (!strcmp(r->name,carry[i])) pair=1;
  r->counterexample=!strcmp(r->name,"zeroWitness");
  if (pair || r->counterexample) {
    CFunction *a=require_pair(u,"after",U64), *b=require_pair(u,"before",U64);
    if (r->counterexample) {
      uint64_t zeros[]={0,0};
      if (c_result(u,a,zeros)!=1 || c_result(u,b,zeros)!=0)
        refuse(k,"STALE","zero witness does not have observations 1 and 0");
      c_print(&contract,"claim refutation of equal returns, witness (0,0) observations (1,0)\n");
      c_module(u,"proofs/m1/edges.lang");
      c_module(u,"proofs/m1/witness.lang");
    } else {
      c_print(&contract,"claim equal canonical carries for after and before\n");
      c_module(u,"proofs/m1/carry.lang");
      c_module(u,"proofs/m1/limits.lang");
      c_module(u,"proofs/m1/boundaries.lang");
    }
  } else if (!strcmp(r->name,"helperLaw")) {
    require_pair(u,"nl_carry",U64);
    require_pair(u,"nl_eq",U64);
    require_pair(u,"nl_le",U64);
    c_print(&contract,"claim isolated helper results for carry, equality and unsigned order\n");
    c_module(u,"proofs/m1/helpers.lang");
  } else refuse(k,"C_CLAIM","unknown M1 statement");
  r->contract=contract.text;
  r->translation=u->evidence.text;
  k->source_len=u->terms.len;
}

static CExpr *skip_groups(CExpr *x) {
  while (x && (x->op==C_GROUP || x->op==C_PROMOTE || x->op==C_USUAL)) x=x->a;
  return x;
}

/* A regression table, never proof evidence. The model under test
   explicitly narrows a promoted sum before the comparison. */
void c_bytes(CUnit *u) {
  CFunction *a=require_pair(u,"after",U8), *b=require_pair(u,"before",U8);
  CExpr *test=skip_groups(a->body->a);
  if (test->op==C_CHOOSE) test=skip_groups(test->a->a);
  if (!test || test->op!=C_LT) refuse(u->k,"C_MODEL","expected a less-than carry test");
  CExpr *left=skip_groups(test->a);
  if (left->op==C_PLUS && left->type==INT32) {
    uint64_t input[]={255,1};
    char why[176];
    snprintf(why,sizeof why,
      "semantic change, int sum reaches %llu before comparison, (255,1) gives (%llu,%llu)",
      (unsigned long long)left->hi,(unsigned long long)c_result(u,a,input),
      (unsigned long long)c_result(u,b,input));
    c_fail(u->k,left->site->line,left->site->col,"C_NARROWING",why);
  }
  if (left->op!=C_CAST || left->type!=U8 || skip_groups(left->a)->op!=C_PLUS)
    refuse(u->k,"C_MODEL","require an explicit byte cast on the sum");
  CText grid;
  c_buffer(&grid,u->k,256*513);
  for (unsigned i=0;i<256;i++) {
    for (unsigned j=0;j<256;j++) {
      uint64_t args[]={i,j};
      uint64_t x=c_result(u,a,args), y=c_result(u,b,args);
      if (x>1 || y>1) refuse(u->k,"C_MODEL","noncanonical sample");
      c_print(&grid,"%u%u",(unsigned)x,(unsigned)y);
    }
    c_print(&grid,"\n");
  }
  fputs(grid.text,stdout);
}
