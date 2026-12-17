/* Exercise verifier rejection beyond the honest prover's run_valid
   check. Keep the digest, equation list and every product correct.
   Change one assigned transition at a time in the actual trace. */
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "run/public.h"
#include "run/scalar.h"
#include "stark/proof.h"
#include "ligero/proof.h"

static Run *memory(uint64_t input) {
  Decoded ops[]={{0,GET},{1,SET},{1,GET},{0,FINISH}};
  Function f={0,4,1,1,4,1,64,64,UINT64_MAX};
  Image im={&f,ops,1,4};
  uint64_t x[MAX_ARGS]={input}, known[MAX_ARGS]={0};
  Run *r=run_new();
  assert(r && scalar_trace(r,&im,0,"w:w",0,known,x,9,RUN_MIN));
  return r;
}

static Run *checker(void) {
  Run *r=run_new();
  Journal *j=journal_new(r);
  assert(r && j);
  journal_step(j,J_ENTER,1,0,1,1,0,0);
  journal_step(j,J_HEAD,2,0,1,2,0,9);
  journal_step(j,J_CONVERT,2,1,1,2,0,1);
  journal_step(j,J_LEAVE,2,1,0,2,0,0);
  assert(journal_end(j,2,1,0));
  const char *answer="OPEN CHECK_BUDGET\n";
  assert(journal_response(j,answer,strlen(answer),1,RUN_MIN));
  journal_free(j);
  return r;
}

static void change(Run *r, const Run *local, Action action, const char *label) {
  assert(run_valid(r));
  unsigned pos=r->n;
  while (pos && r->rows[pos-1].action!=action) --pos;
  assert(pos);
  Fp *v=r->rows[pos-1].value;
  Fp a=v[0], c=v[2];
  v[0]=fp_add(a,fp_one);
  v[2]=fp_mul(v[0],v[1]);
  Hash x, y;
  assert(!run_valid(r) && run_digest(r,&x) && run_digest(local,&y) && hash_same(x,y));
  Proof s={0}, l={0};
  assert(stark_encode(r,x,&s) && !stark_verify(local,y,s.data,s.used));
  assert(ligero_encode(r,x,&l) && !ligero_verify(local,y,l.data,l.used));
  free(s.data); free(l.data);
  v[0]=a; v[2]=c;
  assert(run_valid(r));
  printf("S11 rejected %s row %u in both protocols\n",label,pos-1);
}

int main(void) {
  assert(fp_init());
  Run *r=memory(9), *local=memory(0);
  assert(!run_valid(local));
  change(r,local,R_INIT,"initialization");
  change(r,local,R_SET,"write");
  change(r,local,R_GET,"read");
  change(r,local,R_HALT,"halt");
  change(r,local,R_PAD,"last pad");
  run_free(r); run_free(local);
  r=checker(); local=checker();
  change(r,local,R_CHECK,"step");
  change(r,local,R_RESPONSE,"response");
  change(r,local,R_RESULT,"verdict");
  run_free(r); run_free(local);
  return 0;
}
