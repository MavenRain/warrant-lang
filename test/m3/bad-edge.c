#include <stdint.h>
uint64_t sum(uint64_t n) {
    uint64_t i = 0u;
    uint64_t acc = 0u;
    while (i < n) {
        if (i == 0u) {
            acc = acc + i;
        } else {
            acc = acc + n;
        }
        i = i + 1u;
    }
    return acc;
}
