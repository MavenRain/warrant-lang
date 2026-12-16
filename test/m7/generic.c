#include <stdint.h>
_Static_assert(_Generic((uint64_t)0, unsigned long: 0, unsigned long long: 1), "ok");
_Static_assert(_Generic((uint8_t)0, int: 0, default: 1), "ok");
int constant(void) {
    return _Generic(1 / 0, int: -7, default: 2147483647 + 1);
}
