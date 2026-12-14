#include "kernel/kernel.h"

int cell_meet(Cell *out, Cell a, Cell b) {
  out->zero = a.zero | b.zero;
  out->one  = a.one  | b.one;
  return !(out->zero & out->one);
}

static int below(Cell a, Cell b) {
  return !(b.zero & ~a.zero) && !(b.one & ~a.one);
}

int cover_forced(const Cover *c, Cell on) {
  for (int i = 0; i < c->n; i++) if (below(on,c->a[i])) return 1;
  return 0;
}

int cover_insert(Cover *c, Cell term) {
  if (term.zero & term.one) return 0;
  if (cover_forced(c,term)) return 1;
  int k = 0;
  for (int i = 0; i < c->n; ++i)
    if (!below(c->a[i],term)) c->a[k++] = c->a[i];
  if (k == COVER_MAX) return 0;
  c->a[k] = term;
  c->n = k+1;
  return 1;
}

static int strictly_dominated(const Cover *c, Cell x) {
  for (int i = 0; i < c->n; i++)
    if (below(x,c->a[i]) && (x.zero != c->a[i].zero || x.one != c->a[i].one))
      return 1;
  return 0;
}

int cover_or(Cover *out, const Cover *a, const Cover *b) {
  Cover r = {0};
  for (int i = 0; i < a->n; i++) {
    if (a->a[i].zero & a->a[i].one) return 0;
    if (!cover_forced(b,a->a[i]) && !strictly_dominated(a,a->a[i]) &&
        !cover_insert(&r,a->a[i])) return 0;
  }
  for (int j = 0; j < b->n; j++) {
    if (b->a[j].zero & b->a[j].one) return 0;
    if (!strictly_dominated(b,b->a[j]) && !cover_insert(&r,b->a[j])) return 0;
  }
  *out = r;
  return 1;
}

int cover_and(Cover *out, const Cover *a, const Cover *b) {
  Cover r = {0};
  for (int i = 0; i < a->n; i++) for (int j = 0; j < b->n; j++) {
    Cell meet;
    if (!cell_meet(&meet,a->a[i],b->a[j])) continue;
    uint64_t az = a->a[i].zero, ao = a->a[i].one;
    for (int p = 0; p < a->n; p++)
      if (below(meet,a->a[p])) { az &= a->a[p].zero; ao &= a->a[p].one; }
    uint64_t bz = b->a[j].zero, bo = b->a[j].one;
    for (int q = 0; q < b->n; q++)
      if (below(meet,b->a[q])) { bz &= b->a[q].zero; bo &= b->a[q].one; }
    if ((az | bz) != meet.zero || (ao | bo) != meet.one) continue;
    if (!cover_insert(&r,meet)) return 0;
  }
  *out = r;
  return 1;
}

int cover_implies(const Cover *a, const Cover *b, Cell on) {
  for (int i = 0; i < a->n; i++) {
    Cell meet;
    if (cell_meet(&meet,a->a[i],on) && !cover_forced(b,meet)) return 0;
  }
  return 1;
}

int cover_equal(const Cover *a, const Cover *b, Cell on) {
  return cover_implies(a,b,on) && cover_implies(b,a,on);
}

static int polynomial(const Cover *p, int n) {
  if (!p || p->n < 0 || p->n > COVER_MAX) return 0;
  for (int j = 0; j < p->n; j++)
    if (p->a[j].zero || (p->a[j].one >> n)) return 0;
  return 1;
}

int path_face(Cover *out, const Cover *p, int end) {
  if (!polynomial(p,AXES) || (end != 0 && end != 1)) return 0;
  if (end) { *out = *p; return 1; }
  /* Each join alternative needs a zero factor. This is an endpoint
     equation, not complementation in the lattice of faces. */
  Cover r = {1,{{0,0}}};
  for (int i = 0; i < p->n; i++) {
    Cover clause = {0};
    for (int j = 0; j < AXES; j++) {
      uint64_t b = UINT64_C(1) << j;
      if (p->a[i].one & b) clause.a[clause.n++] = (Cell){b,0};
    }
    if (!cover_and(&r,&r,&clause)) return 0;
  }
  *out = r;
  return 1;
}

/* A twist is a pair of lattice polynomials. Rev only changes coordinates.
   Neither coordinate is defined as the complement of the other. */
Twist *twist_nf(Kernel *k, N *x) {
  enter_kernel(k);
  Twist *r = allocate(k,sizeof *r);
  if (x->tag == TEND) {
    r->pos.n = x->val != 0;
    r->neg.n = !r->pos.n;
  } else if (x->tag == DVAR) {
    int i = k->ctx.directed;
    Local *l = k->ctx.locals;
    for (; l; l = l->prev) if (l->var->tag == DVAR) {
      i--;
      if (l->var == x) break;
    }
    if (!l || i < 0) refuse(k,"DIM_SCOPE","unbound directed name");
    r->pos.n = r->neg.n = 1;
    r->pos.a[0].one = D_BIT(2*i);
    r->neg.a[0].one = D_BIT(2*i+1);
  } else if (x->tag == REV) {
    Twist *a = twist_nf(k,x->a[0]);
    r->pos = a->neg;
    r->neg = a->pos;
  } else if (x->tag == TMEET || x->tag == TJOIN) {
    Twist *a = twist_nf(k,x->a[0]);
    Twist *b = twist_nf(k,x->a[1]);
    int meet = x->tag == TMEET;
    if (!(meet ? cover_and : cover_or)(&r->pos,&a->pos,&b->pos) ||
        !(meet ? cover_or : cover_and)(&r->neg,&a->neg,&b->neg))
      refuse(k,"DIM_LIMIT","twisted polynomial exceeds the clause bound");
  } else refuse(k,"DIM_SORT","expected a twisted pair");
  leave_kernel(k);
  return r;
}

/* Positive expressions preserve the product order (p increasing, n
   decreasing). Endpoints are allowed as restrictions but not as edges. */
int allowed_map(const Twist *t, int edge) {
  uint64_t pos = 0;
  for (int i = 0; i < D_MAX; i++) pos |= D_BIT(2*i);
  for (int i = 0; i < t->pos.n; i++) if (t->pos.a[i].one & ~pos) return 0;
  for (int i = 0; i < t->neg.n; i++) if (t->neg.a[i].one & ~(pos << 1)) return 0;
  Cell zero = {pos,pos << 1}, one = {pos << 1,pos};
  int p0 = cover_forced(&t->pos,zero), n0 = cover_forced(&t->neg,zero);
  int p1 = cover_forced(&t->pos,one), n1 = cover_forced(&t->neg,one);
  return p0 != n0 && p1 != n1 && (!edge || (!p0 && p1));
}
