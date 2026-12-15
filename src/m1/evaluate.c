/* A concrete interpreter for examples and counterexamples. A successful
   sample cannot certify a universal statement. The symbolic rules are
   instantiated in terms.c and checked separately for every schedule. */
#include <string.h>
#include "m1/m1.h"

static uint64_t visit(CUnit *u, CExpr *x, const uint64_t *args, int right) {
  uint64_t a=0,b=0,v=0;
  if (x->c) {
    a=visit(u,x->a,args,right);
    v=visit(u,a ? x->b : x->c,args,right);
  } else {
    if (right && x->b) b=visit(u,x->b,args,right);
    if (x->a) a=visit(u,x->a,args,right);
    if (!right && x->b) b=visit(u,x->b,args,right);
    switch (x->op) {
    case C_ARG: v=args[x->value]; break;
    case C_LITERAL: v=x->value; break;
    case C_GROUP: case C_CAST: case C_PROMOTE: case C_USUAL: case C_RETURN: v=a; break;
    case C_TRUTH: v=a!=0; break;
    case C_PLUS: v=a+b; break;
    case C_MINUS: v=a-b; break;
    case C_LT: v=a<b; break;
    case C_GT: v=a>b; break;
    case C_LE: v=a<=b; break;
    case C_GE: v=a>=b; break;
    case C_EQ: v=a==b; break;
    case C_NE: v=a!=b; break;
    case C_CHOOSE: refuse(u->k,"CHECK_INTERNAL","missing branch");
    }
  }
  if (x->type!=INT32) v&=c_max(x->type);
  if (v<x->lo || v>x->hi)
    refuse(u->k,"CHECK_INTERNAL","concrete value outside derived interval");
  return v;
}

uint64_t c_result(CUnit *u, CFunction *f, const uint64_t *args) {
  for (unsigned i=0;i<f->nargs;i++)
    if (args[i]>c_max(f->types[i])) refuse(u->k,"C_INPUT","outside parameter range");
  uint64_t a=visit(u,f->body,args,0), b=visit(u,f->body,args,1);
  if (a!=b) refuse(u->k,"CHECK_INTERNAL","conflicting concrete orders");
  return a;
}

static uint64_t argument(Kernel *k, const char *s) {
  uint64_t n=0;
  if (!*s) refuse(k,"C_INPUT","empty argument");
  while (*s) {
    unsigned d=(unsigned)(*s++-'0');
    if (d>9 || n>(UINT64_MAX-d)/10) refuse(k,"C_INPUT","expected unsigned decimal");
    n=10*n+d;
  }
  return n;
}

void c_evaluate(CUnit *u, const char *name, unsigned n, char **words) {
  CFunction *f=NULL;
  for (unsigned i=0;i<u->nfunctions;i++)
    if (!strcmp(u->functions[i].name->word,name)) f=&u->functions[i];
  Kernel *k=u->k;
  k->site=NULL;
  k->name=name;
  if (!f) refuse(k,"C_NAME","unknown function");
  if (n!=f->nargs) refuse(k,"C_INPUT","argument count mismatch");
  uint64_t args[C_ARGS]={0};
  for (unsigned i=0;i<n;i++) args[i]=argument(k,words[i]);
  printf("%llu\n",(unsigned long long)c_result(u,f,args));
}
