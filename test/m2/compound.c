#include <stdint.h>
uint64_t restricted(uint64_t x, uint64_t d) {
    if (d && d < 64u) return (x / d) << d;
    return 0u;
}
uint64_t demorgan(uint64_t x, uint64_t d) {
    if (!d || !(d < 64u)) return 0u;
    return (x / d) << d;
}
