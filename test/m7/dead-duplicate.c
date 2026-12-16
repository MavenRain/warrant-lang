#include <stdint.h>
int constant(void) {
    return _Generic(0, int: 1,
                    default: _Generic(1, int: 3, signed int: 4));
}
