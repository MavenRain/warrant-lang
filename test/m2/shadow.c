#include <stdint.h>
static uint64_t keep(uint64_t x) {
    return x;
}
uint64_t hidden(uint64_t keep) {
    return keep(keep);
}
