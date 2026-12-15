#include <stdint.h>
static uint64_t nl_mod(uint64_t x, uint64_t d) {
  return d == 0u ? 0u : x % d;
}
uint64_t both(uint64_t x, uint64_t d) {
    return d != 0u && x / d != 0u;
}
uint64_t either(uint64_t x, uint64_t d) {
    return d == 0u || x % d == 0u;
}
uint64_t shift(uint64_t x, uint64_t d) {
    if (d < 64u) return (x << d) >> d;
    return 0u;
}
