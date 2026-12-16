#include <stdint.h>
_Static_assert(-17 / 5 == -3, "ok");
_Static_assert(-17 % 5 == -2, "ok");
_Static_assert(-17 / -5 == 3, "ok");
_Static_assert((-2147483647 - 1) / 1 == (-2147483647 - 1), "ok");
int constant(void) {
    return (-2147483647 - 1) + 2 * (7 - 6);
}
