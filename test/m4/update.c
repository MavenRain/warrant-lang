#include <stdint.h>
struct block {
    uint8_t tag;
    uint64_t words[4];
};
struct block replace_word(struct block b, uint64_t k, uint64_t v) {
    b.words[k] = v;
    return b;
}
