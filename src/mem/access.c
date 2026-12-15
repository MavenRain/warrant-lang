/* Access to typed elements. The finite subobject proof is rebuilt
   in the kernel, including the mask reached by the actual writes. */
#include "mem/mem.h"

static void bits(CText *s, unsigned mask) {
  c_print(s,"(pair (pair b%u b%u) (pair b%u b%u))",
          mask&1u,(mask>>1)&1u,(mask>>2)&1u,(mask>>3)&1u);
}

const char *mem_slot(unsigned i) {
  static const char *const names[]={"zero2","one2","slotTwo","slotThree"};
  return names[i];
}

void mem_initial(Memory *m, Object *o) {
  CText *s=&m->code;
  c_print(s,"def auto%uV0 : Automatic := openObject %u ",o->id,o->id);
  bits(s,o->mask);
  c_print(s,"\n");
}

void mem_final(Memory *m, Object *o) {
  CText *s=&m->code;
  c_print(s,"def endObject%u : Path (Prod (Prod Nat Bit) (Quad Bit))\n"
            "  (pair (retire auto%uV%u) (second auto%uV%u)) (pair (pair %u b0) ",
            o->id,o->id,o->version,o->id,o->version,o->id);
  bits(s,o->mask);
  c_print(s,") := refl\n");
}

void mem_access(Memory *m, Object *o, CToken *at, unsigned i, MemAccess mode) {
  int read=mode==M_READ || mode==M_FIELD;
  Layout *p=&m->layout;
  if (!o || !o->live) mem_fail(m,at,"MEM_LIFETIME","no live base");
  if (i>=o->count) mem_fail(m,at,"MEM_BOUNDS","index outside declared subobject");
  unsigned off=o->base+i*p->stride;
  if (o->align!=p->align || off%p->align || off+p->stride>o->size ||
      (o->type==M_BLOCK && off<p->words))
    mem_fail(m,at,"MEM_LAYOUT","misaligned or missing word");
  unsigned bit=1u<<i, before=o->mask;
  if (read && !(before&bit)) mem_fail(m,at,"MEM_UNINITIALIZED","uninitialized word");
  CText *s=&m->code;
  unsigned v=o->version;
  c_print(s,"def access%u : Path (Prod Bit Bit)\n  (accessBits auto%uV%u ",
          ++m->checks,o->id,v);
  bits(s,(1u<<o->count)-1u);
  c_print(s," %s b%u) (pair b1 b1) := refl\n",mem_slot(i),(unsigned)read);
  if (mode==M_CHOICE && !(before&bit))
    mem_fail(m,at,"MEM_UNINITIALIZED","symbolic writes here require all fields present");
  if (!read && mode!=M_CHOICE) {
    o->mask|=bit;
    o->version++;
    c_print(s,"def auto%uV%u : Automatic := initialize auto%uV%u %s\n",
            o->id,o->version,o->id,v,mem_slot(i));
  }
  c_print(&m->c.evidence,
    "access %u %s id=%u at=%u:%u bytes=%u:%u conversion=%s live=1 "
    "index=%u bound=%u offset=%u align=%u mask=%x->%x\n",
    m->checks,read ? "read" : mode==M_CHOICE ? "write-case" : "write",o->id,at->line,at->col,at->start,at->end,
    o->type==M_SCALAR || o->type==M_POINTER || mode==M_FIELD || mode==M_INIT ?
      "none" : "array-to-first",i,o->count,off,p->align,before,o->mask);
}

void mem_all(Memory *m, Object *o, CToken *at) {
  if (!o->live || o->type!=M_BLOCK || !o->tag || m->layout.tag!=0)
    mem_fail(m,at,"MEM_FIELDS","struct field unavailable");
  c_print(&m->c.evidence,"read-tag id=%u at=%u:%u offset=0 align=1 initialized=1\n",
          o->id,at->line,at->col);
  for (unsigned i=0;i<o->count;i++) mem_access(m,o,at,i,M_FIELD);
}
