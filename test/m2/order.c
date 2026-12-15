#include <stdint.h>
static uint64_t diff(uint64_t a, uint64_t b) {
    return a - b;
}
uint64_t mixed(uint64_t x) {
    return diff(x++, x);
}
