/* The fixed C11 profile probe. Never take a submitted file here. */
#include <stdint.h>
#include <stddef.h>
#include <limits.h>
#include <stdio.h>

struct block {
    uint8_t tag;
    uint64_t words[4];
};

typedef uint64_t four[4];
typedef struct block B;
#define SIZE(T, S, A) _Static_assert(sizeof(T) == S && _Alignof(T) == A, #T)
_Static_assert(__STDC_VERSION__ == 201112L && CHAR_BIT == 8, "target");
SIZE(uint8_t, 1, 1);
SIZE(uint64_t, 8, 8);
SIZE(four, 32, 8);
SIZE(B, 40, 8);
SIZE(size_t, 8, 8);
SIZE(uint64_t *, 8, 8);
SIZE(const uint64_t *, 8, 8);
_Static_assert(offsetof(B, tag) == 0 && offsetof(B, words) == 8, "offset");
_Static_assert(offsetof(B, words[3]) == 32, "last word");

int main(void) {
    unsigned tag = offsetof(B, tag), words = offsetof(B, words);
    unsigned stride = offsetof(B, words[1]) - words;
    printf("u8 %u %u u64 %u %u array %u %u\n",
           (unsigned)sizeof(uint8_t), (unsigned)_Alignof(uint8_t),
           (unsigned)sizeof(uint64_t), (unsigned)_Alignof(uint64_t),
           (unsigned)sizeof(four), (unsigned)_Alignof(four));
    printf("layout block %u %u tag %u words %u %u\n",
           (unsigned)sizeof(B), (unsigned)_Alignof(B), tag, words, stride);
    printf("padding %u %u tail %u\n", tag + 1, words - tag - 1,
           (unsigned)(sizeof(B) - words - sizeof(four)));
    printf("word-pointer %u %u const %u %u size_t %u %u\n",
           (unsigned)sizeof(uint64_t *), (unsigned)_Alignof(uint64_t *),
           (unsigned)sizeof(const uint64_t *), (unsigned)_Alignof(const uint64_t *),
           (unsigned)sizeof(size_t), (unsigned)_Alignof(size_t));
    return 0;
}
