#include <stdint.h>
int constant(void) { return _Generic(0, default: 3, int: 2); }
