/* Build only in the dedicated fault-injection executable. Never use
   these deterministic bytes for private inputs or outside this test. */
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "ligero/proof.h"

enum { FIELDS=3*768+1792+2814+2559, POOLS=(FIELDS+127)/128, CALLS=POOLS+1 };
static unsigned calls, fail, reject, salts;

int fixtureRandom(void *buf, size_t n) {
  if (++calls==fail) return -1;
  memset(buf,0,n);
  if (n==8192*64) {
    ++salts;
    return 0;
  }
  assert(n==128*32);
  for (unsigned i=0; i<128 && reject; ++i,--reject)
    memset((unsigned char *)buf+32*i,255,32);
  return 0;
}

int main(void) {
  assert(fp_init());
  Hash id=run_hash("fixture",7);
  Run *r=run_new();
  Wire zero={0};
  assert(run_finish(r,zero,fp_zero,RUN_MIN) && run_valid(r));
  for (fail=1; fail<=CALLS; ++fail) {
    calls=salts=0;
    Proof p={0};
    assert(!ligero_encode(r,id,&p) && !p.data && !p.used);
    assert(calls==fail);
  }
  fail=calls=salts=0;
  reject=512;
  Proof p={0};
  assert(!ligero_encode(r,id,&p) && !p.data && !p.used && !reject);
  assert(calls==4 && !salts);
  calls=0;
  reject=511;
  assert(ligero_encode(r,id,&p) && !reject);
  assert(calls==(FIELDS+511+127)/128+1 && salts==1);
  fail=1; calls=0;
  assert(ligero_verify(r,id,p.data,p.used) && !calls);
  free(p.data);
  run_free(r);
  printf("S11 entropy %d call failures, 511/512 rejects and no verifier draws ok\n",CALLS);
  return 0;
}
