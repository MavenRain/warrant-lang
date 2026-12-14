#ifndef WARRANT_LIMITS_H
#define WARRANT_LIMITS_H

#include <stdint.h>

/* Leave the destination alone on failure. */
static inline int bound_add(uint64_t x, uint64_t y, uint64_t *out) {
  if (x > UINT64_MAX-y) return 0;
  *out=x+y;
  return 1;
}

static inline int bound_mul(uint64_t x, uint64_t y, uint64_t *out) {
  if (y && x > UINT64_MAX/y) return 0;
  *out=x*y;
  return 1;
}

#endif
