#include <stdint.h>
uint64_t sum(uint64_t n) {
    uint64_t i = 0u;
    uint64_t acc = 0u;
    while (i < n) {
        n = n;
        acc = acc + i;
        i = i + 1u;
    }
    return acc;
}
