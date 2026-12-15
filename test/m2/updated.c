#include <stdint.h>
static uint64_t ratio(uint64_t x, uint64_t d) {
    uint64_t copy = d;
    return x / copy;
}
uint64_t wrapper(uint64_t x, uint64_t d) {
    if (d == 0u) return 0u;
    return ratio(x, d);
}
uint64_t outer(uint64_t x, uint64_t d) {
    return wrapper(x, d);
}
