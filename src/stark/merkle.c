#include "stark/internal.h"

/* Each tree is an array heap. Number the root 1. Leaf addresses in
   this file are zero-based within the leaf level. */
static Hash leaf(unsigned role, unsigned size, unsigned index, Hash salt,
                 const Fp *row, unsigned width) {
  unsigned char in[84+32*WIDTH];
  memcpy(in,"W10-LEAF",8);
  le32(in+8,role); le32(in+12,size); le32(in+16,index);
  memcpy(in+20,salt.bytes,64);
  for (unsigned i=0; i<width; ++i) fp_encode(in+84+32*i,row[i]);
  return run_hash(in,84+32*width);
}

Hash last_root(unsigned role, Hash salt, Fp value) {
  return leaf(role,1,0,salt,&value,1);
}

static Hash branch(unsigned role, unsigned size, unsigned index, Hash left, Hash right) {
  unsigned char in[148];
  memcpy(in,"W10-NODE",8);
  le32(in+8,role); le32(in+12,size); le32(in+16,index);
  memcpy(in+20,left.bytes,64);
  memcpy(in+84,right.bytes,64);
  return run_hash(in,sizeof in);
}

int commit(Tree *t, unsigned role, unsigned size, unsigned width) {
  t->role=role; t->size=size; t->width=width;
  t->salts=malloc(size*sizeof(Hash));
  t->nodes=malloc(2*size*sizeof(Hash));
  if (!t->salts || !t->nodes || !random_bytes(t->salts,size*sizeof(Hash))) return 0;
  for (unsigned i=0; i<size; ++i) {
    Fp row[WIDTH];
    for (unsigned j=0; j<width; ++j) row[j]=t->column[j][i];
    t->nodes[size+i]=leaf(role,size,i,t->salts[i],row,width);
  }
  for (unsigned i=size-1; i; --i)
    t->nodes[i]=branch(role,size,i,t->nodes[2*i],t->nodes[2*i+1]);
  return 1;
}

void free_tree(Tree *t) {
  free(t->salts);
  free(t->nodes);
  for (unsigned j=0; j<WIDTH; ++j) free(t->column[j]);
}

static int compare_index(const void *a, const void *b) {
  unsigned x=*(const unsigned *)a, y=*(const unsigned *)b;
  return (x>y)-(x<y);
}

/* Queries sample with replacement. Deduplicate only the encoding. */
void positions(View *v, unsigned role, unsigned size, const unsigned *queries) {
  unsigned count=0;
  for (unsigned j=0; j<QUERIES; ++j) {
    unsigned i=queries[j]&(size-1);
    v->index[count++]=i;
    if (role==1) v->index[count++]=(i+STRIDE)&(size-1);
    if (role>=2) v->index[count++]=i^(size/2);
  }
  qsort(v->index,count,sizeof(unsigned),compare_index);
  v->count=0;
  for (unsigned i=0; i<count; ++i)
    if (!i || v->index[i]!=v->index[i-1]) v->index[v->count++]=v->index[i];
}

/* The ordered frontier determines exactly which sibling hashes follow
   the openings. A queried pair needs no extra sibling. */
int expose(Proof *p, const Tree *t, const View *v) {
  unsigned at[MAX_OPEN], count=v->count;
  for (unsigned i=0; i<count; ++i) {
    unsigned index=v->index[i];
    at[i]=t->size+index;
    for (unsigned j=0; j<t->width; ++j) {
      unsigned char bytes[32];
      fp_encode(bytes,t->column[j][index]);
      if (!proof_put(p,bytes,32)) return 0;
    }
    if (!proof_put(p,t->salts[index].bytes,64)) return 0;
  }
  while (at[0]>1) {
    unsigned n=0;
    for (unsigned i=0; i<count; ++i) {
      unsigned sibling=at[i]^1;
      at[n++]=at[i]/2;
      if (i+1<count && at[i+1]==sibling) ++i;
      else if (!proof_put(p,t->nodes[sibling].bytes,64)) return 0;
    }
    count=n;
  }
  return 1;
}

int authenticate(Reader *r, Hash root, unsigned role, unsigned size, View *v) {
  unsigned at[MAX_OPEN], count=v->count, width=role==0 ? WIDTH : 1;
  Hash known[MAX_OPEN];
  for (unsigned i=0; i<count; ++i) {
    Hash salt;
    at[i]=size+v->index[i];
    for (unsigned j=0; j<width; ++j)
      if (!read_field(r,&v->opened[i][j])) return 0;
    if (!proof_read(r,salt.bytes,64)) return 0;
    known[i]=leaf(role,size,v->index[i],salt,v->opened[i],width);
  }
  while (at[0]>1) {
    unsigned n=0;
    for (unsigned i=0; i<count; ++i) {
      unsigned index=at[i];
      Hash current=known[i], other;
      if (i+1<count && at[i+1]==(index^1)) other=known[++i];
      else if (!proof_read(r,other.bytes,64)) return 0;
      at[n]=index/2;
      if (index&1) known[n]=branch(role,size,at[n],other,current);
      else known[n]=branch(role,size,at[n],current,other);
      ++n;
    }
    count=n;
  }
  return count==1 && hash_same(known[0],root);
}

const Fp *stark_lookup(const View *v, unsigned index) {
  unsigned lo=0, hi=v->count;
  while (lo<hi) {
    unsigned m=lo+(hi-lo)/2;
    if (v->index[m]==index) return v->opened[m];
    if (v->index[m]<index) lo=m+1;
    else hi=m;
  }
  return NULL;
}
