/* Bounded proposal generation. Only c11-suggest calls this function.
   The checker consumes the same small grammar for external proposals. */
#include "c11/c11.h"

static void spend(Kernel *k, unsigned *left, const char *phase) {
  if (!*left) refuse(k,"CHECK_LIMIT",phase);
  --*left;
}

const char *scan_suggest(C11 *p) {
  EffectUnit *t=p->unit;
  Kernel *k=t->c.k;
  CText s;
  c_buffer(&s,k,256);
  unsigned left=t->request->steps;
  c_print(&s,"source %s\nscan 1\n",t->c.hash);
  spend(k,&left,"proposal budget before word normalization");
  uint64_t index[3];
  index[0]=p->wrapped ? UINT64_MAX+UINT64_C(1) : 0;
  for (unsigned j=0;j<2;j++) index[j+1]=index[j]+1;
  c_print(&s,"word %u%u%u\n",(unsigned)index[0],(unsigned)index[1],(unsigned)index[2]);
  spend(k,&left,"proposal budget before branch simplification");
  unsigned guard[3], initial[2];
  for (unsigned j=0;j<3;j++) guard[j]=index[j]<2;
  for (unsigned j=0;j<2;j++) initial[j]=index[j]==0;
  c_print(&s,"branch %u%u%u%u%u\n",guard[0],guard[1],guard[2],initial[0],initial[1]);
  spend(k,&left,"proposal budget before invariant");
  char cell[2]={p->reversed ? 'y' : 'x',p->reversed ? 'x' : 'y'};
  char acc='z';
  c_print(&s,"invariant");
  for (unsigned j=0;j<3;j++) {
    c_print(&s," %c%c%c",acc,cell[0],cell[1]);
    if (!guard[j]) break;
    if (j>=2 || index[j]>=2) refuse(k,"MISSING_PROOF","no bounded invariant");
    char v=cell[index[j]];
    if (initial[j]) acc=v;
    else if (acc=='x' && v=='y') acc='s';
    else if (acc=='y' && v=='x') acc='r';
    else refuse(k,"MISSING_PROOF","unsupported symbolic sum");
    cell[index[j]]='z';
  }
  spend(k,&left,"proposal budget before separation");
  if (index[0]==index[1]) refuse(k,"MISSING_PROOF","overlapping indices");
  c_print(&s,"\napart %u%u\n",(unsigned)index[0],(unsigned)index[1]);
  return s.text;
}
