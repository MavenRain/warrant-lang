#include <stdint.h>
struct block {
    uint8_t tag : 1;
    uint64_t words[4];
};
