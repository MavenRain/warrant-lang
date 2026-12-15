#include <stdint.h>
uint8_t after(uint8_t a, uint8_t b) {
    return (uint8_t)(a + b) < a ? 1u : 0u;
}
uint8_t before(uint8_t a, uint8_t b) {
    return a > UINT8_MAX - b ? 1u : 0u;
}
