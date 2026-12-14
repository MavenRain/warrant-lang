/* Encode a validated plan. The only section payloads are function types,
   function signatures, function exports and code, all in source order. */
#include <string.h>
#include "kernel/entry.h"
#include "kernel/digest.h"

typedef struct { Kernel *k; unsigned char *bytes; size_t n; } Sink;

static Sink sink(Kernel *k) {
  return (Sink){k,allocate(k,MODULE_MAX),0};
}

static void append(Sink *s, const void *bytes, size_t n) {
  if (n>MODULE_MAX-s->n) refuse(s->k,"REFUSE_BOUND","module exceeds 1 MiB");
  memcpy(s->bytes+s->n,bytes,n);
  s->n+=n;
}

static void byte(Sink *s, unsigned v) {
  unsigned char b=(unsigned char)v;
  append(s,&b,1);
}

static void index32(Sink *s, uint64_t n) {
  if (n>UINT32_MAX) refuse(s->k,"REFUSE_BOUND","section index exceeds u32");
  while (n>=128) {
    byte(s,128 | (unsigned)(n&127));
    n>>=7;
  }
  byte(s,(unsigned)n);
}

static void word(Sink *s, uint64_t n) {
  /* Signed LEB128 with explicit sign extension in unsigned arithmetic. */
  uint64_t fill=(n>>63) ? UINT64_MAX<<57 : 0;
  for (;;) {
    unsigned chunk=(unsigned)(n&127);
    n=(n>>7)|fill;
    int end=(chunk & 64) ? n==UINT64_MAX : !n;
    byte(s,end ? chunk : chunk|128);
    if (end) return;
  }
}

static void vector(Sink *dest, Sink *src) {
  index32(dest,src->n);
  append(dest,src->bytes,src->n);
  src->n=0;
}

static void section(Sink *dest, unsigned id, Sink *src) {
  byte(dest,id);
  vector(dest,src);
}

Module encode(Plan *p) {
  Sink out=sink(p->k), part=sink(p->k), body=sink(p->k);
  append(&out,"\0asm\1\0\0\0",8);
  index32(&part,p->count);
  for (size_t i=0;i<p->count;i++) {
    byte(&part,0x60);
    index32(&part,p->entries[i].arity);
    for (unsigned j=0;j<p->entries[i].arity;j++) byte(&part,0x7e);
    index32(&part,1);
    byte(&part,0x7e);
  }
  section(&out,1,&part);
  index32(&part,p->count);
  for (size_t i=0;i<p->count;i++) index32(&part,i);
  section(&out,3,&part);
  index32(&part,p->count);
  for (size_t i=0;i<p->count;i++) {
    const char *name=p->entries[i].name;
    index32(&part,strlen(name));
    append(&part,name,strlen(name));
    byte(&part,0);
    index32(&part,i);
  }
  section(&out,7,&part);
  index32(&part,p->count);
  for (size_t i=0;i<p->count;i++) {
    index32(&body,1);
    index32(&body,2);
    byte(&body,0x7e);
    for (Instruction *j=p->entries[i].first;j;j=j->next) {
      byte(&body,j->code);
      if (j->code==CONST64) word(&body,j->operand);
      else if (j->code==GET || j->code==SET || j->code==CALL) index32(&body,j->operand);
    }
    vector(&part,&body);
  }
  section(&out,10,&part);
  Module module={out.bytes,out.n,{0}};
  if (!digest(module.bytes,module.size,module.sha256))
    refuse(p->k,"IO","cannot hash module");
  return module;
}
