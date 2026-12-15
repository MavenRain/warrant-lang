#include <stdint.h>
uint64_t divide(uint64_t x, uint64_t d) {
    if (d == 0u) return 0u;
    return x / d;
}

static uint64_t nl_div(uint64_t x, uint64_t d) {
  return d == 0u ? 0u : x / d;
}
