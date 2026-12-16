/* Independent arithmetic controls. Build this as a host test only. */
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "stark/field.h"

/* Little-endian base-256 school arithmetic. No Montgomery operations,
   production constants or field functions are used in this oracle. */
static void octet_add(unsigned char *a, const unsigned char *b) {
  static const unsigned char modulus[32]={[0]=1,[24]=17,[31]=8};
  unsigned carry=0;
  for (unsigned i=0; i<32; ++i) {
    unsigned sum=carry+a[i]+b[i];
    a[i]=(unsigned char)sum;
    carry=sum>>8;
  }
  assert(!carry);
  for (int i=31; i>=0; --i) {
    if (a[i]<modulus[i]) return;
    if (a[i]>modulus[i]) break;
  }
  unsigned borrow=0;
  for (unsigned i=0; i<32; ++i) {
    unsigned d=256u+a[i]-modulus[i]-borrow;
    a[i]=(unsigned char)d;
    borrow=d<256;
  }
  assert(!borrow);
}

static void oracle(Fp a, Fp b) {
  unsigned char left[32], right[32], got[32], product[32]={0};
  fp_encode(left,a);
  fp_encode(right,b);
  for (int i=255; i>=0; --i) {
    octet_add(product,product);
    if ((right[i/8]>>(i%8))&1) octet_add(product,left);
  }
  fp_encode(got,fp_mul(a,b));
  assert(!memcmp(got,product,32));
  octet_add(left,right);
  fp_encode(got,fp_add(a,b));
  assert(!memcmp(got,left,32));
}

static Fp slow(Fp a, Fp b) {
  unsigned char raw[32];
  fp_encode(raw,b);
  Fp value=fp_zero;
  for (int i=255; i>=0; --i) {
    value=fp_add(value,value);
    if ((raw[i/8]>>(i%8))&1) value=fp_add(value,a);
  }
  return value;
}

static void boundaries(void) {
  unsigned char p[32]={1}, bytes[32]={0};
  p[24]=17; p[31]=8;
  Fp x;
  assert(!fp_decode(&x,p));
  p[0]=0;
  assert(fp_decode(&x,p));
  assert(fp_equal(fp_add(x,fp_one),fp_zero));
  assert(fp_equal(fp_mul(x,x),fp_one));
  assert(fp_equal(fp_sub(fp_zero,fp_one),x));
  oracle(x,x);
  oracle(x,fp_one);
  oracle(x,fp_zero);
  fp_encode(bytes,x);
  assert(!memcmp(bytes,p,32));
  memset(bytes,255,32);
  assert(!fp_decode(&x,bytes));
  assert(fp_equal(fp_u64(0),fp_zero) && fp_equal(fp_u64(1),fp_one));
  Fp top=fp_u64(UINT64_MAX);
  fp_encode(bytes,fp_mul(top,top));
  unsigned char square[32]={1,0,0,0,0,0,0,0,254,255,255,255,255,255,255,255};
  assert(!memcmp(bytes,square,32));
}

static void arithmetic(void) {
  uint64_t seed=67;
  for (unsigned t=0; t<256; ++t) {
    unsigned char bytes[32], out[32];
    Fp a,b;
    for (unsigned i=0; i<32; ++i) {
      seed=seed*UINT64_C(6364136223846793005)+1;
      bytes[i]=(unsigned char)(seed>>56);
    }
    bytes[31]&=7;
    assert(fp_decode(&a,bytes));
    fp_encode(out,a);
    assert(!memcmp(bytes,out,32));
    b=fp_sub(fp_pow(fp_u64(3),t),a);
    oracle(a,b);
    oracle(a,a);
    assert(fp_equal(fp_mul(a,b),slow(a,b)));
    assert(fp_equal(fp_mul(a,a),slow(a,a)));
    assert(fp_equal(fp_mul(a,fp_inv(a)),fp_one));
    assert(fp_equal(fp_sub(fp_add(a,b),a),b));
  }
}

static void polynomial(void) {
  for (unsigned n=2; n<=FP_MAX_DOMAIN; n*=2) {
    Fp w=fp_root(n);
    assert(fp_equal(fp_pow(w,n),fp_one));
    assert(fp_equal(fp_pow(w,n/2),fp_sub(fp_zero,fp_one)));
    assert(fp_equal(fp_mul(w,w),fp_root(n/2)));
  }
  enum { N=64 };
  Fp coefficients[N], values[N], shift=fp_u64(3);
  for (unsigned i=0; i<N; ++i) coefficients[i]=fp_u64(i*i+1);
  memcpy(values,coefficients,sizeof values);
  fp_coset(values,N,shift);
  Fp point=shift, w=fp_root(N);
  for (unsigned i=0; i<N; ++i) {
    Fp y=fp_zero;
    for (int j=N-1; j>=0; --j) y=fp_add(fp_mul(y,point),coefficients[j]);
    assert(fp_equal(y,values[i]));
    point=fp_mul(point,w);
  }
  memcpy(values,coefficients,sizeof values);
  fp_fft(values,N,0);
  fp_fft(values,N,1);
  assert(!memcmp(values,coefficients,sizeof values));
}

int main(void) {
  {
    unsigned char raw[32]={1};
    Fp decoded;
    assert(!fp_ready());
    assert(!fp_decode(&decoded,raw));
  }
  assert(fp_init());
  assert(fp_ready());
  boundaries();
  arithmetic();
  polynomial();
  puts("S10 field, canonical bytes, orders and polynomial transforms ok");
  return 0;
}
