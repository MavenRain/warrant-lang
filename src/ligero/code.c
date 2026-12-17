#include "ligero/internal.h"

/* Map wire 3*i+j to share row 3*(i/K)+j and message slot i%K.
   Start at beta, since a fixed malformed mask could cancel an
   equation whose weight was constant. */
int lg_linear(LgLinear *map, const Run *r, Fp beta) {
  unsigned rows=3*(r->n/LG_K);
  map->weights=calloc(rows*LG_N,sizeof(Fp));
  if (!map->weights) return 0;
  Fp w=beta;
  map->constant=fp_zero;
  for (unsigned e=0; e<r->equations; ++e) {
    map->constant=fp_add(map->constant,fp_mul(w,r->linear[e].constant));
    for (unsigned i=r->linear[e].first; i<r->linear[e+1].first; ++i) {
      const RunTerm *t=&r->items[i];
      unsigned wire=t->wire.index, gate=wire/3, row=3*(gate/LG_K)+wire%3;
      Fp *slot=&map->weights[row*LG_N+gate%LG_K];
      *slot=fp_add(*slot,fp_mul(w,t->coefficient));
    }
    w=fp_mul(w,beta);
  }
  for (unsigned i=0; i<rows; ++i) {
    Fp *row=map->weights+i*LG_N;
    fp_fft(row,LG_K,1);
    fp_coset(row,LG_N,fp_u64(3));
  }
  return 1;
}

/* The local check of one party's view. The last three entries are
   independent blinders committed before the projection weights. */
LgPoint lg_point(const LgInstance *in, const LgCoins *coins, const LgLinear *map,
                 unsigned col, const Fp *v) {
  unsigned rows=3*in->blocks;
  LgPoint p={v[rows],v[rows+1],v[rows+2]};
  for (unsigned j=0; j<rows; ++j) {
    p.degree=fp_add(p.degree,fp_mul(coins->degree[j],v[j]));
    p.linear=fp_add(p.linear,fp_mul(map->weights[j*LG_N+col],v[j]));
  }
  for (unsigned b=0; b<in->blocks; ++b) {
    Fp delta=fp_sub(fp_mul(v[3*b],v[3*b+1]),v[3*b+2]);
    p.product=fp_add(p.product,fp_mul(coins->product[b],delta));
  }
  return p;
}
