/* Scope and simultaneous substitution. Derived from Purview, see docs/TRUST.md. */
#include <stdarg.h>
#include <stdlib.h>
#include <string.h>
#include "kernel/kernel.h"

void refuse(Kernel *k, const char *code, const char *why) {
  int line = k->site ? k->site->line : 1;
  int col = k->site ? k->site->col : 1;
  diag_fail(&k->diag,code,k->name,"%s:%d:%d: %s",k->file,line,col,why);
  longjmp(*k->abort,1);
}

void enter_kernel(Kernel *k) {
  if (!k->fuel) refuse(k,"CHECK_BUDGET","work limit while checking the term");
  k->fuel--;
  if (k->depth >= MAX_DEPTH) {
    if (k->observe) k->observe(k,J_FULL,0);
    refuse(k,"CHECK_DEPTH","term nesting limit");
  }
  k->depth++;
  if (k->observe) k->observe(k,J_ENTER,0);
}

void leave_kernel(Kernel *k) {
  k->depth--;
  if (k->observe) k->observe(k,J_LEAVE,0);
}

void *allocate(Kernel *k, size_t bytes) {
  void *p = arena_alloc(&k->arena,bytes);
  if (!p) refuse(k,"CHECK_MEMORY","checker allocation limit");
  return p;
}

N *reserve_node(Kernel *k, int tag, int count) {
  N *x = allocate(k,sizeof(N) + (size_t)count * sizeof(N *));
  x->id = ++k->serial;
  x->tag = tag;
  x->external = tag == INTERVAL || tag == SHAPE || tag == EDGE;
  x->count = count;
  return x;
}

N *node(Kernel *k, int tag, int count, ...) {
  N *x = reserve_node(k,tag,count);
  va_list ap;
  va_start(ap,count);
  for (int i = 0; i < count; i++) x->a[i] = va_arg(ap,N *);
  va_end(ap);
  return x;
}

N *literal(Kernel *k, int tag, uint64_t val) {
  N *x = reserve_node(k,tag,0);
  x->val = val;
  return x;
}

N *universe(Kernel *k, int level) {
  N *u = literal(k,UNIV,(uint64_t)level);
  u->external = level >= 2; /* classifiers without a higher guest universe */
  return u;
}

N *bind(Kernel *k, int tag, N *dom, N *x, N *body) {
  N *r = node(k,tag,3,dom,x,body);
  if (tag == PI) r->external = dom->external || body->external;
  return r;
}

int variable_sort(int domain) {
  return domain == INTERVAL ? PVAR : domain == SHAPE ? DVAR : VAR;
}

N *arrow(Kernel *k, N *dom, N *cod) {
  return bind(k,PI,dom,node(k,variable_sort(dom->tag),0),cod);
}

N *app_typed(Kernel *k, N *f, N *a, N *dom) { return node(k,APP,3,f,a,dom); }

N *at_path(Kernel *k, N *p, N *i, N *type) {
  return node(k,AT,3,p,i,type);
}

N *constant_line(Kernel *k, N *x) {
  return bind(k,LAM,node(k,INTERVAL,0),node(k,PVAR,0),x);
}

Local *lookup(Kernel *k, const char *name) {
  for (Local *l = k->ctx.locals; l; l = l->prev)
    if (l->name && !strcmp(name,l->name)) {
      return l;
    }
  return NULL;
}

N *push(Kernel *k, const char *name, N *dom) {
  Local *l = allocate(k,sizeof *l);
  int tag = variable_sort(dom->tag);
  if (dom->tag == INTERVAL) {
    if (k->ctx.paths == P_MAX) refuse(k,"DIM_LIMIT","too many path names");
    k->ctx.paths++;
  }
  if (dom->tag == SHAPE) {
    if (k->ctx.directed == D_MAX) refuse(k,"DIM_LIMIT","too many directed names");
    k->ctx.directed++;
  }
  *l = (Local){name,node(k,tag,0),dom,k->ctx.locals};
  k->ctx.locals = l;
  return l->var;
}

typedef struct Image Image;
struct Image {
  N *from, *to;
  const Image *tail;
};

/* Variables are distinct objects. Freshen each crossed binder and stop
   at a replacement, even if it mentions other variables in the domain.
   References are closed. No evaluation takes place during substitution. */
static N *replace(Kernel *k, N *x, const Image *env) {
  enter_kernel(k);
  N *r = x;
  if (x->tag == VAR || x->tag == PVAR || x->tag == DVAR) {
    for (const Image *e = env; e; e = e->tail)
      if (x == e->from) { r = e->to; break; }
  } else if (x->tag == PI || x->tag == SIG || x->tag == LAM || x->tag == ABS) {
    N *dom = replace(k,x->a[0],env);
    N *v = node(k,x->a[1]->tag,0);
    Image under = {x->a[1],v,env};
    r = bind(k,x->tag,dom,v,replace(k,x->a[2],&under));
  } else if (x->count) {
    for (int j = 0; j < x->count; j++) {
      N *part = replace(k,x->a[j],env);
      if (part != x->a[j] && r == x) {
        r = reserve_node(k,x->tag,x->count);
        r->external = x->external;
        r->val = x->val;
        memcpy(r->a,x->a,(size_t)x->count * sizeof(N *));
      }
      if (r != x) r->a[j] = part;
    }
  }
  leave_kernel(k);
  return r;
}

N *open_body(Kernel *k, N *binder, N *a) {
  Image env = {binder->a[1],a,NULL};
  N *result = replace(k,binder->a[2],&env);
  return result;
}

int mentions(Kernel *k, N *term, N *v) {
  enter_kernel(k);
  int found = term == v;
  for (int j = 0; j < term->count && !found; j++) found = mentions(k,term->a[j],v);
  leave_kernel(k);
  return found;
}

/* Adjacent checked lambda binders form a telescope. Each image has
   already been checked at the domain with the earlier images applied.
   Do one traversal of the remaining body, never of the images. */
N *open_many(Kernel *k, N *fn, N *const *args, int n) {
  if (n < 1 || n > MAX_ARGS) refuse(k,"CHECK_ARITY","invalid substitution length");
  Image env[MAX_ARGS];
  N *p = fn;
  for (int i = 0; i < n; i++) {
    if (p->tag != LAM) refuse(k,"CHECK_INTERNAL","expected a lambda prefix");
    env[i] = (Image){p->a[1],args[i],i ? &env[i-1] : NULL};
    p = p->a[2];
  }
  N *result = replace(k,p,&env[n-1]);
  return result;
}

static uint64_t mix64(uint64_t h, uint64_t v) {
  return h ^ (v + UINT64_C(0x9e3779b97f4a7c15) + (h << 6) + (h >> 2));
}

static uint64_t node_fp(Kernel *k, N *x) {
  if (!x) return 0;
  if (x->fp) return x->fp;
  enter_kernel(k);
  uint64_t h = mix64(UINT64_C(0xcbf29ce484222325),(uint64_t)x->tag + 1);
  h = mix64(h,(uint64_t)x->count);
  h = mix64(h,x->val);
  h = mix64(h,(uint64_t)x->external);
  for (int i = 0; i < x->count; i++) h = mix64(h,node_fp(k,x->a[i]));
  leave_kernel(k);
  if (!h) h = 1;
  x->fp = h;
  return h;
}

typedef struct StructPair StructPair;
struct StructPair { N *a, *b; const StructPair *prev; };

/* Literal structural equality up to fresh binder names. */
static int identical(Kernel *k, N *x, N *y, const StructPair *scope,
                     unsigned *seen_a, unsigned *seen_b) {
  if (!x || !y || x->tag != y->tag || x->count != y->count || x->val != y->val ||
      x->external != y->external) return 0;
  if (x->tag <= DVAR) {
    for (const StructPair *p = scope; p; p = p->prev)
      if (x == p->a || y == p->b) return x == p->a && y == p->b;
    return x == y;
  }
  if (node_fp(k,x) != node_fp(k,y)) return 0;
  if (!scope) {
    if (x == y) return 1;
    unsigned h = ((x->id * 2654435761u) ^ (y->id * 2246822519u)) & 255u;
    if (seen_a[h] == x->id && seen_b[h] == y->id) return 1;
  }
  enter_kernel(k);
  int ok = 1;
  if (x->tag == PI || x->tag == SIG || x->tag == ABS || x->tag == LAM) {
    StructPair here = {x->a[1],y->a[1],scope};
    ok = here.a->tag == here.b->tag &&
         identical(k,x->a[0],y->a[0],scope,seen_a,seen_b) &&
         identical(k,x->a[2],y->a[2],&here,seen_a,seen_b);
  } else {
    for (int i = 0; i < x->count && ok; i++)
      ok = identical(k,x->a[i],y->a[i],scope,seen_a,seen_b);
  }
  leave_kernel(k);
  if (ok && !scope) {
    unsigned h = ((x->id * 2654435761u) ^ (y->id * 2246822519u)) & 255u;
    seen_a[h] = x->id;
    seen_b[h] = y->id;
  }
  return ok;
}

int same_structure(Kernel *k, N *x, N *y) {
  if (x == y) return 1;
  if (!x || !y || x->tag != y->tag || x->count != y->count || x->val != y->val ||
      x->external != y->external) return 0;
  if (x->tag <= DVAR) return 0;
  if (node_fp(k,x) != node_fp(k,y)) return 0;
  unsigned seen_a[256] = {0}, seen_b[256] = {0};
  return identical(k,x,y,NULL,seen_a,seen_b);
}
