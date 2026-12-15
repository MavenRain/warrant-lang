#include <stdint.h>
struct block {
    uint8_t tag;
    uint64_t words[4];
};
uint64_t read_bytes(struct block b) {
    return ((uint8_t *)&b)[1];
}
