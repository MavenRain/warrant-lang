#include <stdint.h>
void copy_words(uint64_t *dst, const uint64_t *src, uint64_t n) {
    if (n == 0u) return;
    uint64_t i = 0u;
    while (i < n) {
        dst[i] = src[0];
        i = i + 1u;
    }
}
