#include <stdint.h>
uint64_t sum_words(const uint64_t *xs, uint64_t n) {
    uint64_t i = 0u, acc = 0u;
    while (i <= n) {
        acc = acc + xs[i];
        i = i + 1u;
    }
    return acc;
}
