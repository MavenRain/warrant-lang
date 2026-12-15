#include <stdint.h>
uint64_t invalid(uint64_t x, uint64_t d) {
    if (d || d < 64u) return x / d;
    return 0u;
}
