#include <stdint.h>

/* Rank, cast, promotion, comparison and selection controls. */
uint64_t sizes(unsigned char x, unsigned short int y, unsigned z, unsigned long v) {
  return x + y + z + v + 4294967296U;
}

unsigned long long nested(uint16_t a, uint32_t b, uint64_t c) {
  return a ? b != c ? (uint8_t)(a + b) : b : c;
}

unsigned short truncate16(unsigned long long x) {
  return (uint16_t)(x - 1u);
}

uint8_t signed_path(unsigned char b) {
  return (unsigned char)(UINT8_MAX - b);
}

uint64_t extremes(void) {
  return UINT16_MAX + UINT32_MAX + 18446744073709551615ULL;
}

unsigned comparisons32(uint16_t a, uint16_t b) {
  return (a < b) + (a >= b) + (a <= b) + (a > b) + (a == b) + (a != b);
}
