#include <stdint.h>
int constant(void) { return _Generic(0, int: 1 / 0, default: 3); }
