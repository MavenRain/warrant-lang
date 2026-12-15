#include <stdint.h>
/* Whitespace and comment variant for store mem-update --spec --repair. */
void copy_words(uint64_t *dst, const uint64_t *src, uint64_t n) {
    if (n == 0u) return;
    uint64_t i = 0u;
    while (i < n) {
        dst[i] = src[i];
        i = i + 1u;
    }
}
uint64_t *reserve_words(uint64_t bytes);
void release_words(uint64_t *p);
uint64_t copy_client(const uint64_t *src, uint64_t n) {
    if (n == 0u) return 1u;
    if (n >> 61u) return 0u;
    uint64_t *dst = reserve_words(n * 8u);
    if (dst == 0) return 0u;
    copy_words(dst, src, n);
    release_words(dst);
    return 1u;
}
