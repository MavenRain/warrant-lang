/* Only fixed, defined C11 examples. Never include a submitted file. */
#include <stdint.h>
#include <stdio.h>
#include "grid.h"
#include "divide.c"
#include "blocks.c"
#include "short.c"
#include "compound.c"
#include "copied.c"
#include "positive.c"
#include "promotions.c"
#include "calls.c"
#include "arguments.c"

typedef uint64_t (*Binary)(uint64_t, uint64_t);
#define ENTRY(file,name,spec) name,
static const Binary model[]={ FIXED_CASES(ENTRY) };
int main(void) {
  for (unsigned i=0;i<sizeof model/sizeof *model;i++)
    for (unsigned a=0;a<sizeof inputs/sizeof *inputs;a++)
      for (unsigned b=0;b<sizeof inputs/sizeof *inputs;b++)
        printf("%llu\n",(unsigned long long)model[i](inputs[a],inputs[b]));
  return ferror(stdout) ? 1 : 0;
}
