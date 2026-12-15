/* Typed by-value parameters and one visible-field observer. These
   productions allow exactly the premises stated in the sidecar. */
#include <string.h>
#include "mem/mem.h"

static Object *block_parameter(Memory *m) {
  CFunction *f=&m->c.functions[m->c.nfunctions-1];
  mem_take(m,")");
  mem_enter(m);
  return mem_open(m,f->params[0],M_BLOCK,4,15);
}

static void keep(Memory *m) {
  m->kind=M_KEEP;
  mem_begin(m,"struct block","keep_fields");
  mem_arg(m,"struct block","b");
  Object *b=block_parameter(m);
  mem_take(m,"struct block");
  CToken *id=mem_take(m,"copy =");
  mem_all(m,b,mem_take(m,"b ;"));
  Object *copy=mem_open(m,id,M_BLOCK,4,b->mask);
  mem_take(m,"return");
  mem_all(m,copy,mem_take(m,"copy ;"));
  mem_exit(m);
  c_print(&m->code,"def keptFields : Prod Block4 U64 -> U64 -> Prod Block4 U64 :=\n"
          "  fun raw freshPad => pair (pair (first (first raw)) (second (first raw))) freshPad\n");
}

static void update(Memory *m) {
  m->kind=M_REPLACE;
  mem_begin(m,"struct block","replace_word");
  mem_arg(m,"struct block","b");
  mem_arg(m,"uint64_t","k");
  mem_arg(m,"uint64_t","v");
  c_print(&m->specification,"requires replace_word below k 4\n");
  mem_require(m,"MEM_BOUND_REQUIRED");
  Object *b=block_parameter(m);
  CFunction *f=&m->c.functions[0];
  Object *k=mem_open(m,f->params[1],M_SCALAR,1,1);
  Object *v=mem_open(m,f->params[2],M_SCALAR,1,1);
  CToken *at=mem_take(m,"b . words [");
  mem_access(m,k,mem_take(m,"k ] ="),0,M_READ);
  mem_access(m,v,mem_take(m,"v ;"),0,M_READ);
  c_print(&m->c.evidence,"choice index=k premise=k<4 id=%u exactly-one-write\n",b->id);
  for (unsigned i=0;i<4;i++) mem_access(m,b,at,i,M_CHOICE);
  mem_take(m,"return");
  mem_all(m,b,mem_take(m,"b ;"));
  mem_exit(m);
  c_print(&m->code,"def edited : Block4 -> U64 -> U64 -> Block4 :=\n"
          "  fun b k v => pair (first b) (put4 U64 (second b) (slot4 k) v)\n");
}

static Object *counter(Memory *m, const char *name) {
  mem_take(m,"uint64_t");
  CToken *id=mem_take(m,name);
  mem_take(m,"= 0u ;");
  Object *o=mem_open(m,id,M_SCALAR,1,0);
  mem_access(m,o,id,0,M_INIT);
  return o;
}

static void unrolled(Memory *m) {
  mem_begin(m,"uint64_t","sum_four");
  mem_arg(m,"struct block","b");
  Object *b=block_parameter(m);
  mem_take(m,"return");
  for (unsigned i=0;i<4;i++) {
    if (i) mem_take(m,"+");
    CToken *at=mem_take(m,"b . words [");
    const char *s=mem_at(m)->word;
    if (s[0]<'0' || s[0]>'9' || s[1]) mem_fail(m,mem_at(m),"C_INDEX","expected one digit");
    unsigned k=(unsigned)(s[0]-'0');
    mem_take(m,s);
    mem_take(m,"]");
    mem_access(m,b,at,k,M_READ);
    m->indices[i]=k;
  }
  mem_take(m,";");
  mem_exit(m);
  c_print(&m->code,"def fourExpression : Block4 -> U64 := fun b =>\n"
          "  add64 (add64 (add64 (read4 U64 (second b) %s) (read4 U64 (second b) %s))\n"
          "    (read4 U64 (second b) %s)) (read4 U64 (second b) %s)\n",
          mem_slot(m->indices[0]),mem_slot(m->indices[1]),
          mem_slot(m->indices[2]),mem_slot(m->indices[3]));
}

static void prefix(Memory *m) {
  m->kind=M_PREFIX;
  mem_begin(m,"uint64_t","sum_block");
  mem_arg(m,"struct block","b");
  mem_arg(m,"uint64_t","n");
  Object *b=block_parameter(m);
  Object *n=mem_open(m,m->c.functions[0].params[1],M_SCALAR,1,1);
  Object *i=counter(m,"i");
  Object *acc=counter(m,"acc");
  CToken *head=mem_take(m,"while (");
  c_print(&m->specification,
          "requires sum_block atmost n 4\nwhile sum_block %u %u\n"
          "invariant sum_block prefix acc i b.words\nwrites sum_block i acc\n"
          "variant sum_block gap n i\nensures sum_block sum b.words n\n",head->line,head->col);
  mem_require(m,"MEM_PREFIX");
  mem_access(m,i,mem_take(m,"i"),0,M_READ);
  int weak=mem_is(m,"<=");
  mem_take(m,weak ? "<=" : "<");
  mem_access(m,n,mem_take(m,"n )"),0,M_READ);
  mem_enter(m);
  CToken *write=mem_take(m,"acc =");
  mem_access(m,acc,mem_take(m,"acc +"),0,M_READ);
  CToken *read=mem_take(m,"b . words [");
  mem_access(m,i,mem_take(m,"i ] ;"),0,M_READ);
  if (weak)
    mem_fail(m,read,"MEM_BOUNDS","read b.words[i] index=4 n=4 bound=4 under i <= n");
  c_print(&m->c.evidence,"choice index=i guard=i<n premise=n<=4 id=%u one-read-per-step\n",
          b->id);
  for (unsigned k=0;k<4;k++) mem_access(m,b,read,k,M_READ);
  mem_access(m,acc,write,0,M_WRITE);
  CToken *inc=mem_take(m,"i =");
  mem_access(m,i,mem_take(m,"i"),0,M_READ);
  if (mem_is(m,";")) mem_fail(m,inc,"MEM_VARIANT","remaining length unchanged");
  mem_take(m,"+ 1u ;");
  mem_access(m,i,inc,0,M_WRITE);
  mem_exit(m);
  mem_take(m,"return");
  mem_access(m,acc,mem_take(m,"acc ;"),0,M_READ);
  mem_exit(m);
  c_print(&m->c.evidence,"loop site=%u:%u uint64_t modular-add, promoted 1u, "
          "strict unsigned guard, scalar writes, separate read-only frame\n",head->line,head->col);
  c_print(&m->code,"def BlockState : Type 0 := Prod QR (Prod Block4 Frame)\n"
          "def blockStart : Block4 -> Frame -> BlockState :=\n"
          "  fun b f => pair (pair zero64 zero64) (pair b f)\n"
          "def blockTest : U64 -> BlockState -> Bit := fun n s => less64 (first (first s)) n\n"
          "def blockStep : End BlockState := fun s =>\n"
          "  pair (pair (add64 (first (first s)) one64)\n"
          "    (add64 (second (first s)) (read4 U64 (second (first (second s))) (slot4 (first (first s))))))\n"
          "    (second s)\n");
  unrolled(m);
  mem_scan(m);
}

void mem_block(Memory *m) {
  Layout *p=&m->layout;
  CToken *at=mem_take(m,"struct block { uint8_t tag");
  if (mem_is(m,":")) mem_fail(m,mem_at(m),"C_BITFIELD","bit-fields excluded");
  mem_take(m,"; uint64_t words [ 4 ] ; } ;");
  c_print(&m->specification,"layout block %u %u tag %u words %u %u\n",
          p->size,p->align,p->tag,p->words,p->stride);
  for (unsigned i=m->c.pos;i<m->c.ntokens;i++) {
    CToken *t=&m->c.tokens[i];
    if (!strcmp(t->word,"memcmp"))
      mem_fail(m,t,"C_BYTEWISE","object representations are unobservable");
    if (!strcmp(t->word,"*") || !strcmp(t->word,"&"))
      mem_fail(m,t,"C_PUNNING","no address or reinterpretation of block storage");
  }
  mem_require(m,"MEM_LAYOUT");
  c_print(&m->c.evidence,"struct block at=%u:%u tag=uint8_t words=uint64_t[4]\n",
          at->line,at->col);
  c_print(&m->contract,"block requires initialized tag and four words by value\n");
  if (mem_is(m,"struct")) {
    if (m->c.ntokens-m->c.pos>=3 && !strcmp(m->c.tokens[m->c.pos+2].word,"keep_fields"))
      keep(m);
    else update(m);
  } else prefix(m);
}
