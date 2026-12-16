#include "run/scalar.h"
#include <stdlib.h>

/* The immutable schedule is specialized to the validated module.
   Every mutable word has a latest defining wire. A suspended frame
   keeps its own names even when the child reuses physical stack space. */
typedef struct { Wire wire; uint64_t value; } WordCell;
typedef struct {
  size_t id, pc, sp;
  WordCell local[MAX_ARGS+SCRATCH], stack[SLOTS_MAX];
} Activation;

static WordCell cell(Wire wire, uint64_t value) {
  WordCell c={wire,value};
  return c;
}

static Fp minus_one(void) { return fp_sub(fp_zero,fp_one); }

static WordCell constant(Run *r, Action kind, uint64_t site, uint64_t value) {
  Fp x=fp_u64(value);
  Wire w=gate(r,kind,site,x,fp_one,x);
  fixed(r,w,x);
  fixed(r,lane(w,1),fp_one);
  return cell(lane(w,2),value);
}

static WordCell transfer(Run *r, Action kind, uint64_t site, WordCell a) {
  Fp x=fp_u64(a.value);
  Wire w=gate(r,kind,site,x,fp_one,x);
  link_wire(r,w,a.wire);
  fixed(r,lane(w,1),fp_one);
  return cell(lane(w,2),a.value);
}

static WordCell bit(Run *r, Action kind, uint64_t site, uint64_t value) {
  Fp x=fp_u64(value);
  Wire w=gate(r,kind,site,x,x,x);
  link_wire(r,w,lane(w,1));
  link_wire(r,w,lane(w,2));
  return cell(w,value);
}

/* Start the equation sum_i b_i 2^i = target. The caller appends the
   negated target without disclosing its value. */
static Fp decompose(Run *r, uint64_t site, uint64_t x, unsigned bits) {
  Wire wires[64];
  for (unsigned i=0; i<bits; ++i) wires[i]=bit(r,R_BIT,site,(x>>i)&1).wire;
  equation(r,fp_zero);
  Fp weight=fp_one;
  for (unsigned i=0; i<bits; ++i) {
    term(r,wires[i],weight);
    weight=fp_add(weight,weight);
  }
  return weight;
}

static WordCell input_word(Run *r, unsigned index, char tag, unsigned visible,
                           uint64_t known, uint64_t advice) {
  Fp x=fp_u64(advice);
  Wire w=gate(r,R_INPUT,index,x,fp_one,x);
  fixed(r,lane(w,1),fp_one);
  if ((visible>>index)&1) fixed(r,w,fp_u64(known));
  decompose(r,index,advice,tag=='w' ? 64 : tag=='t' ? 4 : 1);
  term(r,w,minus_one());
  return cell(lane(w,2),advice);
}

static void difference(Run *r, Wire target, Wire a, Wire b) {
  equation(r,fp_zero);
  term(r,target,minus_one());
  term(r,a,fp_one);
  term(r,b,minus_one());
}

static WordCell compare(Run *r, unsigned op, uint64_t site, WordCell x, WordCell y) {
  if (op==LE64) {
    WordCell flag=bit(r,R_COMPARE,site,x.value<=y.value);
    /* diff + x - y - 2^64 (1 - flag) = 0 over the field.
       Both sides are bounded far below the modulus. */
    Fp radix=decompose(r,site,y.value-x.value,64);
    term(r,x.wire,fp_one);
    term(r,y.wire,minus_one());
    term(r,flag.wire,radix);
    term(r,(Wire){1},fp_sub(fp_zero,radix));
    return flag;
  }
  uint64_t same=x.value==y.value;
  Fp d=fp_sub(fp_u64(x.value),fp_u64(y.value));
  Wire u=gate(r,R_INVERSE,site,d,same ? fp_zero : fp_inv(d),fp_u64(1-same));
  difference(r,u,x.wire,y.wire);
  Wire v=gate(r,R_EQUAL,site,d,fp_u64(same),fp_zero);
  link_wire(r,v,u);
  fixed(r,lane(v,2),fp_zero);
  equation(r,minus_one());
  term(r,lane(u,2),fp_one);
  term(r,lane(v,1),fp_one);
  return cell(lane(v,1),same);
}

static WordCell binary(Run *r, unsigned op, uint64_t site, WordCell x, WordCell y) {
  if (op==LE64 || op==EQ64) return compare(r,op,site,x,y);
  if (op==MUL64) {
    uint64_t product=x.value*y.value;
    Wire w=gate(r,R_PRODUCT,site,fp_u64(x.value),fp_u64(y.value),fp_u64(product));
    link_wire(r,w,x.wire); link_wire(r,lane(w,1),y.wire);
    return cell(lane(w,2),product);
  }
  uint64_t value=op==ADD64 ? x.value+y.value : x.value-y.value;
  Fp result=fp_u64(value);
  Wire w=gate(r,op==ADD64 ? R_ADD : R_SUB,site,result,fp_one,result);
  fixed(r,lane(w,1),fp_one);
  equation(r,fp_zero);
  term(r,w,minus_one());
  term(r,x.wire,fp_one);
  term(r,y.wire,op==ADD64 ? fp_one : minus_one());
  return cell(lane(w,2),value);
}

static WordCell choose(Run *r, uint64_t site, WordCell yes, WordCell no, WordCell test) {
  uint64_t result=test.value ? yes.value : no.value;
  Fp x=fp_u64(result), base=fp_u64(no.value);
  Wire mul=gate(r,R_SELECT,site,fp_u64(test.value),fp_sub(fp_u64(yes.value),base),
                fp_sub(x,base));
  link_wire(r,mul,test.wire);
  difference(r,lane(mul,1),yes.wire,no.wire);
  Wire dst=gate(r,R_RESULT,site,x,fp_one,x);
  difference(r,lane(mul,2),dst,no.wire);
  fixed(r,lane(dst,1),fp_one);
  return cell(lane(dst,2),result);
}

static void initialize(Activation *a, const Image *im, size_t id) {
  const Function *f=&im->functions[id];
  a->id=id; a->pc=f->begin; a->sp=0;
  for (size_t i=0; i<SCRATCH; ++i) a->local[f->arity+i]=cell((Wire){0},0);
}

static size_t frame_size(const Function *f) {
  return 8*(FIXED+f->arity+f->slots);
}

static int expand(Run *r, const Image *im, Activation *frames, uint64_t answer, unsigned bound) {
  const Function *root=&im->functions[frames->id];
  size_t bytes=frame_size(root), peak=bytes, cumulative=bytes, depth=1, high=1;
  for (uint64_t t=0; t<root->steps && !r->failed; ++t) {
    Activation *a=frames+depth-1;
    const Function *f=&im->functions[a->id];
    if (a->pc>=f->end || a->pc>=im->used || a->sp>f->slots) return 0;
    uint64_t site=a->pc | (a->id<<20) | (a->sp<<32) | ((depth-1)<<40) | (t<<45);
    const Decoded *d=&im->code[a->pc++];
    size_t n=d->imm;
    WordCell *s=a->stack;
    if (d->code==GET || d->code==CONST64) {
      if (a->sp>=f->slots) return 0;
      if (d->code==GET && n>=f->arity+SCRATCH) return 0;
      s[a->sp++]=d->code==GET ? transfer(r,R_GET,site,a->local[n]) : constant(r,R_CONST,site,n);
    } else if (d->code==SET) {
      if (!a->sp || n<f->arity || n>=f->arity+SCRATCH) return 0;
      a->local[n]=transfer(r,R_SET,site,s[--a->sp]);
    } else if (d->code==WRAP32 || d->code==EXTEND64) {
      if (!a->sp) return 0;
      WordCell x=s[a->sp-1], flag=bit(r,R_COERCE,site,x.value);
      link_wire(r,flag.wire,x.wire);
      s[a->sp-1]=flag;
    } else if (d->code==SELECT) {
      if (a->sp<3) return 0;
      a->sp-=2;
      s[a->sp-1]=choose(r,site,s[a->sp-1],s[a->sp],s[a->sp+1]);
    } else if (d->code==CALL) {
      if (n>=a->id || depth==FRAMES_MAX) return 0;
      const Function *child=im->functions+n;
      if (a->sp<child->arity || child->arity>MAX_ARGS || child->slots>SLOTS_MAX) return 0;
      (void)constant(r,R_CALL,site,n);
      Activation *b=frames+depth++;
      initialize(b,im,n);
      a->sp-=child->arity;
      for (size_t j=0; j<child->arity; ++j)
        b->local[j]=transfer(r,R_ARGUMENT,site,s[a->sp+j]);
      bytes+=frame_size(child); cumulative+=frame_size(child);
      if (peak<bytes) peak=bytes;
      if (high<depth) high=depth;
    } else if (d->code==FINISH) {
      if (a->sp!=1 || a->pc!=f->end) return 0;
      WordCell result=transfer(r,R_RETURN,site,s[0]);
      if (depth==1)
        return t+1==root->steps && high==root->frames && peak==root->peak &&
               cumulative==root->cumulative && run_finish(r,result.wire,fp_u64(answer),bound);
      bytes-=frame_size(f);
      Activation *parent=frames+(--depth)-1;
      if (parent->sp>=im->functions[parent->id].slots) return 0;
      parent->stack[parent->sp++]=result;
    } else {
      if (a->sp<2 || (d->code!=ADD64 && d->code!=MUL64 && d->code!=SUB64 &&
                       d->code!=LE64 && d->code!=EQ64)) return 0;
      --a->sp;
      s[a->sp-1]=binary(r,d->code,site,s[a->sp-1],s[a->sp]);
    }
  }
  return 0;
}

int scalar_trace(Run *r, const Image *im, size_t index, const char *schema,
                 unsigned visible, const uint64_t *known, const uint64_t *values,
                 uint64_t answer, unsigned bound) {
  if (index>=im->count) return 0;
  const Function *f=im->functions+index;
  if (f->arity>MAX_ARGS || f->steps>STEPS_MAX || f->slots>SLOTS_MAX) return 0;
  Activation *frames=calloc(FRAMES_MAX,sizeof *frames);
  if (!frames) return 0;
  initialize(frames,im,index);
  for (unsigned j=0; j<f->arity; ++j)
    frames->local[j]=input_word(r,j,schema[j],visible,known[j],values[j]);
  int ok=expand(r,im,frames,answer,bound);
  free(frames);
  return ok;
}
