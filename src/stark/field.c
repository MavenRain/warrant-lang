#include "field.h"
#include <string.h>

static const Fp prime={{1,0,0,0,0,0,17,0x08000000}};
static const Fp raw_one={{1}};
const Fp fp_zero={{0}};
/* R = 2^256. Montgomery one is R - 31*p. */
const Fp fp_one={{0xffffffe1,0xffffffff,0xffffffff,0xffffffff,
                  0xffffffff,0xffffffff,0xfffffdf0,0x07ffffff}};
static Fp rr, roots[20];
static int initialized=0;

int fp_ready(void) { return initialized; }

int fp_equal(Fp a, Fp b) {
  return !memcmp(a.limb,b.limb,sizeof a.limb);
}

static int ge(Fp a, Fp b) {
  for (int i=7; i>=0; --i)
    if (a.limb[i]!=b.limb[i]) return a.limb[i]>b.limb[i];
  return 1;
}

/* Unsigned wrap implements subtraction mod R. */
static Fp difference(Fp a, Fp b) {
  uint64_t borrow=0;
  for (int i=0; i<8; ++i) {
    uint64_t v=(uint64_t)a.limb[i]-b.limb[i]-borrow;
    a.limb[i]=(uint32_t)v;
    borrow=v>>63;
  }
  return a;
}

static Fp sum(Fp a, Fp b) {
  uint64_t carry=0;
  for (int i=0; i<8; ++i) {
    uint64_t v=(uint64_t)a.limb[i]+b.limb[i]+carry;
    a.limb[i]=(uint32_t)v;
    carry=v>>32;
  }
  return a;
}

Fp fp_add(Fp a, Fp b) {
  Fp c=sum(a,b);
  return ge(c,prime) ? difference(c,prime) : c;
}

Fp fp_sub(Fp a, Fp b) {
  Fp c=difference(a,b);
  return (c.limb[7]>>31) ? sum(c,prime) : c;
}

Fp fp_mul(Fp a, Fp b) {
  uint32_t t[16]={0};
  for (int i=0; i<8; ++i) {
    uint64_t carry=0;
    for (int j=0; j<8; ++j) {
      uint64_t v=(uint64_t)a.limb[i]*b.limb[j]+t[i+j]+carry;
      t[i+j]=(uint32_t)v;
      carry=v>>32;
    }
    t[i+8]=(uint32_t)carry;
  }
  /* Cancel one low limb per iteration. p[0]=1, p[1..5]=0.
     t never exceeds p^2 + (R-1)*p < R^2, so carry fits. */
  for (int i=0; i<8; ++i) {
    uint32_t m=0u-t[i];
    uint64_t carry=m!=0;
    for (int j=i+1; carry && j<i+6; ++j) {
      carry+=t[j]; t[j]=(uint32_t)carry; carry>>=32;
    }
    carry+=(uint64_t)m*17+t[i+6];
    t[i+6]=(uint32_t)carry;
    carry=(carry>>32)+(uint64_t)m*0x08000000+t[i+7];
    t[i+7]=(uint32_t)carry;
    carry>>=32;
    for (int j=i+8; carry; ++j) {
      carry+=t[j]; t[j]=(uint32_t)carry; carry>>=32;
    }
  }
  Fp c;
  memcpy(c.limb,t+8,sizeof c.limb);
  return ge(c,prime) ? difference(c,prime) : c;
}

Fp fp_u64(uint64_t value) {
  Fp x={{(uint32_t)value,(uint32_t)(value>>32)}};
  return fp_mul(x,rr);
}

void fp_encode(unsigned char out[32], Fp a) {
  Fp x=fp_mul(a,raw_one);
  for (int i=0; i<32; ++i) out[i]=(unsigned char)(x.limb[i/4]>>(8*(i%4)));
}

int fp_decode(Fp *a, const unsigned char in[32]) {
  if (!initialized) return 0;
  Fp x=fp_zero;
  for (int i=0; i<32; ++i) x.limb[i/4]|=(uint32_t)in[i]<<(8*(i%4));
  if (ge(x,prime)) return 0;
  *a=fp_mul(x,rr);
  return 1;
}

Fp fp_pow(Fp x, unsigned k) {
  Fp result=fp_one;
  while (k) {
    if (k&1) result=fp_mul(result,x);
    k>>=1;
    if (k) x=fp_mul(x,x);
  }
  return result;
}

static Fp power(Fp x, Fp exponent) {
  Fp result=fp_one;
  for (int i=251; i>=0; --i) {
    result=fp_mul(result,result);
    if ((exponent.limb[i/32]>>(i%32))&1) result=fp_mul(result,x);
  }
  return result;
}

Fp fp_inv(Fp x) {
  return power(x,difference(prime,sum(raw_one,raw_one)));
}

int fp_init(void) {
  initialized=0;
  memset(&rr,0,sizeof rr);
  memset(roots,0,sizeof roots);
  rr=fp_one;
  for (int i=0; i<256; ++i) rr=fp_add(rr,rr);
  if (!fp_equal(fp_mul(rr,raw_one),fp_one)) {
    memset(&rr,0,sizeof rr);
    return 0;
  }
  /* 3^((p-1)/2^19), followed by the complete chain of squares. */
  Fp exponent={{0,0,0,0,0,17u<<13,0,1u<<8}};
  roots[19]=power(fp_u64(3),exponent);
  for (int i=18; i>=0; --i) roots[i]=fp_mul(roots[i+1],roots[i+1]);
  if (!fp_equal(roots[1],fp_sub(fp_zero,fp_one)) || !fp_equal(roots[0],fp_one)) {
    memset(&rr,0,sizeof rr);
    memset(roots,0,sizeof roots);
    return 0;
  }
  initialized=1;
  return 1;
}

Fp fp_root(unsigned n) {
  int i=0;
  while (n>1) { n>>=1; ++i; }
  return roots[i];
}

void fp_fft(Fp *data, unsigned n, int inverse) {
  for (unsigned i=1,j=0; i<n; ++i) {
    unsigned bit=n>>1;
    while (j&bit) { j^=bit; bit>>=1; }
    j^=bit;
    if (i<j) {
      Fp tmp=data[i]; data[i]=data[j]; data[j]=tmp;
    }
  }
  for (unsigned width=2; width<=n; width*=2) {
    Fp w=fp_root(width);
    if (inverse) w=fp_pow(w,width-1);
    Fp scale=fp_one;
    for (unsigned j=0; j<width/2; ++j) {
      for (unsigned i=j; i<n; i+=width) {
        Fp a=data[i], b=fp_mul(data[i+width/2],scale);
        data[i]=fp_add(a,b);
        data[i+width/2]=fp_sub(a,b);
      }
      scale=fp_mul(scale,w);
    }
  }
  if (inverse) {
    Fp scale=fp_inv(fp_u64(n));
    for (unsigned i=0; i<n; ++i) data[i]=fp_mul(data[i],scale);
  }
}

void fp_coset(Fp *coefficients, unsigned n, Fp shift) {
  Fp scale=fp_one;
  for (unsigned i=0; i<n; ++i) {
    coefficients[i]=fp_mul(coefficients[i],scale);
    scale=fp_mul(scale,shift);
  }
  fp_fft(coefficients,n,0);
}
