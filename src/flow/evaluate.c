/* Differential oracle for fixed tests. This walks the checked tree.
   It neither invokes a C compiler nor supplies any proof evidence. */
#include <string.h>
#include "flow/flow.h"

typedef struct {
  Flow *f;
  unsigned reverse;
  uint64_t value[F_SLOTS];
  unsigned char initialized[F_SLOTS];
} Frame;

static uint64_t invoke(Flow *, Routine *, const uint64_t *, unsigned);

static uint64_t visit(Frame *p, CExpr *x) {
  Flow *f=p->f;
  flow_spend(f,x->site);
  Detail *d=&f->extra[x->id];
  if (d->kind==LOAD) {
    if (!p->initialized[d->slot]) flow_fail(f,x->site,"CHECK_INTERNAL","unset slot");
    return p->value[d->slot];
  }
  if (d->kind==FLOW_CALL) {
    Routine *r=&f->routine[d->callee];
    unsigned n=r->signature->nargs;
    uint64_t args[C_ARGS]={0};
    for (unsigned j=0;j<n;j++) {
      unsigned i=p->reverse ? n-j-1 : j;
      args[i]=visit(p,d->args[i]);
    }
    return invoke(f,r,args,p->reverse);
  }
  if (x->op==C_LITERAL) return x->value;
  if (x->op==C_CHOOSE) return visit(p,visit(p,x->a) ? x->b : x->c);
  if (d->kind==LOGICAL_AND) return visit(p,x->a) && visit(p,x->b);
  if (d->kind==LOGICAL_OR) return visit(p,x->a) || visit(p,x->b);
  uint64_t a,b=0,v=0;
  if (p->reverse && x->b) b=visit(p,x->b);
  a=visit(p,x->a);
  if (!p->reverse && x->b) b=visit(p,x->b);
  if ((d->kind==QUOTIENT || d->kind==REMAINDER) && !b)
    flow_fail(f,x->site,"CHECK_INTERNAL","zero divisor");
  if ((d->kind==SHIFT_LEFT || d->kind==SHIFT_RIGHT) && b>=c_width(x->type))
    flow_fail(f,x->site,"CHECK_INTERNAL","excessive shift");
  switch (d->kind) {
    case NEGATE: v=!a; break;
    case QUOTIENT: v=a/b; break;
    case REMAINDER: v=a%b; break;
    case SHIFT_LEFT: v=a<<b; break;
    case SHIFT_RIGHT: v=a>>b; break;
    case ORDINARY:
      switch (x->op) {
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
        case C_ARG: case C_LITERAL: case C_CHOOSE:
          flow_fail(f,x->site,"CHECK_INTERNAL","missing operation");
      }
      break;
    case LOAD: case LOGICAL_AND: case LOGICAL_OR: case FLOW_CALL:
      flow_fail(f,x->site,"CHECK_INTERNAL","missing evaluation rule");
  }
  if (x->type!=INT32) v&=c_max(x->type);
  if (v<x->lo || v>x->hi) flow_fail(f,x->site,"CHECK_INTERNAL","outside typed interval");
  return v;
}

static int execute(Frame *p, Stmt *s, uint64_t *out) {
  for (;s;s=s->next) {
    flow_spend(p->f,s->at);
    switch (s->kind) {
      case BLOCK:
        if (execute(p,s->yes,out)) return 1;
        break;
      case EXIT:
        *out=visit(p,s->expr);
        return 1;
      case BRANCH:
        if (execute(p,visit(p,s->expr) ? s->yes : s->no,out)) return 1;
        break;
      case FLOW_WHILE:
        while (visit(p,s->expr)) {
          if (execute(p,s->yes,out)) refuse(p->f->c.k,"CHECK_INTERNAL","unexpected loop exit");
        }
        break;
      case DECLARE: case ASSIGN:
        if (s->kind==DECLARE) p->initialized[s->slot]=0;
        if (s->expr) {
          p->value[s->slot]=visit(p,s->expr);
          p->initialized[s->slot]=1;
        }
        break;
    }
  }
  return 0;
}

static uint64_t invoke(Flow *f, Routine *r, const uint64_t *args, unsigned reverse) {
  Frame frame={.f=f,.reverse=reverse};
  for (unsigned j=0;j<r->signature->nargs;j++) {
    if (args[j]>c_max(r->signature->types[j])) refuse(f->c.k,"C_INPUT","parameter out of range");
    frame.value[j]=args[j];
    frame.initialized[j]=1;
  }
  if (r->spec.pre.line && !args[r->spec.nonzero])
    flow_fail(f,r->signature->name,"FLOW_PRE","input outside nonzero contract");
  uint64_t out=0;
  if (!execute(&frame,r->body,&out)) refuse(f->c.k,"CHECK_INTERNAL","missing return");
  return out;
}

static uint64_t decimal(Kernel *k, const char *s) {
  uint64_t x=0;
  if (!*s) refuse(k,"C_INPUT","missing unsigned decimal");
  for (;*s;s++) {
    unsigned d=(unsigned)(*s-'0');
    if (d>9 || x>(UINT64_MAX-d)/10) refuse(k,"C_INPUT","expected unsigned decimal");
    x=x*10+d;
  }
  return x;
}

void flow_evaluate(Flow *f, const char *name, unsigned n, char **args) {
  f->c.k->site=NULL;
  f->c.k->name=name;
  unsigned i=0;
  while (i<f->c.nfunctions && strcmp(f->c.functions[i].name->word,name)) ++i;
  if (i==f->c.nfunctions) refuse(f->c.k,"C_NAME","unknown function");
  Routine *r=&f->routine[i];
  unsigned m=r->signature->nargs;
  if (m ? !n || n%m || n/m>256 : n!=0) refuse(f->c.k,"C_INPUT","need 1 to 256 complete tuples");
  unsigned count=m ? n/m : 1;
  uint64_t tuples[256][C_ARGS]={0}, results[256]={0};
  for (unsigned k=0;k<count;k++)
    for (unsigned j=0;j<m;j++) tuples[k][j]=decimal(f->c.k,*args++);
  for (unsigned k=0;k<count;k++) {
    f->work=0;
    uint64_t v=invoke(f,r,tuples[k],0);
    f->work=0;
    if (invoke(f,r,tuples[k],1)!=v) refuse(f->c.k,"CHECK_INTERNAL","different operand orders");
    results[k]=v;
  }
  for (unsigned k=0;k<count;k++) printf("%llu\n",(unsigned long long)results[k]);
}
