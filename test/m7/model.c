/* Fixed independent C11 calculations. No submitted source is compiled. */
#include <stdint.h>
#include <stdio.h>

typedef unsigned long long Word;

static int constants(void) {
  _Static_assert(sizeof(int)==4 && sizeof(Word)==8,"target widths");
  _Static_assert(_Alignof(uint8_t)==1 && _Alignof(uint16_t)==2,"small types");
  _Static_assert(_Alignof(int)==4 && _Alignof(uint32_t)==4,"integer types");
  _Static_assert(_Alignof(uint64_t)==8,"word");
  _Static_assert(_Generic((uint8_t)0,int: 0,default: 1),"no promotion");
  _Static_assert(_Generic(+(uint16_t)5,int32_t: 1,default: 0),"promotion");
  _Static_assert(_Generic((uint64_t)1,unsigned long long: 1,default: 0),"rank");
  volatile int zero=0;
  if (-17/5!=-3 || -17%5!=-2 || -17/-5!=3 || INT32_MIN/1!=INT32_MIN) return 1;
  if ((uint8_t)-1!=255 || (uint16_t)65536!=0 || (uint8_t)-256!=0) return 1;
  int delta=(int32_t)(uint16_t)1000-1024;
  printf("0 constant | return=%d\n",INT32_MIN+2*(7-6));
  printf("1 constant | return=%d\n",_Generic(_Alignof(unsigned long),
         unsigned long long: 1,unsigned long: 8));
  printf("2 constant | return=%d\n",(uint16_t)65535*(uint8_t)255);
  printf("3 constant | return=%d\n",_Generic(1/zero,int: -7,default: 1/zero));
  printf("4 constant | return=%d\n",delta*100/125);
  return 0;
}

static Word output(Word v, Word *store, int ok) {
  Word old=*store;
  if (ok) *store=v;
  printf(" W(%llu,%d,%llu,%llu)",v,ok,old,*store);
  return (Word)ok;
}

static void selected(Word x, Word y, unsigned plan) {
  static const char *const names[]={"00","01","10","11","history"};
  const Word old=7, frame=11;
  Word store=old, result=0;
  printf("5 selected %llu %llu %llu %llu %s | events",old,frame,x,y,names[plan]);
  if (_Generic((uint64_t)0,unsigned long: 0,
               unsigned long long: output(x,&store,plan>=2))) {
    int last=plan==4 ? (int)(store%2) : (int)(plan%2);
    result=_Generic((Word)0,uint64_t: output(x+y,&store,last),default: 0);
  }
  printf(" return=%llu store=%llu frame=%llu\n",result,store,frame);
}

static void scan(Word x, Word y, unsigned reverse) {
  Word a[2]={reverse ? y : x,reverse ? x : y};
  Word first=a[0], result=0;
  for (Word i=reverse ? 0u : UINT64_MAX+1u;i<2u;i++) {
    result+=a[i];
    a[i]=0;
  }
  printf("%u scan_two %llu %llu | first=%llu return=%llu cells=%llu,%llu\n",
         6+reverse,x,y,first,result,a[0],a[1]);
}

int main(void) {
  static const Word operands[]={0,1,2,UINT64_MAX,UINT64_C(1)<<63};
  if (constants()) return 1;
  for (unsigned i=0;i<5;i++) for (unsigned j=0;j<5;j++) {
    for (unsigned p=0;p<5;p++) selected(operands[i],operands[j],p);
    for (unsigned r=0;r<2;r++) scan(operands[i],operands[j],r);
  }
  return 0;
}
