#include "run/public.h"
#include <stdlib.h>
#include <string.h>

/* Public partial evaluation. Both parties reconstruct each event in
   the kernel, including its register reads. No log comes from a proof.
   Each block exports a checked counter transition and a digest of all
   its public instructions. A final partial block has its own length. */
struct Journal {
  Run *run;
  unsigned debits, conversions, depth, used, blocks;
  int failed, ended;
  Wire previous;
  Fp clock;
  Hash digest;
  unsigned char input[72+32*JOURNAL_BLOCK];
};

Journal *journal_new(Run *r) {
  Journal *j=calloc(1,sizeof *j);
  if (j) {
    j->run=r;
    memcpy(j->input,"W10-STEP",8);
  }
  return j;
}

void journal_free(Journal *j) { free(j); }

Hash journal_digest(const Journal *j) { return j->digest; }

static void checkpoint(Journal *j) {
  Run *r=j->run;
  memcpy(j->input+8,j->digest.bytes,64);
  j->digest=run_hash(j->input,72+32*j->used);
  uint64_t pos=j->debits+((uint64_t)j->conversions<<22)+((uint64_t)j->depth<<44);
  Fp now=fp_u64(pos), delta=fp_sub(now,j->clock);
  /* All 512 bits are bound in the statement's hash chain. Use its
     first 248 bits as the public multiplier in this row. */
  unsigned char bytes[32]={0};
  memcpy(bytes,j->digest.bytes,31);
  Fp factor;
  if (!fp_decode(&factor,bytes)) { j->failed=1; return; }
  Wire a=gate(r,R_CHECK,((uint64_t)j->blocks<<32)+j->used,now,factor,fp_mul(now,factor));
  equation(r,delta);
  term(r,j->previous,fp_one);
  term(r,a,fp_sub(fp_zero,fp_one));
  fixed(r,lane(a,1),factor);
  j->previous=a; j->clock=now;
  j->used=0;
  ++j->blocks;
}

void journal_step(Journal *j, StepKind kind, unsigned debits, unsigned conversions,
                  unsigned depth, unsigned serial, unsigned done, uint64_t detail) {
  if (j->failed) return;
  switch (kind) {
  case J_ENTER: ++j->depth; ++j->debits; break;
  case J_HEAD: case J_FULL: ++j->debits; break;
  case J_LEAVE:
    if (!j->depth) { j->failed=1; return; }
    --j->depth;
    break;
  case J_CONVERT: ++j->conversions; break;
  }
  if (j->ended || debits!=j->debits || conversions!=j->conversions || depth!=j->depth ||
      debits>=(1u<<22) || conversions>=(1u<<22) || depth>=(1u<<20)) {
    j->failed=1; return;
  }
  unsigned char *p=j->input+72+32*j->used++;
  le32(p,kind); le32(p+4,debits); le32(p+8,conversions); le32(p+12,depth);
  le32(p+16,serial); le32(p+20,done); le64(p+24,detail);
  if (j->used==JOURNAL_BLOCK) checkpoint(j);
}

int journal_end(Journal *j, unsigned debits, unsigned conversions, unsigned depth) {
  if (j->used || !j->blocks) checkpoint(j);
  if (j->ended) return 0;
  j->ended=1;
  return !j->failed && !j->run->failed && j->debits==debits &&
         j->conversions==conversions && j->depth==depth;
}

int journal_bind(Journal *j, const char *bytes, size_t n) {
  if (!j->ended || j->failed) return 0;
  Run *r=j->run;
  for (size_t i=0; i<n; i+=8) {
    uint64_t word=0;
    unsigned width=n-i>=8 ? 8 : (unsigned)(n-i);
    for (unsigned k=0; k<width; ++k) word|=(uint64_t)(unsigned char)bytes[i+k]<<(8*k);
    Fp x=fp_u64(word);
    Wire a=gate(r,R_RESPONSE,i+width,x,fp_one,x);
    fixed(r,a,x);
    fixed(r,lane(a,1),fp_one);
  }
  Wire a=gate(r,R_EVENT,n,j->clock,fp_one,j->clock);
  link_wire(r,a,j->previous);
  fixed(r,lane(a,1),fp_one);
  return !r->failed;
}

int journal_response(Journal *j, const char *bytes, size_t n, unsigned status, unsigned bound) {
  if (!journal_bind(j,bytes,n)) return 0;
  Run *r=j->run;
  Fp rc=fp_u64(status);
  Wire last=gate(r,R_RESULT,0,rc,fp_one,rc);
  fixed(r,last,rc);
  fixed(r,lane(last,1),fp_one);
  return run_finish(r,lane(last,2),rc,bound);
}
