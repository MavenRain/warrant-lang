#include <stdint.h>
uint64_t conflict(uint64_t x, uint64_t d) {
    if (d && !d) {
        if (d) return x;
    }
    return 0u;
}
