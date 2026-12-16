#include "stark/internal.h"

typedef struct {
  unsigned size, folds, queries[QUERIES];
  Fp beta, mix[MIX], alpha[MAX_FOLDS], last;
  Hash roots[MAX_TREES];
  View opened[MAX_TREES];
} Check;

static int parse(Check *c, unsigned n, Hash statement, Reader *r) {
  unsigned char prefix[PREFIX_BYTES], got[PREFIX_BYTES];
  Transcript tr;
  begin_protocol(&tr,prefix,n,statement);
  if (!proof_read(r,got,sizeof got) || memcmp(got,prefix,sizeof prefix)) return 0;
  c->size=STRIDE*n;
  c->folds=fold_count(n);
  for (unsigned j=0; j<c->folds+2; ++j) {
    if (!proof_read(r,c->roots[j].bytes,64)) return 0;
    absorb(&tr,c->roots[j]);
    if (!j) c->beta=coin(&tr,0);
    else if (j==1) {
      for (unsigned k=0; k<MIX; ++k) c->mix[k]=coin(&tr,k);
    } else c->alpha[j-2]=coin(&tr,0);
  }
  Hash salt, state;
  if (!read_field(r,&c->last) || !proof_read(r,salt.bytes,64) ||
      !proof_read(r,state.bytes,64)) return 0;
  absorb(&tr,last_root(tr.phase,salt,c->last));
  if (!hash_same(state,tr.state)) return 0;
  draw_queries(&tr,c->queries,c->size);
  for (unsigned j=0; j<c->folds+2; ++j) {
    unsigned size=j<2 ? c->size : c->size>>(j-2);
    View *v=c->opened+j;
    positions(v,j,size,c->queries);
    if (!authenticate(r,c->roots[j],j,size,v)) return 0;
  }
  return !r->left;
}

static int queries(const Check *c, const Batch *b) {
  Fp w=fp_root(c->size), shift_inv=fp_inv(fp_u64(3)), half=fp_inv(fp_u64(2));
  for (unsigned q=0; q<QUERIES; ++q) {
    unsigned size=c->size, i=c->queries[q];
    const Fp *row=stark_lookup(c->opened,i), *s=stark_lookup(c->opened+1,i);
    const Fp *next=stark_lookup(c->opened+1,(i+STRIDE)%size);
    if (!row || !s || !next) return 0;
    Fp expected=combine(b,i,row,*s,*next);
    Fp inv=fp_mul(shift_inv,fp_pow(w,size-i));
    for (unsigned j=0; j<c->folds; ++j) {
      const View *layer=c->opened+2+j;
      const Fp *here=stark_lookup(layer,i), *there=stark_lookup(layer,i^(size/2));
      if (!here || !there || !fp_equal(*here,expected)) return 0;
      expected=fold_pair(*here,*there,fp_mul(c->alpha[j],inv),half);
      inv=fp_mul(inv,inv);
      size/=2;
      i%=size;
    }
    if (!fp_equal(expected,c->last)) return 0;
  }
  return 1;
}

/* Witness values in the local Run are deliberately never read. */
int stark_verify(const Run *r, Hash statement, const unsigned char *data, size_t size) {
  if (!fp_ready() || !r || r->failed || !r->live || r->n<RUN_MIN || r->n>RUN_MAX ||
      (r->n&(r->n-1)) || !data || size>PROOF_LIMIT || size<stark_header_size(r->n)) return 0;
  Reader input={data,size};
  Batch b;
  memset(&b,0,sizeof b);
  Check *c=malloc(sizeof *c);
  if (!c) return 0;
  int ok=parse(c,r->n,statement,&input) && coefficients(&b,r,c->beta);
  if (ok) {
    extend_coefficients(&b);
    memcpy(b.mix,c->mix,sizeof b.mix);
    ok=queries(c,&b);
  }
  free(c);
  release_batch(&b);
  return ok;
}
