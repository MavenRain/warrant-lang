#include <stdint.h>
_Static_assert((uint8_t)-1 == 255, "ok");
_Static_assert((uint16_t)65536 == 0, "ok");
_Static_assert((uint8_t)-256 == 0u, "ok");
_Static_assert(_Generic(+(uint16_t)5, int32_t: 1, default: 0), "ok");
int constant(void) {
    return (uint16_t)65535 * (uint8_t)255;
}
