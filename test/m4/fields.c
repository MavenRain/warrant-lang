#include <stdint.h>
struct block {
    uint8_t tag;
    uint64_t words[4];
};
struct block keep_fields(struct block b) {
    struct block copy = b;
    return copy;
}
