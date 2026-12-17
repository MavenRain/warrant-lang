/* Bidirectional rules. Terms in a telescope use fresh variables, never
   textual substitution. Only the checker constructs core applications. */
#include <string.h>
#include "kernel/kernel.h"

typedef const Term T;
typedef struct { const char *name; int tag, arity; } Builtin;
enum { PATHP = TAG_COUNT, REFL, TABLE, STEP, HBACK, TBACK, EQUIV };
static const Builtin ops[] = {
  {"Nat",NAT,0},{"Fin",FIN,1},{"Bit",BIT,0},{"b0",DIGIT,0},{"b1",DIGIT,0},
  {"elimBit",ELIM,4},{"Prod",PROD,2},
  {"pair",PAIR,2},{"pack",PACK,2},{"witness",WIT,1},{"payload",PAY,1},
  {"first",FST,1},{"second",SND,1},
  {"Path",PATH,3},{"PathP",PATHP,3},{"refl",REFL,0},{"$at",AT,2},
  {"I",INTERVAL,0},{"D",SHAPE,1},{"i0",END,0},{"i1",END,0},
  {"$meet",MEET,2},{"$join",JOIN,2},{"t0",TEND,0},{"t1",TEND,0},
  {"rev",REV,1},{"tmeet",TMEET,2},{"tjoin",TJOIN,2},
  {"dtable",TABLE,3},{"Edge",EDGE,3},{"checkStep",STEP,4},
  {"top",TOP,0},{"bot",BOTTOM,0},{"at0",P0,1},{"at1",P1,1},{"d0",D0,1},{"d1",D1,1},
  {"both",AND,2},{"union",OR,2},{"emptySys",NO_ARMS,0},{"on",ARM,3},
  {"hcomp",HCOMP,3},{"transp",TRANSP,3},{"hcompBack",HBACK,3},{"transpBack",TBACK,3},
  {"Equiv",EQUIV,2},{"Glue",GLUE,2},{"via",VIA,2},{"glue",INTRO,3},{"unglue",UNGLUE,2},
  {"natAdd",ADD,2},{"natMul",MUL,2},{"natSub",SUB,2},{"natEq",EQ,2},{"natLe",LE,2}
};

static const Builtin *builtin(const char *s) {
  for (size_t i = 0; i < sizeof ops/sizeof *ops; i++)
    if (!strcmp(ops[i].name,s)) return ops + i;
  return NULL;
}

static int is(T *t, const char *s) {
  return t->kind == TERM_VAR && !strcmp(t->name,s);
}

int protected_name(const char *name) { return builtin(name)!=NULL; }

static void need(Kernel *k, int ok, const char *why) {
  if (!ok) refuse(k,"TYPE_MISMATCH",why);
}

static void fibrant(Kernel *k, int level) {
  if (level == EXTERNAL) refuse(k,"UNIVERSE","dimension judgements cannot inhabit a universe");
}

/* An inferred constructor has no surface type expression on which to
   run type_term. Check the same formation premise on each field. */
static N *field_type(Kernel *k, N *ty) {
  if (ty->external) refuse(k,"UNIVERSE","a data field requires a type in a guest universe");
  return ty;
}

static Judgement inferred_pair(Kernel *k, Judgement a, Judgement b) {
  N *type = node(k,PROD,2,field_type(k,a.ty),field_type(k,b.ty));
  return (Judgement){node(k,PAIR,2,a.x,b.x),type};
}

static void fresh_name(Kernel *k, const char *s) {
  if (s && builtin(s)) refuse(k,"REFUSE_NAME","a binder cannot shadow a kernel operation");
}

static int higher(int a, int b) { return a > b ? a : b; }

static N *domain(Kernel *k, T *t, int *lev) {
  *lev = EXTERNAL;
  if (is(t,"I")) return node(k,INTERVAL,0);
  if (t->kind == TERM_APP && is(t->left,"D")) {
    if (t->right->kind != TERM_NAT || t->right->nat != 1)
      refuse(k,"DIM_SORT","bind one independent twist per D 1");
    return literal(k,SHAPE,t->right->nat);
  }
  if (t->kind==TERM_APP && t->left->kind==TERM_APP &&
      t->left->left->kind==TERM_APP && is(t->left->left->left,"Edge")) {
    int level;
    N *a=type_term(k,t->left->left->right,&level);
    fibrant(k,level);
    N *start=check(k,t->left->right,a);
    N *end=check(k,t->right,a);
    return node(k,EDGE,3,a,start,end);
  }
  return type_term(k,t,lev);
}

static N *opened(Kernel *k, N *pi, N *x) {
  return open_body(k,pi,x);
}


static Judgement typed(Kernel *k, T *t, N *hint);
N *check(Kernel *k, T *t, N *ty) { return typed(k,t,ty).x; }
Judgement infer(Kernel *k, T *t) { return typed(k,t,NULL); }

N *type_term(Kernel *k, T *t, int *level) {
  Judgement j = infer(k,t);
  N *u = whnf(k,j.ty);
  if (u->tag != UNIV) refuse(k,"UNIVERSE","expected a type");
  *level = (int)u->val;
  return j.x;
}

static N *dim(Kernel *k, T *t) {
  enter_kernel(k);
  N *r = NULL;
  if (is(t,"i0") || is(t,"i1")) r = literal(k,END,is(t,"i1"));
  else if (t->kind == TERM_VAR) {
    Local *l = lookup(k,t->name);
    if (l && l->dom->tag == INTERVAL) r = l->var;
  } else if (t->kind == TERM_APP && t->left->kind == TERM_APP) {
    T *h = t->left->left;
    if (is(h,"$meet") || is(h,"$join")) {
      N *a = dim(k,t->left->right);
      N *b = dim(k,t->right);
      r = node(k,is(h,"$meet") ? MEET : JOIN,2,a,b);
    }
  }
  if (!r) refuse(k,"DIM_SORT","expected i0, i1, a path name, meet or join");
  leave_kernel(k);
  return r;
}

static N *interval(Kernel *k, T *t) {
  N *r = dim(k,t);
  (void)path_nf(k,r);
  return r;
}

/* Normalise a whole pair before testing variance. No coercion from I.
   The four unary tables elaborate to restrictions, identity or swap. */
static N *twist(Kernel *k, T *t) {
  enter_kernel(k);
  N *r = NULL;
  if (is(t,"t0") || is(t,"t1")) r = literal(k,TEND,is(t,"t1"));
  else if (t->kind == TERM_VAR) {
    Local *l = lookup(k,t->name);
    if (l && l->dom->tag == SHAPE) r = l->var;
  } else if (t->kind == TERM_APP) {
    T *h = t->left;
    if (is(h,"rev")) r = node(k,REV,1,twist(k,t->right));
    else if (h->kind == TERM_APP && (is(h->left,"tmeet") || is(h->left,"tjoin"))) {
      N *a = twist(k,h->right), *b = twist(k,t->right);
      r = node(k,is(h->left,"tmeet") ? TMEET : TJOIN,2,a,b);
    } else if (h->kind == TERM_APP && h->left->kind == TERM_APP &&
               is(h->left->left,"dtable")) {
      N *a = twist(k,h->left->right);
      if (h->right->kind != TERM_NAT || h->right->nat != 1)
        refuse(k,"DIM_MAP","expected a one-edge table");
      if (is(t->right,"v01")) r = a;
      else if (is(t->right,"v10")) r = node(k,REV,1,a);
      else if (is(t->right,"v00") || is(t->right,"v11"))
        r = literal(k,TEND,is(t->right,"v11"));
      else refuse(k,"DIM_MAP","invalid table endpoints");
    }
  }
  if (!r) refuse(k,"DIM_SORT","expected a twisted dimension");
  leave_kernel(k);
  return r;
}

static N *direction(Kernel *k, T *t, int edge) {
  N *r = twist(k,t);
  if (!allowed_map(twist_nf(k,r),edge))
    refuse(k,"DIM_MAP","the pair does not preserve directed boundaries and order");
  return r;
}

static N *argument(Kernel *k, T *t, N *dom) {
  if (dom->tag == INTERVAL) return interval(k,t);
  if (dom->tag == SHAPE) return direction(k,t,0);
  return check(k,t,dom);
}

static Judgement lambda(Kernel *k, T *t, N *want) {
  Context save = k->ctx;
  int lev = 0;
  fresh_name(k,t->name);
  N *dom = t->left ? domain(k,t->left,&lev) : NULL;
  if (want && want->tag == PATH) {
    if (dom && dom->tag != INTERVAL) refuse(k,"DIM_SORT","a path abstracts I");
    dom = node(k,INTERVAL,0);
    N *v = push(k,t->name,dom);
    N *body = check(k,t->right,app_typed(k,want->a[0],v,dom));
    N *abs = bind(k,ABS,dom,v,body);
    k->ctx = save;
    for (int end = 0; end < 2; end++) {
      N *r = literal(k,END,end);
      demand(k,app_typed(k,want->a[0],r,dom),open_body(k,abs,r),want->a[end+1],"PATH_BOUNDARY");
    }
    return (Judgement){abs,want};
  }
  if (want) {
    need(k,want->tag == PI,"lambda needs a function or path type");
    if (dom) demand(k,NULL,dom,want->a[0],"TYPE_MISMATCH");
    dom = want->a[0];
  }
  if (!dom) refuse(k,"TYPE_INFER","give a domain to this lambda");
  N *v = push(k,t->name,dom);
  Judgement body = typed(k,t->right,want ? opened(k,want,v) : NULL);
  k->ctx = save;
  N *pi = want ? want : bind(k,PI,dom,v,body.ty);
  return (Judgement){bind(k,LAM,dom,v,body.x),pi};
}

static Judgement product_type(Kernel *k, T *t) {
  int p,q;
  fresh_name(k,t->name);
  Context saved = k->ctx;
  N *dom = domain(k,t->left,&p);
  N *x = push(k,t->name,dom);
  N *cod = type_term(k,t->right,&q);
  k->ctx = saved;
  int tag = t->kind == TERM_PI ? PI : SIG;
  if (tag == SIG) fibrant(k,higher(p,q));
  return (Judgement){bind(k,tag,dom,x,cod),universe(k,higher(p,q))};
}

static N *line_type(Kernel *k, T *t, int *level) {
  if (t->kind != TERM_LAM) {
    Judgement j = infer(k,t);
    N *pi = whnf(k,j.ty);
    need(k,pi->tag == PI && pi->a[0]->tag == INTERVAL,"expected a type line over I");
    Context saved = k->ctx;
    N *i = push(k,NULL,pi->a[0]);
    N *u = whnf(k,opened(k,pi,i));
    if (u->tag != UNIV) refuse(k,"UNIVERSE","line must land in a universe");
    *level = (int)u->val;
    fibrant(k,*level);
    k->ctx = saved;
    return j.x;
  }
  if (t->left && !is(t->left,"I")) refuse(k,"DIM_SORT","expected a line over I");
  fresh_name(k,t->name);
  Context saved = k->ctx;
  N *dom = node(k,INTERVAL,0);
  N *v = push(k,t->name,dom);
  N *a = type_term(k,t->right,level);
  fibrant(k,*level);
  k->ctx = saved;
  return bind(k,LAM,dom,v,a);
}

N *motive(Kernel *k, T *t, N *dom) {
  Context saved = k->ctx;
  if (t->kind == TERM_LAM && !t->left) {
    fresh_name(k,t->name);
    N *v = push(k,t->name,dom);
    int level;
    N *body = type_term(k,t->right,&level);
    fibrant(k,level);
    k->ctx = saved;
    return bind(k,LAM,dom,v,body);
  }
  Judgement j = infer(k,t);
  N *pi = whnf(k,j.ty);
  need(k,pi->tag == PI,"expected a motive");
  demand(k,NULL,pi->a[0],dom,"TYPE_MISMATCH");
  N *v = push(k,NULL,dom);
  N *u = whnf(k,open_body(k,pi,v));
  if (u->tag != UNIV || u->val >= EXTERNAL)
    refuse(k,"UNIVERSE","the motive must return a fibrant type");
  k->ctx = saved;
  return j.x;
}

static Judgement path_op(Kernel *k, int op, T **a, N *want) {
  N *iv = node(k,INTERVAL,0);
  if (op == REFL) {
    if (!want) refuse(k,"TYPE_INFER","refl needs a path type");
    need(k,want->tag == PATH,"refl expects a path");
    N *line = want->a[0], *x = want->a[1];
    N *base = app_typed(k,line,literal(k,END,0),iv);
    Context save = k->ctx;
    N *i = push(k,NULL,iv);
    demand(k,NULL,app_typed(k,line,i,iv),base,"TYPE_REFL");
    k->ctx = save;
    demand(k,whnf(k,base),x,want->a[2],"TYPE_REFL");
    return (Judgement){bind(k,ABS,iv,node(k,PVAR,0),x),want};
  }
  if (op == AT) {
    Judgement j = infer(k,a[0]);
    N *t = whnf(k,j.ty);
    need(k,t->tag == PATH,"@ requires a path");
    N *i = interval(k,a[1]);
    return (Judgement){at_path(k,j.x,i,t),app_typed(k,t->a[0],i,iv)};
  }
  int level;
  N *line = op == PATH ? constant_line(k,type_term(k,a[0],&level)) : line_type(k,a[0],&level);
  fibrant(k,level);
  N *x = check(k,a[1],app_typed(k,line,literal(k,END,0),iv));
  N *y = check(k,a[2],app_typed(k,line,literal(k,END,1),iv));
  return (Judgement){node(k,PATH,3,line,x,y),universe(k,level)};
}

static N *face_term(Kernel *k, T *t) {
  enter_kernel(k);
  N *r = NULL;
  if (is(t,"bot") || is(t,"top")) r = node(k,is(t,"top") ? TOP : BOTTOM,0);
  else if (t->kind == TERM_APP) {
    T *h = t->left;
    if (is(h,"at0") || is(h,"at1"))
      r = node(k,is(h,"at1") ? P1 : P0,1,interval(k,t->right));
    else if (is(h,"d0") || is(h,"d1"))
      r = node(k,is(h,"d1") ? D1 : D0,1,direction(k,t->right,0));
    else if (h->kind == TERM_APP) {
      T *f = h->left;
      if (is(f,"union") || is(f,"both")) {
        N *a = face_term(k,h->right);
        N *b = face_term(k,t->right);
        r = node(k,is(f,"union") ? OR : AND,2,a,b);
      }
    }
  }
  if (!r) refuse(k,"DIM_SORT","expected an endpoint face, both, union, top or bot");
  leave_kernel(k);
  return r;
}

typedef struct {
  int mode, start;
  N *type, *base;
} Boundary;

static N *check_arm(Kernel *k, T *t, Boundary rule, N **ty) {
  if (rule.mode == GLUE) {
    if (t->kind != TERM_APP || t->left->kind != TERM_APP || !is(t->left->left,"via"))
      refuse(k,"GLUE_TYPE","each arm needs via TYPE EQUIVALENCE");
    int level;
    N *a = type_term(k,t->left->right,&level);
    if (level != rule.start) refuse(k,"UNIVERSE","Glue must stay in one universe");
    *ty = equiv_type(k,a,rule.type);
    N *e = check(k,t->right,*ty);
    return node(k,VIA,2,a,e);
  }
  if (rule.mode == INTRO) {
    N *via = forced_arm(k,rule.type->a[1]);
    if (!via) refuse(k,"GLUE_COVER","value clause lies outside the type system");
    *ty = via->a[0];
    N *x = check(k,t,*ty);
    N *out = app_typed(k,node(k,WIT,2,via->a[1],equiv_type(k,*ty,rule.type->a[0])),x,*ty);
    demand(k,rule.type->a[0],out,rule.base,"GLUE_BOUNDARY");
    return x;
  }
  N *iv = node(k,INTERVAL,0);
  *ty = arrow(k,iv,rule.type);
  N *tube = check(k,t,*ty);
  N *at_cap = app_typed(k,tube,literal(k,END,rule.start),iv);
  demand(k,rule.type,at_cap,rule.base,"HCOMP_CAP");
  return tube;
}

static N *system_term(Kernel *k, T *t, Boundary rule) {
  N *sys = node(k,NO_ARMS,0);
  int count = 0;
  Cell saved = k->ctx.face;
  while (!is(t,"emptySys")) {
    if (t->kind != TERM_APP || t->left->kind != TERM_APP ||
        t->left->left->kind != TERM_APP || !is(t->left->left->left,"on"))
      refuse(k,"TYPE_SYSTEM","use on FACE VALUE REST or emptySys");
    N *guard = face_term(k,t->left->left->right);
    Cover *f = face_nf(k,guard);
    int live = 0;
    for (int i = 0; i < f->n; i++) {
      Cell c;
      if (!cell_meet(&c,saved,f->a[i])) continue;
      live++;
      if (++count > COVER_MAX) refuse(k,"FACE_LIMIT","too many partial elements");
      k->ctx.face = c;
      N *ty;
      N *x = check_arm(k,t->left->right,rule,&ty);
      k->ctx.face = saved;
      N *arm = node(k,ARM,4,f->n == 1 ? guard : cell_guard(k,f->a[i]),x,node(k,NO_ARMS,0),ty);
      if (!compatible(k,arm,sys)) refuse(k,"FACE_OVERLAP","branches disagree on a common face");
      sys = node(k,ARM,4,arm->a[0],x,sys,ty);
    }
    if (!live) refuse(k,"EMPTY_FACE","omit an impossible clause");
    t = t->right;
  }
  return sys;
}

static Judgement kan(Kernel *k, int op, T **a) {
  int level, start = op == HBACK || op == TBACK;
  if (op == HCOMP || op == HBACK) {
    N *type = type_term(k,a[0],&level);
    fibrant(k,level);
    N *cap = check(k,a[2],type);
    Boundary rule = {HCOMP,start,type,cap};
    N *r = node(k,HCOMP,3,type,system_term(k,a[1],rule),cap);
    r->val = (uint64_t)start;
    return (Judgement){r,type};
  }
  N *iv = node(k,INTERVAL,0);
  N *line = line_type(k,a[0],&level);
  N *guard = face_term(k,a[1]);
  Cover *f = face_nf(k,guard);
  N *from = app_typed(k,line,literal(k,END,start),iv);
  N *base = check(k,a[2],from);
  Context saved = k->ctx;
  for (int i = 0; i < f->n; ++i) {
    Cell c;
    if (!cell_meet(&c,saved.face,f->a[i])) continue;
    k->ctx.face = c;
    N *j = push(k,NULL,iv);
    demand(k,universe(k,level),app_typed(k,line,j,iv),from,"TRANSP_CONST");
    k->ctx = saved;
  }
  N *r = node(k,TRANSP,3,line,guard,base);
  r->val = (uint64_t)start;
  return (Judgement){r,app_typed(k,line,literal(k,END,1-start),iv)};
}

/* An observer over D alone supplies no authority. The external premise
   carries the two states, and observing it produces only a state. */
static Judgement directed_step(Kernel *k, T **a) {
  Judgement f = infer(k,a[0]);
  N *edge = whnf(k,f.ty);
  if (edge->tag != EDGE)
    refuse(k,"STEP_EVIDENCE","checkStep needs an Edge premise");
  N *ty = edge->a[0];
  for (int end = 0; end < 2; end++) {
    N *x = check(k,a[1+end],ty);
    demand(k,ty,x,edge->a[1+end],"STEP_BOUNDARY");
  }
  N *d = direction(k,a[3],1);
  return (Judgement){node(k,OBSERVE,3,f.x,edge,d),ty};
}

static Judgement operation(Kernel *k, const Builtin *b, T **a, N *want) {
  int op = b->tag;
  switch (op) {
  case EDGE:
    refuse(k,"DIM_SORT","Edge is a context premise only");
    break;
  case STEP: return directed_step(k,a);
  case ELIM: {
    N *bit = node(k,BIT,0);
    N *p = motive(k,a[0],bit);
    N *z = check(k,a[1],app_typed(k,p,literal(k,DIGIT,0),bit));
    N *o = check(k,a[2],app_typed(k,p,literal(k,DIGIT,1),bit));
    N *x = check(k,a[3],bit);
    return (Judgement){node(k,ELIM,4,p,z,o,x),app_typed(k,p,x,bit)};
  }
  case EQUIV: case GLUE: case INTRO: case UNGLUE: {
    int level;
    N *type = type_term(k,a[0],&level);
    fibrant(k,level);
    if (op == EQUIV) {
      int other;
      N *r = type_term(k,a[1],&other);
      if (level != other) refuse(k,"UNIVERSE","equivalence endpoints need the same level");
      return (Judgement){equiv_type(k,type,r),universe(k,level)};
    }
    if (op == GLUE) {
      Boundary rule = {GLUE,level,type,NULL};
      N *s = system_term(k,a[1],rule);
      return (Judgement){node(k,GLUE,2,type,s),universe(k,level)};
    }
    N *g = presentation(k,type);
    if (g->tag != GLUE) refuse(k,"GLUE_TYPE","give the Glue presentation");
    if (op == UNGLUE) {
      N *x = check(k,a[1],type);
      return (Judgement){node(k,UNGLUE,2,g,x),g->a[0]};
    }
    N *base = check(k,a[2],g->a[0]);
    Boundary rule = {INTRO,0,g,base};
    N *s = system_term(k,a[1],rule);
    if (!cover_equal(extent(k,g->a[1]),extent(k,s),k->ctx.face))
      refuse(k,"GLUE_COVER","value clauses must cover exactly the type face");
    return (Judgement){node(k,INTRO,3,g,s,base),type};
  }
  case HCOMP: case HBACK: case TRANSP: case TBACK: return kan(k,op,a);
  case VIA: case TOP: case BOTTOM: case P0: case P1: case D0: case D1:
  case AND: case OR: case NO_ARMS: case ARM:
    refuse(k,"DIM_SORT","a face or system cannot be used as a value");
    break;
  case END: case INTERVAL: case SHAPE: case REV: case TEND: case TMEET: case TJOIN:
  case TABLE: case MEET: case JOIN:
    refuse(k,"DIM_SORT","dimensions are not values");
    break;
  case PATH: case PATHP: case REFL: case AT: return path_op(k,op,a,want);
  case NAT: case BIT: return (Judgement){node(k,op,0),universe(k,0)};
  case DIGIT: return (Judgement){literal(k,DIGIT,!strcmp(b->name,"b1")),node(k,BIT,0)};
  case FIN: return (Judgement){node(k,FIN,1,check(k,a[0],node(k,NAT,0))),universe(k,0)};
  case PROD: {
    int p,q;
    N *x = type_term(k,a[0],&p);
    fibrant(k,p);
    N *y = type_term(k,a[1],&q);
    fibrant(k,q);
    return (Judgement){node(k,op,2,x,y),universe(k,higher(p,q))};
  }
  case PACK: case PAIR: {
    if (!want) {
      if (op == PACK) refuse(k,"TYPE_INFER","pack needs a Sigma type");
      Judgement x = infer(k,a[0]);
      Judgement y = infer(k,a[1]);
      return inferred_pair(k,x,y);
    }
    need(k,want->tag == (op == PACK ? SIG : PROD),"wrong pair type");
    N *x = check(k,a[0],want->a[0]);
    N *y = check(k,a[1],op == PACK ? opened(k,want,x) : want->a[1]);
    return (Judgement){node(k,op,2,x,y),want};
  }
  case FST: case SND: case WIT: case PAY: {
    int dep = op == WIT || op == PAY;
    Judgement p = infer(k,a[0]);
    N *ty = whnf(k,p.ty);
    need(k,ty->tag == (dep ? SIG : PROD),"projection expects a pair");
    N *r = op == PAY ? opened(k,ty,node(k,WIT,2,p.x,ty)) : ty->a[op == SND];
    return (Judgement){node(k,op,2,p.x,ty),r};
  }
  case ADD: case MUL: case SUB: case LE: case EQ: {
    N *nat = node(k,NAT,0);
    N *x = check(k,a[0],nat);
    N *y = check(k,a[1],nat);
    N *r = node(k,op,2,x,y);
    if (op == ADD || op == MUL) (void)upper_bound(k,r);
    return (Judgement){r,op == LE || op == EQ ? node(k,BIT,0) : nat};
  }
  default: refuse(k,"CHECK_INTERNAL","unhandled operation");
  }
  return (Judgement){NULL,NULL};
}

static Judgement apply_term(Kernel *k, Judgement f, T *t) {
  N *pi = whnf(k,f.ty);
  if (pi->tag != PI) refuse(k,"TYPE_NOT_FUNCTION","application needs a function");
  N *x = argument(k,t,pi->a[0]);
  return (Judgement){node(k,APP,3,f.x,x,pi->a[0]),opened(k,pi,x)};
}

static Judgement spine(Kernel *k, T *t, N *want) {
  int n = 0;
  T *args[MAX_ARGS];
  T *h = t;
  while (h->kind == TERM_APP) {
    if (n == MAX_ARGS) refuse(k,"CHECK_ARITY","application spine exceeds limit");
    args[MAX_ARGS-1-n++] = h->right;
    h = h->left;
  }
  T **a = args + MAX_ARGS-n;
  Judgement j = {NULL,NULL};
  int used = 0;
  const Builtin *b = h->kind==TERM_VAR ? builtin(h->name) : NULL;
  if (h->kind == TERM_VAR) {
    Local *l = lookup(k,h->name);
    if (b) {
      if (n < b->arity) {
        refuse(k,"TYPE_ARITY","kernel operation is missing an argument");
      }
      used = b->arity;
      j = operation(k,b,a,n == used ? want : NULL);
    } else if (l) {
      if (l->var->tag != VAR) refuse(k,"DIM_SORT","dimension used as an ordinary value");
      j = (Judgement){l->var,l->dom};
    } else {
      size_t i = 0;
      while (i < k->decls.count && strcmp(h->name,k->decls.items[i].name)) i++;
      if (i == k->decls.count) {
        if (is(h,"_")) refuse(k,"MISSING_PROOF","give a complete term");
        if (is(h,"fold") || is(h,"unfold"))
          refuse(k,"REFUSE_BOUND","iteration has no M0 resource rule");
        if (is(h,"natDiv") || is(h,"natMod"))
          refuse(k,"REFUSE_PARTIAL","no total division rule at M0");
        if (is(h,"Eq") || is(h,"transport"))
          refuse(k,"REFUSE_PROOF","kit proofs can trap even when erased");
        refuse(k,"NAME_UNKNOWN",h->name);
      }
      if (i >= k->done || !k->defs[i].value.x)
        refuse(k,"REFUSE_REC","only earlier definitions are in scope");
      j = (Judgement){literal(k,REF,i),k->defs[i].value.ty};
      Dependency *dep = allocate(k,sizeof *dep);
      *dep = (Dependency){i,k->defs[k->done].deps,k->reading_type};
      k->defs[k->done].deps = dep;
    }
  } else j = infer(k,h);
  for (; used < n; used++) {
    j=apply_term(k,j,a[used]);
  }
  return j;
}

static Judgement elaborate(Kernel *k, T *t, N *want) {
  switch (t->kind) {
  case TERM_UNIV:
    if (t->nat > 1) refuse(k,"UNIVERSE","the supported levels are Type 0 and Type 1");
    return (Judgement){universe(k,(int)t->nat),universe(k,(int)t->nat+1)};
  case TERM_NAT:
    if (want && want->tag == FIN) {
      check_index(k,want->a[0],t->nat);
      N *literal_index = literal(k,FIN_LIT,t->nat);
      return (Judgement){literal_index,want};
    }
    return (Judgement){literal(k,NUM,t->nat),node(k,NAT,0)};
  case TERM_PI: case TERM_SIGMA: return product_type(k,t);
  case TERM_LAM: return lambda(k,t,want);
  case TERM_VAR: case TERM_APP: return spine(k,t,want);
  }
  refuse(k,"CHECK_INTERNAL","unknown syntax node");
  return (Judgement){NULL,NULL};
}

static Judgement typed(Kernel *k, T *t, N *hint) {
  T *site = k->site;
  k->site = t;
  enter_kernel(k);
  Judgement j = elaborate(k,t,hint ? whnf(k,hint) : NULL);
  /* Preserve the external classifier through opening. */
  if (j.ty->tag == UNIV && j.ty->val == EXTERNAL) { j.x->external = 1; j.x->fp = 0; }
  if (hint) {
    demand(k,NULL,j.ty,hint,"TYPE_MISMATCH");
    j.ty = hint;
  }
  leave_kernel(k);
  k->site = site;
  return j;
}

static const Term *decl_site(Kernel *k, const Decl *d) {
  if (d->body) return d->body;
  if (d->type) return d->type;
  Term *site=allocate(k,sizeof *site);
  site->line=d->line;
  site->col=d->col;
  return site;
}

void check_declaration(Kernel *k, size_t index) {
  Decl *d=&k->decls.items[index];
  k->name=d->name;
  k->site=decl_site(k,d);
  if (d->kind==DECL_AXIOM) refuse(k,"REFUSE_AXIOM","a declaration needs a proof");
  if (d->kind==DECL_FAMILY) refuse(k,"REFUSE_DATA","unchecked families are not admitted");
  if (d->is_rec) refuse(k,"REFUSE_REC","use a checked eliminator");
  fresh_name(k,d->name);
  int level;
  k->reading_type=1;
  N *type=d->type ? type_term(k,d->type,&level) : NULL;
  k->reading_type=0;
  Judgement j=typed(k,d->body,type);
  k->defs[index].name = d->name;
  k->defs[index].value = j;
}

void program(Kernel *k) {
  const char *input = k->file;
  k->defs = allocate(k,(1+k->decls.count)*sizeof *k->defs);
  for (; k->done < k->decls.count; k->done++) {
    Decl *d = &k->decls.items[k->done];
    k->file = d->origin == ORIGIN_DOMAIN ? "kernel/prelude.lang" :
              d==k->proposal ? k->spec_file : input;
    k->name=d->name;
    k->site=decl_site(k,d);
    for (size_t i = 0; i < k->done; i++)
      if (!strcmp(k->defs[i].name,d->name)) refuse(k,"REFUSE_NAME","duplicate definition");
    check_declaration(k,k->done);
  }
  k->file = input;
  k->name = NULL;
  k->site = NULL;
}
