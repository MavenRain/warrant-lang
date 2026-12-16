#include "run/public.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static Wire public_word(Run *r, unsigned index, uint64_t value) {
  Fp x=fp_u64(value);
  Wire w=gate(r,R_INPUT,index,x,fp_one,x);
  fixed(r,w,x);
  fixed(r,lane(w,1),fp_one);
  return lane(w,2);
}

static int parse_word(const char *s, uint64_t *out) {
  if (!s || !*s) return 0;
  uint64_t n=0;
  for (; *s; ++s) {
    unsigned d=(unsigned)(*s-'0');
    if (d>9 || n>(UINT64_MAX-d)/10) return 0;
    n=10*n+d;
  }
  *out=n;
  return 1;
}

static uint64_t planned_arg(unsigned kind, uint64_t x, uint64_t y) {
  return kind==0 ? x : kind==1 ? y : x+y;
}

/* A second check on the public M6 evaluator's own event bytes. Neither
   the response nor the schedule is read out of a proof. Check replies,
   read and write arguments, event count, writes and framing against the
   checked C emitter, caller's strategy and starting state. */
int service_rows(Run *r, const char *text, unsigned n, const char *const *args,
                 const ServicePlan *plan) {
  if ((n!=2 && n!=4 && n!=5) || strncmp(text,"events",6)) return 0;
  text+=6;
  uint64_t store=0, frame=0, arg_x=0, arg_y=0;
  if (!parse_word(args[0],&store) || !parse_word(args[1],&frame)) return 0;
  if (n>=4 && !parse_word(args[2],&arg_x)) return 0;
  if (n==5 && (!parse_word(args[3],&arg_y) || !plan || !plan->active ||
               plan->first>2 || plan->last>2 || plan->extra>2)) return 0;
  Wire previous=public_word(r,0,store), untouched=public_word(r,1,frame);
  const char *strategy=args[n-1];
  int history=n==5 && !strcmp(strategy,"history");
  unsigned count=0, success=1, first_reply=0, policy=1;
  while (text[0]==' ' && (text[1]=='R' || text[1]=='W')) {
    int read=text[1]=='R', used=0;
    unsigned long long a,before,after;
    unsigned reply;
    if (n==2 || read!=(n==4) || count>=(read ? 1u : 2u) ||
        sscanf(text+2,"(%llu,%u,%llu,%llu)%n",&a,&reply,&before,&after,&used)!=4 ||
        !used || reply>1 || before!=store) return 0;
    if (!read && count==1 && !first_reply && !plan->continues) return 0;
    uint64_t want=read ? arg_x :
      planned_arg(count==0 ? plan->first : (first_reply ? plan->last : plan->extra),arg_x,arg_y);
    if ((uint64_t)a!=want) return 0;
    if (!history) {
      if (strlen(strategy)<=count) return 0;
      policy=(unsigned)(strategy[count]-'0');
    }
    if (reply!=policy) return 0;
    /* reply * (argument - before) = after - before for a write.
       For reads the left factor is zero for both possible replies. */
    Fp enable=fp_u64(read ? 0 : reply), start=fp_u64(before), end=fp_u64(after);
    Wire change=gate(r,R_EVENT,count,enable,fp_sub(fp_u64(a),start),fp_sub(end,start));
    fixed(r,change,enable);
    equation(r,fp_u64(a));
    term(r,previous,fp_sub(fp_zero,fp_one));
    term(r,lane(change,1),fp_sub(fp_zero,fp_one));
    Wire current=public_word(r,count+2,after);
    equation(r,fp_zero);
    term(r,previous,fp_one);
    term(r,lane(change,2),fp_one);
    term(r,current,fp_sub(fp_zero,fp_one));
    previous=current;
    if (count==0) first_reply=reply;
    success&=reply;
    policy=(unsigned)(a&1);
    store=after;
    ++count;
    text+=2+used;
  }
  if ((n==2 && count!=0) || (n==4 && count!=1) ||
      (n==5 && count!=(first_reply || plan->continues ? 2u : 1u))) return 0;
  unsigned result;
  int used=0;
  if (n==2 && !strncmp(text," silent",7)) text+=7;
  else {
    if (sscanf(text," return=%u%n",&result,&used)!=1 || !used || result!=success) return 0;
    text+=used;
  }
  unsigned long long last, saved;
  used=0;
  if (sscanf(text," store=%llu frame=%llu%n",&last,&saved,&used)!=2 ||
      !used || strcmp(text+used,"\n")) return 0;
  fixed(r,previous,fp_u64(last));
  fixed(r,untouched,fp_u64(saved));
  return !r->failed;
}
