#include <stdint.h>
struct block {
    uint8_t tag;
    uint64_t words[4];
};
uint64_t sum_block(struct block b, uint64_t n) {
    uint64_t i = 0u;
    uint64_t acc = 0u;
    while (i <= n) {
        acc = acc + b.words[i];
        i = i + 1u;
    }
    return acc;
}
uint64_t sum_four(struct block b) {
    return b.words[0] + b.words[1] + b.words[2] + b.words[3];
}
