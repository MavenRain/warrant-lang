#include <string.h>
#include "c11/c11.h"

static int alignment(CType type) {
  static const int bytes[]={1,2,4,4,8,8};
  return bytes[type];
}

static int fits(CType type, int64_t x) {
  if (type==INT32) return x>=INT32_MIN && x<=INT32_MAX;
  if (x<0) return 0;
  if (type==U8) return x<=UINT8_MAX;
  if (type==U16) return x<=UINT16_MAX;
  return x<=UINT32_MAX;
}

/* All evaluated arithmetic is on promoted signed 32-bit operands.
   Their products, sums and differences fit the host's int64_t.
   Narrow unsigned casts also retain a division witness. */
static int64_t compute(EffectUnit *t, Ice *n) {
  int64_t x=0,y=0,z=0;
  if (n->op!=ICE_GENERIC && n->a) x=compute(t,n->a);
  if (n->b) {
    y=compute(t,n->b);
    if (!fits(n->operand,x) || !fits(n->operand,y))
      trace_fail(t,n->site,"C_CONVERSION","require value-preserving usual conversions");
  }
  switch (n->op) {
    case ICE_LITERAL: z=n->value; break;
    case ICE_ALIGNMENT: z=alignment(n->operand); break;
    case ICE_CONVERT:
      if (n->type==U8 || n->type==U16) {
        int64_t base=n->type==U8 ? 256 : 65536;
        n->quotient=(x<0 ? -x : x)/base;
        z=(x%base+base)%base;
      } else if (!fits(n->type,x))
        trace_fail(t,n->site,"C_CONVERSION","non-exact wider or signed cast");
      else z=x;
      break;
    case ICE_PLUS: z=x; break;
    case ICE_NEGATIVE: z=-x; break;
    case ICE_SUM: z=x+y; break;
    case ICE_DIFFERENCE: z=x-y; break;
    case ICE_PRODUCT: z=x*y; break;
    case ICE_DIVIDE: case ICE_REMAINDER:
      if (!y) trace_fail(t,n->site,"ZERO_DIVISOR","division or remainder by zero");
      if (x==INT32_MIN && y==-1)
        trace_fail(t,n->site,"DIV_OVERFLOW","quotient of minimum by -1 is unrepresentable");
      n->quotient=x/y;
      n->residue=x%y;
      z=n->op==ICE_DIVIDE ? n->quotient : n->residue;
      break;
    case ICE_EQUAL: z=x==y; break;
    case ICE_DIFFERENT: z=x!=y; break;
    case ICE_GENERIC: z=compute(t,n->arm[n->chosen]); break;
    case ICE_EMIT: refuse(t->c.k,"CHECK_INTERNAL","call in integer expression");
  }
  if (!fits(n->type,z))
    trace_fail(t,n->site,"INT_OVERFLOW","result outside converted int range");
  n->evaluated=1;
  n->value=z;
  return z;
}

void ice_compute(C11 *p) {
  EffectUnit *t=p->unit;
  for (unsigned i=0;i<p->assertions;i++)
    if (!compute(t,p->asserts[i]))
      trace_fail(t,p->asserts[i]->site,"STATIC_ASSERT","false integer constant expression");
  if (p->answer) {
    if (!fits(INT32,compute(t,p->answer)))
      trace_fail(t,p->answer->site,"C_CONVERSION","return value does not fit int");
  } else {
    p->first->evaluated=p->first->arm[p->first->chosen]->evaluated=2;
    p->last->evaluated=p->last->arm[p->last->chosen]->evaluated=3;
  }
  for (unsigned i=0;i<p->count;i++) {
    Ice *n=p->nodes[i];
    if (n->evaluated==1) c_print(&t->c.evidence,"value %u %lld\n",n->id,(long long)n->value);
    else c_print(&t->c.evidence,"%s %u\n",n->evaluated==2 ? "first-call" :
                 n->evaluated==3 ? "on-success" : "unevaluated",n->id);
  }
}

void c11_evaluate(C11 *p, const char *name, unsigned n, char **args) {
  Kernel *k=p->unit->c.k;
  k->site=NULL;
  k->name=name;
  if (p->scan) scan_evaluate(p,name,n,args);
  else if (p->wrapper) {
    if (strcmp(name,"selected")) refuse(k,"C_FUNCTION","expected selected");
    trace_evaluate(p->unit,"helper",n,args);
  } else {
    if (strcmp(name,"constant")) refuse(k,"C_FUNCTION","expected constant");
    if (n) refuse(k,"C_ARGUMENT","expected no arguments");
    printf("return=%lld\n",(long long)p->answer->value);
  }
}
