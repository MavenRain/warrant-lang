#include <stdint.h>
struct block {
    uint8_t tag;
    uint64_t words[4];
};
uint64_t check_bytes(struct block x, struct block y) {
    return memcmp(&x, &y, sizeof x) == 0;
}
