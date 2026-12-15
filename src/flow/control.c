/* Lower a structured block with its remaining continuation. Each arm
   gets a private environment. A return consumes no continuation. */
#include <string.h>
#include "flow/flow.h"

void flow_spend(Flow *f, CToken *at) {
  if (++f->work>F_PATH_WORK) flow_fail(f,at,"CHECK_LIMIT","path expansion");
}

static int unwrap_not(const char *s, size_t len, const char **inner, size_t *ilen) {
  if (len<10 || strncmp(s,"(bitNot ",8) || s[len-1]!=')') return 0;
  unsigned depth=0;
  for (size_t i=0;i<len;i++) {
    if (s[i]=='(') ++depth;
    else if (s[i]==')' && !--depth && i+1<len) return 0;
  }
  if (depth) return 0;
  *inner=s+8;
  *ilen=len-9;
  return 1;
}

static unsigned peel_not(const char *s, const char **base, size_t *blen) {
  const char *p=s;
  size_t len=strlen(s);
  unsigned n=0;
  while (unwrap_not(p,len,&p,&len)) ++n;
  *base=p;
  *blen=len;
  return n;
}

const char *flow_fact(PathState *p, const char *test, int arm) {
  const char *tb;
  size_t tlen;
  unsigned tn=peel_not(test,&tb,&tlen);
  if (tlen==2 && (!memcmp(tb,"b0",2) || !memcmp(tb,"b1",2))) {
    int val=(tb[1]=='1') ^ (int)(tn&1u);
    if (val==arm) return "refl";
  }
  for (unsigned i=p->state->count;i;i--) {
    const Fact *g=&p->state->guards[i-1];
    const char *gb;
    size_t glen;
    unsigned gn=peel_not(g->test,&gb,&glen);
    if (glen!=tlen || memcmp(gb,tb,tlen)) continue;
    if ((g->arm ^ (int)(gn&1u)) != (arm ^ (int)(tn&1u))) continue;
    if (gn==tn) return g->path;
    if (tn>gn) {
      const char *term=flow_text(p->f,"(%s @ j)",g->path);
      for (unsigned k=1;k<tn-gn;k++) term=flow_text(p->f,"(bitNot %s)",term);
      return flow_text(p->f,"(fun j => bitNot %s)",term);
    }
    const char *cur=g->test;
    size_t clen=strlen(cur);
    const char *proof=g->path;
    int cur_arm=g->arm;
    for (unsigned k=0;k<gn-tn;k++) {
      const char *inner;
      size_t ilen;
      if (!unwrap_not(cur,clen,&inner,&ilen)) break;
      char *sub=flow_text(p->f,"%.*s",(int)ilen,inner);
      proof=flow_text(p->f,"(%s %s %s)",cur_arm ? "notIsOne" : "notIsZero",sub,proof);
      cur=inner;
      clen=ilen;
      cur_arm=!cur_arm;
    }
    return proof;
  }
  return NULL;
}

static void derive(PathState *p, CToken *at, Value test, int arm, const char *h) {
  State *s=p->state;
  /* A derived conjunct in an impossible branch can contradict the
     outer context. Retain the first proof, never suppress both arms. */
  if (flow_fact(p,test.value,!arm)) return;
  if (s->count==F_GUARDS) flow_fail(p->f,at,"CHECK_LIMIT","active branch premises");
  c_print(&p->f->c.evidence,"guard %u:%u %s arm=%d test=%s\n",
    at->line,at->col,h,arm,test.value);
  s->guards[s->count++]=(Fact){test.value,h,arm};
  Logic *l=test.logic;
  if (!l) return;
  const char *x=l->left.value, *y=l->right.value;
  if (l->op==NEGATE)
    derive(p,at,l->left,!arm,flow_text(p->f,"(%s %s %s)",arm ? "notIsOne" : "notIsZero",x,h));
  if (l->op==LOGICAL_AND && arm) {
    derive(p,at,l->left,1,flow_text(p->f,"(andLeft %s %s %s)",x,y,h));
    derive(p,at,l->right,1,flow_text(p->f,"(andRight %s %s %s)",x,y,h));
  }
  if (l->op==LOGICAL_OR && !arm) {
    derive(p,at,l->left,0,flow_text(p->f,"(fun k => first (neither %s %s %s @ k))",x,y,h));
    derive(p,at,l->right,0,flow_text(p->f,"(fun k => second (neither %s %s %s @ k))",x,y,h));
  }
}

void flow_assume(PathState *p, CToken *at, Value test, int arm) {
  derive(p,at,test,arm,flow_text(p->f,"g%u",p->state->count));
}

Value flow_select(PathState *p, const char *type, Value t, Value a, Value b, unsigned n) {
  Flow *f=p->f;
  if (!a.value || !b.value) {
    int arm=a.value!=NULL;
    Value v=arm ? a : b;
    const char *h=flow_fact(p,t.value,arm);
    if (!h || !v.value) refuse(f->c.k,"CHECK_INTERNAL","unguarded dead arm");
    v.proof=flow_text(f,"(followed Bit %s %s %s (demand Bit %s (Path Bit %s b%d) %s %s) %s)",
      type,t.value,v.value,t.value,t.value,arm,h,t.proof,v.proof);
    return v;
  }
  const char *x=flow_text(f,"(pick %s %s %s %s)",type,t.value,a.value,b.value);
  const char *q=flow_text(f,"(guarded %s %s %s %s %s (fun g%u => %s) (fun g%u => %s))",
    type,t.value,a.value,b.value,t.proof,n,a.proof,n,b.proof);
  /* Equal state joins can share one answer. Keep the evaluation of
     the test and both conditional safety proofs under changeAnswer. */
  if (!strcmp(a.value,b.value)) {
    q=flow_text(f,"(changeAnswer %s %s %s (samePick %s %s %s) %s)",
                type,x,a.value,type,t.value,a.value,q);
    return (Value){.value=a.value,.proof=q,.closed=a.closed};
  }
  return (Value){.value=x,.proof=q,.closed=t.closed && a.closed && b.closed};
}

typedef struct Tail Tail;
struct Tail {
  Stmt *resume;
  Tail *parent;
};

static Value walk(PathState *p, Stmt *s, Tail *tail);

static Value fork_path(PathState *p, Stmt *s, Tail *tail, Value test, int arm, int allow_dead) {
  if (allow_dead && flow_fact(p,test.value,!arm)) return (Value){0};
  State local=*p->state;
  PathState sub={p->f,p->r,&local,p->segment};
  if (!flow_fact(p,test.value,arm)) flow_assume(&sub,s->at,test,arm);
  return walk(&sub,arm ? s->yes : s->no,tail);
}

static Value walk(PathState *p, Stmt *s, Tail *tail) {
  while (!s && tail) {
    s=tail->resume;
    tail=tail->parent;
  }
  Flow *f=p->f;
  if ((p->segment==LOOP_ENTRY && s==p->r->loop.head) ||
      (p->segment==LOOP_BODY && !s)) return loop_endpoint(p);
  if (!s) flow_fail(f,p->r->body->end,"FLOW_RETURN","reachable end needs a return");
  if (s->kind==FLOW_WHILE || (s->kind==EXIT && p->segment!=STRAIGHT))
    flow_fail(f,s->at,"C_LOOP","unexpected control transfer");
  flow_spend(f,s->at);
  c_print(&f->c.evidence,"execute stmt=%u guards=%u\n",s->id,p->state->count);
  Tail rest={s->next,tail};
  if (s->kind==BLOCK) return walk(p,s->yes,&rest);
  if (s->kind==DECLARE) p->state->locals[s->slot]=(Value){0};
  if (!s->expr) return walk(p,s->next,tail);
  Value v=flow_value(p,s->expr);
  if (s->kind==EXIT) return v;
  const char *result=p->segment==STRAIGHT ? flow_type(p->r->signature->result) : "QR";
  if (s->kind==BRANCH) {
    Value yes=fork_path(p,s,&rest,v,1,1);
    Value no=fork_path(p,s,&rest,v,0,yes.value!=NULL);
    return flow_select(p,result,v,yes,no,p->state->count);
  }
  p->state->locals[s->slot]=v;
  p->state->last[s->slot]=s->at;
  Value next=walk(p,s->next,tail);
  next.proof=flow_text(f,"(followed %s %s %s %s %s %s)",
    flow_type(s->expr->type),result,v.value,next.value,v.proof,next.proof);
  return next;
}

Value flow_segment(PathState *p, Stmt *s) {
  return walk(p,s,NULL);
}

static void signature(CText *out, CFunction *fn, const char *tag, unsigned id, int dependent) {
  c_print(out,"def %s%u : ",tag,id);
  for (unsigned n=0;n<fn->nargs;n++) {
    const char *type=flow_type(fn->types[n]);
    if (dependent) c_print(out,"(a%u : %s) -> ",n,type);
    else c_print(out,"%s -> ",type);
  }
}

void flow_compile(Flow *f, unsigned id) {
  Routine *r=&f->routine[id];
  CFunction *fn=r->signature;
  State state={0};
  PathState p={f,r,&state,STRAIGHT};
  CText *s=&f->c.terms;
  size_t start=s->len;
  const char *args="";
  for (unsigned j=0;j<fn->nargs;j++) {
    state.locals[j].value=flow_text(f,"a%u",j);
    args=flow_text(f,"%s a%u",args,j);
  }
  f->c.k->name=fn->name->word;
  Contract *c=&r->spec;
  const char *pre="", *call=args;
  if (c->pre.line) {
    unsigned j=c->nonzero, w=c_width(fn->types[j]);
    const char *test=zero_test(f,fn->types[j],state.locals[j].value);
    state.guards[state.count++]=(Fact){test,"h",0};
    pre=flow_text(f,"Path Bit %s b0 -> ",test);
    call=flow_text(f,"%s h",args);
    c_print(s,"def inhabited%u : Path Bit (equal%u one%u zero%u) b0 := refl\n",
            id,w,w,w);
    c_print(&f->contract,"total flow%u nonzero a%u witness a%u=1 others=0 inhabited%u\n",
            id,j,j,id);
  } else c_print(&f->contract,"total flow%u witness zero tuple\n",id);
  Value v=walk(&p,r->body,NULL);
  const char *lam=fn->nargs ? flow_text(f,"fun%s => ",args) : "";
  const char *bind=c->pre.line ? flow_text(f,"fun%s => ",call) : lam;
  const char *type=flow_type(fn->result);
  signature(s,fn,"value",id,0);
  c_print(s,"%s := %s%s\n",type,lam,v.value);
  signature(s,fn,"safe",id,1);
  c_print(s,"%sTotal %s (value%u%s) := %s%s\n",pre,type,id,args,bind,v.proof);
  if (c->post.line) {
    const char *rhs=flow_text(f,"(%s a%u a%u)",c->op,c->x,c->d);
    if (!c->pre.line || c->nonzero!=c->d || strcmp(rhs,v.value))
      spec_fail(f,c->post,"FLOW_POST","need the declared result with a nonzero denominator");
    signature(s,fn,"post",id,1);
    c_print(s,"%sPath U64 (value%u%s) %s := %srefl\n",pre,id,args,rhs,bind);
    c_print(&f->contract,"post%u %s\n",id,rhs);
  }
  signature(s,fn,"flow",id,c->pre.line!=0);
  c_print(s,"%sResult %s := %spack (value%u%s) (safe%u%s)\n",pre,type,bind,id,args,id,call);
  char hash[65];
  c_hash(f->c.k,s->text+start,s->len-start,hash);
  c_print(&f->c.evidence,"translation %s flow%u bytes=%lu:%lu sha256=%s\n",
          fn->name->word,id,(unsigned long)start,(unsigned long)s->len,hash);
  f->c.k->name=NULL;
}
