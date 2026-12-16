/* R1. Construct a closed instruction sequence for every export, then check
   transitive costs on the sequence the Wasm writer actually consumes. */
#include <string.h>
#include "kernel/entry.h"
#include "kernel/limits.h"
#include "launch/launch.h"
#include "run/command.h"

static uint64_t plus(Kernel *k, uint64_t a, uint64_t b) {
  uint64_t r=0;
  if (!bound_add(a,b,&r)) refuse(k,"BOUND_OVERFLOW","resource sum exceeds u64");
  return r;
}

static uint64_t times(Kernel *k, uint64_t a, uint64_t b) {
  uint64_t r=0;
  if (!bound_mul(a,b,&r)) refuse(k,"BOUND_OVERFLOW","resource product exceeds u64");
  return r;
}

static uint64_t larger(uint64_t a, uint64_t b) { return a>b ? a : b; }

static void put(Plan *p, unsigned code, uint64_t operand) {
  Entry *e=&p->entries[p->count];
  Instruction *i=allocate(p->k,sizeof *i);
  i->code=code;
  i->operand=operand;
  if (e->last) e->last->next=i;
  else e->first=i;
  e->last=i;
}

static void op(Plan *p, unsigned code) { put(p,code,0); }

static void unsupported(Kernel *k) {
  refuse(k,"REFUSE_LOWER","need a fully applied first-order word expression");
}

/* Emit all branches, without unfolding a definition or reducing a redex.
   Check the runtime type and upper endpoint at each occurrence. */
static uint64_t expression(Plan *p, N *x, int expected);

static uint64_t call(Plan *p, N *f) {
  Kernel *k=p->k;
  N *args[MAX_ARGS];
  unsigned n=0;
  while (f->tag == APP) {
    if (n == MAX_ARGS) unsupported(k);
    args[n++]=f->a[1];
    f=f->a[0];
  }
  if (f->tag != REF || f->val>=k->done || !p->positions[f->val]) unsupported(k);
  size_t index=p->positions[f->val]-1;
  if (index>=p->count) unsupported(k);
  Entry *callee=&p->entries[index];
  if (n != callee->arity) unsupported(k);
  while (n) (void)expression(p,args[--n],NAT);
  put(p,CALL,index);
  return callee->result_max;
}

static void saturating_sub(Plan *p, unsigned a) {
  /* Spill only after evaluating both operands. Select max(x,y) and
     subtract y. Even the temporary subtraction cannot underflow. */
  put(p,SET,a+1);
  put(p,SET,a);
  put(p,GET,a+1);
  put(p,GET,a);
  put(p,GET,a);
  put(p,GET,a+1);
  op(p,LE64);
  op(p,SELECT);
  put(p,GET,a+1);
  op(p,SUB64);
}

static uint64_t expression(Plan *p, N *x, int expected) {
  Kernel *k=p->k;
  Entry *e=&p->entries[p->count];
  uint64_t a,b,hi=0;
  enter_kernel(k);
  switch (x->tag) {
  case VAR: {
    unsigned i=0;
    while (i<e->arity && e->params[i]!=x) ++i;
    if (i==e->arity || expected!=NAT) unsupported(k);
    put(p,GET,i);
    hi=UINT64_MAX;
    break;
  }
  case NUM: case DIGIT:
    if (expected!=(x->tag==NUM ? NAT : BIT)) unsupported(k);
    put(p,CONST64,x->val);
    hi=x->val;
    break;
  case APP: case REF:
    if (expected!=NAT) unsupported(k);
    hi=call(p,x);
    break;
  case ELIM:
    if (x->a[0]->tag!=LAM || x->a[0]->a[2]->tag!=expected) unsupported(k);
    a=expression(p,x->a[2],expected);
    b=expression(p,x->a[1],expected);
    (void)expression(p,x->a[3],BIT);
    op(p,WRAP32);
    op(p,SELECT);
    hi=larger(a,b);
    break;
  case ADD: case MUL: case SUB: case EQ: case LE:
    if (expected!=((x->tag==EQ || x->tag==LE) ? BIT : NAT)) unsupported(k);
    a=expression(p,x->a[0],NAT);
    b=expression(p,x->a[1],NAT);
    if (x->tag==SUB) {
      saturating_sub(p,e->arity);
      hi=a;
    } else if (x->tag==ADD || x->tag==MUL) {
      if (!(x->tag==ADD ? bound_add(a,b,&hi) : bound_mul(a,b,&hi)))
        refuse(k,"REFUSE_TRAP","word operation lacks a static bound");
      op(p,x->tag==ADD ? ADD64 : MUL64);
    } else {
      op(p,x->tag==EQ ? EQ64 : LE64);
      op(p,EXTEND64);
      hi=1;
    }
    break;
  default:
    unsupported(k);
  }
  leave_kernel(k);
  return hi;
}

static void lower(Plan *p, Definition *d) {
  Entry *e=&p->entries[p->count];
  N *body=d->value.x, *type=d->value.ty;
  e->name=d->name;
  while (type->tag==PI) {
    if (e->arity==MAX_ARGS || type->a[0]->tag!=NAT ||
        body->tag!=LAM || body->a[0]->tag!=NAT) unsupported(p->k);
    e->params[e->arity++]=body->a[1];
    type=type->a[2];
    body=body->a[2];
  }
  if (!e->arity || type->tag!=NAT) unsupported(p->k);
  e->result_max=expression(p,body,NAT);
  op(p,FINISH);
}

static void invariant(Kernel *k, int ok) {
  if (!ok) refuse(k,"CHECK_INTERNAL","inconsistent instruction sequence");
}

/* All slots are words, except for an immediately consumed i32 condition.
   Count each instruction including calls and returns. Add every invocation
   for total work and allocation, but only the largest child for peak. */
static void analyze(Plan *p) {
  Kernel *k=p->k;
  Entry *e=&p->entries[p->count];
  uint64_t h=0, peak_child=0;
  unsigned initialized=0;
  int condition=0;
  e->frames=1;
  for (Instruction *i=e->first; i; i=i->next) {
    uint64_t n=i->operand, pop=0, push=1;
    e->steps=plus(k,e->steps,1);
    invariant(k,!condition || i->code==SELECT || i->code==EXTEND64);
    switch (i->code) {
    case CONST64: break;
    case GET:
      invariant(k,n<e->arity+2);
      if (n>=e->arity) invariant(k,initialized & (1U<<(n-e->arity)));
      break;
    case SET:
      invariant(k,n>=e->arity && n<e->arity+2);
      initialized |= 1U<<(n-e->arity);
      pop=1;
      push=0;
      break;
    case CALL: {
      invariant(k,n<p->count);
      Entry *child=&p->entries[n];
      pop=child->arity;
      e->steps=plus(k,e->steps,child->steps);
      e->frames=larger(e->frames,plus(k,child->frames,1));
      e->allocated=plus(k,e->allocated,child->allocated);
      peak_child=larger(peak_child,child->stack_bytes);
      break;
    }
    case ADD64: case SUB64: case MUL64:
      pop=2;
      break;
    case EQ64: case LE64: case WRAP32:
      pop=i->code==WRAP32 ? 1 : 2;
      condition=1;
      break;
    case SELECT: case EXTEND64:
      invariant(k,condition);
      condition=0;
      pop=i->code==SELECT ? 3 : 1;
      break;
    case FINISH:
      invariant(k,h==1 && !i->next);
      push=0;
      break;
    default:
      invariant(k,0);
    }
    invariant(k,h>=pop);
    h=plus(k,h-pop,push);
    e->slots=larger(e->slots,h);
  }
  invariant(k,e->last && e->last->code==FINISH);

  /* Logical machine with four control words, two scratch locals and
     a full operand area per frame. No linear memory or heap. */
  uint64_t frame=times(k,8,plus(k,plus(k,6,e->arity),e->slots));
  e->stack_bytes=plus(k,frame,peak_child);
  e->allocated=plus(k,frame,e->allocated);
  e->input=times(k,8,e->arity);
  e->addresses=plus(k,e->input,8);
  e->decode=plus(k,plus(k,2,e->arity),times(k,4,e->input));
  e->total=plus(k,e->steps,plus(k,e->decode,33));
  /* Retain input, decoded words, output and two working words. */
  uint64_t io=plus(k,times(k,2,e->input),24);
  e->live=plus(k,e->stack_bytes,io);
  e->total_bytes=plus(k,e->allocated,io);
}

static void entry_site(Kernel *k, size_t i) {
  k->name=k->defs[i].name;
  k->site=k->decls.items[i].body;
  if (k->entry_sources) k->file=k->entry_sources[i];
}

static Plan checked_plan(Kernel *k, const unsigned char *selected) {
  const char *file=k->file;
  Plan p={k,allocate(k,(k->done-k->prelude_count)*sizeof(Entry)),0,
          allocate(k,k->done*sizeof(size_t))};
  for (size_t i=k->prelude_count; i<k->done; i++) {
    if (selected && !selected[i]) continue;
    entry_site(k,i);
    if (!k->decls.items[i].type) unsupported(k);
    p.entries[p.count].definition=i;
    lower(&p,&k->defs[i]);
    analyze(&p);
    p.positions[i]=++p.count;
  }
  for (size_t i=0; i<p.count; i++) {
    Entry *e=&p.entries[i];
    entry_site(k,e->definition);
    if (e->total>STEPS_MAX || e->slots>SLOTS_MAX || e->frames>FRAMES_MAX)
      refuse(k,"REFUSE_BOUND","entry exceeds the M0 resource profile");
  }
  k->file=file;
  k->name=NULL;
  k->site=NULL;
  return p;
}

static void report(const Entry *e, const Module *module) {
  printf("%s arity=%u input_bytes=%llu decode=%llu wasm_steps=%llu total_steps=%llu "
         "frames=%llu operand_slots=%llu stack_bytes=%llu peak_bytes=%llu "
         "allocated_bytes=%llu heap_bytes=0 wasm_addresses=0 output_bytes=8 max=%llu "
         "io_addresses=%llu max_io_offset=%llu module_bytes=%lu resident_bytes=%llu "
         "module_sha256=%s\n",
         e->name,e->arity,(unsigned long long)e->input,(unsigned long long)e->decode,
         (unsigned long long)e->steps,(unsigned long long)e->total,
         (unsigned long long)e->frames,(unsigned long long)e->slots,
         (unsigned long long)e->stack_bytes,(unsigned long long)e->live,
         (unsigned long long)e->total_bytes,(unsigned long long)e->result_max,
         (unsigned long long)e->addresses,(unsigned long long)(e->input-1),
         (unsigned long)module->size,(unsigned long long)e->resident,module->sha256);
}

uint64_t decimal_word(Kernel *k, const char *s) {
  uint64_t n=0;
  if (!*s || (*s=='0' && s[1])) refuse(k,"INPUT","expected a canonical unsigned word");
  while (*s) {
    unsigned d=(unsigned)(*s++ - '0');
    if (d>9 || !bound_mul(n,10,&n) || !bound_add(n,d,&n))
      refuse(k,"INPUT","expected a canonical unsigned word");
  }
  return n;
}

/* A reference calculation on the source, independent of the Wasm writer. */
static void evaluate(Plan *p, int argc, char **argv) {
  Kernel *k=p->k;
  size_t i=0;
  while (i<p->count && strcmp(p->entries[i].name,argv[0])) ++i;
  if (i==p->count) refuse(k,"INPUT","unknown entry");
  Entry *e=&p->entries[i];
  k->name=e->name;
  k->site=k->decls.items[k->prelude_count+i].body;
  if (argc-1!=(int)e->arity) refuse(k,"INPUT","wrong number of arguments");
  N *args[MAX_ARGS];
  for (unsigned j=0; j<e->arity; j++) args[j]=literal(k,NUM,decimal_word(k,argv[j+1]));
  N *fn=k->defs[k->prelude_count+i].value.x;
  N *v=whnf(k,open_many(k,fn,args,(int)e->arity));
  invariant(k,v->tag==NUM && v->val<=e->result_max);
  printf("%llu\n",(unsigned long long)v->val);
}

static Module checked_module(Plan *plan) {
  Plan p=*plan;
  Kernel *k=p.k;
  const char *file=k->file;
  Module m=encode(&p);
  for (size_t i=0; i<p.count; i++) {
    Entry *e=&p.entries[i];
    entry_site(k,e->definition);
    invariant(k,e->input>=8);
    e->resident=plus(k,e->live,m.size);
  }
  k->file=file;
  k->name=NULL;
  k->site=NULL;
  return m;
}

void check_entries(Kernel *k, const unsigned char *selected) {
  Plan p=checked_plan(k,selected);
  /* Reserve the full store identifier width. A pure rename cannot
     invalidate this size check. No module is exported by the store. */
  for (size_t i=0;i<p.count;i++) {
    char *name=allocate(k,64);
    snprintf(name,64,"e%062lu",(unsigned long)i);
    p.entries[i].name=name;
  }
  (void)checked_module(&p);
}

void scalar(Kernel *k, const char *command, int argc, char **argv) {
  Plan p=checked_plan(k,NULL);
  Module m=checked_module(&p);
  if (!strcmp(command,"build")) publish_file(k,argv[1],m.bytes,m.size);
  else if (!strcmp(command,"eval")) evaluate(&p,argc,argv);
  else if (!strcmp(command,"bounds")) {
    for (size_t i=0; i<p.count; i++) report(&p.entries[i],&m);
  } else entry_command(&p,&m,command,argc,argv);
  if (k->execution && (!strcmp(command,"eval") || !strcmp(command,"machine")))
    execution_projection(&p,&m,argv);
}
