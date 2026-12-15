/* One translation unit keeps the pinned M1 token, name, literal, rank and
   conversion rules private to the two grammars. They are compiled once.
   Their original bytes and order remain part of the M1 semantic identity. */
#include "flow/flow.h"
#include "m1/tokens.c"
#include "m1/parser.c"

static void expect(CUnit *u, const char *word) {
  if (!take(u,word)) fail(u,here(u),"C_EXPECT",word);
}

static int slot_lookup(Parser *p, CToken *t) {
  for (unsigned i=p->used;i;i--) {
    unsigned n=p->active[i-1];
    if (!strcmp(t->word,p->r->slots[n].at->word)) return (int)n;
  }
  return -1;
}

static unsigned declare(Parser *p, CToken *at, CType type) {
  Routine *r=p->r;
  int prev=slot_lookup(p,at);
  if (prev>=0 && r->slots[prev].scope==p->scope)
    fail(p->u,at,"C_DUPLICATE","duplicate name in block");
  if (r->count==F_SLOTS) fail(p->u,at,"CHECK_LIMIT","slot bound");
  unsigned slot=r->count++;
  r->slots[slot]=(Slot){at,type,p->scope};
  p->active[p->used++]=slot;
  return slot;
}

static CExpr *expr(Parser *, unsigned, unsigned);

static CExpr *as_test(CUnit *u, CExpr *x) {
  return convert(u,C_TRUTH,INT32,x->site,x);
}

/* Only an earlier complete definition is visible. Local objects can
   hide one, but never designate code in this fragment. */
static CExpr *call(Parser *p, CToken *at, unsigned depth) {
  CUnit *u=p->u;
  if (slot_lookup(p,at)>=0) fail(u,at,"C_CALL","object hides function");
  if (!strcmp(at->word,p->r->signature->name->word))
    fail(u,at,"C_RECURSION","recursive call");
  unsigned i=0;
  while (i<u->nfunctions && strcmp(at->word,u->functions[i].name->word)) ++i;
  if (i==u->nfunctions) fail(u,at,"C_EXTERNAL","need an earlier checked definition");
  CFunction *fn=&u->functions[i];
  Detail d={.kind=FLOW_CALL,.callee=i};
  unsigned h=0;
  for (unsigned j=0;j<fn->nargs;j++) {
    if ((j && !take(u,",")) || is(u,")")) fail(u,at,"C_ARITY","missing argument");
    CToken *site=here(u);
    CExpr *a=expr(p,1,depth+1);
    CExpr *v=convert(u,C_RETURN,fn->types[j],site,a);
    p->f->extra[v->id].conversion="parameter";
    h=max(h,v->height);
    d.args[j]=v;
  }
  if (!take(u,")")) fail(u,here(u),"C_ARITY","expected end of arguments");
  CExpr *x=expression_node(u,C_GROUP,fn->result,at,NULL,NULL,NULL);
  x->end=u->tokens[u->pos-1].end;
  x->height=h+1;
  if (x->height>C_DEPTH) fail(u,at,"CHECK_LIMIT","call expression depth");
  p->f->extra[x->id]=d;
  return x;
}

static CExpr *atom(Parser *p, unsigned depth) {
  CUnit *u=p->u;
  CToken *t=here(u);
  if (take(u,"(")) {
    if (typename_start(here(u)->word)) {
      CType type=unsigned_type(u,"C_CAST");
      expect(u,")");
      CExpr *arg=expr(p,9,depth+1);
      return convert(u,C_CAST,type,t,arg);
    }
    CExpr *a=expr(p,1,depth+1);
    expect(u,")");
    CExpr *x=convert(u,C_GROUP,a->type,t,a);
    x->end=u->tokens[u->pos-1].end;
    return x;
  }
  if (take(u,"!")) {
    CExpr *a=as_test(u,expr(p,9,depth+1));
    CExpr *x=expression_node(u,C_GROUP,INT32,t,a,NULL,NULL);
    p->f->extra[x->id].kind=NEGATE;
    x->hi=1;
    return x;
  }
  const char *s=t->word;
  if (!*s) fail(u,t,"C_EXPECT","expression");
  ++u->pos;
  const char *m=c_expansion(s);
  if (m || digit(*s) || *s=='.') return integer_constant(u,t,m ? m : s);
  if (!alpha(*s)) fail(u,t,"C_ORDER","only effect-free expressions are admitted");
  int i=slot_lookup(p,t);
  if (take(u,"(")) return call(p,t,depth);
  if (i<0) fail(u,t,"C_SCOPE","name is outside its scope");
  CExpr *x=expression_node(u,C_ARG,p->r->slots[i].type,t,NULL,NULL,NULL);
  p->f->extra[x->id].kind=LOAD;
  p->f->extra[x->id].slot=(unsigned)i;
  return x;
}

/* A higher precedence binds more tightly. Conversion nodes belong to
   their operand, including operands which will never execute. */
static CExpr *expr(Parser *p, unsigned min, unsigned depth) {
  CUnit *u=p->u;
  if (depth>C_DEPTH) fail(u,here(u),"CHECK_LIMIT","expression depth");
  CExpr *a=atom(p,depth);
  static const struct { const char *s; unsigned prec; COp op; Extra extra; } table[]={
    {"||",2,C_GROUP,LOGICAL_OR}, {"&&",3,C_GROUP,LOGICAL_AND},
    {"==",4,C_EQ,ORDINARY}, {"!=",4,C_NE,ORDINARY},
    {"<",5,C_LT,ORDINARY}, {">",5,C_GT,ORDINARY},
    {"<=",5,C_LE,ORDINARY}, {">=",5,C_GE,ORDINARY},
    {"<<",6,C_GROUP,SHIFT_LEFT}, {">>",6,C_GROUP,SHIFT_RIGHT},
    {"+",7,C_PLUS,ORDINARY}, {"-",7,C_MINUS,ORDINARY},
    {"/",8,C_GROUP,QUOTIENT}, {"%",8,C_GROUP,REMAINDER}
  };
  for (;;) {
    CToken *at=here(u);
    unsigned i=0;
    while (i<sizeof table/sizeof *table && !is(u,table[i].s)) i++;
    if (i==sizeof table/sizeof *table || table[i].prec<min) break;
    ++u->pos;
    CExpr *b=expr(p,table[i].prec+1,depth+1);
    if (table[i].extra==ORDINARY) a=binary(u,at,table[i].op,a,b);
    else if (table[i].extra==LOGICAL_AND || table[i].extra==LOGICAL_OR) {
      CExpr *l=as_test(u,a), *r=as_test(u,b);
      a=expression_node(u,C_GROUP,INT32,at,l,r,NULL);
      p->f->extra[a->id].kind=table[i].extra;
      a->hi=1;
    } else {
      /* Unlike the arithmetic operators, shifts promote each operand
         separately. The left operand alone supplies the result type. */
      int shift=table[i].extra==SHIFT_LEFT || table[i].extra==SHIFT_RIGHT;
      if (shift) {
        if (a->type<INT32) a=convert(u,C_PROMOTE,INT32,at,a);
        if (b->type<INT32) b=convert(u,C_PROMOTE,INT32,at,b);
      } else balance(u,at,&a,&b);
      if (a->type==INT32) fail(u,at,"C_SIGNED","require unsigned operation after promotion");
      a=expression_node(u,C_GROUP,a->type,at,a,b,NULL);
      p->f->extra[a->id].kind=table[i].extra;
    }
  }
  CToken *site=here(u);
  if (min==1 && take(u,"?")) {
    CExpr *test=as_test(u,a);
    CExpr *l=expr(p,1,depth+1);
    expect(u,":");
    CExpr *r=expr(p,1,depth+1);
    CType type=balance(u,site,&l,&r);
    a=expression_node(u,C_CHOOSE,type,site,test,l,r);
    a->lo=l->lo<r->lo ? l->lo : r->lo;
    a->hi=l->hi>r->hi ? l->hi : r->hi;
  }
  if (member(here(u)->word," ++ -- = += -= *= /= %= &= |= ^= >>= <<= "))
    fail(u,here(u),"C_ORDER","writes require separate full expressions");
  return a;
}

static Stmt *statement(Parser *, unsigned, int);

static void block(Parser *p, Stmt *s, unsigned depth) {
  CUnit *u=p->u;
  unsigned count=p->used, outer=p->scope;
  if (depth) p->scope=++p->f->scope;
  s->scope=p->scope;
  Stmt **tail=&s->yes;
  while (!is(u,"}")) {
    if (!*here(u)->word) fail(u,here(u),"C_EXPECT","unclosed block");
    *tail=statement(p,depth+1,1);
    tail=&(*tail)->next;
  }
  ++u->pos;
  p->used=count;
  p->scope=outer;
}

static CExpr *store_value(Parser *p, CToken *site, CType type, const char *reason,
                          unsigned depth) {
  CExpr *v=expr(p,1,depth+1);
  CExpr *x=convert(p->u,C_RETURN,type,site,v);
  p->f->extra[x->id].conversion=reason;
  return x;
}

static Stmt *statement(Parser *p, unsigned depth, int allow_decl) {
  CUnit *u=p->u;
  Flow *f=p->f;
  if (depth>C_DEPTH || f->nstmts==F_STMTS)
    fail(u,here(u),"CHECK_LIMIT","block depth or statement count");
  Stmt *s=&f->stmts[f->nstmts++];
  s->id=f->nstmts;
  s->at=here(u);
  s->scope=p->scope;
  if (take(u,"{")) {
    s->kind=BLOCK;
    block(p,s,depth);
  } else if (take(u,"if")) {
    s->kind=BRANCH;
    expect(u,"(");
    s->expr=as_test(u,expr(p,1,depth+1));
    expect(u,")");
    s->yes=statement(p,depth+1,0);
    if (take(u,"else")) s->no=statement(p,depth+1,0);
  } else if (take(u,"while")) {
    Loop *l=&p->r->loop;
    if (depth!=1 || l->head || p->in_loop)
      fail(u,s->at,"C_LOOP","only one outer while");
    l->head=s;
    l->count=p->used;
    memcpy(l->visible,p->active,p->used*sizeof *p->active);
    s->kind=FLOW_WHILE;
    expect(u,"(");
    s->expr=as_test(u,expr(p,1,depth+1));
    expect(u,")");
    p->in_loop=1;
    s->yes=statement(p,depth+1,0);
    p->in_loop=0;
  } else {
    if (take(u,"return")) {
      if (p->in_loop) fail(u,s->at,"C_CONTROL","early loop exit");
      s->kind=EXIT;
      s->expr=store_value(p,s->at,p->r->signature->result,"return",depth);
    } else if (allow_decl && typename_start(s->at->word)) {
      s->kind=DECLARE;
      CType type=unsigned_type(u,"C_TYPE");
      CToken *t=name(u);
      /* C scope starts after this declarator, before the initializer. */
      s->slot=declare(p,t,type);
      if (take(u,"="))
        s->expr=store_value(p,t,type,"initialize",depth);
    } else {
      if (member(s->at->word," for do break continue goto switch "))
        fail(u,s->at,"C_CONTROL","unsupported control transfer");
      int n=slot_lookup(p,s->at);
      if (n<0) fail(u,s->at,"C_STATEMENT","expected a scoped assignment");
      s->kind=ASSIGN;
      s->slot=(unsigned)n;
      ++u->pos;
      if (!take(u,"=")) fail(u,here(u),"C_ORDER","require one simple assignment");
      s->expr=store_value(p,s->at,p->r->slots[n].type,"assign",depth);
    }
    expect(u,";");
  }
  s->end=&u->tokens[u->pos-1];
  return s;
}

static void routine(Flow *f) {
  CUnit *u=&f->c;
  unsigned i=u->nfunctions;
  if (i==C_FUNCS) fail(u,here(u),"CHECK_LIMIT","function count");
  Routine *r=&f->routine[i];
  CFunction *fn=r->signature=&u->functions[i];
  Parser p={.f=f,.u=u,.r=r,.scope=++f->scope};
  fn->first=here(u)->start;
  fn->local=take(u,"static");
  fn->result=unsigned_type(u,"C_TYPE");
  fn->name=name(u);
  const char *s=u->k->name=fn->name->word;
  if (!strcmp(s,"main") || (!fn->local && external(s)) ||
      ((!strncmp(s,"int",3) || !strncmp(s,"uint",4)) && !strcmp(s+strlen(s)-2,"_t")))
    fail(u,fn->name,"C_RESERVED","entry or library identifier");
  for (unsigned j=0;j<i;j++) {
    CFunction *prev=&u->functions[j];
    if (!strcmp(s,prev->name->word) ||
        (!fn->local && !prev->local && !strncmp(s,prev->name->word,31)))
      fail(u,fn->name,"C_DUPLICATE","duplicate function");
  }
  expect(u,"(");
  if (!take(u,"void")) do {
    unsigned a=fn->nargs;
    if (a==C_ARGS) fail(u,here(u),"CHECK_LIMIT","parameter count");
    fn->types[a]=unsigned_type(u,"C_TYPE");
    fn->params[a]=name(u);
    declare(&p,fn->params[a],fn->types[a]);
    ++fn->nargs;
  } while (take(u,","));
  expect(u,")");
  if (!is(u,"{")) fail(u,here(u),"C_DEFINITION","function body required");
  r->first_node=u->nnodes;
  r->body=statement(&p,0,0);
  r->end_node=u->nnodes;
  fn->end=r->body->end->end;
  c_hash(u->k,u->raw+fn->first,fn->end-fn->first,r->hash);
  ++u->nfunctions;
  u->k->name=NULL;
}

void flow_parse(Flow *f) {
  CUnit *u=&f->c;
  c_lex(u);
  if (!u->ntokens) fail(u,here(u),"C_DEFINITION","empty translation unit");
  while (u->pos<u->ntokens) routine(f);
  c_profile(u);
  c_bind(u);
  for (unsigned i=0;i<u->nfunctions;i++) {
    Routine *r=&f->routine[i];
    for (unsigned j=r->signature->nargs;j<r->count;j++) {
      CToken *t=r->slots[j].at;
      if (occurs(u->stream,u->expanded,t->word))
        fail(u,t,"C_NAME","local occurs in header");
      char key[96];
      snprintf(key,sizeof key,"#define %s",t->word);
      const char *m=u->macros;
      while ((m=strstr(m,key))) {
        int line=m==u->macros || m[-1]=='\n';
        m+=strlen(key);
        if (line && !alpha(*m) && !digit(*m))
          fail(u,t,"C_MACRO","local is a header macro");
      }
    }
  }
}
