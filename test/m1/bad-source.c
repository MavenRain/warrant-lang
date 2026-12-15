#include <stdint.h>
uint64_t after(uint64_t a, uint64_t b) {
    return a + b <= a ? 1u : 0u;
}
uint64_t before(uint64_t a, uint64_t b) {
    return a > UINT64_MAX - b ? 1u : 0u;
}
