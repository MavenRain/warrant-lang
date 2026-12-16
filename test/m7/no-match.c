#include <stdint.h>
int constant(void) { return _Generic((uint16_t)1, int: 2); }
