#include "ligero/internal.h"

/* Coefficient lists have fixed lengths. Remaining slots are zero
   from calloc. No degree or length comes from the untrusted proof. */
static int receive(Reader *reader, Fp *p, unsigned bound) {
  for (unsigned i=0; i<bound; ++i)
    if (!read_field(reader,p+i)) return 0;
  return 1;
}

static int check_messages(const LgReplies *a, Fp constant) {
  Fp sum=fp_add(a->linear[0],fp_add(a->linear[LG_K],a->linear[2*LG_K]));
  if (!fp_equal(fp_add(fp_mul(fp_u64(LG_K),sum),constant),fp_zero)) return 0;
  for (unsigned i=0; i<LG_K; ++i) {
    Fp coeff=fp_zero;
    for (unsigned j=i; j<LG_P; j+=LG_K) coeff=fp_add(coeff,a->product[j]);
    if (!fp_equal(coeff,fp_zero)) return 0;
  }
  return 1;
}

static int open_view(Reader *reader, const LgInstance *in, Hash root, unsigned col, Fp *v) {
  for (unsigned j=0; j<in->width; ++j)
    if (!read_field(reader,v+j)) return 0;
  Hash salt;
  if (!proof_read(reader,salt.bytes,64)) return 0;
  Hash h=lg_leaf(in,col,v,salt);
  for (unsigned j=LG_N+col; j>1; j/=2) {
    Hash sibling;
    if (!proof_read(reader,sibling.bytes,64)) return 0;
    h=(j&1) ? lg_node(in,j/2,sibling,h) : lg_node(in,j/2,h,sibling);
  }
  return hash_same(h,root);
}

static int check_views(Reader *reader, const LgInstance *in, Hash root, const LgCoins *coins,
                       const LgLinear *map, LgReplies *a, const unsigned char *picked) {
  if (!check_messages(a,map->constant)) return 0;
  fp_coset(a->degree,LG_N,fp_u64(3));
  fp_coset(a->linear,LG_N,fp_u64(3));
  fp_coset(a->product,LG_N,fp_u64(3));
  for (unsigned i=0; i<LG_N; ++i) if (picked[i]) {
    Fp v[LG_WIDTH];
    if (!open_view(reader,in,root,i,v)) return 0;
    LgPoint p=lg_point(in,coins,map,i,v);
    if (!fp_equal(p.degree,a->degree[i]) || !fp_equal(p.linear,a->linear[i]) ||
        !fp_equal(p.product,a->product[i])) return 0;
  }
  return !reader->left;
}

int ligero_verify(const Run *r, Hash statement, const unsigned char *data, size_t n) {
  LgInstance in;
  if (!data || n<LG_FIRST || n>LG_LIMIT || !lg_instance(&in,r,statement) ||
      memcmp(data,in.header,LG_HEADER)) return 0;
  Hash root;
  LgCoins coins;
  unsigned char picked[LG_N];
  memcpy(root.bytes,data+LG_HEADER,64);
  lg_coins(&coins,&in,root);
  const unsigned char *reply=data+LG_HEADER+64;
  if (!lg_queries(picked,&in,root,&coins,reply)) return 0;
  size_t expected=LG_FIRST;
  for (unsigned i=0; i<LG_N; ++i) if (picked[i])
    expected+=in.width*32+64*(1+LG_LEVELS);
  if (n!=expected) return 0;

  Reader reader={reply,n-(LG_HEADER+64)};
  LgReplies *a=calloc(1,sizeof *a);
  LgLinear map={0};
  int ok=a && receive(&reader,a->degree,LG_D) && receive(&reader,a->linear,LG_L) &&
         receive(&reader,a->product,LG_P) && lg_linear(&map,r,coins.beta) &&
         check_views(&reader,&in,root,&coins,&map,a,picked);
  free(map.weights);
  free(a);
  return ok;
}
