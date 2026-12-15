/* Elaborate each node in source order. Only fixed operators, generated
   binders and checked word digits enter Warrant syntax. The source never
   contributes an identifier, operator spelling or numeral verbatim. */
#include <string.h>
#include "m1/m1.h"

static const char *word(const CExpr *x) {
  if (x->op==C_TRUTH) return "Bit";
  switch (x->type) {
  case U8: return "U8";
  case U16: return "U16";
  case U32: case INT32: return "U32";
  case ULONG64: case U64: return "U64";
  }
  return NULL;
}

static void literal_word(CText *s, unsigned width, uint64_t value) {
  if (width==1) c_print(s,"b%u",(unsigned)value);
  else if (value<2) c_print(s,"%s%u",value ? "one" : "zero",width);
  else if (width==64 && value==UINT64_MAX) c_print(s,"max64");
  else {
    unsigned half=width/2;
    c_print(s,"(pair ");
    literal_word(s,half,value&((UINT64_C(1)<<half)-1));
    c_print(s," ");
    literal_word(s,half,value>>half);
    c_print(s,")");
  }
}

/* Convert the already promoted and balanced operand. Unsigned
   truncation keeps the low digits. Widening supplies zero high digits. */
static void single(CText *s, CExpr *x, const char *arg) {
  unsigned from=c_width(x->a->type), to=c_width(x->type);
  if (x->op==C_TRUTH) c_print(s,"(nonzero%u %s)",from,arg);
  else if (from==to) c_print(s,"%s",arg);
  else if (from>to) {
    if (from==32 && to==8) c_print(s,"(lowByte %s)",arg);
    else {
      for (unsigned w=from;w>to;w/=2) c_print(s,"(first ");
      c_print(s,"%s",arg);
      for (unsigned w=from;w>to;w/=2) c_print(s,")");
    }
  } else if (to==16) c_print(s,"(pair %s zero8)",arg);
  else {
    if (to==64) c_print(s,"(widen32 ");
    if (from<32) c_print(s,"(promote%u %s)",from,arg);
    else c_print(s,"%s",arg);
    if (to==64) c_print(s,")");
  }
}

static int comparison(const CExpr *x) { return x->op>=C_LT && x->op<=C_NE; }

static void operation(CText *s, CExpr *x, const char *left, const char *right) {
  static const char *const names[]={
    "add","sub","less","less","atMost","atMost","equal","equal"
  };
  unsigned width=c_width(x->a->type);
  int swap=x->op==C_GT || x->op==C_GE;
  if (x->op==C_NE) c_print(s,"(bitNot ");
  c_print(s,"(%s%u %s %s)",names[x->op-C_PLUS],width,
    swap ? right : left,swap ? left : right);
  if (x->op==C_NE) c_print(s,")");
}

static const char *take_text(CText *s) {
  char *result=allocate(s->k,s->len+1);
  memcpy(result,s->text,s->len+1);
  s->len=0;
  return result;
}

static void expression(CText *s, CExpr *x) {
  CExpr *a=x->a;
  if (x->op==C_ARG) c_print(s,"p%u",(unsigned)x->value);
  else if (x->op==C_LITERAL) literal_word(s,c_width(x->type),x->value);
  else if (x->op==C_TRUTH && a->bit) {
    x->form=a->bit;
    return;
  } else if (x->op==C_CHOOSE)
    c_print(s,"(pick %s %s %s %s)",word(x),a->form,x->b->form,x->c->form);
  else if (!x->b) single(s,x,a->form);
  else {
    operation(s,x,a->form,x->b->form);
    if (comparison(x)) {
      x->bit=take_text(s);
      c_print(s,"(asInt %s)",x->bit);
    }
  }
  x->form=take_text(s);
}

static void arguments(CText *s, CFunction *f) {
  for (unsigned i=0;i<f->nargs;i++) c_print(s," p%u",i);
}
static void reference(CText *s, CFunction *f, CExpr *x) {
  c_print(s," (node%u",x->id);
  arguments(s,f);
  c_print(s,")");
}

static void parameters(CText *s, CFunction *f) {
  for (unsigned i=0;i<f->nargs;i++) c_print(s,"(p%u : U%u) -> ",i,c_width(f->types[i]));
}
static void lambda(CText *s, CFunction *f) {
  c_print(s," :=\n  ");
  if (f->nargs) {
    c_print(s,"fun");
    arguments(s,f);
    c_print(s," => ");
  }
}

static void action(CText *s, CExpr *x) {
  if (x->b) {
    c_print(s,"%s %s %s (fun l r => ",word(x->a),word(x->b),word(x));
    if (comparison(x)) c_print(s,"(asInt ");
    operation(s,x,"l","r");
    if (comparison(x)) c_print(s,")");
  } else {
    c_print(s,"%s %s (fun v => ",word(x->a),word(x));
    single(s,x,"v");
  }
  c_print(s,")");
}

/* State the execution before supplying its proof. Even a proof of
   totality with the same schedule and answer has to fit this plan. */
static void plan(CText *s, CFunction *f, CExpr *x) {
  CExpr *children[]={x->a,x->b,x->c};
  c_print(s,"pack (");
  if (!x->a) c_print(s,"constantPlan %s %s",word(x),x->form);
  else if (x->c) c_print(s,"choicePlan %s",word(x));
  else if (x->op==C_TRUTH && x->a->bit) c_print(s,"unaryPlan U32 Bit nonzero32");
  else {
    c_print(s,"%s ",x->b ? "binaryPlan" : "unaryPlan");
    action(s,x);
  }
  for (unsigned i=0;i<3 && children[i];i++) {
    c_print(s," (witness");
    reference(s,f,children[i]);
    c_print(s,")");
  }
  c_print(s,")\n    (payload (");
}

static void node_rule(CText *s, CFunction *f, CExpr *x) {
  CExpr *a=x->a, *b=x->b, *c=x->c;
  c_print(s,"def node%u : ",x->id);
  parameters(s,f);
  c_print(s,"Total %s %s",word(x),x->form);
  lambda(s,f);
  plan(s,f,x);
  if (!a) c_print(s,"leaf %s %s",word(x),x->form);
  else if (x->op==C_TRUTH && a->bit) c_print(s,"condition %s",a->bit);
  else if (c)
    c_print(s,"select %s %s %s %s",word(x),a->form,b->form,c->form);
  else {
    c_print(s,"%s ",b ? "combine" : "unary");
    action(s,x);
    c_print(s," %s",a->form);
    if (b) c_print(s," %s",b->form);
  }
  if (a) reference(s,f,a);
  if (b) reference(s,f,b);
  if (c) reference(s,f,c);
  c_print(s,"))\n");
}

/* Fixed public names select declarations by name and signature only.
   All bodies, including mutations, go through exactly the same rules. */
static const char *role(CFunction *f) {
  static const char *const from[]={"after","before","nl_carry","nl_eq","nl_le"};
  static const char *const to[]={"after","before","nlCarry","nlEq","nlLe"};
  if (f->result==U64 && f->nargs==2 && f->types[0]==U64 && f->types[1]==U64)
    for (size_t i=0;i<sizeof from/sizeof from[0];i++)
      if (!strcmp(f->name->word,from[i])) return to[i];
  return NULL;
}

void c_module(CUnit *u, const char *path) {
  const char *text=c_read(u->k,path,65536);
  size_t n=strlen(text);
  char hash[65];
  c_hash(u->k,text,n,hash);
  c_print(&u->evidence,"module %s %lu %s\n",path,(unsigned long)n,hash);
  c_print(&u->terms,"%s\n",text);
}

void c_terms(CUnit *u) {
  static const char *const files[]={
    "words","compare","decode","prefix","arithmetic","radix","values",
    "flags","exact","comparisons","difference","ranges","ties","meaning",
    "evaluator","orders","plans","schedule","executions","rules","conversions",
    "truth","condition","returns"
  };
  CText *s=&u->terms;
  c_buffer(s,u->k,C_TEXT);
  c_buffer(&u->scratch,u->k,C_TEXT);
  c_module(u,"test/kernel/adder.lang");
  for (size_t i=0;i<sizeof files/sizeof files[0];i++) {
    char path[128];
    snprintf(path,sizeof path,"proofs/m1/%s.lang",files[i]);
    c_module(u,path);
  }
  c_hash(u->k,s->text,s->len,u->library);
  unsigned next=0;
  for (unsigned i=0;i<u->nfunctions;i++) {
    CFunction *f=&u->functions[i];
    char local[32];
    snprintf(local,sizeof local,"function%u",i);
    const char *name=role(f);
    if (!name) name=local;
    unsigned start=(unsigned)s->len;
    while (next<f->body->id) {
      CExpr *x=&u->nodes[next++];
      expression(&u->scratch,x);
      node_rule(s,f,x);
    }
    c_print(s,"def %s : ",name);
    parameters(s,f);
    c_print(s,"Result %s",word(f->body));
    lambda(s,f);
    c_print(s,"pack %s",f->body->form);
    reference(s,f,f->body);
    c_print(s,"\n");
    char hash[65];
    c_hash(u->k,s->text+start,s->len-start,hash);
    c_print(&u->evidence,"binding %s %s node%u bytes=%u:%lu sha256=%s\n",
      f->name->word,name,f->body->id,start,(unsigned long)s->len,hash);
  }
  u->k->source=s->text;
  u->k->source_len=s->len;
}
