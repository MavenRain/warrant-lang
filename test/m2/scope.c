#include <stdint.h>
uint64_t gone(void) {
    { uint64_t x = 1u; }
    return x;
}
