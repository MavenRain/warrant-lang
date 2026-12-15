#include <stdint.h>
uint64_t divide(uint64_t x, uint64_t d) {
    uint64_t q = x / d;
    if (d == 0u) return 0u;
    return q;
}
