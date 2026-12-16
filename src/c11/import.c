#include <string.h>
#include "c11/c11.h"

static void library(EffectUnit *t) {
  trace_library(t);
  CUnit *u=&t->c;
  c_module(u,"proofs/m7/range.lang");
  c_module(u,"proofs/m7/range-law.lang");
  c_module(u,"proofs/m7/types.lang");
  c_module(u,"proofs/m7/types-law.lang");
  c_module(u,"proofs/m7/checks.lang");
  c_module(u,"proofs/m7/checks-law.lang");
}

static void claim(C11 *p, const char *name) {
  EffectUnit *t=p->unit;
  if (p->wrapper && !strcmp(name,"selectedPrefixes")) {
    if (t->helper.first!=T_X || t->helper.last!=T_SUM)
      trace_fail(t,t->helper.first!=T_X ? p->first->site : p->last->site,
                 "TRACE_SELECTION","selected call is not the next prefix");
    c_module(&t->c,"proofs/m7/selected.lang");
  } else if (!p->wrapper && !strcmp(name,"constantLaw"))
    c_module(&t->c,"proofs/m7/constant.lang");
  else refuse(t->c.k,"C_CLAIM","unknown C11 claim or signature");
}

C11 *c11_import(Kernel *k, Replay *r) {
  C11 *p=allocate(k,sizeof *p);
  EffectUnit *t=trace_open(k,r,"c11");
  p->unit=t;
  library(t);
  if (t->c.ntokens>=2 && trace_is(t,"uint64_t") &&
      !strcmp(t->c.tokens[1].word,"scan_two")) {
    scan_import(p);
    trace_close(t);
    return p;
  }
  if (r->certificate) refuse(k,"BAD_CERT","expected scan_two source");
  if (r->suggest) refuse(k,"C_PROPOSAL","no proposer for this production");
  ice_parse(p);
  if (t->c.pos!=t->c.ntokens)
    trace_fail(t,trace_at(t),"C_SYNTAX","trailing tokens");
  ice_compute(p);
  ice_terms(p);
  c_print(&t->code,"def verifiedPlan : Path W2 sourceChecks (pair b1 b1) := refl\n");
  trace_bind(t,p->wrapper ? trace_assumption(T_PAIR) : NULL);
  if (p->wrapper) trace_observer(t);
  else c_print(&t->contract,"H unique empty argument tuple, true static assertions\n"
               "E sequential, no services or memory\n"
               "O termination and exact returned int\ninput constant(void)\n");
  if (r->name) claim(p,r->name);
  trace_close(t);
  return p;
}
