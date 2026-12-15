/* Each Value keeps the rule which supplies its schedule and definedness.
   The formula can mention earlier answers. Only a checked proof permits
   exposing it through Result. Never splice input identifiers into terms. */
#include <stdarg.h>
#include <string.h>
#include "flow/flow.h"

char *flow_text(Flow *f, const char *fmt, ...) {
  va_list ap;
  va_start(ap,fmt);
  int n=vsnprintf(NULL,0,fmt,ap);
  va_end(ap);
  if (n<0) refuse(f->c.k,"IO","formatting flow terms");
  if (n>C_TEXT) refuse(f->c.k,"CHECK_LIMIT","term expansion");
  char *s=allocate(f->c.k,(size_t)n+1);
  va_start(ap,fmt);
  int m=vsnprintf(s,(size_t)n+1,fmt,ap);
  va_end(ap);
  if (n!=m) refuse(f->c.k,"IO","formatting flow terms");
  return s;
}

const char *flow_type(CType t) {
  static const char *const types[]={"U8","U16","U32","U32","U64","U64"};
  return types[t];
}

static const char *digits(Flow *f, unsigned w, uint64_t n) {
  if (w==1) return n ? "b1" : "b0";
  if (n<2) return flow_text(f,"%s%u",n ? "one" : "zero",w);
  if (w==64 && n==UINT64_MAX) return "max64";
  w/=2;
  const char *lo=digits(f,w,n&((UINT64_C(1)<<w)-1));
  const char *hi=digits(f,w,n>>w);
  return flow_text(f,"(pair %s %s)",lo,hi);
}

static Value leaf(Flow *f, const char *type, const char *v) {
  return (Value){.value=v,.proof=flow_text(f,"(leaf %s %s)",type,v)};
}

static Value unary_rule(Flow *f, const char *from, const char *to,
                        const char *op, Value a, const char *v) {
  return (Value){.value=v,.proof=flow_text(f,"(unary %s %s %s %s %s)",from,to,op,a.value,a.proof),
                 .closed=a.closed};
}

static Value as_int(Flow *f, Value b) {
  Value v=unary_rule(f,"Bit","U32","asInt",b,flow_text(f,"(asInt %s)",b.value));
  v.bit=b.value;
  v.logic=b.logic;
  return v;
}

static const char *cast(Flow *f, const char *v, unsigned from, unsigned to) {
  while (from>to) {
    v=flow_text(f,"(first %s)",v);
    from/=2;
  }
  while (from<to) {
    v=flow_text(f,"(pair %s zero%u)",v,from);
    from*=2;
  }
  return v;
}

static Value convert_value(PathState *p, CExpr *x, Value a) {
  Flow *f=p->f;
  const char *from=flow_type(x->a->type);
  unsigned w=c_width(x->a->type), out=c_width(x->type);
  if (x->op==C_TRUTH) {
    if (a.bit)
      return (Value){.value=a.bit,.proof=flow_text(f,"(condition %s %s)",a.bit,a.proof),
                     .logic=a.logic,.closed=a.closed};
    const char *op=w>=32 ? flow_text(f,"(fun z => bitNot (equal%u z zero%u))",w,w)
                         : flow_text(f,"nonzero%u",w);
    const char *v=w>=32 ? flow_text(f,"(bitNot (equal%u %s zero%u))",w,a.value,w)
                        : flow_text(f,"(nonzero%u %s)",w,a.value);
    if (x->a->op==C_LITERAL) v=x->a->value ? "b1" : "b0";
    return unary_rule(f,from,"Bit",op,a,v);
  }
  if (w==out) return a;
  const char *body=cast(f,"z",w,out);
  const char *v=x->a->op==C_LITERAL ? digits(f,out,x->a->value&c_max(x->type))
                                    : cast(f,a.value,w,out);
  Value converted=unary_rule(f,from,flow_type(x->type),flow_text(f,"(fun z => %s)",body),a,v);
  if (w<32 && out>=32) {
    const char *h=flow_fact(p,flow_text(f,"(nonzero%u %s)",w,a.value),1);
    if (h) {
      const char *proof=flow_text(f,"(promoted%u %s %s)",w,a.value,h);
      converted.nonzero=out==32 ? proof :
        flow_text(f,"(zeroExtend %s %s)",cast(f,a.value,w,32),proof);
    }
  } else if (w==32 && out==64) {
    const char *h=flow_nonzero(p,x->a,a);
    if (h) converted.nonzero=flow_text(f,"(zeroExtend %s %s)",a.value,h);
  }
  return converted;
}

static Value branch_value(PathState *p, CExpr *x, Value t, int arm, int allow_dead) {
  Flow *f=p->f;
  if (allow_dead && flow_fact(p,t.value,!arm)) return (Value){0};
  unsigned n=p->state->count;
  if (!flow_fact(p,t.value,arm)) flow_assume(p,x->site,t,arm);
  Extra e=f->extra[x->id].kind;
  Value v;
  if (e==LOGICAL_AND && !arm) { v=leaf(f,"Bit","b0"); v.closed=1; }
  else if (e==LOGICAL_OR && arm) { v=leaf(f,"Bit","b1"); v.closed=1; }
  else v=flow_value(p,x->op==C_CHOOSE && !arm ? x->c : x->b);
  p->state->count=n;
  return v;
}

/* A successful match selects a candidate path. The kernel must still
   check its endpoints. In particular, narrowing precedes the lookup. */
const char *flow_nonzero(PathState *p, CExpr *x, Value v) {
  unsigned w=c_width(x->type);
  if (v.closed && x->lo==x->hi && x->lo) return "refl";
  if (v.nonzero) return v.nonzero;
  const char *eq=zero_test(p->f,x->type,v.value);
  const char *h=flow_fact(p,eq,0);
  if (h) return h;
  h=flow_fact(p,flow_text(p->f,"(equal%u zero%u %s)",w,w,v.value),0);
  if (h) return flow_text(p->f,"(backward%u %s %s)",w,v.value,h);
  h=flow_fact(p,flow_text(p->f,"(less%u zero%u %s)",w,w,v.value),1);
  return h ? flow_text(p->f,"(positive%u %s %s)",w,v.value,h) : NULL;
}

static Value partial(PathState *p, CExpr *x, Value l, Value r, Extra extra) {
  Flow *f=p->f;
  unsigned w=c_width(x->type), n=c_width(x->b->type);
  int shift=extra==SHIFT_LEFT || extra==SHIFT_RIGHT;
  const char *goal, *proof;
  if (shift) {
    const char *limit=digits(f,n,w);
    const char *less=flow_text(f,"(less%u %s %s)",n,r.value,limit);
    goal=flow_text(f,"(Path Bit %s b1)",less);
    proof=r.closed && x->b->hi<w && x->b->hi==x->b->lo ? "refl" : flow_fact(p,less,1);
    if (!proof) {
      const char *h=flow_fact(p,flow_text(f,"(atMost%u %s %s)",n,limit,r.value),0);
      if (h) proof=flow_text(f,"(under%u %s %s %s)",n,r.value,limit,h);
    }
    if (!proof) flow_fail(f,x->site,"FLOW_SHIFT","count must be below promoted left width");
  } else {
    goal=flow_text(f,"(Path Bit (equal%u %s zero%u) b0)",n,r.value,n);
    proof=flow_nonzero(p,x->b,r);
    if (!proof) flow_fail(f,x->site,"FLOW_DIVISOR","nonzero divisor required at evaluation");
  }
  c_print(&f->c.evidence,"obligation #%u site=%u:%u %s by %s\n",
          x->id,x->site->line,x->site->col,goal,proof);
  const char *type=flow_type(x->type);
  const char *op=extra==QUOTIENT ? "quotient" : extra==REMAINDER ? "modulus" :
                 extra==SHIFT_LEFT ? "left64" : "right64";
  const char *v=flow_text(f,"(%s %s %s)",op,cast(f,l.value,w,64),cast(f,r.value,n,64));
  v=cast(f,v,64,w);
  if (w!=64 || n!=64) {
    const char *body=flow_text(f,"(%s %s %s)",op,cast(f,"a",w,64),cast(f,"b",n,64));
    op=flow_text(f,"(fun a b => %s)",cast(f,body,64,w));
  }
  const char *z=flow_text(f,"(combine %s %s %s %s %s %s %s %s)",
    type,flow_type(x->b->type),type,op,l.value,r.value,l.proof,r.proof);
  return (Value){.value=v,.proof=flow_text(f,"(demand %s %s %s %s %s)",type,v,goal,proof,z),
                 .closed=l.closed && r.closed};
}

static Value operation(PathState *p, CExpr *x, Value l, Value r) {
  static const char *const names[]={"add","sub","less","less","atMost","atMost","equal","equal"};
  Flow *f=p->f;
  const char *t=flow_type(x->a->type);
  unsigned w=c_width(x->a->type);
  int cmp=x->op>=C_LT, swap=x->op==C_GT || x->op==C_GE;
  const char *op=flow_text(f,"%s%u",names[x->op-C_PLUS],w);
  const char *v=flow_text(f,"(%s %s %s)",op,swap ? r.value : l.value,swap ? l.value : r.value);
  if (swap) op=flow_text(f,"(fun a b => %s b a)",op);
  if (x->op==C_NE) {
    op=flow_text(f,"(fun a b => bitNot (%s a b))",op);
    v=flow_text(f,"(bitNot %s)",v);
  }
  Value z={.value=v,.proof=flow_text(f,"(combine %s %s %s %s %s %s %s %s)",
           t,t,cmp ? "Bit" : t,op,l.value,r.value,l.proof,r.proof),
           .closed=l.closed && r.closed};
  return cmp ? as_int(f,z) : z;
}

Value flow_value(PathState *p, CExpr *x) {
  Flow *f=p->f;
  flow_spend(f,x->site);
  const char *type=flow_type(x->type);
  Detail *d=&f->extra[x->id];
  if (d->kind==FLOW_CALL) return flow_call(p,x,d);
  if (d->kind==LOAD) {
    const char *v=p->state->locals[d->slot].value;
    if (!v) flow_fail(f,x->site,"FLOW_INIT","read requires an initialized slot");
    c_print(&f->c.evidence,"read #%u slot=%u initialized value=%s\n",x->id,d->slot,v);
    Value load=leaf(f,type,v);
    load.nonzero=p->state->locals[d->slot].nonzero;
    load.closed=p->state->locals[d->slot].closed;
    return load;
  }
  if (x->op==C_LITERAL) {
    Value lit=leaf(f,type,digits(f,c_width(x->type),x->value));
    lit.closed=1;
    return lit;
  }
  Value a=flow_value(p,x->a);
  if (d->kind==NEGATE) {
    Value b=unary_rule(f,"Bit","Bit","bitNot",a,flow_text(f,"(bitNot %s)",a.value));
    b.logic=allocate(f->c.k,sizeof *b.logic);
    *b.logic=(Logic){.op=NEGATE,.left=a};
    return as_int(f,b);
  }
  if (d->kind==LOGICAL_AND || d->kind==LOGICAL_OR || x->op==C_CHOOSE) {
    Value yes=branch_value(p,x,a,1,1);
    Value no=branch_value(p,x,a,0,yes.value!=NULL);
    int logical=x->op!=C_CHOOSE;
    Value out=flow_select(p,logical ? "Bit" : type,a,yes,no,p->state->count);
    if (logical && yes.value && no.value) {
      out.logic=allocate(f->c.k,sizeof *out.logic);
      *out.logic=(Logic){d->kind,a,d->kind==LOGICAL_AND ? yes : no};
    }
    return logical ? as_int(f,out) : out;
  }
  if (!x->b) return convert_value(p,x,a);
  Value b=flow_value(p,x->b);
  if (d->kind!=ORDINARY) return partial(p,x,a,b,d->kind);
  return operation(p,x,a,b);
}
