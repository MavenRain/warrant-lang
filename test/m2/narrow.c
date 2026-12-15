#include <stdint.h>
static uint32_t small(uint32_t x, uint32_t d) {
    return x / d;
}
uint32_t wrong(uint64_t x, uint64_t d) {
    if (d == 0u) return 0u;
    return small(x, d);
}
