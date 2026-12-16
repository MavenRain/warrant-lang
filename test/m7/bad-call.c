#include <stdint.h>
int constant(void) { return _Generic(0, int: 3, default: emit(1)); }
