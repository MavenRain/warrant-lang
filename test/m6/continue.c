#include <stdint.h>
uint64_t write_record(uint64_t value);

static uint64_t emit(uint64_t value) {
    return write_record(value);
}

uint64_t helper(uint64_t x, uint64_t y) {
    if (emit(x) == 0u) return 0u;
    return emit(x + y);
}

uint64_t inlined(uint64_t x, uint64_t y) {
    if (write_record(x) == 0u) {
        write_record(x + y);
        return 0u;
    }
    return write_record(x + y);
}
