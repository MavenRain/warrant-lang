/* Work against the public arithmetic relation without a command driver. */
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "run/form.h"

static Run *instance(unsigned rows, uint64_t x, uint64_t y, uint64_t result) {
  Run *r=run_new();
  assert(r);
  Wire a=gate(r,R_PRODUCT,0,fp_u64(x),fp_u64(y),fp_u64(x*y));
  equation(r,fp_sub(fp_zero,fp_u64(8)));
  term(r,a,fp_one);
  term(r,lane(a,1),fp_one);
  if (!run_finish(r,lane(a,2),fp_u64(result),rows)) {
    run_free(r);
    return NULL;
  }
  return r;
}

int main(void) {
  assert(fp_init());
  Run *a=instance(0,3,5,15), *b=instance(1024,5,3,15), *c=instance(1024,0,0,15);
  assert(a && b && c && a->n==1024 && a->live==3);
  assert(run_valid(a) && run_valid(b) && !run_valid(c));
  Hash x,y,z;
  assert(run_digest(a,&x) && run_digest(b,&y) && run_digest(c,&z));
  assert(hash_same(x,y) && hash_same(y,z));
  b->rows[1].value[0]=fp_u64(4);
  b->rows[1].value[2]=fp_u64(12);
  assert(!run_valid(b));
  run_free(b);
  b=instance(1024,3,5,16);
  assert(!run_valid(b) && run_digest(b,&y) && !hash_same(x,y));
  for (unsigned i=0; i<a->n; ++i) {
    for (unsigned j=0; j<3; ++j) {
      Fp saved=a->rows[i].value[j];
      a->rows[i].value[j]=fp_add(saved,fp_one);
      assert(!run_valid(a));
      a->rows[i].value[j]=saved;
    }
  }
  run_free(a); run_free(b); run_free(c);
  assert(!instance(1023,3,5,15) && !instance(1025,3,5,15));
  a=instance(RUN_MAX,3,5,15);
  assert(a && run_valid(a));
  run_free(a);
  assert(!instance(RUN_MAX+1,3,5,15));
  puts("S10 shape, initial state, edges, last live state, padding and bounds ok");
  return 0;
}
