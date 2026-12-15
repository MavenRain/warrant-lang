/* Defined fixed C11 experiments, independent of the submitted text.
   Limit real allocations to fourteen words. Use a simulated failure
   for the last representable byte count. */
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

#define U(x) ((unsigned long long)(x))

static void words(const uint64_t *a, uint64_t n) {
    for (uint64_t j = 0; j < n; ++j) printf(" %llu", U(a[j]));
}

static void move_words(uint64_t *to, const uint64_t *from, uint64_t count) {
    if (count == 0) return;
    for (uint64_t j = 0; j < count; ++j) to[j] = from[j];
}

static int client(const uint64_t *src, uint64_t n, unsigned choice) {
    unsigned calls = 0, releases = 0, status = 0;
    printf("21 copy_client %llu %u", U(n), choice);
    if (!n) status = 1;
    else if (n <= SIZE_MAX / sizeof(uint64_t)) {
        ++calls;
        if (choice && n > 14) return 1;
        uint64_t *out = choice ? malloc((size_t)n * sizeof *out) : NULL;
        if (choice && !out) return 1;
        if (out) {
            move_words(out, src, n);
            for (uint64_t j = 0; j < n; ++j) {
                if (src[j] != out[j]) {
                    free(out);
                    return 1;
                }
            }
            words(src, n);
            free(out);
            ++releases;
            status = 1;
        }
    }
    printf(" | word %u reserve %u release %u escape 0\n", status, calls, releases);
    return 0;
}

static int compare(const uint64_t *src, unsigned count) {
    uint64_t a[17], sum = 0;
    for (unsigned j = 0; j < 17; ++j) a[j] = 37;
    for (unsigned j = 0; j < count; ++j) sum += src[j];
    printf("6 sum_words %u", count);
    words(src, count);
    printf(" | word %llu\n", U(sum));
    move_words(count ? a + 1 : NULL, src, count);
    if (a[0] != 37) return 1;
    for (unsigned j = count + 1; j < 17; ++j) if (a[j] != 37) return 1;
    printf("11 copy_words %u", count);
    words(src, count);
    printf(" | copy");
    words(count ? a + 1 : NULL, count);
    puts("");
    return 0;
}

int main(void) {
    const uint64_t sample[15] = {
        UINT64_MAX, 1, 2, UINT64_MAX, 0, UINT64_C(1) << 63, UINT64_C(1) << 63,
        7, 8, 9, 15, 255, 65535, UINT32_MAX, 11
    };
    uint64_t values[15];
    for (unsigned j = 0; j < 15; ++j) values[j] = sample[j];
    for (unsigned n = 0; n <= 15; ++n) {
        const uint64_t *base = n ? values : NULL;
        const uint64_t *limit = n ? base + n : base;
        if (limit) printf("1 end_words %u | end %llu\n", n, U(limit - base));
        else puts("1 end_words 0 | unchanged");
        if (compare(base, n)) return 1;
        if (n < 15 && (client(NULL, n, 0) || client(base, n, 1))) return 1;
        for (unsigned j = 0; j < 15; ++j) if (values[j] != sample[j]) return 1;
    }
    if (client(NULL, UINT64_MAX / 8, 0)) return 1;
    if (client(NULL, UINT64_MAX / 8 + 1, 1)) return 1;
    if (client(NULL, UINT64_C(1) << 63, 1)) return 1;
    return client(NULL, UINT64_MAX, 0);
}
