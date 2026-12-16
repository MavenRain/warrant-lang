/* Bound the real representation, including the duplicate used during
   validation. No authority comes from the caller's capacity options. */
#include <string.h>
#include "launch/internal.h"
#include "kernel/limits.h"

static uint64_t sum(Kernel *k, uint64_t x, uint64_t y) {
  uint64_t n=0;
  if (!bound_add(x,y,&n)) refuse(k,"BOUND_OVERFLOW","entry size sum");
  return n;
}

static uint64_t mul(Kernel *k, uint64_t x, uint64_t y) {
  uint64_t n=0;
  if (!bound_mul(x,y,&n)) refuse(k,"BOUND_OVERFLOW","entry size product");
  return n;
}

static uint64_t aligned(Kernel *k, uint64_t n, uint64_t unit) {
  return mul(k,sum(k,n,unit-1)/unit,unit);
}

void cost_image(Request *r, size_t module_size) {
  const Image *im=&r->image;
  const Entry *e=r->entry;
  Charge *c=&r->charge;
  Kernel *k=r->k;
  if (sizeof(size_t)!=8 || sizeof(uintptr_t)!=8 || sizeof(Decoded)!=16 ||
      sizeof(Function)!=72 || sizeof(Instance)!=472 || sizeof(uint64_t)!=8)
    refuse(k,"ENTRY_PLATFORM","unsupported data layout");
  c->functions=aligned(k,sizeof(Instance),8);
  uint64_t fn=mul(k,im->count,sizeof(Function));
  uint64_t ops=mul(k,im->used,sizeof(Decoded));
  c->code=sum(k,c->functions,fn);
  c->stack=sum(k,c->code,ops);
  c->data=aligned(k,sum(k,c->stack,e->stack_bytes),S9_PAGE);
  if (c->data>S9_DATA_MAX) refuse(k,"ENTRY_CAPACITY","instance too large");
  c->stack_limit=sum(k,S9_STACK,e->stack_bytes);

  /* The arena charges payload. Also cover one 32-byte header per
     minimum chunk. Include the native stack and main image once. */
  uint64_t arena=(uint64_t)ARENA_MB<<20;
  c->memory=sum(k,sum(k,arena,mul(k,arena/65536,32)),
                sum(k,S9_THREAD_MAX+S9_IMAGE_MAX,c->data));

  /* Precharge the validator and adapter in bounded work units.
     The step account itself is exact and private to the interpreter. */
  c->validation=sum(k,mul(k,4,ENTRY_CAP),sum(k,mul(k,16,module_size),
                    sum(k,mul(k,32,im->count),mul(k,16,im->used))));
  c->adapter=sum(k,sum(k,e->decode,33),
                 sum(k,mul(k,8,tuple_size(r,0)+tuple_size(r,1)),
                   sum(k,c->data,(S9_TEXT_MAX+S9_STACK)/S9_PAGE)));
  c->fuel=sum(k,sum(k,c->validation,c->adapter),e->steps);

  /* Every backward branch starts another forward segment of at most
     S9_NATIVE_OPS instructions. One dispatch edge, two per bounded
     copy loop. Charge an extra test per loop, including empty loops. */
  uint64_t copies=sum(k,1+e->arity,mul(k,1+MAX_ARGS,e->steps));
  copies=sum(k,copies,(WIRE_HEAD+2+1)+2*(8+1));
  c->native_ops=mul(k,S9_NATIVE_OPS,sum(k,sum(k,1,e->steps),mul(k,2,copies)));
}

static int layout(const Request *r, Instance *vm) {
  const Charge *c=&r->charge;
  unsigned char *base=(unsigned char *)vm;
  void *functions=base+c->functions,*code=base+c->code,*stack=base+c->stack;
  size_t fn=c->code-c->functions,ops=c->stack-c->code;
  Span regions[]={{(uintptr_t)vm,sizeof *vm},{(uintptr_t)functions,fn},
                  {(uintptr_t)code,ops},{(uintptr_t)stack,r->entry->stack_bytes}};
  Span adapter[]={{(uintptr_t)vm->input,sizeof vm->input},
                  {(uintptr_t)vm->words,sizeof vm->words},
                  {(uintptr_t)vm->output,sizeof vm->output},
                  {(uintptr_t)vm->template,sizeof vm->template}};
  if (!separated(regions,4) || !separated(adapter,4) ||
      r->entry->stack_bytes>c->data-c->stack) return 0;
  vm->functions=memcpy(functions,r->image.functions,fn);
  vm->code=memcpy(code,r->image.code,ops);
  vm->stack=stack;
  vm->capacity=r->entry->stack_bytes/8;
  vm->selected=r->index;
  vm->budget=c->fuel-c->validation-c->adapter;
  return 1;
}

uint64_t run_reserved(Request *r, const unsigned char *wire, size_t n, const uint64_t *arguments) {
  unsigned char reply[OUTPUT_CAP];
  uint64_t zero=0,check;
  size_t width=put_tuple(r,1,&zero,reply);
  read_tuple(r,1,reply,width,&check);
  Reservation pages;
  volatile unsigned char anchor=0;
  if (!reserve_pages(&pages,r->charge.data,(uintptr_t)&anchor,(uintptr_t)interpret))
    refuse(r->k,"ENTRY_CAPACITY","reservation unavailable");
  Instance *vm=pages.data;
  if (!layout(r,vm)) {
    release_pages(&pages);
    refuse(r->k,"ENTRY_ADDRESS","invalid instance regions");
  }
  memcpy(vm->input,wire,n);
  memcpy(vm->words,arguments,r->entry->input);
  memcpy(vm->template,reply,width);
  memcpy(vm->output,reply,width);
  vm->output_size=width;

  /* This is the sole entry edge. No code in the interval can refuse. */
  int complete=interpret(vm);

  uint64_t answer=vm->result,steps=vm->executed;
  memcpy(reply,vm->output,width);
  release_pages(&pages);
  if (!complete) refuse(r->k,"CHECK_INTERNAL","broken execution invariant after entry");
  if (!r->k->execution) {
    observation(r,answer);
    fputs("wire=",stdout);
    for (size_t i=0;i<width;i++) printf("%02x",(unsigned)reply[i]);
    putchar('\n');
  }
  fprintf(stderr,"executed=%llu stack=%llu reserved=%lu image=%lu text=%lu native=%lu "
          "fuel=%llu native_ops=%llu\n",
          (unsigned long long)steps,(unsigned long long)r->entry->stack_bytes,
          (unsigned long)pages.size,(unsigned long)pages.image,(unsigned long)pages.text.size,
          (unsigned long)pages.stack.size,(unsigned long long)r->charge.fuel,
          (unsigned long long)r->charge.native_ops);
  return answer;
}
