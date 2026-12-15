/* Only the two external declarations below may occur. Bodies and
   implementations of those services stay outside the proof boundary. */
#include <string.h>
#include "mem/heap.h"

static void services(Memory *m) {
  CUnit *u=&m->c;
  mem_begin(m,"uint64_t *","reserve_words");
  mem_arg(m,"uint64_t","bytes");
  mem_take(m,")");
  u->functions[u->nfunctions-1].end=mem_take(m,";")->end;
  heap_require(m,"allocator reserve_words bytes null-or-fresh aligned 8 raw","MEM_ALIGNMENT");
  mem_begin(m,"void","release_words");
  mem_arg(m,"uint64_t *","p");
  mem_take(m,")");
  u->functions[u->nfunctions-1].end=mem_take(m,";")->end;
  heap_require(m,"release release_words live exclusive base","MEM_RELEASE");
  c_print(&u->evidence,"external reserve_words release_words by contract\n");
}

static Span allocate_words(Memory *m, Object *n) {
  mem_take(m,"if (");
  mem_access(m,n,mem_take(m,"n == 0u ) return 1u ;"),0,M_READ);
  if (!mem_is(m,"if"))
    mem_fail(m,mem_at(m),"MEM_BYTE_COUNT","missing overflow guard");
  mem_take(m,"if (");
  mem_access(m,n,mem_take(m,"n >>"),0,M_READ);
  if (!mem_is(m,"61u"))
    mem_fail(m,mem_at(m),"MEM_BYTE_COUNT","test all three high bits");
  mem_take(m,"61u ) return 0u ; uint64_t *");
  CToken *at=mem_take(m,"dst =");
  Object *dst=mem_open(m,at,M_POINTER,1,0);
  CToken *request=mem_take(m,"reserve_words (");
  mem_access(m,n,mem_take(m,"n *"),0,M_READ);
  if (!mem_is(m,"8u"))
    mem_fail(m,mem_at(m),"MEM_BYTE_COUNT","allocation must match the word stride");
  mem_take(m,"8u ) ;");
  mem_access(m,dst,at,0,M_INIT);
  if (!mem_is(m,"if")) mem_fail(m,mem_at(m),"MEM_NULL","unchecked allocation result");
  mem_take(m,"if (");
  mem_access(m,dst,mem_take(m,"dst == 0 ) return 0u ;"),0,M_READ);
  c_print(&m->c.evidence,
    "call reserve_words at=%u:%u guard=n>0,n>>61==0 bytes=n*8 null=return0 "
    "success=fresh-identity offset=0 raw exclusive\n",request->line,request->col);
  return heap_span(m,dst,H_OWNED,0);
}

static void transfer(Memory *m, Span *dst, Span *src, Object *n) {
  if (mem_is(m,"if")) {
    mem_take(m,"if (");
    if (mem_is(m,"dst") && m->c.pos+1<m->c.ntokens &&
        !strcmp(m->c.tokens[m->c.pos+1].word,"["))
      heap_readable(m,dst,mem_at(m));
    mem_fail(m,mem_at(m),"MEM_CLEANUP","exit with a live allocation");
  }
  CToken *call=mem_take(m,"copy_words (");
  mem_access(m,dst->pointer,mem_take(m,"dst ,"),0,M_READ);
  mem_access(m,src->pointer,mem_take(m,"src ,"),0,M_READ);
  mem_access(m,n,mem_take(m,"n ) ;"),0,M_READ);
  if (!src->live || !src->initialized || !dst->live || dst->permission!=H_OWNED)
    mem_fail(m,call,"MEM_CALL","copy preconditions");
  dst->initialized=1;
  c_print(&m->c.evidence,
    "call copy_words at=%u:%u separate=fresh initialized=dst[0,n) "
    "effective-type=uint64_t src=unchanged frame=unchanged\n",call->line,call->col);
}

static void release_words(Memory *m, Span *dst) {
  if (!mem_is(m,"release_words"))
    mem_fail(m,mem_at(m),"MEM_CLEANUP","exit without releasing the live destination");
  CToken *call=mem_take(m,"release_words (");
  if (!dst->live || dst->permission!=H_OWNED || !mem_is(m,"dst"))
    mem_fail(m,mem_at(m),"MEM_RELEASE","expected the live owned destination");
  mem_access(m,dst->pointer,mem_take(m,"dst"),0,M_READ);
  if (!mem_is(m,")")) mem_fail(m,mem_at(m),"MEM_RELEASE","release requires the allocation base");
  mem_take(m,") ;");
  dst->live=0;
  c_print(&m->c.evidence,
    "call release_words at=%u:%u base=dst live=0 key=spent escape=none\n",
    call->line,call->col);
  if (mem_is(m,"release_words"))
    mem_fail(m,mem_at(m),"MEM_DOUBLE_RELEASE","double release of destination");
  mem_take(m,"return");
  if (mem_is(m,"dst")) heap_readable(m,dst,mem_at(m));
  mem_take(m,"1u ;");
}

void heap_client(Memory *m) {
  m->kind=M_CLIENT;
  services(m);
  mem_begin(m,"uint64_t","copy_client");
  mem_arg(m,"const uint64_t *","src");
  mem_arg(m,"uint64_t","n");
  mem_take(m,")");
  mem_enter(m);
  Object *p=heap_parameter(m,0,M_POINTER);
  Object *n=heap_parameter(m,1,M_SCALAR);
  heap_require(m,"requires copy_client when-allocated n shared src n initialized","MEM_READ");
  heap_require(m,"ensures copy_client unchanged src frame no-escape leak-free","MEM_ESCAPE");
  Span dst=allocate_words(m,n);
  Span src=heap_span(m,p,H_SHARED,1);
  transfer(m,&dst,&src,n);
  release_words(m,&dst);
  mem_exit(m);
}
