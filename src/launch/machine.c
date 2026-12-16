/* Reference execution of the checked common plan. Deliberately keep
   linked instructions, recursive calls and native arrays separate from
   the iterative Wasm engine. This diagnostic holds no launch authority. */
#include "launch/internal.h"

typedef struct {
  Plan *plan;
  uint64_t steps, depth, live, frames, peak, allocated;
} Run;

static uint64_t evaluate(Run *r, size_t index, const uint64_t *args) {
  const Entry *e=&r->plan->entries[index];
  Kernel *k=r->plan->k;
  uint64_t locals[MAX_ARGS+SCRATCH]={0},stack[SLOTS_MAX];
  uint64_t bytes=8*(FIXED+e->arity+e->slots);
  unsigned h=0;
  for (unsigned j=0;j<e->arity;j++) locals[j]=args[j];
  r->depth++;
  r->live+=bytes;
  r->allocated+=bytes;
  if (r->live>r->peak) r->peak=r->live;
  if (r->depth>r->frames) r->frames=r->depth;
  for (const Instruction *i=e->first;i;i=i->next) {
    uint64_t n=i->operand;
    r->steps++;
    switch (i->code) {
    case CONST64: stack[h++]=n; break;
    case GET: stack[h++]=locals[n]; break;
    case SET: locals[n]=stack[--h]; break;
    case CALL: {
      h-=r->plan->entries[n].arity;
      uint64_t result=evaluate(r,n,stack+h);
      stack[h++]=result;
      break;
    }
    case WRAP32: case EXTEND64: stack[h-1]=(uint32_t)stack[h-1]; break;
    case SELECT: {
      uint64_t test=stack[--h];
      uint64_t no=stack[--h];
      if (!test) stack[h-1]=no;
      break;
    }
    case EQ64: case LE64: case ADD64: case MUL64: case SUB64: {
      uint64_t y=stack[--h],x=stack[h-1];
      if (i->code==ADD64) stack[h-1]=x+y;
      if (i->code==MUL64) stack[h-1]=x*y;
      if (i->code==SUB64) stack[h-1]=x-y;
      if (i->code==EQ64) stack[h-1]=x==y;
      if (i->code==LE64) stack[h-1]=x<=y;
      break;
    }
    case FINISH:
      if (h!=1 || stack[0]>e->result_max) refuse(k,"CHECK_INTERNAL","machine result mismatch");
      r->depth--;
      r->live-=bytes;
      return stack[0];
    default: refuse(k,"CHECK_INTERNAL","unknown plan instruction");
    }
  }
  refuse(k,"CHECK_INTERNAL","missing return");
  return 0;
}

void machine(Plan *p, size_t index, const uint64_t *arguments) {
  Run run={p,0,0,0,0,0,0};
  uint64_t answer=evaluate(&run,index,arguments);
  const Entry *e=&p->entries[index];
  if (run.steps!=e->steps || run.frames!=e->frames || run.peak!=e->stack_bytes ||
      run.live || run.depth || run.allocated!=e->allocated)
    refuse(p->k,"CHECK_INTERNAL","machine cost mismatch");
  printf("%llu\n",(unsigned long long)answer);
  fprintf(stderr,"machine steps=%llu frames=%llu peak=%llu allocated=%llu\n",
          (unsigned long long)run.steps,(unsigned long long)run.frames,
          (unsigned long long)run.peak,(unsigned long long)run.allocated);
}
