#include <stdint.h>
uint64_t local_store(uint64_t x) {
    uint64_t a[4];
    a[1] = x;
    return a[2];
}
