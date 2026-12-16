/* Check the independent validator with a tiny hand-encoded identity.
   Vary the internal plan even when the supplied and expected module
   images agree. No modified image or plan is ever executed. */
#include <stdio.h>
#include <string.h>
#include "launch/internal.h"

static unsigned char wasm[]={
  0,'a','s','m',1,0,0,0,
  1,6,1,0x60,1,0x7e,1,0x7e,
  3,2,1,0,
  7,6,1,2,'i','d',0,0,
  10,8,1,6,1,2,0x7e,GET,0,FINISH
};
static Instruction end={FINISH,0,NULL},read_arg={GET,0,&end};
static Entry e={
  .name="id",.arity=1,.first=&read_arg,.last=&end,.result_max=UINT64_MAX,
  .steps=2,.frames=1,.slots=1,.stack_bytes=64,.allocated=64,
  .input=8,.decode=35,.total=70,.live=104,.total_bytes=104,
  .addresses=16,.resident=104+sizeof wasm
};
static Kernel k;
static Plan plan={&k,&e,1,NULL};
static Module expected={wasm,sizeof wasm,{0}};

static int validate(int accept, const char *name) {
  jmp_buf fail;
  k.abort=&fail;
  k.depth=0;
  diag_init(&k.diag);
  if (setjmp(fail)) {
    if (!accept && k.diag.set && !strcmp(k.diag.code,"ENTRY_MODULE")) return 1;
    diag_print(&k.diag,stderr);
    return 0;
  }
  Image im=validate_module(&plan,&expected,wasm,sizeof wasm);
  if (accept && im.count==1 && im.used==2 && im.functions[0].maximum==UINT64_MAX)
    return 1;
  fprintf(stderr,"unexpected validation of %s\n",name);
  return 0;
}

int main(void) {
  jmp_buf fail;
  k.abort=&fail;
  k.file="test/s9-validator.c";
  k.fuel=CHECK_FUEL;
  arena_init(&k.arena,1<<20);
  if (setjmp(fail)) return 1;
  N *nat=node(&k,NAT,0),*var=node(&k,VAR,0);
  Definition id={"id",{bind(&k,LAM,nat,var,var),bind(&k,PI,nat,var,nat)},NULL};
  e.params[0]=var;
  k.done=1;
  k.defs=&id;
  if (!validate(1,"identity")) return 1;
  int ok=1;
#define CHANGE(field) do { e.field^=1; ok&=validate(0,#field); e.field^=1; } while (0)
  CHANGE(arity);
  CHANGE(result_max);
  CHANGE(steps);
  CHANGE(frames);
  CHANGE(slots);
  CHANGE(stack_bytes);
  CHANGE(allocated);
  CHANGE(input);
  CHANGE(decode);
  CHANGE(total);
  CHANGE(live);
  CHANGE(total_bytes);
  CHANGE(addresses);
  CHANGE(resident);
#undef CHANGE
  k.done=2;
  ok&=validate(0,"omitted definition");
  k.done=1;
  /* A consistent wrong plan, writer and maximum must still disagree
     with the checked source. */
  wasm[sizeof wasm-3]=read_arg.code=CONST64;
  e.result_max=0;
  ok&=validate(0,"wrong lowering");
  wasm[sizeof wasm-3]=read_arg.code=GET;
  e.result_max=UINT64_MAX;
  ok&=validate(1,"restored identity");
  arena_release(&k.arena);
  if (ok) puts("S9 validator checked 14 fields, coverage and reverse lowering");
  return !ok;
}
