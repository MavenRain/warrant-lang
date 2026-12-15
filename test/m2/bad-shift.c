#include <stdint.h>
uint64_t over(uint64_t x, uint64_t d) {
    if (d <= 64u) return x << d;
    return 0u;
}
