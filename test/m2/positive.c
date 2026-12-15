#include <stdint.h>
uint64_t positive(uint64_t x, uint64_t d) {
    if (d > 0u) return x / d;
    return 0u;
}
