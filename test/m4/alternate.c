#include <stdint.h>
uint64_t local_store(uint64_t x) {
    uint64_t b[2];
    b[1] = x;
    return b[1];
}
uint64_t local_zero(uint64_t x) {
    uint64_t a[4] = {x};
    return a[3];
}
uint64_t local_shadow(uint64_t x) {
    uint64_t a[2] = {x, 0u};
    {
        uint64_t a[1];
        a[0] = 0u;
    }
    return a[0];
}
