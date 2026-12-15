#include <stdint.h>
uint64_t local_vla(uint64_t x) {
    uint64_t a[x];
    return 0u;
}
