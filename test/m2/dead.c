#include <stdint.h>
uint64_t never(uint64_t x) {
    uint64_t empty;
    if (0u && empty) return empty;
    if (1u || empty) return 1u ? x : empty;
    return empty;
}
