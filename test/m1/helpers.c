#include <stdint.h>
static uint64_t nl_eq(uint64_t a, uint64_t b) {
  return a == b ? 1u : 0u;
}

static uint64_t nl_le(uint64_t a, uint64_t b) {
  return a <= b ? 1u : 0u;
}

static uint64_t nl_carry(uint64_t a, uint64_t b) {
  return a + b < a ? 1u : 0u;
}
