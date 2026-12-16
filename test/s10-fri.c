/* A separate coefficient-domain prover for the public all-zero result.
   No private data. Rebuild every tree and path for each negative case.
   This test does not link the production prover. */
#include <assert.h>
#include <stdio.h>

#include "stark/internal.h"

enum { N=RUN_MIN, D=2*N, M=STRIDE*N, H=11 };

static Fp *polynomial(unsigned size) {
  Fp *p=calloc(size,sizeof *p);
  assert(p);
  return p;
}

static void bind_tree(Tree *t, Transcript *tr, Proof *p, unsigned size, unsigned width) {
  assert(commit(t,tr->phase,size,width));
  assert(proof_put(p,t->nodes[1].bytes,64));
  absorb(tr,t->nodes[1]);
}

static void exercise(unsigned degree, int corrupt) {
  Run *r=run_new();
  assert(r && run_finish(r,(Wire){0},fp_zero,N) && run_valid(r));
  Tree *trees=calloc(H+2,sizeof *trees);
  View *v=malloc(sizeof *v);
  Proof p={malloc(PROOF_LIMIT),0};
  assert(trees && v && p.data);
  Hash id=run_hash("toy",3);
  Transcript tr;
  unsigned char prefix[PREFIX_BYTES];
  begin_protocol(&tr,prefix,N,id);
  assert(proof_put(&p,prefix,sizeof prefix));

  /* A=C=0, B=1, U=X^degree. Compute the public sum directly from
     the equations in their source order, independently of batch.c. */
  for (unsigned i=0; i<WIDTH; ++i) trees[0].column[i]=polynomial(M);
  for (unsigned i=0; i<M; ++i) trees[0].column[1][i]=fp_one;
  Fp shift=fp_u64(3);
  trees[0].column[3][degree]=fp_one;
  fp_coset(trees[0].column[3],M,shift);
  bind_tree(trees,&tr,&p,M,WIDTH);
  Fp *s=trees[1].column[0]=polynomial(M);
  Fp beta=coin(&tr,0), weight=fp_one;
  for (unsigned j=0; j<r->equations; ++j) {
    s[j%N]=fp_add(s[j%N],fp_mul(weight,r->linear[j].constant));
    for (unsigned i=r->linear[j].first; i<r->linear[j+1].first; ++i) {
      unsigned w=r->items[i].wire.index;
      if (w%3==1) s[w/3]=fp_add(s[w/3],fp_mul(weight,r->items[i].coefficient));
    }
    weight=fp_mul(weight,beta);
  }
  Fp running=fp_zero;
  for (unsigned i=0; i<N; ++i) {
    Fp next=fp_add(running,s[i]);
    s[i]=running; running=next;
  }
  assert(fp_equal(running,fp_zero));
  fp_fft(s,N,1);
  Fp *coeff=polynomial(D+1);
  memcpy(coeff,s,N*sizeof(Fp));
  fp_coset(s,M,shift);
  bind_tree(trees+1,&tr,&p,M,1);

  /* No masks are needed for this public vector. Both quotients are
     the zero polynomial, since S(gX)-S(X) and Y agree in degree <N. */
  Fp scale=coin(&tr,6);
  for (unsigned i=0; i<N; ++i) coeff[i]=fp_mul(coeff[i],scale);
  coeff[0]=fp_add(coeff[0],coin(&tr,1));
  coeff[N/2]=fp_add(coeff[N/2],coin(&tr,4));
  coeff[degree]=fp_one;
  for (unsigned j=0; j<H; ++j) {
    unsigned size=M>>j, top=D>>j;
    Fp *values=trees[j+2].column[0]=polynomial(size);
    memcpy(values,coeff,(top+1)*sizeof(Fp));
    fp_coset(values,size,shift);
    bind_tree(trees+2+j,&tr,&p,size,1);
    Fp alpha=coin(&tr,0);
    for (unsigned i=0; i<top/2; ++i)
      coeff[i]=fp_add(coeff[2*i],fp_mul(alpha,coeff[2*i+1]));
    coeff[top/2]=coeff[top];
    if (corrupt && j==3) coeff[0]=fp_add(coeff[0],fp_one);
    shift=fp_mul(shift,shift);
  }
  assert(fp_equal(coeff[1],degree==D ? fp_one : fp_zero));
  Hash salt;
  unsigned char raw[32];
  assert(random_bytes(salt.bytes,64));
  fp_encode(raw,coeff[0]);
  absorb(&tr,last_root(tr.phase,salt,coeff[0]));
  assert(proof_put(&p,raw,32) && proof_put(&p,salt.bytes,64) && proof_put(&p,tr.state.bytes,64));
  size_t header=p.used;
  assert(header==stark_header_size(N));
  unsigned queries[QUERIES];
  draw_queries(&tr,queries,M);
  for (unsigned j=0; j<H+2; ++j) {
    positions(v,j,trees[j].size,queries);
    assert(expose(&p,trees+j,v));
  }
  Reader reader={p.data+header,p.used-header};
  for (unsigned j=0; j<H+2; ++j) {
    positions(v,j,trees[j].size,queries);
    assert(authenticate(&reader,trees[j].nodes[1],j,trees[j].size,v));
    free_tree(trees+j);
  }
  assert(!reader.left);
  assert(stark_verify(r,id,p.data,p.used)==(degree==D-1 && !corrupt));
  run_free(r);
  free(coeff); free(trees); free(v); free(p.data);
}

int main(void) {
  assert(fp_init());
  exercise(D-1,0);
  exercise(D,0);
  exercise(D-1,1);
  puts("S10 independent FRI degrees 2047/2048 and wrong fold with valid paths ok");
  return 0;
}
