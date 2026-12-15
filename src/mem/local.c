/* Straight-line automatic storage. A nested compound can hide an
   array. References always resolve to the innermost live declaration. */
#include <string.h>
#include "mem/mem.h"

static unsigned number(Memory *m, int extent) {
  CToken *t=mem_at(m);
  const char *s=t->word;
  if (*s<'0' || *s>'9' || s[1])
    mem_fail(m,t,"C_EXTENT","one fixed decimal digit required");
  unsigned n=(unsigned)(*s-'0');
  if (extent && (!n || n>MEM_SLOTS))
    mem_fail(m,t,"C_EXTENT","array length must be one through four");
  m->c.pos++;
  return n;
}

static int array_ref(Memory *m, CToken *id) {
  return id->word[0] && !id->word[1] && strchr("abcd",id->word[0]) &&
    m->c.pos+1<m->c.ntokens && !strcmp(m->c.tokens[m->c.pos+1].word,"[");
}

static Object *resolve(Memory *m, CToken *id, unsigned base) {
  for (unsigned i=m->count;i>base;i--) {
    Object *o=&m->objects[i-1];
    if (o->live && o->type==M_ARRAY && !strcmp(o->name,id->word)) return o;
  }
  for (unsigned i=m->count;i>base;i--) {
    Object *o=&m->objects[i-1];
    if (!o->live && o->type==M_ARRAY && !strcmp(o->name,id->word))
      mem_fail(m,id,"MEM_LIFETIME","array has no live declaration");
  }
  mem_fail(m,id,"C_BINDING","undeclared local array");
  return NULL;
}

static unsigned subscript(Memory *m, CToken *id) {
  mem_take(m,id->word);
  mem_take(m,"[");
  unsigned i=number(m,0);
  mem_take(m,"]");
  return i;
}

static const char *value(Memory *m, Object *parameter, unsigned base) {
  if (mem_is(m,"x")) {
    mem_access(m,parameter,mem_take(m,"x"),0,M_READ);
    return "x";
  }
  if (mem_is(m,"0u")) { mem_take(m,"0u"); return "zero64"; }
  if (mem_is(m,"1u")) { mem_take(m,"1u"); return "one64"; }
  if (mem_is(m,"UINT64_MAX")) { mem_take(m,"UINT64_MAX"); return "max64"; }
  CToken *id=mem_at(m);
  if (!array_ref(m,id))
    mem_fail(m,id,"C_INITIALIZER","only constants and the input word in a right operand");
  Object *o=resolve(m,id,base);
  unsigned i=subscript(m,id);
  mem_access(m,o,id,i,M_READ);
  mem_fail(m,id,"C_INITIALIZER","only constants and the input word in a right operand");
  return NULL;
}

static void store(Memory *m, Object *o, CToken *at, unsigned i, const char *word,
                  MemAccess how) {
  unsigned v=o->version;
  mem_access(m,o,at,i,how);
  o->value[i]=word;
  c_print(&m->code,"def array%uV%u : U64 -> Quad U64 := fun x =>\n"
          "  put4 U64 (array%uV%u x) %s %s\n",o->id,o->version,
          o->id,v,mem_slot(i),word);
}

static void declaration(Memory *m, Object *parameter, unsigned base) {
  mem_take(m,"uint64_t");
  CToken *name=mem_at(m);
  if (!name->word[0] || name->word[1] || !strchr("abcd",name->word[0]))
    mem_fail(m,name,"C_BINDING","expected local a through d");
  m->c.pos++;
  mem_take(m,"[");
  unsigned n=number(m,1);
  mem_take(m,"]");
  Object *o=mem_open(m,name,M_ARRAY,n,0);
  c_print(&m->code,"def array%uV0 : U64 -> Quad U64 := fun x => uniform U64 zero64\n",o->id);
  if (mem_is(m,"=")) {
    const char *words[MEM_SLOTS];
    CToken *at[MEM_SLOTS];
    unsigned used=0;
    mem_take(m,"= {");
    /* No dependency between initializer evaluations. Do not expose
       an earlier element while an initializer is still being read. */
    for (;;) {
      if (used==n) mem_fail(m,mem_at(m),"C_INITIALIZER","too many elements");
      at[used]=mem_at(m);
      words[used++]=value(m,parameter,base);
      if (!mem_is(m,",")) break;
      mem_take(m,",");
      if (mem_is(m,"}")) break;
    }
    CToken *end=mem_take(m,"}");
    c_print(&m->c.evidence,"initializer id=%u explicit=%u zero-fill=%u\n",o->id,used,n-used);
    for (unsigned j=0;j<n;j++)
      store(m,o,j<used ? at[j] : end,j,j<used ? words[j] : "zero64",M_INIT);
  }
  mem_take(m,";");
}

static void statements(Memory *m, Object *parameter, unsigned base) {
  while (!mem_is(m,"}") && !mem_is(m,"return")) {
    if (mem_is(m,"{")) {
      mem_enter(m);
      statements(m,parameter,base);
      mem_exit(m);
    } else if (mem_is(m,"uint64_t")) {
      declaration(m,parameter,base);
    } else if (mem_is(m,"union")) {
      mem_fail(m,mem_at(m),"C_UNION","unions excluded");
    } else {
      CToken *id=mem_at(m);
      if (!array_ref(m,id))
        mem_fail(m,id,"C_MEMORY","expected local array assignment");
      Object *o=resolve(m,id,base);
      unsigned i=subscript(m,id);
      mem_take(m,"=");
      const char *rhs=value(m,parameter,base);
      mem_take(m,";");
      store(m,o,id,i,rhs,M_WRITE);
    }
  }
}

static void result(Memory *m, Object *parameter, unsigned f, unsigned base) {
  static const char *const functions[]={"local_store","local_zero","local_shadow"};
  static const char *const defs[]={"localStore","localZero","localShadow"};
  char other[32];
  snprintf(other,sizeof other,"localValue%u",f);
  const char *def=other;
  for (unsigned i=0;i<3;i++)
    if (!strcmp(m->c.functions[f].name->word,functions[i])) def=defs[i];
  mem_take(m,"return");
  if (mem_is(m,"x") || mem_is(m,"0u") || mem_is(m,"1u") || mem_is(m,"UINT64_MAX")) {
    m->results[f]=value(m,parameter,base);
    c_print(&m->code,"def %s : U64 -> U64 := fun x => %s\n",def,m->results[f]);
  } else {
    CToken *id=mem_at(m);
    if (!array_ref(m,id))
      mem_fail(m,id,"C_MEMORY","expected local value or array element");
    Object *o=resolve(m,id,base);
    unsigned i=subscript(m,id);
    mem_access(m,o,id,i,M_READ);
    m->results[f]=o->value[i];
    c_print(&m->code,"def %s : U64 -> U64 := fun x => read4 U64 (array%uV%u x) %s\n",
            def,o->id,o->version,mem_slot(i));
  }
  mem_take(m,";");
}

void mem_locals(Memory *m) {
  m->kind=M_LOCAL;
  if (m->request->spec) refuse(m->c.k,"C_MEMORY_SPEC","locals take no sidecar");
  while (mem_is(m,"uint64_t")) {
    unsigned f=m->c.nfunctions;
    unsigned base=m->count;
    CToken *name=&m->c.tokens[m->c.pos+1];
    const char *suffix=name->word+strspn(name->word,"abcdefghijklmnopqrstuvwxyz_");
    if (strncmp(name->word,"local_",6) || !name->word[6] || *suffix ||
        strlen(name->word)>C_NAME_BYTES)
      mem_fail(m,name,"C_MEMORY","expected local_ function with a lower-case suffix");
    mem_begin(m,"uint64_t",name->word);
    mem_arg(m,"uint64_t","x");
    mem_take(m,")");
    mem_enter(m);
    Object *x=mem_open(m,m->c.functions[f].params[0],M_SCALAR,1,1);
    statements(m,x,base);
    result(m,x,f,base);
    mem_exit(m);
  }
  c_print(&m->contract,"locals x:U64, fresh automatic arrays, no escaping storage\n");
}
