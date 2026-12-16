/* Small decoded images isolate the arithmetic trace from the reader.
   Complete source/module/launch checks are separate CLI tests. */
#include <assert.h>
#include <stdio.h>
#include <string.h>

#include "run/scalar.h"

static Run *example(unsigned code, uint64_t x, uint64_t y, uint64_t answer,
                    unsigned visible, uint64_t known, unsigned bound) {
  Decoded ops[]={{0,GET},{1,GET},{0,0},{0,FINISH},{0,FINISH}};
  unsigned count=4;
  ops[2].code=code;
  if (code==LE64 || code==EQ64) { ops[3].code=EXTEND64; count=5; }
  Function f={0,count,2,2,count,1,80,80,UINT64_MAX};
  Image im={&f,ops,1,count};
  uint64_t values[MAX_ARGS]={x,y}, public_values[MAX_ARGS]={known,y};
  Run *r=run_new();
  assert(r);
  assert(scalar_trace(r,&im,0,"ww:w",visible,public_values,values,answer,bound));
  return r;
}

static void corners(void) {
  const uint64_t values[]={0,1,2,UINT32_MAX,(uint64_t)UINT32_MAX+1,UINT64_MAX};
  for (unsigned i=0; i<6; ++i) {
    for (unsigned j=0; j<6; ++j) {
      uint64_t a=values[i], b=values[j];
      Run *le=example(LE64,a,b,a<=b,0,0,0), *eq=example(EQ64,a,b,a==b,0,0,0);
      assert(run_valid(le) && run_valid(eq));
      run_free(le); run_free(eq);
    }
  }
  Run *r=example(ADD64,1,2,3,1,2,0);
  assert(!run_valid(r)); run_free(r);
  r=example(MUL64,1,UINT64_MAX,UINT64_MAX,1,1,0);
  assert(run_valid(r)); run_free(r);
  r=example(SUB64,UINT64_MAX,1,UINT64_MAX-1,1,UINT64_MAX,0);
  assert(run_valid(r)); run_free(r);
}

static void nested(void) {
  Decoded ops[]={
    {0,GET},{1,SET},{1,GET},{0,FINISH},
    {0,GET},{3,SET},{1,GET},{0,CALL},{3,GET},{2,GET},{0,WRAP32},{0,SELECT},{0,FINISH}
  };
  Function f[]={{0,4,1,1,4,1,64,64,UINT64_MAX},
                {4,13,3,3,13,2,160,160,UINT64_MAX}};
  Image im={f,ops,2,13};
  uint64_t x[MAX_ARGS]={9,12,0}, public_values[MAX_ARGS]={0};
  Hash shape[2], same[2];
  for (unsigned j=0; j<2; ++j) {
    Run *r=run_new();
    x[2]=j;
    assert(r && scalar_trace(r,&im,1,"wtb:w",0,public_values,x,j ? 12 : 9,1024));
    assert(run_valid(r) && run_digest(r,&shape[j]));
    for (unsigned i=1; i<r->live; ++i) {
      Fp *v=r->rows[i].value;
      Fp a=v[0], c=v[2];
      v[0]=fp_add(a,fp_one); v[2]=fp_mul(v[0],v[1]);
      assert(!run_valid(r));
      v[0]=a; v[2]=c;
    }
    run_free(r);
    r=run_new();
    assert(r && scalar_trace(r,&im,1,"wtb:w",0,public_values,x,9,1024));
    assert(run_digest(r,&same[j]) && run_valid(r)==(j==0));
    run_free(r);
  }
  assert(!hash_same(shape[0],shape[1]) && hash_same(same[0],same[1]));
  x[0]=12;
  for (unsigned j=0; j<2; ++j) {
    Run *r=run_new();
    x[2]=j;
    assert(r && scalar_trace(r,&im,1,"wtb:w",0,public_values,x,12,1024));
    assert(run_valid(r) && run_digest(r,&same[j]));
    run_free(r);
  }
  assert(hash_same(same[0],same[1]));
  Run *r=run_new();
  x[2]=2;
  assert(r && scalar_trace(r,&im,1,"wtb:w",0,public_values,x,12,1024));
  assert(!run_valid(r)); run_free(r);
}

int main(void) {
  assert(fp_init());
  corners();
  nested();
  Run *a=example(LE64,0,UINT64_MAX,1,0,0,0);
  Run *b=example(LE64,1,0,1,0,0,0);
  Hash x,y;
  assert(run_valid(a) && !run_valid(b));
  assert(run_digest(a,&x) && run_digest(b,&y) && hash_same(x,y));
  run_free(a); run_free(b);
  puts("S10 scalar decoding, comparisons, frame isolation and secret-independent shape ok");
  return 0;
}
