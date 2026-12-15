#include <stdint.h>
uint64_t scoped(uint64_t x, uint64_t d) {
    uint64_t result;
    if (d == 0u) {
        uint64_t x = 1u;
        result = x;
    } else {
        result = x;
    }
    return result;
}
uint64_t early(uint64_t x, uint64_t d) {
    if (d == 0u) return 1u;
    return x;
}
