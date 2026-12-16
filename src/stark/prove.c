#include "stark/internal.h"

/* Interpolate the evaluations on H. Add (X^n-1)*R in coefficient
   form and change to the disjoint coset L. */
static int mask(Fp *p, unsigned n, unsigned count) {
  fp_fft(p,n,1);
  if (!random_fields(p+n,count)) return 0;
  for (unsigned i=0; i<count; ++i) p[i]=fp_sub(p[i],p[i+n]);
  fp_coset(p,n*STRIDE,fp_u64(3));
  return 1;
}

static int seal(Tree *tree, Proof *proof, Transcript *tr, unsigned size) {
  if (!commit(tree,tr->phase,size,tr->phase==0 ? WIDTH : 1)) return 0;
  Hash root=tree->nodes[1];
  absorb(tr,root);
  return proof_put(proof,root.bytes,64);
}

static int witness(Tree *w, const Run *r) {
  for (unsigned j=0; j<WIDTH; ++j) {
    Fp *p=calloc(STRIDE*r->n,sizeof *p);
    if (!p) return 0;
    w->column[j]=p;
    if (j<3) {
      for (unsigned i=0; i<r->n; ++i) p[i]=r->rows[i].value[j];
      if (!mask(p,r->n,r->n/2)) return 0;
    } else {
      if (!random_fields(p,2*r->n)) return 0;
      fp_coset(p,STRIDE*r->n,fp_u64(3));
    }
  }
  return 1;
}

static int accumulator(Tree *s, const Run *r, const Batch *b) {
  Fp *p=calloc(b->size,sizeof *p);
  if (!p) return 0;
  s->column[0]=p;
  for (unsigned i=1; i<r->n; ++i)
    p[i]=fp_add(p[i-1],contribution(b,i-1,r->rows[i-1].value));
  return mask(p,r->n,r->n);
}

static int build_batch(Tree *trees, Batch *b, const Transcript *tr) {
  for (unsigned j=0; j<MIX; ++j) b->mix[j]=coin(tr,j);
  extend_coefficients(b);
  Fp *p=malloc(b->size*sizeof *p), *s=trees[1].column[0];
  if (!p) return 0;
  trees[2].column[0]=p;
  for (unsigned i=0; i<b->size; ++i) {
    Fp row[WIDTH];
    for (unsigned j=0; j<WIDTH; ++j) row[j]=trees[0].column[j][i];
    p[i]=combine(b,i,row,s[i],s[(i+STRIDE)%b->size]);
  }
  return 1;
}

/* FRI reduces the degree bound to one. Commit to one constant before
   deriving any positions, including the positions in the first layer. */
static int fri(Tree *trees, Proof *proof, Transcript *tr, unsigned size) {
  Fp shift_inv=fp_inv(fp_u64(3)), half=fp_inv(fp_u64(2));
  while (size>RATE_INVERSE) {
    Tree *tree=&trees[tr->phase];
    if (!seal(tree,proof,tr,size)) return 0;
    Fp *p=tree->column[0];
    Fp ratio=fp_mul(coin(tr,0),shift_inv);
    if (size==2*RATE_INVERSE) {
      Fp last=fold_pair(p[0],p[size/2],ratio,half);
      Hash salt;
      unsigned char bytes[32];
      if (!random_bytes(salt.bytes,64)) return 0;
      absorb(tr,last_root(tr->phase,salt,last));
      fp_encode(bytes,last);
      return proof_put(proof,bytes,32) && proof_put(proof,salt.bytes,64) &&
             proof_put(proof,tr->state.bytes,64);
    }
    Fp step=fp_pow(fp_root(size),size-1);
    Fp *values=malloc(size/2*sizeof *values);
    if (!values) return 0;
    trees[tr->phase].column[0]=values;
    for (unsigned i=0; i<size/2; ++i) {
      values[i]=fold_pair(p[i],p[i+size/2],ratio,half);
      ratio=fp_mul(ratio,step);
    }
    shift_inv=fp_mul(shift_inv,shift_inv);
    size/=2;
  }
  return 0;
}

static int write_proof(Tree *trees, Batch *b, const Run *r, Hash statement, Proof *p) {
  unsigned char prefix[PREFIX_BYTES];
  Transcript tr;
  begin_protocol(&tr,prefix,r->n,statement);
  if (!proof_put(p,prefix,sizeof prefix)) return 0;
  if (!witness(trees,r) || !seal(trees,p,&tr,STRIDE*r->n)) return 0;
  if (!coefficients(b,r,coin(&tr,0)) || !accumulator(trees+1,r,b) ||
      !seal(trees+1,p,&tr,b->size)) return 0;
  if (!build_batch(trees,b,&tr) || !fri(trees,p,&tr,b->size)) return 0;
  unsigned queries[QUERIES];
  draw_queries(&tr,queries,b->size);
  View *v=malloc(sizeof *v);
  if (!v) return 0;
  int ok=1;
  for (unsigned j=0; ok && j<tr.phase-1; ++j) {
    positions(v,j,trees[j].size,queries);
    ok=expose(p,trees+j,v);
  }
  free(v);
  return ok;
}

int stark_encode(const Run *r, Hash statement, Proof *p) {
  if (!fp_ready() || !r || r->failed || !r->live || r->n<RUN_MIN || r->n>RUN_MAX ||
      (r->n&(r->n-1)) || !p || p->data || p->used) return 0;
  Tree trees[MAX_TREES];
  Batch b;
  memset(trees,0,sizeof trees);
  memset(&b,0,sizeof b);
  p->data=malloc(PROOF_LIMIT);
  if (!p->data) return 0;
  int ok=write_proof(trees,&b,r,statement,p);
  for (unsigned i=0; i<MAX_TREES; ++i) free_tree(trees+i);
  release_batch(&b);
  if (!ok) { free(p->data); p->data=NULL; p->used=0; }
  return ok;
}
