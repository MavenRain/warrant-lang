#include <stdint.h>
uint64_t lost_bits(uint64_t x, uint64_t d) {
    if (d) return x / (uint16_t)d;
    return 0u;
}
