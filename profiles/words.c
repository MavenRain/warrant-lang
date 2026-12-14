#include <stdint.h>
#include <limits.h>
#include <stddef.h>
#include <stdio.h>

#define STRING_(x) #x
#define STRING(x) STRING_(x)
#define KIND(x) _Generic((x), signed char: "schar", unsigned char: "uchar", short: "short", unsigned short: "ushort", int: "int", unsigned int: "uint", long: "long", unsigned long: "ulong", long long: "ll", unsigned long long: "ull", default: "other")
#define MEASURE(t) printf(#t " bytes=%u align=%u\n", (unsigned)sizeof(t), (unsigned)_Alignof(t))
_Static_assert(__STDC_VERSION__ == 201112L, "C11 mode");
_Static_assert(CHAR_BIT == 8, "byte width");
_Static_assert(sizeof(uint64_t) == 8, "word width");
_Static_assert(sizeof(void *) == 8, "pointer width");
_Static_assert(UINT64_MAX == 18446744073709551615ULL, "word maximum");
_Static_assert((uint64_t)-1 == UINT64_MAX, "unsigned conversion");
_Static_assert((uint64_t)(UINT64_MAX + 1u) == 0, "wrap");
int main(void) {
    uint64_t x = 1;
    const unsigned char *bytes = (const unsigned char *)&x;
    printf("STDC=%s STDC_VERSION=%s CHAR_BIT=%s UINT64_MAX=%s\n",
           STRING(__STDC__), STRING(__STDC_VERSION__), STRING(CHAR_BIT), STRING(UINT64_MAX));
    printf("char_signed=%d low_first=%d byte0=%u byte7=%u\n",
           (char)-1 < 0, bytes[0] == 1, (unsigned)bytes[0], (unsigned)bytes[7]);
    MEASURE(char);
    MEASURE(short);
    MEASURE(int);
    MEASURE(long);
    MEASURE(long long);
    MEASURE(void *);
    MEASURE(size_t);
    MEASURE(uint8_t);
    MEASURE(uint16_t);
    MEASURE(uint32_t);
    MEASURE(uint64_t);
    printf("typedefs u8=%s u16=%s u32=%s u64=%s size_t=%s\n", KIND((uint8_t)0),
           KIND((uint16_t)0), KIND((uint32_t)0), KIND(x), KIND((size_t)0));
    printf("promotions u8+u8=%s u16+u16=%s uint+long=%s ulong+ll=%s\n",
           KIND((uint8_t)1 + (uint8_t)2), KIND((uint16_t)1 + (uint16_t)2),
           KIND(1u + 1L), KIND(1UL + 1LL));
    printf("carry MAX=%s sum=%s diff=%s cmp=%s branch=%s\n",
           KIND(UINT64_MAX), KIND(x+x), KIND(UINT64_MAX-x), KIND(x+x<x), KIND(x+x<x ? 1u : 0u));
    return 0;
}
