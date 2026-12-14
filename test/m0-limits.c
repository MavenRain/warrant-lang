/* Boundary laws for the operators used in every resource calculation. */
#include <assert.h>
#include <stdint.h>
#include "kernel/limits.h"

int main(void) {
  uint64_t x = 0;
  assert(bound_add(UINT64_MAX,0,&x) && x == UINT64_MAX);
  assert(bound_add(UINT64_MAX-3,3,&x) && x == UINT64_MAX);
  assert(!bound_add(1,UINT64_MAX,&x) && x == UINT64_MAX);
  assert(!bound_add(UINT64_MAX,1,&x) && x == UINT64_MAX);
  assert(bound_mul(UINT64_MAX,1,&x) && x == UINT64_MAX);
  assert(bound_mul(0,UINT64_MAX,&x) && x == 0);
  assert(bound_mul(UINT64_MAX,0,&x) && x == 0);
  assert(!bound_mul(UINT64_MAX,2,&x) && x == 0);
  assert(!bound_mul(UINT64_C(1)<<32,UINT64_C(1)<<32,&x) && x == 0);
  assert(bound_mul(UINT64_MAX/8,8,&x) && x == UINT64_MAX-7);
  assert(!bound_mul(UINT64_MAX/8+1,8,&x) && x == UINT64_MAX-7);
  return 0;
}
