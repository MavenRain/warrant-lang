#include <stdint.h>
uint64_t exhaustive(uint64_t x, uint64_t d) {
    if (d == 0u) return 0u;
    if (d != 0u) return x / d;
}
uint64_t reverse(uint64_t x, uint64_t d) {
    if (0u == d) return 0u;
    return x / d;
}
