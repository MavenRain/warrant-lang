#include "ligero/internal.h"

typedef struct {
  Fp *rows, *noise;
  Hash *salt, *tree;
  LgReplies *reply;
  LgLinear map;
} Sender;

static void column(const Sender *s, unsigned width, unsigned col, Fp *out) {
  for (unsigned j=0; j<width; ++j) out[j]=s->rows[j*LG_N+col];
}

static void multiple(Fp *p, const Fp *mask, unsigned n) {
  for (unsigned j=0; j<n; ++j) {
    p[j]=fp_sub(p[j],mask[j]);
    p[j+LG_K]=fp_add(p[j+LG_K],mask[j]);
  }
}

/* Share each trace row polynomial with its own random multiple of
   Z. R is unrestricted, S sums to zero on H and Z divides T. */
static int share(Sender *s, const Run *r, const LgInstance *in) {
  unsigned rows=3*in->blocks;
  unsigned count=rows*LG_PRIVATE+LG_D+(LG_L-1)+(LG_P-LG_K);
  s->noise=malloc(count*sizeof(Fp));
  s->salt=malloc(LG_N*sizeof(Hash));
  if (!s->noise || !s->salt || !random_fields(s->noise,count) ||
      !random_bytes(s->salt,LG_N*sizeof(Hash))) return 0;
  s->rows=calloc(in->width*LG_N,sizeof(Fp));
  s->tree=malloc(2*LG_N*sizeof(Hash));
  if (!s->rows || !s->tree) return 0;
  const Fp *next=s->noise;
  for (unsigned j=0; j<rows; ++j) {
    Fp *p=s->rows+j*LG_N;
    for (unsigned i=0; i<LG_K; ++i)
      p[i]=r->rows[(j/3)*LG_K+i].value[j%3];
    fp_fft(p,LG_K,1);
    multiple(p,next,LG_PRIVATE);
    next+=LG_PRIVATE;
  }
  Fp *d=s->rows+rows*LG_N, *l=d+LG_N, *t=l+LG_N;
  memcpy(d,next,LG_D*sizeof(Fp));
  next+=LG_D;
  memcpy(l+1,next,(LG_L-1)*sizeof(Fp));
  next+=LG_L-1;
  l[0]=fp_sub(fp_zero,fp_add(l[LG_K],l[2*LG_K]));
  multiple(t,next,LG_P-LG_K);
  for (unsigned j=0; j<in->width; ++j)
    fp_coset(s->rows+j*LG_N,LG_N,fp_u64(3));
  for (unsigned i=0; i<LG_N; ++i) {
    Fp v[LG_WIDTH];
    column(s,in->width,i,v);
    s->tree[LG_N+i]=lg_leaf(in,i,v,s->salt[i]);
  }
  for (unsigned i=LG_N-1; i; --i)
    s->tree[i]=lg_node(in,i,s->tree[2*i],s->tree[2*i+1]);
  return 1;
}

static int field(Proof *p, Fp x) {
  unsigned char buf[32];
  fp_encode(buf,x);
  return proof_put(p,buf,sizeof buf);
}

/* Interpolate from the coset. Fail closed on an unexpected high
   coefficient instead of silently truncating a polynomial. */
static int send_reply(Proof *p, Fp *values, unsigned bound) {
  Fp scale=fp_one, inv=fp_inv(fp_u64(3));
  fp_fft(values,LG_N,1);
  for (unsigned j=0; j<bound; ++j) {
    if (!field(p,fp_mul(values[j],scale))) return 0;
    scale=fp_mul(scale,inv);
  }
  for (unsigned j=bound; j<LG_N; ++j)
    if (!fp_equal(values[j],fp_zero)) return 0;
  return 1;
}

static int send_views(Proof *p, const Sender *s, const LgInstance *in, const LgCoins *coins) {
  unsigned char picked[LG_N];
  if (!lg_queries(picked,in,s->tree[1],coins,p->data+LG_HEADER+64)) return 0;
  for (unsigned i=0; i<LG_N; ++i) if (picked[i]) {
    for (unsigned j=0; j<in->width; ++j)
      if (!field(p,s->rows[j*LG_N+i])) return 0;
    if (!proof_put(p,s->salt[i].bytes,64)) return 0;
    for (unsigned j=LG_N+i; j>1; j/=2)
      if (!proof_put(p,s->tree[j^1].bytes,64)) return 0;
  }
  return 1;
}

static int build(Sender *s, const Run *r, const LgInstance *in, Proof *p) {
  if (!share(s,r,in)) return 0;
  LgCoins coins;
  lg_coins(&coins,in,s->tree[1]);
  if (!lg_linear(&s->map,r,coins.beta)) return 0;
  LgReplies *reply=s->reply=malloc(sizeof *reply);
  if (!reply) return 0;
  for (unsigned i=0; i<LG_N; ++i) {
    Fp v[LG_WIDTH];
    column(s,in->width,i,v);
    LgPoint point=lg_point(in,&coins,&s->map,i,v);
    reply->degree[i]=point.degree;
    reply->linear[i]=point.linear;
    reply->product[i]=point.product;
  }
  p->data=malloc(PROOF_LIMIT);
  return p->data && proof_put(p,in->header,LG_HEADER) && proof_put(p,s->tree[1].bytes,64) &&
         send_reply(p,reply->degree,LG_D) && send_reply(p,reply->linear,LG_L) &&
         send_reply(p,reply->product,LG_P) && p->used==LG_FIRST &&
         send_views(p,s,in,&coins) && p->used<=LG_LIMIT;
}

int ligero_encode(const Run *r, Hash statement, Proof *p) {
  LgInstance in;
  if (!p || p->data || p->used || !lg_instance(&in,r,statement)) return 0;
  Sender s={0};
  int ok=build(&s,r,&in,p);
  free(s.rows);
  free(s.noise);
  free(s.salt);
  free(s.tree);
  free(s.reply);
  free(s.map.weights);
  if (!ok) {
    free(p->data);
    p->data=NULL;
    p->used=0;
  }
  return ok;
}
