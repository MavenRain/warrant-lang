#include <stdint.h>
uint64_t byte_div(uint64_t x, uint64_t d) {
    uint8_t byte = (uint8_t)d;
    if (byte) return x / byte;
    return 0u;
}
uint64_t half_mod(uint64_t x, uint64_t d) {
    uint16_t part = (uint16_t)d;
    return part ? x % part : 0u;
}
uint64_t shift_low(uint64_t x, uint64_t d) {
    if (d >= 32u) return 0u;
    return (uint32_t)x << d;
}
uint64_t shift_word(uint64_t x, uint64_t d) {
    uint32_t count = (uint32_t)d;
    if (64u <= count) return 0u;
    return x >> count;
}
