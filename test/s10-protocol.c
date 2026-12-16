/* Recompute the public constraints with no opening values or witness.
   Exercise the protocol against invalid assignments even when an honest
   command would decline them before the polynomial construction. */
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "stark/proof.h"

static Run *relation(uint64_t x, uint64_t y, uint64_t z, uint64_t result) {
  Run *r=run_new();
  assert(r);
  Wire a=gate(r,R_PRODUCT,0,fp_u64(x),fp_u64(y),fp_u64(z));
  equation(r,fp_sub(fp_zero,fp_u64(8)));
  term(r,a,fp_one);
  term(r,lane(a,1),fp_one);
  assert(run_finish(r,lane(a,2),fp_u64(result),0));
  return r;
}

static void invalid(const Run *claim, Run *bad, Hash statement) {
  assert(!run_valid(bad));
  Proof p={0};
  assert(stark_encode(bad,statement,&p));
  assert(!stark_verify(claim,statement,p.data,p.used));
  free(p.data);
  run_free(bad);
}

int main(void) {
  {
    unsigned char raw[32]={1};
    Fp decoded;
    assert(!fp_ready());
    assert(!fp_decode(&decoded,raw));
    assert(!run_new());
    Run *stub=calloc(1,sizeof *stub);
    assert(stub);
    stub->n=RUN_MIN;
    stub->live=2;
    Proof early={0};
    Hash h={0};
    assert(!run_valid(stub) && !run_digest(stub,&h));
    assert(!stark_encode(stub,h,&early) && !early.data);
    unsigned char buf[1024]={0};
    assert(!stark_verify(stub,h,buf,sizeof buf));
    free(stub);
  }
  assert(fp_init());
  assert(fp_ready());
  Hash id=run_hash("independent statement",21);
  Run *receiver=relation(0,0,0,15), *a=relation(3,5,15,15), *b=relation(0,0,0,16);
  Proof p={0}, q={0};
  assert(stark_encode(a,id,&p) && stark_encode(a,id,&q));
  assert(stark_verify(receiver,id,p.data,p.used));
  assert(stark_verify(receiver,id,q.data,q.used));
  assert(p.used!=q.used || memcmp(p.data,q.data,p.used));
  printf("S10 independent proofs %zu and %zu bytes\n",p.used,q.used);
  free(q.data);
  assert(!stark_verify(b,id,p.data,p.used));
  assert(!stark_verify(receiver,run_hash("substitution",12),p.data,p.used));
  assert(!stark_verify(receiver,id,p.data,p.used-1));
  assert(!stark_verify(receiver,id,p.data,1));
  assert(p.used<PROOF_LIMIT);
  p.data[p.used]=0;
  assert(!stark_verify(receiver,id,p.data,p.used+1));
  size_t sites[]={0,8,12,16,80,144,208,stark_header_size(a->n)-1,stark_header_size(a->n),
                  stark_header_size(a->n)+4*32,p.used/2,p.used-1};
  for (unsigned i=0; i<sizeof sites/sizeof sites[0]; ++i) {
    p.data[sites[i]]^=1;
    assert(!stark_verify(receiver,id,p.data,p.used));
    p.data[sites[i]]^=1;
  }
  memset(p.data+stark_header_size(a->n),255,32);
  assert(!stark_verify(receiver,id,p.data,p.used));
  free(p.data);
  invalid(receiver,relation(4,4,15,15),id);
  invalid(receiver,relation(1,15,15,15),id);
  Run *bad=relation(3,5,15,15);
  bad->rows[bad->n-1].value[0]=bad->rows[bad->n-1].value[2]=fp_u64(14);
  invalid(receiver,bad,id);
  run_free(receiver); run_free(a); run_free(b);
  puts("S10 transcript, FRI, opening, nonlinear, wiring and padding controls ok");
  return 0;
}
