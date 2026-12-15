/* Reconstruct the one admitted aggregate. The independent C11 probes
   and the accepted layout must agree with the model at each import. */
#include <string.h>
#include "mem/mem.h"

static unsigned aligned(unsigned n, unsigned a) {
  return (n+a-1)/a*a;
}

void mem_layout(Memory *m) {
  Kernel *k=m->c.k;
  Layout *p=&m->layout;
  p->align=8;
  p->tag=0;
  p->stride=8;
  p->words=aligned(p->tag+1,p->align);
  p->size=aligned(p->words+MEM_SLOTS*p->stride,p->align);
  char expected[256];
  int n=snprintf(expected,sizeof expected,
    "u8 1 1 u64 8 8 array %u %u\nlayout block %u %u tag %u words %u %u\n"
    "padding %u %u tail %u\nword-pointer 8 8 const 8 8 size_t 8 8\n",
    MEM_SLOTS*p->stride,p->align,p->size,p->align,
    p->tag,p->words,p->stride,p->tag+1,p->words-p->tag-1,p->size-p->words-4*p->stride);
  if (n<0 || (size_t)n>=sizeof expected || strcmp(expected,c_read(k,"memory/layout.txt",256)) ||
      strcmp(expected,c_read(k,"build/layout.tcc",256)) ||
      strcmp(expected,c_read(k,"build/layout.clang",256)) ||
      strcmp(expected,c_read(k,"build/layout.txt",256)))
    refuse(k,"STALE","layout disagreement, no memory access rules");
  c_print(&m->c.evidence,"layout-probe c11\n%s",expected);
  c_print(&m->code,
    "def wordOffset : Nat := %u\n"
    "def sourceLayout : Prod (Prod Nat Nat) (Prod (Prod Nat Nat) (Prod Nat Nat)) :=\n"
    "  pair (pair %u %u) (pair (pair %u wordOffset) (pair %u %u))\n",
    p->words,p->size,p->align,p->tag,p->stride,p->words-p->tag-1);
}

Object *mem_open(Memory *m, CToken *at, MemType type, unsigned n, unsigned mask) {
  if (m->count>=MEM_OBJECTS) refuse(m->c.k,"CHECK_LIMIT","automatic objects");
  if (!n || n>MEM_SLOTS || mask>=(1u<<n)) refuse(m->c.k,"CHECK_INTERNAL","object extent");
  const char *name=at->word;
  for (unsigned i=0;i<m->count;i++) {
    Object *a=&m->objects[i];
    if (a->live && a->depth==m->depth && !strcmp(a->name,name))
      mem_fail(m,at,"C_BINDING","duplicate in one scope");
  }
  Object *o=&m->objects[m->count++];
  int block=type==M_BLOCK;
  o->id=m->count;
  o->type=type;
  o->at=at;
  o->name=name;
  o->live=1;
  o->depth=m->depth;
  o->align=m->layout.align;
  o->size=block ? m->layout.size : n*m->layout.stride;
  o->base=block ? m->layout.words : 0;
  o->count=n;
  o->mask=mask;
  o->tag=block;
  c_print(&m->c.evidence,
    "open id=%u depth=%u name=%s at=%u:%u bytes=%u:%u type=%s size=%u align=%u "
    "base=%u length=%u stride=%u mask=%x tag=%u\n",
    o->id,o->depth,name,at->line,at->col,at->start,at->end,
    block ? "struct-block" : type==M_ARRAY ? "uint64_t[]" : type==M_POINTER ? "word-pointer" : "uint64_t",
    o->size,o->align,o->base,o->count,m->layout.stride,o->mask,o->tag);
  mem_initial(m,o);
  return o;
}

void mem_enter(Memory *m) {
  mem_take(m,"{");
  if (++m->depth>C_DEPTH) refuse(m->c.k,"CHECK_LIMIT","memory scopes");
}

void mem_exit(Memory *m) {
  CToken *at=mem_take(m,"}");
  if (!m->depth) refuse(m->c.k,"CHECK_INTERNAL","missing scope");
  for (unsigned i=m->count;i;i--) {
    Object *o=&m->objects[i-1];
    if (o->live && o->depth==m->depth) {
      mem_final(m,o);
      o->live=0;
      c_print(&m->c.evidence,"retire id=%u at=%u:%u mask=%x live=0\n",
              o->id,at->line,at->col,o->mask);
    }
  }
  m->depth--;
  if (!m->depth) m->c.functions[m->c.nfunctions-1].end=at->end;
}
