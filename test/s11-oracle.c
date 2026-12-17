/* Independent W11LIG01 sender. No production Ligero prover, channel,
   tree or projection routines. Fixed public trace (0,1,0) throughout.
   Nothing private here. Each variant binds a new genuine opening set. */
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "ligero/proof.h"

enum { K=1024, N=8192, D=1792, L=2815, P=3583, RESPONSE=224,
       FIRST=RESPONSE+32*(D+L+P), COLUMN=6*32+64, PATH=13*64 };
typedef enum {
  VALID, DEGREE_D, DEGREE_L, DEGREE_P, SUM, REMAINDER, FIELD, SHARE,
  WRONG_WEIGHT, WRONG_ACTION, WRONG_LINK
} Variant;

static Hash tree[N*2];
static unsigned char columns[N][COLUMN];
static unsigned char proof[FIRST+768*(COLUMN+PATH)];
static Fp response[D+L+P];

static Hash node(Hash ctx, unsigned i) {
  unsigned char buf[204];
  memcpy(buf,"W11-NODE",8);
  memcpy(buf+8,ctx.bytes,64);
  le32(buf+72,i);
  memcpy(buf+76,tree[2*i].bytes,64);
  memcpy(buf+140,tree[2*i+1].bytes,64);
  return run_hash(buf,sizeof buf);
}

/* x^(D-1), x^(L-1), (x^K-1)*x^(P-1-K) hit every last
   permitted coefficient. Raise each once, keeping the same replies. */
static void commit_columns(Hash ctx, Variant v) {
  Fp x=fp_u64(3), omega=fp_root(N);
  for (unsigned i=0; i<N; ++i) {
    unsigned char leaf[76+COLUMN], *c=columns[i];
    memset(c,0,COLUMN);
    fp_encode(c+32,fp_one);
    fp_encode(c+96,fp_pow(x,D-1+(v==DEGREE_D)));
    Fp s=fp_pow(x,L-1+(v==DEGREE_L));
    Fp t=fp_mul(fp_sub(fp_pow(x,K),fp_one),fp_pow(x,P-1-K+(v==DEGREE_P)));
    fp_encode(c+128,v==SUM ? fp_add(s,fp_one) : s);
    fp_encode(c+160,v==REMAINDER ? fp_add(t,fp_one) : t);
    if (v==SHARE) { c[0]=1; c[24]=17; c[31]=8; }
    le32(c+192,i);
    memcpy(leaf,"W11-LEAF",8);
    memcpy(leaf+8,ctx.bytes,64);
    le32(leaf+72,i);
    memcpy(leaf+76,c,COLUMN);
    tree[N+i]=run_hash(leaf,sizeof leaf);
    x=fp_mul(x,omega);
  }
  for (unsigned i=N-1; i; --i) tree[i]=node(ctx,i);
  memcpy(proof+160,tree[1].bytes,64);
}

static Fp reduce(Hash h) {
  Fp x=fp_zero;
  for (unsigned i=64; i; --i)
    x=fp_add(fp_mul(x,fp_u64(256)),fp_u64(h.bytes[i-1]));
  return x;
}

static void replies(const Run *r, Variant v, Fp beta, Fp weight) {
  memset(response,0,sizeof response);
  Fp *linear=response+D, *product=linear+L;
  /* Only the B shares are nonzero. Interpolate their public multipliers. */
  Fp power=v==WRONG_WEIGHT ? fp_one : beta;
  for (unsigned j=0; j<r->equations; ++j) {
    for (unsigned i=r->linear[j].first; i<r->linear[j+1].first; ++i) {
      RunTerm t=r->items[i];
      if (t.wire.index%3==1) {
        Fp *p=linear+t.wire.index/3;
        *p=fp_add(*p,fp_mul(t.coefficient,power));
      }
    }
    power=fp_mul(power,beta);
  }
  fp_fft(linear,K,1);
  response[0]=weight;
  response[D-1]=linear[L-1]=product[P-1]=fp_one;
  product[P-1-K]=fp_sub(fp_zero,fp_one);
  if (v==SUM) linear[0]=fp_add(linear[0],fp_one);
  if (v==REMAINDER) product[0]=fp_one;
  for (unsigned i=0; i<D+L+P; ++i) fp_encode(proof+RESPONSE+32*i,response[i]);
  if (v==FIELD) {
    unsigned char *p=proof+RESPONSE+32;
    p[0]=1; p[24]=17; p[31]=8;
  }
}

static size_t send_proof(const Run *r, Hash id, Variant v) {
  Hash relation;
  assert(run_digest(r,&relation));
  memcpy(proof,"W11LIG01",8);
  le32(proof+8,K); le32(proof+12,768);
  memcpy(proof+16,id.bytes,64);
  le32(proof+80,K); le32(proof+84,768);
  le32(proof+88,N); le32(proof+92,6);
  memcpy(proof+96,relation.bytes,64);
  if (v==WRONG_ACTION) proof[96]^=1;
  Hash ctx=run_hash(proof,160);
  commit_columns(ctx,v);

  unsigned char coin[140], draw[76], picked[N]={0};
  static unsigned char link[136+5*64+FIRST-RESPONSE];
  memcpy(coin,"W11-COIN",8);
  memcpy(coin+8,ctx.bytes,64);
  memcpy(coin+72,tree[1].bytes,64);
  memcpy(link,"W11-LINK",8);
  memcpy(link+8,coin+8,128);
  Fp coins[5];
  for (unsigned j=0; j<5; ++j) {
    le32(coin+136,j);
    Hash h=run_hash(coin,sizeof coin);
    coins[j]=reduce(h);
    memcpy(link+136+j*64,h.bytes,64);
  }
  replies(r,v,coins[0],coins[2]);
  memcpy(link+136+5*64,proof+RESPONSE,FIRST-RESPONSE);
  if (v==WRONG_LINK) link[136+4*64]^=1;
  Hash state=run_hash(link,sizeof link);
  memcpy(draw,"W11-DRAW",8);
  memcpy(draw+8,state.bytes,64);
  for (unsigned j=0; j<48; ++j) {
    le32(draw+72,j);
    Hash h=run_hash(draw,sizeof draw);
    for (unsigned k=0; k<64; k+=4) picked[read32(h.bytes+k)%N]=1;
  }
  size_t pos=FIRST;
  for (unsigned i=0; i<N; ++i) if (picked[i]) {
    memcpy(proof+pos,columns[i],COLUMN); pos+=COLUMN;
    for (unsigned j=N+i; j>1; j/=2) {
      memcpy(proof+pos,tree[j^1].bytes,64); pos+=64;
    }
  }
  return pos;
}

int main(void) {
  assert(fp_init());
  Run *r=run_new();
  Wire initial={0};
  assert(run_finish(r,initial,fp_zero,K) && run_valid(r));
  Hash id=run_hash("fixture",7);
  for (unsigned i=VALID; i<=WRONG_LINK; ++i) {
    size_t n=send_proof(r,id,(Variant)i);
    assert(n<=sizeof proof);
    assert(ligero_verify(r,id,proof,n)==(i==VALID));
    if (i==VALID) {
      assert(n<sizeof proof);
      assert(!ligero_verify(r,id,proof,n-COLUMN-PATH));
      memcpy(proof+n,proof+FIRST,COLUMN+PATH);
      assert(!ligero_verify(r,id,proof,n+COLUMN+PATH));
      Hash h=run_hash(proof,(uint32_t)n);
      printf("S11 independent vector %zu bytes SHA-512 ",n);
      for (unsigned k=0; k<64; ++k) printf("%02x",h.bytes[k]);
      puts("");
    }
  }
  run_free(r);
  puts("S11 degree boundaries, sums, remainders, canonical fields and transcript ok");
  return 0;
}
