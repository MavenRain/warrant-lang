/* Closed memory productions. Every accepted subscript names its
   base, extent, permission and a checked symbolic index rule. */
#include <string.h>
#include "mem/heap.h"

Object *heap_parameter(Memory *m, unsigned i, MemType t) {
  CFunction *f=&m->c.functions[m->c.nfunctions-1];
  if (i>=f->nargs) refuse(m->c.k,"CHECK_INTERNAL","missing heap parameter");
  return mem_open(m,f->params[i],t,1,1);
}

void heap_require(Memory *m, const char *line, const char *code) {
  c_print(&m->specification,"%s\n",line);
  mem_require(m,code);
}

Span heap_span(Memory *m, Object *p, Permission permission, unsigned initialized) {
  c_print(&m->c.evidence,"grant %s slot=%u referent=symbolic when=%s live align=8 "
          "subobject=uint64_t[n] first=0 limit=n %s initialized=%u\n",
          p->name,p->id,m->kind==M_CLIENT ? "reserve-success" : "n>0",
          permission==H_SHARED ? "shared-read" : "exclusive",initialized);
  return (Span){p,permission,1,initialized,m->layout.align};
}

void heap_readable(Memory *m, Span *s, CToken *site) {
  if (!s->live || !s->pointer->live)
    mem_fail(m,site,"MEM_AFTER_RELEASE","use after release");
  if (!s->initialized) mem_fail(m,site,"MEM_UNINITIALIZED","raw storage has no value");
}

static void heap_index(Memory *m, Span *s, CToken *site, int read, const char *index) {
  if (!s->live || !s->pointer->live)
    mem_fail(m,site,"MEM_AFTER_RELEASE","use after release");
  if (!strcmp(index,"n"))
    mem_fail(m,site,"MEM_ONE_PAST","one-past load or store at offset n");
  if (strcmp(index,"i"))
    mem_fail(m,site,"MEM_PREFIX","access does not use the checked loop index");
  if (s->alignment!=8) mem_fail(m,site,"MEM_ALIGNMENT","word alignment required");
  if (read) heap_readable(m,s,site);
  if (!read && s->permission!=H_OWNED)
    mem_fail(m,site,"MEM_WRITE","exclusive destination required");
  mem_access(m,s->pointer,site,0,M_READ);
  c_print(&m->c.evidence,
          "heap-%s %s[i] at=%u:%u bytes=%u:%u pointer-slot=%u arithmetic=same-span "
          "offset=i guard=i<n stride=8 align=8 %s\n",read ? "load" : "store",
          s->pointer->name,site->line,site->col,site->start,site->end,s->pointer->id,
          read ? "typed initialized shared" : "exclusive establishes uint64_t initialized");
}

static Object *init(Memory *m, const char *name) {
  CToken *t=mem_take(m,name);
  mem_take(m,"= 0u");
  Object *o=mem_open(m,t,M_SCALAR,1,0);
  mem_access(m,o,t,0,M_INIT);
  return o;
}

static void positive(Memory *m, Object *n, const char *ret) {
  if (!mem_is(m,"if"))
    mem_fail(m,mem_at(m),"MEM_ZERO_RETURN","return before derived pointers or storage at zero");
  CToken *at=mem_take(m,"if (");
  mem_access(m,n,mem_take(m,"n == 0u ) return"),0,M_READ);
  mem_take(m,ret);
  c_print(&m->c.evidence,"early return at=%u:%u n=0 form=0 access=0\n",at->line,at->col);
}

static void end_words(Memory *m) {
  m->kind=M_END;
  mem_begin(m,"const uint64_t *","end_words");
  mem_arg(m,"const uint64_t *","xs");
  mem_arg(m,"uint64_t","n");
  mem_take(m,")");
  mem_enter(m);
  Object *xs=heap_parameter(m,0,M_POINTER);
  Object *n=heap_parameter(m,1,M_SCALAR);
  heap_require(m,"requires end_words when-positive n live-aligned xs n","MEM_SPAN");
  heap_require(m,"ensures end_words end-or-unchanged","MEM_END");
  positive(m,n,"xs ;");
  mem_access(m,xs,&m->c.tokens[m->c.pos-2],0,M_READ);
  c_print(&m->c.evidence,"span xs when=n>0 live uint64_t[n] aligned 8 first=0 limit=n\n");
  mem_take(m,"return");
  if (mem_is(m,"(")) mem_fail(m,mem_at(m),"C_POINTER_CAST","pointer casts excluded");
  CToken *at=mem_take(m,"xs +");
  mem_access(m,xs,at,0,M_READ);
  mem_access(m,n,mem_take(m,"n"),0,M_READ);
  if (mem_is(m,"+")) mem_fail(m,mem_at(m),"MEM_RANGE","formation past the one-past limit");
  mem_take(m,";");
  c_print(&m->c.evidence,"form end xs+n at=%u:%u offset=n limit=n no-dereference\n",
          at->line,at->col);
  mem_exit(m);
}

static void loop(Memory *m, Object *i, Object *n) {
  CToken *where=mem_take(m,"while (");
  const char *name=m->c.functions[m->c.nfunctions-1].name->word;
  c_print(&m->specification,"while %s %u %u\n",name,where->line,where->col);
  mem_require(m,"MEM_LOOP_SITE");
  if (m->kind==M_SUM) {
    heap_require(m,"invariant sum_words prefix acc i xs","MEM_PREFIX");
    heap_require(m,"writes sum_words i acc","MEM_FRAME");
    heap_require(m,"variant sum_words gap n i","MEM_VARIANT");
    heap_require(m,"ensures sum_words sum xs n unchanged heap","MEM_RESULT");
  } else {
    heap_require(m,"invariant copy_words copied i dst src","MEM_PREFIX");
    heap_require(m,"writes copy_words i dst","MEM_FRAME");
    heap_require(m,"variant copy_words gap n i","MEM_VARIANT");
    heap_require(m,"ensures copy_words original src to dst unchanged src frame","MEM_RESULT");
  }
  mem_access(m,i,mem_take(m,"i"),0,M_READ);
  CToken *weak=mem_is(m,"<=") ? mem_take(m,"<=") : NULL;
  if (!weak) mem_take(m,"<");
  mem_access(m,n,mem_take(m,"n )"),0,M_READ);
  mem_enter(m);
  if (weak) mem_fail(m,weak,"MEM_ONE_PAST","guard admits i=n at storage access");
  c_print(&m->c.evidence,"while %s at=%u:%u entry=0 step=1 test=i<n variant=gap(n,i)\n",
          name,where->line,where->col);
}

static void advance(Memory *m, Object *i) {
  CToken *lhs=mem_take(m,"i =");
  mem_access(m,i,mem_take(m,"i + 1u ;"),0,M_READ);
  mem_access(m,i,lhs,0,M_WRITE);
  mem_exit(m);
}

static void subscript(Memory *m, Span *s, Object *i, int read) {
  CToken *base=mem_take(m,s->pointer->name);
  mem_take(m,"[");
  heap_index(m,s,base,read,mem_at(m)->word);
  mem_access(m,i,mem_take(m,"i ]"),0,M_READ);
}

static void sum_words(Memory *m) {
  m->kind=M_SUM;
  mem_begin(m,"uint64_t","sum_words");
  mem_arg(m,"const uint64_t *","xs");
  mem_arg(m,"uint64_t","n");
  mem_take(m,")");
  mem_enter(m);
  Object *p=heap_parameter(m,0,M_POINTER);
  Object *n=heap_parameter(m,1,M_SCALAR);
  heap_require(m,"requires sum_words when-positive n shared xs n initialized","MEM_READ");
  Span xs=heap_span(m,p,H_SHARED,1);
  mem_take(m,"uint64_t");
  Object *i=init(m,"i");
  mem_take(m,",");
  Object *acc=init(m,"acc");
  mem_take(m,";");
  loop(m,i,n);
  CToken *lhs=mem_take(m,"acc =");
  mem_access(m,acc,mem_take(m,"acc +"),0,M_READ);
  subscript(m,&xs,i,1);
  mem_take(m,";");
  mem_access(m,acc,lhs,0,M_WRITE);
  advance(m,i);
  mem_take(m,"return");
  mem_access(m,acc,mem_take(m,"acc ;"),0,M_READ);
  mem_exit(m);
}

static void copy_words(Memory *m) {
  m->kind=M_COPY;
  mem_begin(m,"void","copy_words");
  mem_arg(m,"uint64_t *","dst");
  mem_arg(m,"const uint64_t *","src");
  mem_arg(m,"uint64_t","n");
  mem_take(m,")");
  mem_enter(m);
  Object *d=heap_parameter(m,0,M_POINTER);
  Object *s=heap_parameter(m,1,M_POINTER);
  Object *n=heap_parameter(m,2,M_SCALAR);
  heap_require(m,"requires copy_words when-positive n shared src n initialized","MEM_READ");
  heap_require(m,"requires copy_words when-positive n exclusive dst n","MEM_WRITE");
  heap_require(m,"separate copy_words when-positive n dst src","MEM_SEPARATION");
  positive(m,n,";");
  Span src=heap_span(m,s,H_SHARED,1);
  Span dst=heap_span(m,d,H_OWNED,0);
  c_print(&m->c.evidence,"separate dst src by live allocation identity when n>0\n");
  mem_take(m,"uint64_t");
  Object *i=init(m,"i");
  mem_take(m,";");
  loop(m,i,n);
  if (mem_is(m,"src")) mem_fail(m,mem_at(m),"MEM_WRITE","shared source");
  subscript(m,&dst,i,0);
  mem_take(m,"=");
  subscript(m,mem_is(m,"dst") ? &dst : &src,i,1);
  mem_take(m,";");
  advance(m,i);
  mem_exit(m);
}

static void compare_words(Memory *m) {
  mem_begin(m,"uint64_t","compare_words");
  mem_arg(m,"const uint64_t *","xs");
  mem_arg(m,"const uint64_t *","ys");
  mem_take(m,")");
  mem_enter(m);
  mem_take(m,"return xs");
  CToken *op=mem_at(m);
  if (mem_is(m,"<") || mem_is(m,"<=") || mem_is(m,">") || mem_is(m,">="))
    mem_fail(m,op,"C_POINTER_COMPARE","cross-region ordering excluded");
  mem_fail(m,op,"C_MEMORY","expected pointer comparison");
}

void mem_heap(Memory *m) {
  CUnit *u=&m->c;
  if (mem_is(m,"const")) end_words(m);
  else if (mem_is(m,"void")) {
    copy_words(m);
    if (u->pos!=u->ntokens) heap_client(m);
  } else if (mem_is(m,"uint64_t") && u->ntokens>1 && !strcmp(u->tokens[1].word,"compare_words")) {
    compare_words(m);
  } else sum_words(m);
  heap_program(m);
}
