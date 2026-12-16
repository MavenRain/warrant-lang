#include "run/form.h"
#include <stdlib.h>
#include <string.h>

Wire gate(Run *r, Action op, uint64_t address, Fp a, Fp b, Fp c) {
  Wire w={0};
  if (r->failed || r->n>=RUN_MAX) { r->failed=1; return w; }
  Row *row=&r->rows[r->n];
  w.index=3*r->n++;
  row->action=op;
  row->address=address;
  row->value[0]=a; row->value[1]=b; row->value[2]=c;
  return w;
}

/* Each call starts a new equation. Keep an end sentinel even when
   the final equation has no terms. */
void equation(Run *r, Fp constant) {
  if (r->failed || r->equations>=EQUATIONS) { r->failed=1; return; }
  r->linear[r->equations++].constant=constant;
  r->linear[r->equations].first=r->terms;
}

void term(Run *r, Wire wire, Fp coefficient) {
  if (r->failed || !r->equations || r->terms>=TERMS || wire.index>=3*r->n) {
    r->failed=1; return;
  }
  RunTerm *t=&r->items[r->terms++];
  t->wire=wire; t->coefficient=coefficient;
  r->linear[r->equations].first=r->terms;
}

void fixed(Run *r, Wire wire, Fp value) {
  equation(r,fp_sub(fp_zero,value));
  term(r,wire,fp_one);
}

void link_wire(Run *r, Wire a, Wire b) {
  equation(r,fp_zero);
  term(r,a,fp_one);
  term(r,b,fp_sub(fp_zero,fp_one));
}

Run *run_new(void) {
  if (!fp_ready()) return NULL;
  Run *r=calloc(1,sizeof *r);
  if (r) {
    Wire a=gate(r,R_INIT,0,fp_zero,fp_one,fp_zero);
    fixed(r,a,fp_zero);
    fixed(r,lane(a,1),fp_one);
  }
  return r;
}

void run_free(Run *r) { free(r); }

static Fp value(const Run *r, Wire w) {
  return r->rows[w.index/3].value[w.index%3];
}

int run_finish(Run *r, Wire output, Fp claim, unsigned bound) {
  if (!r || !fp_ready() || r->failed || r->live || output.index>=3*r->n) return 0;
  if (!bound) {
    bound=RUN_MIN;
    while (bound<=r->n) bound*=2;
  }
  if (bound<RUN_MIN || bound>RUN_MAX || (bound&(bound-1)) || bound<=r->n) return 0;
  Fp answer=value(r,output);
  Wire prev=gate(r,R_HALT,0,answer,fp_one,answer);
  link_wire(r,prev,output);
  fixed(r,lane(prev,1),fp_one);
  fixed(r,lane(prev,2),claim);
  r->live=r->n;
  while (!r->failed && r->n<bound) {
    Wire next=gate(r,R_PAD,0,answer,fp_one,answer);
    for (unsigned j=0; j<3; ++j) link_wire(r,lane(next,j),lane(prev,j));
    prev=next;
  }
  return !r->failed;
}

int run_valid(const Run *r) {
  if (!r || !fp_ready() || r->failed || !r->live) return 0;
  for (unsigned i=0; i<r->n; ++i) {
    const Fp *v=r->rows[i].value;
    if (!fp_equal(fp_mul(v[0],v[1]),v[2])) return 0;
  }
  for (unsigned j=0; j<r->equations; ++j) {
    Fp x=r->linear[j].constant;
    for (unsigned i=r->linear[j].first; i<r->linear[j+1].first; ++i) {
      const RunTerm *t=r->items+i;
      x=fp_add(x,fp_mul(t->coefficient,value(r,t->wire)));
    }
    if (!fp_equal(x,fp_zero)) return 0;
  }
  return 1;
}

/* Hash only the public schedule, addresses and sparse linear map.
   Sizes are bounded by the fixed Run allocation, below 20 MiB. */
int run_digest(const Run *r, Hash *out) {
  if (!r || !fp_ready() || r->failed || !r->live) return 0;
  uint32_t bytes=24+12*r->n+36*(r->equations+r->terms);
  unsigned char *buf=malloc(bytes);
  if (!buf) return 0;
  memcpy(buf,"W10-FORM",8);
  le32(buf+8,r->n); le32(buf+12,r->live);
  le32(buf+16,r->equations); le32(buf+20,r->terms);
  unsigned char *p=buf+24;
  for (unsigned i=0; i<r->n; ++i,p+=12) {
    le32(p,r->rows[i].action); le64(p+4,r->rows[i].address);
  }
  for (unsigned i=0; i<r->equations; ++i,p+=36) {
    le32(p,r->linear[i].first); fp_encode(p+4,r->linear[i].constant);
  }
  for (unsigned i=0; i<r->terms; ++i,p+=36) {
    le32(p,r->items[i].wire.index); fp_encode(p+4,r->items[i].coefficient);
  }
  *out=run_hash(buf,bytes);
  free(buf);
  return 1;
}
