#include <stdint.h>
uint64_t copied(uint64_t x, uint64_t d) {
    uint64_t copy = d;
    if (d && !copy) {
        if (d) return x;
    }
    return 0u;
}
