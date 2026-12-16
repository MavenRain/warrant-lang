/* Weak-head computation. An irreducible operation stays in the term.
   A tool limit always leaves through refuse, including inside conversion. */
#include <string.h>
#include "kernel/kernel.h"

/* Capture only the outer judgement. Recursive reductions, including
   speculative comparisons inside Kan reduction, belong to its read set. */
static Premise *watch(Kernel *k, int kind, const char *code, N *a) {
  Trace *t=k->trace;
  if (!t || t->active) return NULL;
  t->pending=(Premise){.kind=kind,.code=code,.site=k->site,.ctx=k->ctx,.a=a};
  return t->active=&t->pending;
}

static void finish_watch(Kernel *k, Premise *p) {
  if (!p) return;
  Trace *t=k->trace;
  t->active=NULL;
  if (!p->reads && p->kind!=CONVERT) return;
  Premise *item=allocate(k,sizeof *item);
  *item=*p;
  if (t->last) t->last->next=item;
  else t->first=item;
  t->last=item;
}

static void read_reference(Kernel *k, size_t index) {
  if (!k->trace) return;
  Premise *p=k->trace->active;
  if (!p) refuse(k,"CHECK_INTERNAL","untracked reduction");
  for (ReadRef *r=p->reads;r;r=r->next) if (r->index==index) return;
  ReadRef *r=allocate(k,sizeof *r);
  *r=(ReadRef){index,p->reads};
  p->reads=r;
}

const char *tag_name(int tag) {
  static const char *const names[] = {
    "var","path-name","directed-name","ref","Type","Pi","Sigma","fun","app",
    "PathP","path","@","I","D","endpoint","meet","join","twist","rev",
    "tmeet","tjoin","axis","Nat","number","Bit","bit","elimBit","Prod",
    "pair","pack","first","second","witness","payload","Fin","bounded",
    "natAdd","natMul","natSub","natLe","natEq",
    "bot","top","at0","at1","d0","d1","both","union","emptySys","on",
    "hcomp","transp","Glue","via","glue","unglue","Edge","checkStep"
  };
  return (unsigned)tag < sizeof names / sizeof names[0] ? names[tag] : "unknown";
}

static int path_tag(int t) {
  return t == END || t == MEET || t == JOIN || t == PVAR;
}

Cover *path_nf(Kernel *k, N *x) {
  enter_kernel(k);
  Cover *r = allocate(k,sizeof *r);
  if (x->tag == END) {
    r->n = x->val != 0;
  } else if (x->tag == PVAR) {
    int i = k->ctx.paths;
    Local *l = k->ctx.locals;
    for (; l; l = l->prev) if (l->var->tag == PVAR) {
      i--;
      if (l->var == x) break;
    }
    if (!l || i < 0) refuse(k,"DIM_SCOPE","unbound path name");
    r->n = 1;
    r->a[0].one = UINT64_C(1) << i;
  } else if (x->tag == MEET || x->tag == JOIN) {
    Cover *a = path_nf(k,x->a[0]);
    Cover *b = path_nf(k,x->a[1]);
    if (!(x->tag == MEET ? cover_and(r,a,b) : cover_or(r,a,b)))
      refuse(k,"DIM_LIMIT","path antichain exceeds the clause bound");
  } else refuse(k,"DIM_SORT","expected a Dedekind dimension");
  leave_kernel(k);
  return r;
}

int path_end(Kernel *k, N *x) {
  Cover *p = path_nf(k,x);
  if (cover_forced(p,k->ctx.face)) return 1;
  for (int i = 0; i < p->n; i++)
    if (!(p->a[i].one & k->ctx.face.zero)) return -1;
  return 0;
}

static N *beta(Kernel *k, N *x) {
  N *calls[MAX_ARGS], *args[MAX_ARGS], *h = x;
  int left = 0;
  while (h->tag == APP && left < MAX_ARGS) {
    calls[left++] = h;
    h = h->a[0];
  }
  N *fn = whnf(k,h), *p = fn;
  if (fn->tag != LAM) {
    if (fn == h) return x;
    N *result = fn;
    while (left) {
      N *c = calls[--left];
      result = c->count == 3 ? app_typed(k,result,c->a[1],c->a[2]) : node(k,APP,2,result,c->a[1]);
      result->external = c->external;
    }
    return result;
  }
  int n = 0;
  while (left && p->tag == LAM) {
    args[n++] = calls[--left]->a[1];
    p = p->a[2];
  }
  N *result = n == 1 ? open_body(k,fn,args[0]) : open_many(k,fn,args,n);
  while (left) {
    N *c = calls[--left];
    result = c->count == 3 ? app_typed(k,result,c->a[1],c->a[2]) : node(k,APP,2,result,c->a[1]);
    result->external = c->external;
  }
  return result;
}

/* Ranges are conservative over all substitutions. An unknown Nat can
   use the entire word. Never wrap during analysis or conversion. */
uint64_t upper_bound(Kernel *k, N *x) {
  Premise *premise=watch(k,WORD_BOUND,"REFUSE_TRAP",x);
  enter_kernel(k);
  x = whnf(k,x);
  uint64_t r = UINT64_MAX;
  if (x->tag == NUM) r = x->val;
  else if (x->tag == SUB) r = upper_bound(k,x->a[0]);
  else if (x->tag == ADD || x->tag == MUL) {
    uint64_t a = upper_bound(k,x->a[0]);
    uint64_t b = upper_bound(k,x->a[1]);
    if (x->tag == ADD ? b > UINT64_MAX-a : a && b > UINT64_MAX/a)
      refuse(k,"REFUSE_TRAP","cannot prove word operation fits on all inputs");
    r = x->tag == ADD ? a+b : a*b;
  } else if (x->tag == ELIM) {
    uint64_t a = upper_bound(k,x->a[1]);
    uint64_t b = upper_bound(k,x->a[2]);
    r = a > b ? a : b;
  }
  leave_kernel(k);
  finish_watch(k,premise);
  return r;
}

void check_index(Kernel *k, N *size, uint64_t i) {
  Premise *p=watch(k,INDEX_BOUND,"REFUSE_INDEX",size);
  if (p) p->index=i;
  N *bound=whnf(k,size);
  if (bound->tag!=NUM || i>=bound->val)
    refuse(k,"REFUSE_INDEX","index is not below a known bound");
  finish_watch(k,p);
}

static N *arithmetic(Kernel *k, N *x) {
  N *p = whnf(k,x->a[0]), *q = whnf(k,x->a[1]);
  if (p->tag != NUM || q->tag != NUM) return x;
  uint64_t a = p->val, b = q->val;
  if (x->tag == LE || x->tag == EQ)
    return literal(k,DIGIT,x->tag == LE ? a <= b : a == b);
  if (x->tag == SUB) return literal(k,NUM,a < b ? 0 : a-b);
  if (x->tag == ADD ? b > UINT64_MAX-a : a && b > UINT64_MAX/a)
    refuse(k,"REFUSE_TRAP","word arithmetic exceeds the maximum");
  return literal(k,NUM,x->tag == ADD ? a+b : a*b);
}

static N *step(Kernel *k, N *x) {
  N *a;
  switch (x->tag) {
  case GLUE: case INTRO: case UNGLUE:
  case HCOMP: case TRANSP: return kan_step(k,x);
  case REF:
    read_reference(k,x->val);
    return k->defs[x->val].value.x;
  case APP: return beta(k,x);
  case OBSERVE:
    for (int i=0;i<2;i++) {
      N *f=node(k,i ? D1 : D0,1,x->a[2]);
      if (cover_forced(face_nf(k,f),k->ctx.face)) return x->a[1]->a[1+i];
    }
    break;
  case AT: {
    int end = path_end(k,x->a[1]);
    if (end >= 0) return x->a[2]->a[1+end];
    a = whnf(k,x->a[0]);
    if (a->tag == ABS) return open_body(k,a,x->a[1]);
    break;
  }
  case FST: case SND: case WIT: case PAY:
    a = whnf(k,x->a[0]);
    if (a->tag == PACK || a->tag == PAIR) return a->a[x->tag == SND || x->tag == PAY];
    break;
  case ELIM:
    a = whnf(k,x->a[3]);
    if (a->tag == DIGIT) return x->a[1+a->val];
    break;
  case ADD: case MUL: case SUB: case LE: case EQ:
    return arithmetic(k,x);
  }
  return x;
}

static N *head(Kernel *k, N *x, int stop_at_glue) {
  Premise *p=watch(k,stop_at_glue ? GLUE_FORM : HEAD_FORM,"REUSE_SHAPE",x);
  enter_kernel(k);
  for (;;) {
    if (stop_at_glue && x->tag == GLUE) break;
    if (!k->fuel) refuse(k,"CHECK_BUDGET","head reduction limit");
    k->fuel--;
    if (k->observe) k->observe(k,J_HEAD,((uint64_t)x->id<<32)|(unsigned)x->tag);
    N *r = step(k,x);
    if (r == x) break;
    x = r;
  }
  leave_kernel(k);
  if (p) p->b=x;
  finish_watch(k,p);
  return x;
}

N *whnf(Kernel *k, N *x) { return head(k,x,0); }
N *presentation(Kernel *k, N *x) { return head(k,x,1); }

static int under(Kernel *k, N *dom, N *a, N *b, int kind, N *ty) {
  Context save = k->ctx;
  N *v = push(k,NULL,dom);
  N *left, *right, *body = NULL;
  if (kind == PATH) {
    left = at_path(k,a,v,ty);
    right = at_path(k,b,v,ty);
    body = app_typed(k,ty->a[0],v,node(k,INTERVAL,0));
  } else if (kind == PI) {
    left = app_typed(k,a,v,dom);
    right = app_typed(k,b,v,dom);
    body = open_body(k,ty,v);
  } else {
    left = open_body(k,a,v);
    right = open_body(k,b,v);
  }
  int ok = same(k,body,left,right);
  k->ctx = save;
  return ok;
}

static int same_motive(Kernel *k, N *dom, N *a, N *b) {
  Context saved = k->ctx;
  N *v = push(k,NULL,dom);
  int ok = same(k,NULL,app_typed(k,a,v,dom),app_typed(k,b,v,dom));
  k->ctx = saved;
  return ok;
}

static int same_line(Kernel *k, N *a, N *b) {
  return same_motive(k,node(k,INTERVAL,0),a,b);
}

/* Two abbreviations may meet long before weak head normal form. Look
   for that meeting point with bounded single-step reductions, starting
   with the later definition and never calling unbounded whnf(). In a
   common application spine require the same head, arity, domains and
   every argument. No binder is crossed here. A miss just resumes
   ordinary conversion on the original terms. */
static N *spine(N *x, unsigned *arity) {
  *arity=0;
  while (x->tag==APP && *arity<MAX_ARGS) {
    x=x->a[0];
    ++*arity;
  }
  return x;
}

static N *abbreviated_whnf(Kernel *k, N *x, unsigned *remaining, unsigned floor, unsigned depth);

static N *abbreviated_step(Kernel *k, N *x, unsigned *remaining, unsigned floor, unsigned depth) {
  if (!*remaining || !depth || k->fuel<=floor) return x;
  switch (x->tag) {
  case REF:
    --*remaining;
    read_reference(k,x->val);
    return k->defs[x->val].value.x;
  case APP: {
    N *calls[MAX_ARGS], *args[MAX_ARGS], *h=x;
    int left=0;
    while (h->tag==APP && left<MAX_ARGS) {
      calls[left++]=h;
      h=h->a[0];
    }
    N *fn=abbreviated_whnf(k,h,remaining,floor,depth-1), *p=fn;
    if (fn->tag!=LAM) {
      if (fn==h) return x;
      N *result=fn;
      while (left) {
        N *c=calls[--left];
        result=c->count==3 ? app_typed(k,result,c->a[1],c->a[2]) : node(k,APP,2,result,c->a[1]);
        result->external=c->external;
      }
      return result;
    }
    if (!*remaining || k->fuel<=floor) return x;
    --*remaining;
    int n=0;
    while (left && p->tag==LAM) {
      args[n++]=calls[--left]->a[1];
      p=p->a[2];
    }
    N *result=n==1 ? open_body(k,fn,args[0]) : open_many(k,fn,args,n);
    while (left) {
      N *c=calls[--left];
      result=c->count==3 ? app_typed(k,result,c->a[1],c->a[2]) : node(k,APP,2,result,c->a[1]);
      result->external=c->external;
    }
    return result;
  }
  case FST: case SND: case WIT: case PAY: {
    N *a=abbreviated_whnf(k,x->a[0],remaining,floor,depth-1);
    if ((a->tag==PACK || a->tag==PAIR) && *remaining && k->fuel>floor) {
      --*remaining;
      return a->a[x->tag==SND || x->tag==PAY];
    }
    return x;
  }
  case ELIM:
    if (x->a[3]->tag==DIGIT) {
      --*remaining;
      return x->a[1+x->a[3]->val];
    }
    return x;
  case AT:
    if (x->a[1]->tag==END) {
      --*remaining;
      return x->a[2]->a[1+(x->a[1]->val!=0)];
    }
    return x;
  default:
    return x;
  }
}

static N *abbreviated_whnf(Kernel *k, N *x, unsigned *remaining, unsigned floor, unsigned depth) {
  if (!depth || k->fuel<=floor) return x;
  enter_kernel(k);
  while (*remaining && k->fuel>floor) {
    N *next=abbreviated_step(k,x,remaining,floor,depth);
    if (next==x) break;
    x=next;
  }
  leave_kernel(k);
  return x;
}

static N *peel_ref(N *x) {
  for (unsigned d=0;d<8;d++) {
    unsigned m=0;
    N *h=spine(x,&m);
    if (h->tag==REF) return h;
    if (h->tag==FST || h->tag==SND || h->tag==WIT || h->tag==PAY) { x=h->a[0]; continue; }
    return NULL;
  }
  return NULL;
}

static int abbreviated(Kernel *k, N *a, N *b, unsigned *remaining, unsigned floor, int top) {
  while (*remaining && k->fuel>floor) {
    unsigned m, n;
    N *f=spine(a,&m), *g=spine(b,&n);
    if (m && m==n && f->tag==REF && g->tag==REF && f->val==g->val) {
      --*remaining;
      for (;m;m--,a=a->a[0],b=b->a[0]) {
        if (a->count!=b->count || a->external!=b->external) return 0;
        for (int i=a->count-1;i>0;i--) {
          if (same_structure(k,a->a[i],b->a[i])) continue;
          enter_kernel(k);
          int ok=abbreviated(k,a->a[i],b->a[i],remaining,floor,0);
          leave_kernel(k);
          if (!ok) return 0;
        }
      }
      return same_structure(k,a,b);
    }
    int pa=a->tag==FST || a->tag==SND || a->tag==WIT || a->tag==PAY ||
           (a->tag==ELIM && a->a[3]->tag==DIGIT) ||
           (a->tag==AT && a->a[1]->tag==END);
    int pb=b->tag==FST || b->tag==SND || b->tag==WIT || b->tag==PAY ||
           (b->tag==ELIM && b->a[3]->tag==DIGIT) ||
           (b->tag==AT && b->a[1]->tag==END);
    int proj_a=a->tag==FST || a->tag==SND || a->tag==WIT || a->tag==PAY;
    if (proj_a && a->tag==b->tag && a->count==2 && b->count==2 &&
        a->external==b->external && a->a[0]->tag!=PACK && a->a[0]->tag!=PAIR &&
        b->a[0]->tag!=PACK && b->a[0]->tag!=PAIR && same_structure(k,a->a[1],b->a[1])) {
      --*remaining;
      if (same_structure(k,a->a[0],b->a[0])) return 1;
      enter_kernel(k);
      int ok=abbreviated(k,a->a[0],b->a[0],remaining,floor,0);
      leave_kernel(k);
      if (ok) return 1;
      if (!*remaining || k->fuel<=floor) return 0;
    }
    int ra=f->tag==REF || (m && f->tag==LAM);
    int rb=g->tag==REF || (n && g->tag==LAM);
    if (!pa && !pb && !ra && !rb) return 0;
    /* Contract the supplied lambda before expanding the operation it
       wraps, and prefer the later definition so wrappers meet before
       unfolding inside a projection. */
    int left=m && f->tag==LAM;
    int right=n && g->tag==LAM;
    N *ha=peel_ref(a), *hb=peel_ref(b);
    N **side;
    if (left) side=&a;
    else if (right) side=&b;
    else if (pa && !pb) side=(rb && ha && g->tag==REF && g->val>ha->val) ? &b : &a;
    else if (pb && !pa) side=(ra && hb && f->tag==REF && f->val>hb->val) ? &a : &b;
    else if (pa && pb) side=(!hb || (ha && ha->val>=hb->val)) ? &a : &b;
    else side=(ra && (!rb || f->val>=g->val)) ? &a : &b;
    enter_kernel(k);
    N *next=abbreviated_step(k,*side,remaining,floor,16);
    leave_kernel(k);
    if (next==*side) {
      N **other=(side==&a) ? &b : &a;
      if ((other==&a && !pa && !ra) || (other==&b && !pb && !rb)) return 0;
      side=other;
      enter_kernel(k);
      next=abbreviated_step(k,*side,remaining,floor,16);
      leave_kernel(k);
      if (next==*side) return 0;
    }
    *side=next;
    /* Keep bare reference chains unfolding during store trace recording so
       substitution certificates retain the head alias read. */
    if (same_structure(k,a,b) && !(top && k->trace && a->tag==REF)) return 1;
  }
  return 0;
}

static int compare(Kernel *k, N *ty, N *a, N *b) {
  if (a == b || same_structure(k,a,b)) return 1;
  unsigned remaining=64;
  unsigned floor=k->fuel>4096 ? k->fuel-4096 : 0;
  if (k->depth+80<MAX_DEPTH && k->fuel>4096 && abbreviated(k,a,b,&remaining,floor,1)) return 1;
  N *a0 = a, *b0 = b;
  a = whnf(k,a);
  b = whnf(k,b);
  if (a == b || ((a != a0 || b != b0) && same_structure(k,a,b))) return 1;
  if (path_tag(a->tag) && path_tag(b->tag))
    return cover_equal(path_nf(k,a),path_nf(k,b),k->ctx.face);
  if (a->tag >= BOTTOM && a->tag <= OR && b->tag >= BOTTOM && b->tag <= OR)
    return cover_equal(face_nf(k,a),face_nf(k,b),k->ctx.face);
  if ((a->tag == NO_ARMS || a->tag == ARM) && (b->tag == NO_ARMS || b->tag == ARM))
    return cover_equal(extent(k,a),extent(k,b),k->ctx.face) && compatible(k,a,b);
  if ((a->tag == DVAR || (a->tag >= TEND && a->tag <= TJOIN)) &&
      (b->tag == DVAR || (b->tag >= TEND && b->tag <= TJOIN))) {
    Twist *x = twist_nf(k,a), *y = twist_nf(k,b);
    return cover_equal(&x->pos,&y->pos,k->ctx.face) &&
           cover_equal(&x->neg,&y->neg,k->ctx.face);
  }
  if (ty) {
    ty = whnf(k,ty);
    if (ty->tag == GLUE && (a->tag == INTRO || b->tag == INTRO))
      return glue_equal(k,ty,a,b);
    if (ty->tag == PI && (a->tag == LAM || b->tag == LAM))
      return under(k,ty->a[0],a,b,PI,ty);
    if (ty->tag == PATH && (a->tag == ABS || b->tag == ABS))
      return under(k,node(k,INTERVAL,0),a,b,PATH,ty);
    if ((ty->tag == SIG || ty->tag == PROD) &&
        (a->tag == PACK || b->tag == PACK || a->tag == PAIR || b->tag == PAIR)) {
      int first = ty->tag == SIG ? WIT : FST;
      int second = ty->tag == SIG ? PAY : SND;
      N *xa = node(k,first,2,a,ty), *xb = node(k,first,2,b,ty);
      if (!same(k,ty->a[0],xa,xb)) return 0;
      N *cod = ty->tag == SIG ? open_body(k,ty,xa) : ty->a[1];
      return same(k,cod,node(k,second,2,a,ty),node(k,second,2,b,ty));
    }
  }
  if (a->tag != b->tag || a->val != b->val) return 0;
  if (a->tag == APP) {
    /* Surface applications retain the checked domain. Generated
       applications may share it after their heads agree. */
    if (!same(k,NULL,a->a[0],b->a[0])) return 0;
    N *x = a->count == 3 ? a->a[2] : NULL;
    N *y = b->count == 3 ? b->a[2] : NULL;
    if (x && y && !same(k,NULL,x,y)) return 0;
    return same(k,x ? x : y,a->a[1],b->a[1]);
  }
  if (a->tag == FST || a->tag == SND || a->tag == WIT || a->tag == PAY) {
    N *x = a->count == 2 ? a->a[1] : NULL;
    N *y = b->count == 2 ? b->a[1] : NULL;
    if (x && y && !same(k,NULL,x,y)) return 0;
    return same(k,x ? x : y,a->a[0],b->a[0]);
  }
  if (a->count != b->count) return 0;
  if (a->tag == VAR) return 0;
  if (a->tag == EDGE)
    return same(k,NULL,a->a[0],b->a[0]) && same(k,a->a[0],a->a[1],b->a[1]) &&
           same(k,a->a[0],a->a[2],b->a[2]);
  if (a->tag == OBSERVE)
    return same(k,NULL,a->a[1],b->a[1]) && same(k,a->a[1],a->a[0],b->a[0]) &&
           same(k,NULL,a->a[2],b->a[2]);
  if (a->tag == ELIM) {
    N *bit = node(k,BIT,0);
    if (!same_motive(k,bit,a->a[0],b->a[0])) return 0;
    for (int i = 0; i <= 1; i++)
      if (!same(k,app_typed(k,a->a[0],literal(k,DIGIT,i),bit),
                a->a[1+i],b->a[1+i])) return 0;
    return same(k,bit,a->a[3],b->a[3]);
  }
  if (a->tag == AT)
    return same(k,NULL,a->a[2],b->a[2]) && same(k,NULL,a->a[1],b->a[1]) &&
           same(k,a->a[2],a->a[0],b->a[0]);
  if (a->tag == UNGLUE)
    return same(k,NULL,a->a[0],b->a[0]) && same(k,a->a[0],a->a[1],b->a[1]);
  if (a->tag == INTRO)
    return same(k,NULL,a->a[0],b->a[0]) && same(k,NULL,a->a[1],b->a[1]) &&
           same(k,a->a[0]->a[0],a->a[2],b->a[2]);
  if (a->tag == HCOMP)
    return same(k,NULL,a->a[0],b->a[0]) && same(k,NULL,a->a[1],b->a[1]) &&
           same(k,a->a[0],a->a[2],b->a[2]);
  if (a->tag == TRANSP)
    return same_line(k,a->a[0],b->a[0]) && same(k,NULL,a->a[1],b->a[1]) &&
           same(k,app_typed(k,a->a[0],literal(k,END,a->val),node(k,INTERVAL,0)),a->a[2],b->a[2]);
  if (a->tag == PATH) {
    /* Compare the families under a fresh name first. Each boundary
       then has a common type, including for a path stored on @. */
    int ok = same_line(k,a->a[0],b->a[0]);
    N *iv = node(k,INTERVAL,0);
    for (int e = 0; ok && e < 2; e++)
      ok = same(k,app_typed(k,a->a[0],literal(k,END,e),iv),a->a[1+e],b->a[1+e]);
    return ok;
  }
  if (a->tag == PI || a->tag == SIG || a->tag == ABS || a->tag == LAM)
    return same(k,NULL,a->a[0],b->a[0]) && under(k,a->a[0],a,b,0,NULL);
  for (int i = 0; i < a->count; ++i)
    if (!same(k,NULL,a->a[i],b->a[i])) return 0;
  return 1;
}

static void describe(N *x, char buf[40]) {
  if (x->tag == NUM || x->tag == FIN_LIT)
    snprintf(buf,40,"%llu",(unsigned long long)x->val);
  else if (x->tag == UNIV || x->tag == DIGIT || x->tag == SHAPE)
    snprintf(buf,40,"%s %u",tag_name(x->tag),(unsigned)x->val);
  else if (x->tag == VAR || x->tag == DVAR || x->tag == PVAR)
    snprintf(buf,40,"%s#%u",tag_name(x->tag),x->id);
  else snprintf(buf,40,"%s",tag_name(x->tag));
}

int same(Kernel *k, N *ty, N *a, N *b) {
  Premise *p=watch(k,CONVERT,"FACE_OVERLAP",a);
  if (p) { p->type=ty; p->b=b; }
  if (k->conversions>=k->conversion_limit)
    refuse(k,"CONVERSION_LIMIT","conversion budget exhausted");
  ++k->conversions;
  if (k->observe) k->observe(k,J_CONVERT,((uint64_t)a->id<<32)|b->id);
  enter_kernel(k);
  int r = compare(k,ty,a,b);
  if (!r && !k->different[0]) {
    char l[40], h[40];
    describe(whnf(k,a),l);
    describe(whnf(k,b),h);
    snprintf(k->different,sizeof k->different,"%s vs %s",l,h);
  }
  leave_kernel(k);
  finish_watch(k,p);
  return r;
}

void demand(Kernel *k, N *ty, N *a, N *b, const char *code) {
  Premise *p=watch(k,CONVERT,code,a);
  if (p) { p->type=ty; p->b=b; }
  k->different[0] = 0;
  if (!same(k,ty,a,b)) {
    char msg[180];
    snprintf(msg,sizeof msg,"cannot convert %s to %s (%s)",
             tag_name(whnf(k,a)->tag),tag_name(whnf(k,b)->tag),k->different);
    refuse(k,code,msg);
  }
  finish_watch(k,p);
}
