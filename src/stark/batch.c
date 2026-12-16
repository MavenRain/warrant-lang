#include "stark/internal.h"

void release_batch(Batch *b) {
  for (unsigned col=0; col<4; ++col) free(b->linear[col]);
}

/* Combine the verifier's sparse equations with weights 1,beta,... .
   Summing L_A*A + L_B*B + L_C*C + L_0 over H evaluates this one
   equation. Constants can be assigned to any row of H. */
int coefficients(Batch *b, const Run *r, Fp beta) {
  b->n=r->n; b->size=STRIDE*r->n;
  for (unsigned col=0; col<4; ++col) {
    b->linear[col]=calloc(b->size,sizeof(Fp));
    if (!b->linear[col]) return 0;
  }
  Fp weight=fp_one;
  for (unsigned j=0; j<r->equations; ++j) {
    Fp *constant=&b->linear[3][j%r->n];
    *constant=fp_add(*constant,fp_mul(weight,r->linear[j].constant));
    for (unsigned i=r->linear[j].first; i<r->linear[j+1].first; ++i) {
      const RunTerm *t=&r->items[i];
      unsigned w=t->wire.index;
      Fp *x=&b->linear[w%3][w/3];
      *x=fp_add(*x,fp_mul(weight,t->coefficient));
    }
    weight=fp_mul(weight,beta);
  }
  return 1;
}

void extend_coefficients(Batch *b) {
  Fp shift=fp_u64(3);
  for (unsigned j=0; j<4; ++j) {
    fp_fft(b->linear[j],b->n,1);
    fp_coset(b->linear[j],b->size,shift);
  }
  /* x^(n/2) has period 32, 1/(x^n-1) has period 16. */
  Fp lift=fp_pow(shift,b->n/2), w=fp_root(2*STRIDE);
  for (unsigned i=0; i<2*STRIDE; ++i) {
    b->lift[i]=lift;
    if (i<STRIDE) b->inverse[i]=fp_inv(fp_sub(fp_mul(lift,lift),fp_one));
    lift=fp_mul(lift,w);
  }
}

Fp contribution(const Batch *b, unsigned i, const Fp *row) {
  Fp y=b->linear[3][i];
  for (unsigned j=0; j<3; ++j) y=fp_add(y,fp_mul(b->linear[j][i],row[j]));
  return y;
}

/* On L, Z_H is nonzero. Test the two quotients together with both
   degree tests for the trace columns, the sum and the one-time mask. */
Fp combine(const Batch *b, unsigned i, const Fp *row, Fp sum, Fp next) {
  Fp lift=b->lift[i%(2*STRIDE)], inv=b->inverse[i%STRIDE];
  Fp mul=fp_sub(fp_mul(row[0],row[1]),row[2]);
  Fp difference=fp_sub(fp_sub(next,sum),contribution(b,i,row));
  Fp q=fp_add(fp_mul(b->mix[7],mul),fp_mul(b->mix[8],difference));
  Fp value=fp_add(row[3],fp_add(fp_mul(b->mix[6],sum),fp_mul(q,inv)));
  for (unsigned j=0; j<3; ++j) {
    Fp c=fp_add(b->mix[j],fp_mul(lift,b->mix[j+3]));
    value=fp_add(value,fp_mul(c,row[j]));
  }
  return value;
}

Fp fold_pair(Fp left, Fp right, Fp alpha_over_x, Fp half) {
  Fp even=fp_add(left,right), twice_x_odd=fp_sub(left,right);
  return fp_mul(half,fp_add(even,fp_mul(alpha_over_x,twice_x_odd)));
}
