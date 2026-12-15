#include <stdint.h>
static uint32_t small(uint32_t x, uint32_t d) {
    return x / d;
}
static uint64_t join3(uint64_t a, uint32_t b, uint8_t c) {
    return (a + b) - c;
}
uint64_t many(uint64_t x, uint64_t d) {
    if ((uint32_t)d == 0u) return 0u;
    return join3(d, small(x, d), small(1u, d));
}
