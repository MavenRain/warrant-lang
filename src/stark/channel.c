#include "stark/internal.h"

unsigned fold_count(unsigned rows) {
  unsigned folds=0;
  for (unsigned d=2*rows; d>1; d/=2) ++folds;
  return folds;
}

size_t stark_header_size(unsigned rows) {
  return PREFIX_BYTES+64*(2+fold_count(rows))+FINAL_BYTES;
}

void begin_protocol(Transcript *tr, unsigned char *prefix, unsigned rows, Hash statement) {
  memcpy(prefix,"W10FRI01",8);
  le32(prefix+8,rows);
  le32(prefix+12,QUERIES);
  memcpy(prefix+16,statement.bytes,64);
  memset(tr,0,sizeof *tr);
  tr->instance=run_hash(prefix,PREFIX_BYTES);
}

/* The whole verifier message for a phase is the concatenation of
   disjoint SHA-512 blocks with the same incoming state. */
static Hash block_at(const Transcript *tr, unsigned block) {
  unsigned char in[144];
  memcpy(in,"W10-COIN",8);
  memcpy(in+8,tr->instance.bytes,64);
  le32(in+72,tr->phase);
  le32(in+76,block);
  memcpy(in+80,tr->state.bytes,64);
  return run_hash(in,sizeof in);
}

void absorb(Transcript *tr, Hash root) {
  unsigned char in[76+64*MIX+64];
  unsigned blocks=tr->phase==2 ? MIX : 1;
  memcpy(in,"W10-LINK",8);
  memcpy(in+8,tr->instance.bytes,64);
  le32(in+72,tr->phase);
  for (unsigned i=0; i<blocks; ++i) {
    Hash block=block_at(tr,i);
    memcpy(in+76+64*i,block.bytes,64);
  }
  memcpy(in+76+64*blocks,root.bytes,64);
  tr->state=run_hash(in,76+64*(blocks+1));
  ++tr->phase;
}

Fp coin(const Transcript *tr, unsigned block) {
  Hash h=block_at(tr,block);
  Fp x=fp_zero;
  for (int i=511; i>=0; --i) {
    x=fp_add(x,x);
    if ((h.bytes[i/8]>>(i%8))&1) x=fp_add(x,fp_one);
  }
  return x;
}

void draw_queries(const Transcript *tr, unsigned *queries, unsigned size) {
  for (unsigned i=0; i<QUERIES; i+=16) {
    Hash block=block_at(tr,i/16);
    for (unsigned j=0; j<16; ++j) queries[i+j]=read32(block.bytes+4*j)&(size-1);
  }
}
