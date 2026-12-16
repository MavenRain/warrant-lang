#include <stdint.h>

/* Scale a signed calibration delta, truncating toward zero. */
_Static_assert(125 != 0, "ok");
int constant(void) {
    return ((int32_t)(uint16_t)1000 - 1024) * 100 / 125;
}
