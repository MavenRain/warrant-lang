#include <stdint.h>
uint64_t widened(uint64_t x, uint32_t d) {
    if (d == 0u) return 0u;
    return x / d;
}
