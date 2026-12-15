/* Differential regression only. Compile these fixed fixtures, never
   submitted code. The checker and the proof do not invoke this program. */
#include <stdint.h>
#include <stdio.h>
#include "../../profiles/carry.c"
#include "helpers.c"
#define after after8
#define before before8
#include "byte.c"
#undef after
#undef before
#define after promoted_after
#define before promoted_before
#include "promoted.c"
#undef after
#undef before

static int agrees(uint64_t x, uint64_t y) {
  uint64_t lo=(x&UINT32_MAX)+(y&UINT32_MAX);
  uint64_t hi=(x>>32)+(y>>32)+(lo>>32);
  uint64_t flag=hi>>32;
  return after(x,y)==flag && before(x,y)==flag && nl_carry(x,y)==flag &&
         nl_eq(x,y)==(uint64_t)(x==y) && nl_le(x,y)==(uint64_t)(x<=y);
}

int main(void) {
  static const uint64_t edges[]={
    0,1,2,UINT8_MAX,UINT16_MAX,UINT32_MAX,UINT64_C(1)<<32,
    UINT64_MAX>>1,UINT64_C(1)<<63,UINT64_MAX-1,UINT64_MAX
  };
  for (unsigned i=0;i<sizeof edges/sizeof *edges;i++)
    for (unsigned j=0;j<sizeof edges/sizeof *edges;j++)
      if (!agrees(edges[i],edges[j])) return 1;
  if (promoted_after(255,1)!=0 || promoted_before(255,1)!=1) return 2;
  uint64_t x=17, y=UINT64_MAX;
  for (unsigned a=0;a!=256;a++) {
    for (unsigned b=0;b!=256;b++) {
      unsigned want=(a+b)/256;
      unsigned left=after8((uint8_t)a,(uint8_t)b);
      unsigned right=before8((uint8_t)a,(uint8_t)b);
      if (left!=want || right!=want) return 3;
      if (putchar('0'+(int)left)==EOF || putchar('0'+(int)right)==EOF) return 4;
      x=x*UINT64_C(6364136223846793005)+1;
      y=y*UINT64_C(1442695040888963407)+3;
      if (!agrees(x,y)) return 5;
    }
    if (putchar('\n')==EOF) return 6;
  }
  return fflush(stdout) || ferror(stdout);
}
