/* Host controls. Build both provers' inputs independently. Preserve
   the public relation when the receiver has no assignment. */
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "ligero/proof.h"
#include "stark/proof.h"

static Run *relation(unsigned x, unsigned y, unsigned z, unsigned answer) {
  Run *r=run_new();
  assert(r);
  Wire a=gate(r,R_PRODUCT,23,fp_u64(x),fp_u64(y),fp_u64(z));
  equation(r,fp_sub(fp_zero,fp_u64(8)));
  term(r,a,fp_one);
  term(r,lane(a,1),fp_one);
  assert(run_finish(r,lane(a,2),fp_u64(answer),0));
  return r;
}

static void invalid(const Run *claim, Run *bad, Hash id) {
  assert(!run_valid(bad));
  Hash h, k;
  assert(run_digest(claim,&h) && run_digest(bad,&k));
  assert(!memcmp(h.bytes,k.bytes,64));
  Proof p={0};
  assert(ligero_encode(bad,id,&p));
  assert(!ligero_verify(claim,id,p.data,p.used));
  free(p.data);
  run_free(bad);
}

static void malformed(Run *r, Hash id, Proof p) {
  Proof out={0};
  assert(!ligero_encode(r,id,&out) && !out.data);
  assert(!ligero_verify(r,id,p.data,p.used));
}

static void bounds(Run *r, Hash id, Proof p) {
  unsigned n=r->n, live=r->live, eq=r->equations, terms=r->terms;
  r->n=RUN_MIN/2; malformed(r,id,p);
  r->n=RUN_MIN+1; malformed(r,id,p);
  r->n=RUN_MAX+1; malformed(r,id,p);
  r->n=n;
  r->live=0; malformed(r,id,p);
  r->live=n+1; malformed(r,id,p);
  r->live=live;
  r->equations=EQUATIONS+1; malformed(r,id,p);
  r->equations=eq;
  r->terms=TERMS+1; malformed(r,id,p);
  r->terms=terms;
  r->linear[0].first=1; malformed(r,id,p);
  r->linear[0].first=0;
  r->linear[1].first=terms+1; malformed(r,id,p);
  r->linear[1].first=1;
  --r->linear[eq].first; malformed(r,id,p);
  ++r->linear[eq].first;
  r->items[0].wire.index=3*n; malformed(r,id,p);
  r->items[0].wire.index=0;
  r->failed=1; malformed(r,id,p);
  r->failed=0;
  assert(ligero_verify(r,id,p.data,p.used));
}

static void corrupt(const Run *r, Hash id, Proof p) {
  enum { RESP=224, LINEAR=RESP+1792*32, PRODUCT=LINEAR+2815*32,
         OPEN=PRODUCT+3583*32, SALT=OPEN+6*32 };
  assert(p.used>OPEN && p.used<=OPEN+768*(6*32+14*64));
  assert((p.used-OPEN)%(6*32+14*64)==0);
  assert(!ligero_verify(r,id,NULL,p.used));
  assert(!ligero_verify(r,id,p.data,0));
  assert(!ligero_verify(r,id,p.data,PROOF_LIMIT+1));
  assert(!ligero_verify(r,id,p.data,p.used-1));
  p.data[p.used]=0;
  assert(!ligero_verify(r,id,p.data,p.used+1));
  size_t sites[]={0,7,8,12,16,80,84,88,92,96,160,RESP,LINEAR-1,LINEAR,
                  PRODUCT-1,PRODUCT,OPEN-1,OPEN,OPEN+3*32,SALT,SALT+64,
                  SALT+13*64,p.used-1};
  for (unsigned i=0; i<sizeof sites/sizeof sites[0]; ++i) {
    p.data[sites[i]]^=1;
    assert(!ligero_verify(r,id,p.data,p.used));
    p.data[sites[i]]^=1;
  }
  size_t fields[]={RESP,LINEAR,PRODUCT,OPEN,OPEN+5*32};
  for (unsigned i=0; i<sizeof fields/sizeof fields[0]; ++i) {
    unsigned char save[32], *f=p.data+fields[i];
    memcpy(save,f,32);
    memset(f,255,32);
    assert(!ligero_verify(r,id,p.data,p.used));
    memcpy(f,save,32);
  }
}

int main(void) {
  Hash id=run_hash("independent statement",21);
  Run *stub=calloc(1,sizeof *stub);
  Proof zero={0};
  assert(stub && !fp_ready());
  stub->n=RUN_MIN; stub->live=2;
  malformed(stub,id,zero);
  free(stub);
  assert(fp_init());
  Run *receiver=relation(0,0,0,15), *other=relation(0,0,0,16);
  Run *a=relation(3,5,15,15), *b=relation(5,3,15,15);
  Proof p={0}, q={0}, fri={0};
  assert(run_valid(a) && run_valid(b) && !run_valid(receiver));
  assert(ligero_encode(a,id,&p) && ligero_encode(a,id,&q));
  assert(memcmp(p.data+160,q.data+160,64));
  assert(ligero_verify(receiver,id,p.data,p.used));
  assert(ligero_verify(receiver,id,q.data,q.used));
  printf("S11 independent proofs %zu and %zu bytes\n",p.used,q.used);
  free(q.data);
  q=zero;
  assert(ligero_encode(b,id,&q));
  assert(ligero_verify(receiver,id,q.data,q.used));
  assert(!ligero_verify(other,id,p.data,p.used));
  assert(!ligero_verify(receiver,run_hash("substitution",12),p.data,p.used));
  receiver->rows[1].address++;
  assert(!ligero_verify(receiver,id,p.data,p.used));
  receiver->rows[1].address--;
  assert(stark_encode(a,id,&fri));
  assert(stark_verify(receiver,id,fri.data,fri.used));
  assert(!ligero_verify(receiver,id,fri.data,fri.used));
  assert(!stark_verify(receiver,id,p.data,p.used));
  memcpy(fri.data,"W11LIG01",8);
  memcpy(p.data,"W10FRI01",8);
  assert(!ligero_verify(receiver,id,fri.data,fri.used));
  assert(!stark_verify(receiver,id,p.data,p.used));
  memcpy(p.data,"W11LIG01",8);
  free(fri.data);
  free(q.data);
  malformed(NULL,id,p);
  bounds(receiver,id,p);
  corrupt(receiver,id,p);
  free(p.data);
  invalid(receiver,relation(4,4,15,15),id);
  invalid(receiver,relation(1,15,15,15),id);
  Run *bad=relation(3,5,15,15);
  bad->rows[0].value[0]=bad->rows[0].value[2]=fp_one;
  invalid(receiver,bad,id);
  bad=relation(3,5,15,15);
  bad->rows[bad->n-1].value[0]=bad->rows[bad->n-1].value[2]=fp_u64(14);
  invalid(receiver,bad,id);
  run_free(receiver); run_free(other);
  run_free(a); run_free(b);
  puts("S11 two protocols, shape, projection, product, first equation and padding ok");
  return 0;
}
