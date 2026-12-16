#include <stdint.h>
uint64_t write_record(uint64_t value);

static uint64_t emit(uint64_t value) {
    return write_record(value);
}

uint64_t selected(uint64_t x, uint64_t y) {
    if (_Generic((uint64_t)0, unsigned long: 1 / 0,
                 unsigned long long: emit(x)) == 0u) return 0u;
    return _Generic((unsigned long long)0, uint64_t: emit(x + y),
                    default: 1 / 0);
}
