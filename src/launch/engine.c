/* Execution interval, including final wire production and checking.
   Keep this a native leaf on the pinned host. No external calls, OS
   operations, recursive calls, allocation, error recovery or extra fuel.
   A zero return reports a broken invariant. It is never a refusal. */
#include "launch/internal.h"

int interpret(Instance *vm) {
  const Function *root=vm->functions+vm->selected,*f=root;
  uint64_t *s=vm->stack;
  size_t base=0,pc=f->begin,id=vm->selected,sp=0,depth=1;
  vm->frames=1;
  vm->peak=vm->cumulative=8*(FIXED+f->arity+f->slots);
  for (size_t j=0;j<f->arity;j++) s[CONTROL+j]=vm->words[j];
  for (;;) {
    /* Function bounds and all indices were established by validation. */
    if (pc<f->begin || pc>=f->end || vm->executed==vm->budget) return 0;
    const Decoded *d=vm->code+pc++;
    vm->executed++;
    uint64_t n=d->imm;
    uint64_t *local=s+base+CONTROL,*v=local+f->arity+SCRATCH;
    unsigned op=d->code;
    if (op==CONST64 || op==GET) {
      if (sp>=f->slots || (op==GET && n>=f->arity+SCRATCH)) return 0;
      v[sp++]=op==CONST64 ? n : local[n];
    } else if (op==SET) {
      if (!sp || n<f->arity || n>=f->arity+SCRATCH) return 0;
      local[n]=v[--sp];
    } else if (op==WRAP32 || op==EXTEND64) {
      if (!sp) return 0;
      v[sp-1]&=UINT32_MAX;
    } else if (op==SELECT) {
      if (sp<3) return 0;
      sp-=2;
      if (!v[sp+1]) v[sp-1]=v[sp];
    } else if (op==CALL) {
      if (n>=id) return 0;
      const Function *child=vm->functions+n;
      size_t next=base+FIXED+f->arity+f->slots;
      size_t length=FIXED+child->arity+child->slots;
      if (sp<child->arity || next>vm->capacity || length>vm->capacity-next) return 0;
      sp-=child->arity;
      /* The parent stores its resume point, saved height and function.
         Word zero of a new frame links back to the parent. */
      s[base+1]=pc;
      s[base+2]=sp;
      s[base+3]=id;
      s[next]=base;
      for (size_t j=0;j<child->arity;j++) s[next+CONTROL+j]=v[sp+j];
      s[next+CONTROL+child->arity]=0;
      s[next+CONTROL+child->arity+1]=0;
      vm->cumulative+=8*length;
      if (8*(next+length)>vm->peak) vm->peak=8*(next+length);
      if (++depth>vm->frames) vm->frames=depth;
      id=n;
      base=next;
      f=child;
      sp=0;
      pc=f->begin;
    } else if (op==FINISH) {
      if (pc!=f->end || sp!=1 || v[0]>f->maximum) return 0;
      uint64_t answer=v[0];
      if (!base) {
        vm->result=answer;
        break;
      }
      depth--;
      base=s[base];
      pc=s[base+1];
      sp=s[base+2];
      id=s[base+3];
      f=vm->functions+id;
      if (sp>=f->slots) return 0;
      s[base+FIXED+f->arity+sp++]=answer;
    } else {
      if (sp<2) return 0;
      uint64_t right=v[--sp],left=v[sp-1];
      if (op==EQ64) v[sp-1]=left==right;
      else if (op==LE64) v[sp-1]=left<=right;
      else if (op==ADD64 && left<=UINT64_MAX-right) v[sp-1]=left+right;
      else if (op==MUL64 && (!right || left<=UINT64_MAX/right)) v[sp-1]=left*right;
      else if (op==SUB64 && left>=right) v[sp-1]=left-right;
      else return 0;
    }
  }

  if (vm->executed!=root->steps || vm->peak!=root->peak || vm->frames!=root->frames ||
      vm->cumulative!=root->cumulative || depth!=1) return 0;
  for (size_t i=0;i<WIRE_HEAD+2;i++)
    if (vm->output[i]!=vm->template[i]) return 0;
  unsigned tag=vm->output[WIRE_HEAD],width=vm->output[WIRE_HEAD+1];
  if (WIRE_HEAD+2+width!=vm->output_size) return 0;
  size_t at=WIRE_HEAD+2;
  if (tag=='s') {
    if (width!=9 || vm->result>1) return 0;
    vm->output[at++]=(unsigned char)vm->result;
    width=8;
  } else if (tag=='w') {
    if (width!=8) return 0;
  } else if (width!=1 || (tag!='b' && tag!='t') || vm->result>(tag=='b' ? 1u : 15u))
    return 0;
  for (unsigned i=0;i<width;i++) vm->output[at+i]=(unsigned char)(vm->result>>(8*i));
  uint64_t decoded=0;
  for (unsigned i=width;i;i--) decoded=(decoded<<8)|vm->output[at+i-1];
  return at+width==vm->output_size && decoded==vm->result &&
         (tag!='s' || vm->output[WIRE_HEAD+2]==decoded);
}
