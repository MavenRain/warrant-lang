#include <stdint.h>
union block {
    uint64_t words[4];
    uint8_t tag;
};
