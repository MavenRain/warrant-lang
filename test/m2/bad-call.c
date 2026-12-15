#include <stdint.h>
static uint64_t ratio(uint64_t x, uint64_t d) {
    return x / d;
}
uint64_t wrapper(uint64_t x, uint64_t d) {
    return ratio(x, d);
}
