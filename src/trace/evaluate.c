/* Ground projections for comparison with a separate model. Never link a
   submission, call an external service or run a submitted loop. */
#include <string.h>
#include "trace/trace.h"

static uint64_t number(Kernel *k, const char *s) {
  uint64_t n=0;
  if (!*s) refuse(k,"C_ARGUMENT","expected decimal word");
  for (;*s;s++) {
    unsigned d=(unsigned)(*s-'0');
    if (d>9 || n>(UINT64_MAX-d)/10) refuse(k,"C_ARGUMENT","expected decimal word");
    n=10*n+d;
  }
  return n;
}

static uint64_t argument(Argument a, uint64_t x, uint64_t y) {
  return a==T_X ? x : a==T_Y ? y : x+y;
}

static void event(int read, uint64_t a, int r, uint64_t *store) {
  uint64_t old=*store;
  if (!read && r) *store=a;
  printf(" %c(%llu,%d,%llu,%llu)",read ? 'R' : 'W',(unsigned long long)a,
         r,(unsigned long long)old,(unsigned long long)*store);
}

void trace_evaluate(EffectUnit *t, const char *name, unsigned n, char **values) {
  Kernel *k=t->c.k;
  k->site=NULL;
  if (!k->name) k->name=name;
  int read=t->protocol==T_READ, empty=t->protocol==T_EMPTY;
  if (empty) {
    if (strcmp(name,"empty") && strcmp(name,"silent")) refuse(k,"C_FUNCTION","empty or silent");
  } else if (read) {
    if (strcmp(name,"probe")) refuse(k,"C_FUNCTION","probe");
  } else if (strcmp(name,"helper") && strcmp(name,"inlined")) {
    refuse(k,"C_FUNCTION","helper or inlined");
  }
  if (n!=(empty ? 2u : read ? 4u : 5u)) refuse(k,"C_ARGUMENT","wrong trace arity");
  uint64_t old=number(k,values[0]), frame=number(k,values[1]), store=old;
  int result=1;
  if (empty) {
    if (!strcmp(name,"silent")) result=-1;
    printf("events");
  } else {
    uint64_t x=number(k,values[2]);
    const char *replies=values[n-1];
    int history=!read && !strcmp(replies,"history");
    if (!history && (strlen(replies)!=(read ? 1u : 2u) || strspn(replies,"01")!=strlen(replies)))
      refuse(k,"C_ARGUMENT","wrong strategy");
    result=history ? 1 : replies[0]-'0';
    if (read) {
      printf("events");
      event(1,x,result,&store);
    } else {
      Emitter *e=!strcmp(name,"helper") ? &t->helper : &t->inlined;
      uint64_t y=number(k,values[3]), a=argument(e->first,x,y);
      printf("events");
      event(0,a,result,&store);
      if (result || e->continues) {
        int second=history ? (int)(a&1) : replies[1]-'0';
        event(0,argument(result ? e->last : e->extra,x,y),second,&store);
        if (result) result=second;
      }
    }
  }
  if (result<0) printf(" silent");
  else printf(" return=%d",result);
  printf(" store=%llu frame=%llu\n",(unsigned long long)store,(unsigned long long)frame);
}
