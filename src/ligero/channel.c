#include "ligero/internal.h"

/* Validate all public sizes and indices before hashing or allocating.
   The prover supplies no shape information to the receiver. */
static int shape(const Run *r) {
  if (!fp_ready() || !r || r->failed || r->n<RUN_MIN || r->n>RUN_MAX ||
      (r->n&(r->n-1)) || r->live<2 || r->live>r->n ||
      r->equations>EQUATIONS || r->terms>TERMS || r->linear[0].first ||
      r->linear[r->equations].first!=r->terms) return 0;
  for (unsigned i=0; i<r->equations; ++i)
    if (r->linear[i+1].first<r->linear[i].first) return 0;
  for (unsigned i=0; i<r->terms; ++i)
    if (r->items[i].wire.index>=3*r->n) return 0;
  return 1;
}

int lg_instance(LgInstance *in, const Run *r, Hash statement) {
  Hash relation;
  if (!shape(r) || !run_digest(r,&relation)) return 0;
  in->blocks=r->n/LG_K;
  in->width=3*in->blocks+3;
  unsigned char *h=in->header;
  memcpy(h,"W11LIG01",8);
  le32(h+8,r->n); le32(h+12,LG_QUERIES);
  memcpy(h+16,statement.bytes,64);
  le32(h+80,LG_K); le32(h+84,LG_PRIVATE);
  le32(h+88,LG_N); le32(h+92,in->width);
  memcpy(h+96,relation.bytes,64);
  in->context=run_hash(h,LG_HEADER);
  return 1;
}

Hash lg_leaf(const LgInstance *in, unsigned col, const Fp *values, Hash salt) {
  unsigned char buf[76+LG_WIDTH*32+64];
  memcpy(buf,"W11-LEAF",8);
  memcpy(buf+8,in->context.bytes,64);
  le32(buf+72,col);
  for (unsigned i=0; i<in->width; ++i) fp_encode(buf+76+i*32,values[i]);
  memcpy(buf+76+in->width*32,salt.bytes,64);
  return run_hash(buf,76+in->width*32+64);
}

Hash lg_node(const LgInstance *in, unsigned index, Hash left, Hash right) {
  unsigned char buf[204];
  memcpy(buf,"W11-NODE",8);
  memcpy(buf+8,in->context.bytes,64);
  le32(buf+72,index);
  memcpy(buf+76,left.bytes,64);
  memcpy(buf+140,right.bytes,64);
  return run_hash(buf,sizeof buf);
}

static Fp reduce(Hash h) {
  Fp x=fp_zero;
  for (int i=511; i>=0; --i) {
    x=fp_add(x,x);
    if ((h.bytes[i/8]>>(i%8))&1) x=fp_add(x,fp_one);
  }
  return x;
}

void lg_coins(LgCoins *c, const LgInstance *in, Hash root) {
  unsigned char buf[140];
  memcpy(buf,"W11-COIN",8);
  memcpy(buf+8,in->context.bytes,64);
  memcpy(buf+72,root.bytes,64);
  for (unsigned i=0; i<=4*in->blocks; ++i) {
    le32(buf+136,i);
    c->raw[i]=run_hash(buf,sizeof buf);
  }
  c->beta=reduce(c->raw[0]);
  for (unsigned j=0; j<3*in->blocks; ++j)
    c->degree[j]=reduce(c->raw[1+j]);
  for (unsigned j=0; j<in->blocks; ++j)
    c->product[j]=reduce(c->raw[1+3*in->blocks+j]);
}

/* Bind the complete first verifier message before sampling. Draw
   with replacement, then use the canonical sorted set for opening. */
int lg_queries(unsigned char *picked, const LgInstance *in, Hash root,
               const LgCoins *c, const unsigned char *reply) {
  unsigned count=1+4*in->blocks, size=136+64*count+LG_REPLY;
  unsigned char *buf=malloc(size);
  if (!buf) return 0;
  memcpy(buf,"W11-LINK",8);
  memcpy(buf+8,in->context.bytes,64);
  memcpy(buf+72,root.bytes,64);
  for (unsigned j=0; j<count; ++j) memcpy(buf+136+64*j,c->raw[j].bytes,64);
  memcpy(buf+136+64*count,reply,LG_REPLY);
  Hash state=run_hash(buf,size);
  free(buf);
  unsigned char draw[76];
  memcpy(draw,"W11-DRAW",8);
  memcpy(draw+8,state.bytes,64);
  memset(picked,0,LG_N);
  for (unsigned i=0; i<LG_QUERIES; i+=16) {
    le32(draw+72,i/16);
    Hash block=run_hash(draw,sizeof draw);
    for (unsigned j=0; j<16; ++j)
      picked[read32(block.bytes+4*j)&(LG_N-1)]=1;
  }
  return 1;
}
