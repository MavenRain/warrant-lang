#include <stdint.h>

uint64_t scan_two(uint64_t x, uint64_t y) {
    uint64_t cells[2] = { x, y };
    uint64_t i = UINT64_MAX + 1u;
    uint64_t total = 0u;
    while (i < 2u) {
        if (i == 0u) total = cells[i];
        else total = total + cells[i];
        cells[i] = 0u;
        i = i + 1u;
    }
    return total;
}
