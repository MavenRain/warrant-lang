#include <stdint.h>
uint64_t rest(uint64_t x, uint64_t d) {
    return (d == 0u) && (x % d);
}
