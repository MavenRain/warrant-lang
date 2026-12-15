/* A bounded, diagnostic interpretation of checked operands. This is
   never used to establish a claim. Submitted source is never run. */
#include <string.h>
#include "mem/mem.h"

static uint64_t decimal(Kernel *k, const char *s) {
  if (!*s || (*s=='0' && s[1])) refuse(k,"C_ARGUMENT","expected decimal word");
  uint64_t x=0;
  for (;*s;s++) {
    if (*s<'0' || *s>'9' || x>(UINT64_MAX-(unsigned)(*s-'0'))/10)
      refuse(k,"C_ARGUMENT","out of range decimal word");
    x=10*x+(unsigned)(*s-'0');
  }
  return x;
}

static void block(uint64_t *a) {
  printf("block");
  for (unsigned i=0;i<5;i++) printf(" %llu",(unsigned long long)a[i]);
  puts("");
}

static void heap_eval(Memory *m, const char *name, unsigned count, const uint64_t *a) {
  Kernel *k=m->c.k;
  if (!count) refuse(k,"C_ARGUMENT","expected length");
  uint64_t n=a[0];
  if (!strcmp(name,"copy_client")) {
    if (count<2 || a[1]>1) refuse(k,"C_ARGUMENT","allocation choice must be a bit");
    int called=n && n<=UINT64_MAX/8;
    int copied=called && a[1];
    if ((!copied && count!=2) || (copied && n!=count-2))
      refuse(k,"C_ARGUMENT","expected source words only on allocation success");
    printf("word %u reserve %u release %u escape 0\n",
           (unsigned)(!n || copied),(unsigned)called,(unsigned)copied);
    return;
  }
  if (m->kind==M_END && count!=1)
    refuse(k,"C_ARGUMENT","expected length only");
  if (n>UINT64_MAX/8) refuse(k,"MEM_BYTE_COUNT","span exceeds size_t");
  if (m->kind==M_END) {
    if (n) printf("end %llu\n",(unsigned long long)n);
    else puts("unchanged");
    return;
  }
  if (n!=count-1) refuse(k,"C_ARGUMENT","expected n source words");
  if (m->kind==M_SUM) {
    uint64_t result=0;
    for (unsigned i=1;i<count;i++) result+=a[i];
    printf("word %llu\n",(unsigned long long)result);
    return;
  }
  printf("copy");
  for (unsigned i=1;i<count;i++) printf(" %llu",(unsigned long long)a[i]);
  puts("");
}

void mem_evaluate(Memory *m, const char *name, unsigned n, char **args) {
  CUnit *u=&m->c;
  u->k->site=NULL;
  u->k->name=name;
  unsigned f=0;
  for (;f<u->nfunctions;f++) if (!strcmp(u->functions[f].name->word,name)) break;
  if (f==u->nfunctions) refuse(u->k,"C_ARGUMENT","function or arity");
  if (mem_service(name)) refuse(u->k,"C_ARGUMENT","external prototype");
  if (n>MEM_ARGS) refuse(u->k,"C_ARGUMENT","function or arity");
  uint64_t a[MEM_ARGS], result=0;
  for (unsigned i=0;i<n;i++) a[i]=decimal(u->k,args[i]);
  if (m->kind==M_END || m->kind==M_SUM || m->kind==M_COPY || m->kind==M_CLIENT) {
    heap_eval(m,name,n,a);
    return;
  }
  unsigned count=m->kind==M_LOCAL ? 1 : m->kind==M_REPLACE ? 7 :
                 m->kind==M_PREFIX && !f ? 6 : 5;
  if (n!=count || (count!=1 && a[0]>255)) refuse(u->k,"C_ARGUMENT","arity or tag");
  switch (m->kind) {
  case M_LOCAL:
    if (!strcmp(m->results[f],"x")) result=a[0];
    else if (!strcmp(m->results[f],"one64")) result=1;
    else if (!strcmp(m->results[f],"max64")) result=UINT64_MAX;
    else if (strcmp(m->results[f],"zero64")) refuse(u->k,"CHECK_INTERNAL","local result");
    break;
  case M_END:
  case M_SUM:
  case M_COPY:
  case M_CLIENT: refuse(u->k,"CHECK_INTERNAL","heap evaluated as block");
  case M_KEEP: block(a); return;
  case M_REPLACE:
    if (a[5]>=4) refuse(u->k,"MEM_BOUNDS","index must be below four");
    a[1+a[5]]=a[6];
    block(a);
    return;
  case M_PREFIX:
    if (!f && a[5]>4) refuse(u->k,"MEM_BOUNDS","prefix exceeds four");
    for (unsigned i=0;i<(f ? 4 : a[5]);i++) result+=a[1+(f ? m->indices[i] : i)];
    break;
  }
  printf("word %llu\n",(unsigned long long)result);
}
