#include <stdint.h>
uint64_t local_store(uint64_t x) {
    {
        uint64_t a[4] = {x};
    }
    return a[0];
}
