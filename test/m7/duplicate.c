#include <stdint.h>
int constant(void) {
    return _Generic((uint64_t)0, unsigned long long: 1, uint64_t: 2);
}
