/* Fixed C11 observations. No fixture file is compiled into this program. */
#include <stdint.h>
#include <stdio.h>

typedef struct {
    uint8_t tag;
    uint64_t words[4];
} Sample;

#define U(x) ((unsigned long long)(x))

static Sample replace(Sample s, unsigned k, uint64_t v) {
    s.words[k] = v;
    return s;
}

static void show(Sample s) {
    printf("%u", (unsigned)s.tag);
    for (unsigned i = 0; i < 4; i++) printf(" %llu", U(s.words[i]));
}

static void observe(Sample b) {
    uint64_t x = b.words[0];
    uint64_t s[4];
    s[2] = x;
    uint64_t a[4] = {x};
    printf("2 local_store %llu | word %llu\n", U(x), U(s[2]));
    printf("2 local_zero %llu | word %llu\n", U(x), U(a[3]));
    {
        uint64_t a[1] = {0};
        if (a[0]) return;
    }
    printf("2 local_shadow %llu | word %llu\n", U(x), U(a[0]));
    uint64_t alt[2];
    alt[1] = x;
    printf("11 local_store %llu | word %llu\n", U(x), U(alt[1]));
    printf("11 local_zero %llu | word %llu\n", U(x), U(a[3]));
    printf("11 local_shadow %llu | word %llu\n", U(x), U(a[0]));
    printf("1 keep_fields ");
    show(b);
    printf(" | block ");
    show(b);
    puts("");
    uint64_t total = 0;
    for (unsigned n = 0; n <= 4; n++) {
        printf("8 sum_block ");
        show(b);
        printf(" %u | word %llu\n", n, U(total));
        if (n == 4) break;
        uint64_t v = ~b.words[n];
        printf("7 replace_word ");
        show(b);
        printf(" %u %llu | block ", n, U(v));
        show(replace(b, n, v));
        puts("");
        total += b.words[n];
    }
    printf("8 sum_four ");
    show(b);
    printf(" | word %llu\n", U(b.words[0] + b.words[1] + b.words[2] + b.words[3]));
}

int main(void) {
    observe((Sample){0, {0, 0, 0, 0}});
    observe((Sample){255, {1, 2, 3, 4}});
    observe((Sample){17, {UINT64_MAX, 1, UINT64_MAX, 7}});
    observe((Sample){1, {1ULL << 63, 1ULL << 63, 1ULL << 32, UINT64_MAX}});
    return 0;
}
