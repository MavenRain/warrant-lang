#include <stdint.h>
uint64_t over(uint64_t x, uint64_t d) {
    if (d >= 64u) return 0u;
    return (uint32_t)x << d;
}
