#include <stdint.h>
uint64_t series(uint64_t stop) {
    uint64_t k = 0u;
    uint64_t a = 0u;
    while (k < stop) {
        uint64_t old = k;
        if (a == 0u) {
            k = k + 1u;
            a = a + old;
        } else {
            a = a + k;
            k = old + 1u;
        }
    }
    return a;
}
