/* Fixed defined loops only. Neither compiler runs a submitted program. */
#include <stdint.h>
#include <stdio.h>
#include "sum.c"
#include "branches.c"
int main(void) {
  uint64_t reference=0;
  for (uint64_t n=0;n<256;n++) {
    if (sum(n)!=reference || series(n)!=reference) return 1;
    printf("%llu\n",(unsigned long long)reference);
    reference+=n;
  }
  return ferror(stdout) ? 1 : 0;
}
