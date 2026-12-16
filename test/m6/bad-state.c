#include <stdint.h>
uint64_t read_flag(uint64_t key);
uint64_t probe(uint64_t key) {
    return read_flag(key + 1u);
}
