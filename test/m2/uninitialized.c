#include <stdint.h>
uint64_t uninit(uint64_t x) {
    uint64_t v;
    if (x) v = x;
    return v;
}
