#include <stdint.h>
uint64_t empty(void) {
    return 1u;
}

uint64_t silent(void) {
    while (1u) {}
    return 1u;
}
