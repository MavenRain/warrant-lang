#include <stdint.h>
_Static_assert(_Alignof(uint8_t) == 1, "ok");
_Static_assert(_Alignof(uint16_t) == 2, "ok");
_Static_assert(_Alignof(int) == 4, "ok");
_Static_assert(_Alignof(uint32_t) == 4, "ok");
_Static_assert(_Alignof(uint64_t) == 8, "ok");
int constant(void) {
    return _Generic(_Alignof(unsigned long), unsigned long long: 1, unsigned long: 8);
}
