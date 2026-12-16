#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "run/public.h"

static Run *record(unsigned steps, unsigned changed, const char *reply) {
  Run *r=run_new();
  Journal *j=journal_new(r);
  assert(r && j);
  journal_step(j,J_ENTER,1,0,1,1,0,0);
  for (unsigned i=2; i<=steps; ++i)
    journal_step(j,J_HEAD,i,0,1,i,0,i==changed ? 17 : 9);
  journal_step(j,J_CONVERT,steps,1,1,steps,0,1);
  journal_step(j,J_LEAVE,steps,1,0,steps,0,0);
  assert(journal_end(j,steps,1,0));
  assert(journal_response(j,reply,strlen(reply),1,0));
  journal_free(j);
  return r;
}

static int service_with(const char *text, unsigned n, const char *const *args,
                        const ServicePlan *plan) {
  Run *r=run_new();
  assert(r);
  int ok=service_rows(r,text,n,args,plan) && run_finish(r,(Wire){0},fp_zero,0) && run_valid(r);
  run_free(r);
  return ok;
}

static int service(const char *text, const char *replies) {
  const char *args[]={"22","9","1","4",replies};
  ServicePlan plan={1,0,2,1,0};
  return service_with(text,5,args,&plan);
}

static int service_read(const char *text, const char *key, const char *reply) {
  const char *args[]={"22","9",key,reply};
  return service_with(text,4,args,NULL);
}

int main(void) {
  assert(fp_init());
  const char *writes="events W(1,1,22,1) W(5,1,1,5) return=1 store=5 frame=9\n";
  assert(service(writes,"history") && service(writes,"11"));
  assert(!service(writes,"10"));
  assert(!service("events W(1,0,22,1) return=0 store=1 frame=9\n","00"));
  assert(!service("events W(1,1,22,1) W(5,1,22,5) return=1 store=5 frame=9\n","11"));
  assert(!service("events W(1,0,22,22) return=0 store=22 frame=0\n","00"));
  assert(!service("events W(999,1,22,999) W(5,1,999,5) return=1 store=5 frame=9\n","11"));
  assert(!service("events W(1,1,22,1) W(888,1,1,888) return=1 store=888 frame=9\n","11"));
  assert(!service("events W(1,0,22,22) W(4,1,22,4) return=0 store=4 frame=9\n","01"));
  {
    const char *args[]={"22","9","1","4","01"};
    ServicePlan cont={1,0,2,1,1};
    assert(service_with("events W(1,0,22,22) W(4,1,22,4) return=0 store=4 frame=9\n",5,args,&cont));
    assert(!service_with("events W(1,0,22,22) return=0 store=22 frame=9\n",5,args,&cont));
    assert(!service_with("events W(1,0,22,22) W(5,1,22,5) return=0 store=5 frame=9\n",5,args,&cont));
  }
  assert(service_read("events R(7,1,22,22) return=1 store=22 frame=9\n","7","1"));
  assert(service_read("events R(7,0,22,22) return=0 store=22 frame=9\n","7","0"));
  assert(!service_read("events R(999,1,22,22) return=1 store=22 frame=9\n","7","1"));
  assert(!service_read("events R(7,1,22,7) return=1 store=7 frame=9\n","7","1"));
  Run *r=record(JOURNAL_BLOCK,0,"OPEN CHECK_BUDGET\n");
  Run *s=record(JOURNAL_BLOCK,JOURNAL_BLOCK,"OPEN CHECK_BUDGET\n");
  Run *t=record(JOURNAL_BLOCK,0,"PROVED\n");
  Hash x,y,z;
  assert(run_valid(r) && run_valid(s) && run_valid(t));
  assert(run_digest(r,&x) && run_digest(s,&y) && run_digest(t,&z));
  assert(!hash_same(x,y) && !hash_same(x,z));
  for (unsigned i=1; i<r->live; ++i) {
    Fp *v=r->rows[i].value, b=v[1], c=v[2];
    v[1]=fp_add(v[1],fp_one);
    v[2]=fp_mul(v[0],v[1]);
    assert(!run_valid(r));
    v[1]=b; v[2]=c;
  }
  run_free(r); run_free(s); run_free(t);
  r=run_new();
  Journal *j=journal_new(r);
  assert(r && j);
  journal_step(j,J_ENTER,1,0,1,1,0,0);
  journal_step(j,J_HEAD,3,0,1,2,0,1);
  assert(!journal_end(j,3,0,1));
  journal_free(j); run_free(r);
  puts("S10 public steps, conversion, depth, response and verdict ok");
  return 0;
}
