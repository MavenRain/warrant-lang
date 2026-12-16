/* A closed Wasm subset. Parse the candidate, not a copy of the plan.
   Every cursor stops at its own length. Validate all bodies before any
   instance is allocated, including exports the caller did not select. */
#include <string.h>
#include "launch/internal.h"
#include "kernel/limits.h"

typedef struct {
  Kernel *k;
  const unsigned char *p;
  size_t left;
} Cursor;

static void require_module(Kernel *k, int ok) {
  if (!ok) refuse(k,"ENTRY_MODULE","invalid module or mismatch with checked source");
}

static unsigned octet(Cursor *c) {
  require_module(c->k,c->left>0);
  c->left--;
  return *c->p++;
}

static void exact(Cursor *c, const void *p, size_t n) {
  require_module(c->k,n<=c->left && !memcmp(c->p,p,n));
  c->p+=n;
  c->left-=n;
}

static uint32_t index32(Cursor *c) {
  uint32_t x=0;
  for (unsigned i=0;i<5;i++) {
    unsigned b=octet(c);
    require_module(c->k,i!=4 || b<16);
    x|=(uint32_t)(b&127)<<(7*i);
    if (!(b&128)) {
      require_module(c->k,!i || b);
      return x;
    }
  }
  refuse(c->k,"ENTRY_MODULE","unterminated index");
  return 0;
}

/* U64 bit pattern of a minimal signed immediate. At byte ten only
   the sign bit remains. Never shift by the word width. */
static uint64_t signed_word(Cursor *c) {
  uint64_t x=0;
  unsigned prior=0;
  for (unsigned i=0;i<10;i++) {
    unsigned b=octet(c);
    require_module(c->k,i!=9 || b==0 || b==127);
    x|=(uint64_t)(b&127)<<(7*i);
    if (!(b&128)) {
      require_module(c->k,!i || ((b!=0 || (prior&64)) && (b!=127 || !(prior&64))));
      if ((b&64) && i<9) x|=UINT64_MAX<<(7*(i+1));
      return x;
    }
    prior=b;
  }
  refuse(c->k,"ENTRY_MODULE","unterminated immediate");
  return 0;
}

static Cursor contents(Cursor *c) {
  size_t n=index32(c);
  require_module(c->k,n<=c->left);
  Cursor r={c->k,c->p,n};
  c->p+=n;
  c->left-=n;
  return r;
}

static Cursor section(Cursor *c, unsigned tag, size_t count) {
  require_module(c->k,octet(c)==tag);
  Cursor r=contents(c);
  require_module(c->k,index32(&r)==count);
  return r;
}

static void signatures(Plan *p, Cursor *module) {
  Kernel *k=p->k;
  Cursor types=section(module,1,p->count);
  for (size_t i=0;i<p->count;i++) {
    require_module(k,octet(&types)==0x60);
    unsigned a=index32(&types);
    require_module(k,a && a<=MAX_ARGS && a==p->entries[i].arity);
    for (unsigned j=0;j<a;j++) require_module(k,octet(&types)==0x7e);
    require_module(k,index32(&types)==1 && octet(&types)==0x7e);
  }
  require_module(k,!types.left);
  Cursor functions=section(module,3,p->count);
  for (size_t i=0;i<p->count;i++) require_module(k,index32(&functions)==i);
  require_module(k,!functions.left);
  Cursor exports=section(module,7,p->count);
  for (size_t i=0;i<p->count;i++) {
    const char *name=p->entries[i].name;
    size_t n=index32(&exports);
    require_module(k,n==strlen(name));
    exact(&exports,name,n);
    require_module(k,!octet(&exports) && index32(&exports)==i);
  }
  require_module(k,!exports.left);
}

static uint64_t add(Kernel *k, uint64_t a, uint64_t b) {
  uint64_t n=0;
  require_module(k,bound_add(a,b,&n));
  return n;
}

/* A single i32, if present, must be at the top and immediately
   consumed by select or extend. No other exception to the i64 stack. */
static void body(Plan *p, size_t i, Cursor *c, Image *image, size_t limit) {
  Kernel *k=p->k;
  const Entry *e=&p->entries[i];
  Function *f=&image->functions[i];
  f->begin=image->used;
  f->arity=e->arity;
  f->frames=1;
  require_module(k,index32(c)==1 && index32(c)==SCRATCH && octet(c)==0x7e);
  const Instruction *plan=e->first;
  unsigned height=0,initialized=0;
  int condition=0,ended=0;
  while (c->left) {
    require_module(k,plan && !ended && image->used<limit);
    Decoded *d=&image->code[image->used++];
    d->code=octet(c);
    d->imm=0;
    unsigned pop=0,push=1;
    require_module(k,condition==(d->code==SELECT || d->code==EXTEND64));
    condition=0;
    f->steps=add(k,f->steps,1);
    switch (d->code) {
    case CONST64: d->imm=signed_word(c); break;
    case GET: case SET: {
      unsigned slot=index32(c);
      d->imm=slot;
      require_module(k,slot<f->arity+SCRATCH);
      if (d->code==SET) {
        require_module(k,slot>=f->arity);
        initialized|=1u<<(slot-f->arity);
        pop=1;
        push=0;
      } else if (slot>=f->arity) require_module(k,initialized&(1u<<(slot-f->arity)));
      break;
    }
    case CALL: {
      d->imm=index32(c);
      require_module(k,d->imm<i);
      const Function *child=&image->functions[d->imm];
      pop=(unsigned)child->arity;
      f->steps=add(k,f->steps,child->steps);
      if (child->frames>=f->frames) f->frames=add(k,child->frames,1);
      if (child->peak>f->peak) f->peak=child->peak;
      f->cumulative=add(k,f->cumulative,child->cumulative);
      break;
    }
    case ADD64: case SUB64: case MUL64: pop=2; break;
    case LE64: case EQ64: pop=2; condition=1; break;
    case WRAP32: pop=1; condition=1; break;
    case EXTEND64: pop=1; break;
    case SELECT: pop=3; break;
    case FINISH:
      require_module(k,height==1 && !c->left);
      ended=1;
      push=0;
      break;
    default: refuse(k,"ENTRY_MODULE","forbidden instruction");
    }
    require_module(k,height>=pop);
    height=height-pop+push;
    require_module(k,height<=SLOTS_MAX && f->steps<=STEPS_MAX && f->frames<=FRAMES_MAX);
    if (height>f->slots) f->slots=height;
    require_module(k,d->code==plan->code && d->imm==plan->operand);
    plan=plan->next;
  }
  require_module(k,ended && !plan);
  f->end=image->used;
  uint64_t bytes=8*(FIXED+f->arity+f->slots);
  f->peak=add(k,f->peak,bytes);
  f->cumulative=add(k,f->cumulative,bytes);
  /* Reconstruct the logical M0 adapter independently of the planner.
     Arity was checked against MAX_ARGS while reading the signature.
     The four byte actions and one field action cost 33 per word. */
  uint64_t input=8*f->arity,decode=2+33*f->arity;
  uint64_t total=add(k,f->steps,decode+33),io=16*f->arity+24;
  uint64_t live=add(k,f->peak,io);
  require_module(k,f->steps==e->steps && f->frames==e->frames && f->slots==e->slots &&
                 f->peak==e->stack_bytes && f->cumulative==e->allocated);
  require_module(k,input==e->input && decode==e->decode && input+8==e->addresses &&
                 total==e->total && total<=STEPS_MAX && live==e->live &&
                 add(k,f->cumulative,io)==e->total_bytes && add(k,live,limit)==e->resident);
}

/* Independently read each postfix body backwards against the checked
   definition. This detects a bad lowering even if both the forward
   analyzer and the writer accepted the same faulty instruction list. */
typedef struct {
  Plan *plan;
  Image *image;
  size_t index, pos;
  N *parameters[MAX_ARGS];
} Match;

static void take(Match *m, unsigned code, uint64_t imm) {
  Kernel *k=m->plan->k;
  require_module(k,m->pos>m->image->functions[m->index].begin);
  const Decoded *d=&m->image->code[--m->pos];
  require_module(k,d->code==code && d->imm==imm);
}

static uint64_t match(Match *m, N *x, int type) {
  Kernel *k=m->plan->k;
  unsigned a=m->plan->entries[m->index].arity;
  uint64_t bound=0;
  enter_kernel(k);
  if (x->tag==VAR) {
    unsigned j=0;
    while (j<a && m->parameters[j]!=x) j++;
    require_module(k,type==NAT && j<a);
    take(m,GET,j);
    bound=UINT64_MAX;
  } else if (x->tag==NUM || x->tag==DIGIT) {
    require_module(k,(type==NAT && x->tag==NUM) || (type==BIT && x->tag==DIGIT && x->val<2));
    bound=x->val;
    take(m,CONST64,bound);
  } else if (x->tag==ELIM) {
    require_module(k,x->a[0]->tag==LAM && x->a[0]->a[2]->tag==type);
    take(m,SELECT,0);
    take(m,WRAP32,0);
    require_module(k,match(m,x->a[3],BIT)<=1);
    uint64_t no=match(m,x->a[1],type);
    uint64_t yes=match(m,x->a[2],type);
    bound=no>yes ? no : yes;
  } else if (x->tag==APP) {
    require_module(k,type==NAT && m->pos>m->image->functions[m->index].begin);
    uint64_t j=m->image->code[m->pos-1].imm;
    take(m,CALL,j);
    require_module(k,j<m->index);
    const Function *child=&m->image->functions[j];
    for (unsigned i=0;i<child->arity;i++) {
      require_module(k,x->tag==APP);
      (void)match(m,x->a[1],NAT);
      x=x->a[0];
    }
    require_module(k,x->tag==REF && x->val==m->plan->entries[j].definition);
    bound=child->maximum;
  } else {
    if (type==BIT) {
      require_module(k,x->tag==LE || x->tag==EQ);
      take(m,EXTEND64,0);
      take(m,x->tag==LE ? LE64 : EQ64,0);
    } else if (x->tag==SUB) {
      take(m,SUB64,0); take(m,GET,a+1); take(m,SELECT,0); take(m,LE64,0);
      take(m,GET,a+1); take(m,GET,a); take(m,GET,a); take(m,GET,a+1);
      take(m,SET,a); take(m,SET,a+1);
    } else {
      require_module(k,x->tag==ADD || x->tag==MUL);
      take(m,x->tag==ADD ? ADD64 : MUL64,0);
    }
    uint64_t right=match(m,x->a[1],NAT);
    uint64_t left=match(m,x->a[0],NAT);
    if (type==BIT) bound=1;
    else if (x->tag==SUB) bound=left;
    else if (x->tag==ADD) bound=add(k,left,right);
    else require_module(k,bound_mul(left,right,&bound));
  }
  leave_kernel(k);
  return bound;
}

Image validate_module(Plan *p, const Module *expected, const unsigned char *bytes, size_t n) {
  Kernel *k=p->k;
  require_module(k,n<=MODULE_MAX && p->count && p->count<=MAX_DECLS &&
                 k->prelude_count<=k->done && p->count==k->done-k->prelude_count);
  Cursor module={k,bytes,n};
  exact(&module,"\0asm\1\0\0\0",8);
  signatures(p,&module);
  Cursor code=section(&module,10,p->count);
  require_module(k,!module.left);
  Image image={allocate(k,p->count*sizeof(Function)),allocate(k,n*sizeof(Decoded)),p->count,0};
  for (size_t i=0;i<p->count;i++) {
    Cursor c=contents(&code);
    body(p,i,&c,&image,n);
    const Entry *e=&p->entries[i];
    Function *f=&image.functions[i];
    Match m={p,&image,i,f->end,{0}};
    require_module(k,e->definition==k->prelude_count+i && e->definition<k->done);
    Definition *d=&k->defs[e->definition];
    N *x=d->value.x,*type=d->value.ty;
    require_module(k,!strcmp(d->name,e->name));
    for (unsigned j=0;j<e->arity;j++) {
      require_module(k,type->tag==PI && type->a[0]->tag==NAT && x->tag==LAM && x->a[0]->tag==NAT);
      m.parameters[j]=x->a[1];
      x=x->a[2];
      type=type->a[2];
    }
    require_module(k,type->tag==NAT);
    take(&m,FINISH,0);
    f->maximum=match(&m,x,NAT);
    require_module(k,m.pos==f->begin && f->maximum==e->result_max);
  }
  require_module(k,!code.left && n==expected->size && !memcmp(bytes,expected->bytes,n));
  return image;
}
