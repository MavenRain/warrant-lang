/* One closed loop schema. The lowered inputs retain the initializer
   order and the expression used to initialize the unsigned counter. */
#include <string.h>
#include "c11/c11.h"

static void parse_scan(C11 *p) {
  EffectUnit *t=p->unit;
  trace_begin(t,"uint64_t","scan_two");
  trace_arg(t,"uint64_t","x");
  trace_arg(t,"uint64_t","y");
  trace_take(t,") { uint64_t cells [ 2 ] = {");
  p->reversed=trace_is(t,"y");
  trace_take(t,p->reversed ? "y , x" : "x , y");
  trace_take(t,"} ; uint64_t i =");
  p->wrapped=trace_is(t,"UINT64_MAX");
  trace_take(t,p->wrapped ? "UINT64_MAX + 1u" : "0u");
  trace_take(t,"; uint64_t total = 0u ;");
  CToken *loop=trace_take(t,"while ( i < 2u ) {");
  CToken *first=trace_take(t,"if ( i == 0u ) total = cells [ i ] ;");
  CToken *next=trace_take(t,"else total = total + cells [ i ] ;");
  CToken *clear=trace_take(t,"cells [ i ] = 0u ;");
  trace_take(t,"i = i + 1u ; } return total ;");
  trace_end(t,"}");
  c_print(&t->c.evidence,
          "automatic cells uint64_t[2] initialized=%s live until return\n"
          "i uint64_t initial=%s total uint64_t initial=0\n"
          "while %u:%u guard i < 2 converted uint64_t\n"
          "first %u:%u i == 0 converted uint64_t, read cells[i]\n"
          "next %u:%u add uint64_t total and cells[i]\n"
          "clear %u:%u store uint64_t zero to cells[i], increment i by one\n",
          p->reversed ? "y,x" : "x,y",p->wrapped ? "max+1" : "0",
          loop->line,loop->col,first->line,first->col,next->line,next->col,
          clear->line,clear->col);
  c_print(&t->code,"def sourceIndex : U64 := %s\n"
          "def sourceLeft : U64 -> U64 -> U64 := fun x y => %s\n"
          "def sourceRight : U64 -> U64 -> U64 := fun x y => %s\n"
          "def sourceStart : Path U64 sourceIndex zero64 := %s\n",
          p->wrapped ? "add64 max64 one64" : "zero64",
          p->reversed ? "y" : "x",p->reversed ? "x" : "y",
          p->wrapped ? "startWord" : "refl");
}

void scan_import(C11 *p) {
  EffectUnit *t=p->unit;
  Replay *r=t->request;
  CUnit *u=&t->c;
  p->scan=1;
  parse_scan(p);
  c_module(u,"proofs/m7/scan.lang");
  c_module(u,"proofs/m7/word.lang");
  c_module(u,"proofs/m7/word-law.lang");
  c_module(u,"proofs/m7/tables.lang");
  c_module(u,"proofs/m7/run-law.lang");
  c_module(u,"proofs/m7/turn.lang");
  c_module(u,"proofs/m7/unroll.lang");
  trace_bind(t,NULL);
  if (r->name && strcmp(r->name,"scanCorrect"))
    refuse(u->k,"C_CLAIM","expected scanCorrect");
  c_print(&t->contract,"H arbitrary uint64_t x and y, initialized two-element local array\n"
          "E sequential, no external calls or aliases\n"
          "O three loop heads, guards, disjoint accesses, termination and modular sum\n"
          "input x=one64 y=one64\n");
  if (r->suggest) p->proposal=scan_suggest(p);
  if (r->suggest || r->certificate)
    scan_certificate(p,r->suggest ? p->proposal : r->proof_input);
  else
    c_print(&u->terms,"%s\n",c_read(u->k,"proofs/m7/manual.lang",65536));
  c_module(u,"proofs/m7/scan-law.lang");
}

static uint64_t word_argument(Kernel *k, const char *s) {
  uint64_t x=0;
  if (!*s) refuse(k,"C_ARGUMENT","empty decimal word");
  for (;*s;s++) {
    unsigned d=(unsigned)(*s-'0');
    if (d>9 || x>(UINT64_MAX-d)/10) refuse(k,"C_ARGUMENT","expected decimal uint64_t");
    x=10*x+d;
  }
  return x;
}

void scan_evaluate(C11 *p, const char *name, unsigned n, char **args) {
  Kernel *k=p->unit->c.k;
  k->site=NULL;
  k->name=name;
  if (strcmp(name,"scan_two")) refuse(k,"C_FUNCTION","expected scan_two");
  if (n!=2) refuse(k,"C_ARGUMENT","expected two words");
  uint64_t first=word_argument(k,args[p->reversed ? 1 : 0]);
  uint64_t second=word_argument(k,args[p->reversed ? 0 : 1]);
  printf("first=%llu return=%llu cells=0,0\n",
         (unsigned long long)first,(unsigned long long)(first+second));
}
