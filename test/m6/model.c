/* Fixed C11 projection, independent of the parser and proof terms. */
#include <stdint.h>
#include <stdio.h>

typedef unsigned long long Word;

static void row(unsigned subject, int inline_body, Word x, Word y, unsigned strategy) {
  static const char *const table[]={"00","01","10","11","history"};
  const Word old=7, frame=11;
  const Word accumulated[2]={x,x+y};
  int swap=inline_body && subject==3, same=inline_body && subject==4;
  int extra=inline_body && subject==5;
  Word a=accumulated[swap], b=accumulated[!(swap || same)];
  int first=strategy>=2;
  int last=strategy==4 ? (int)(a%2) : (int)(strategy%2);
  Word after=first ? a : old;
  int attempted=first || extra;
  Word final=attempted && last ? b : after;
  printf("%u %s %llu %llu %llu %llu %s | events W(%llu,%d,%llu,%llu)",
         subject,inline_body ? "inlined" : "helper",old,frame,x,y,
         table[strategy],a,first,old,after);
  if (attempted) printf(" W(%llu,%d,%llu,%llu)",b,last,after,final);
  printf(" return=%d store=%llu frame=%llu\n",first && last,final,frame);
}

int main(void) {
  _Static_assert(sizeof(Word)==8,"word");
  static const unsigned cases[]={0,3,4,5};
  static const Word inputs[][2]={{1,1},{0,0},{UINT64_MAX,1},{4,UINT64_MAX}};
  for (unsigned i=0;i<4;i++) for (unsigned j=0;j<4;j++)
    for (int side=0;side<2;side++) for (unsigned s=0;s<5;s++)
      row(cases[i],side,inputs[j][0],inputs[j][1],s);
  for (unsigned r=0;r<=1;r++)
    printf("1 probe 3 5 9 %u | events R(9,%u,3,3) return=%u store=3 frame=5\n",r,r,r);
  puts("2 empty 3 5 | events return=1 store=3 frame=5");
  puts("2 silent 3 5 | events silent store=3 frame=5");
  return 0;
}
