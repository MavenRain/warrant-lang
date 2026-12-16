/* Type the entire bounded expression before computing any value. */
#include <string.h>
#include "c11/c11.h"

CType ice_promote(CType t) { return t<INT32 ? INT32 : t; }

CType ice_common(CType left, CType right) {
  CType l=ice_promote(left), r=ice_promote(right);
  return l<r ? r : l;
}

static int starts_type(EffectUnit *t) {
  return trace_is(t,"int") || trace_is(t,"int32_t") || trace_is(t,"signed") ||
         trace_is(t,"unsigned") || trace_is(t,"uint8_t") || trace_is(t,"uint16_t") ||
         trace_is(t,"uint32_t") || trace_is(t,"uint64_t");
}

static CType type_name(EffectUnit *t) {
  CToken *id=trace_at(t);
  CType result=INT32;
  if (!starts_type(t)) trace_fail(t,id,"C_TYPE","expected an admitted integer type");
  trace_take(t,id->word);
  if (!strcmp(id->word,"uint8_t")) result=U8;
  else if (!strcmp(id->word,"uint16_t")) result=U16;
  else if (!strcmp(id->word,"uint32_t")) result=U32;
  else if (!strcmp(id->word,"uint64_t")) result=U64;
  else if (!strcmp(id->word,"signed")) {
    if (trace_is(t,"int")) trace_take(t,"int");
  } else if (!strcmp(id->word,"unsigned")) {
    result=U32;
    if (trace_is(t,"char")) { trace_take(t,"char"); result=U8; }
    else if (trace_is(t,"short")) { trace_take(t,"short"); result=U16; }
    else if (trace_is(t,"long")) {
      trace_take(t,"long");
      result=ULONG64;
      if (trace_is(t,"long")) { trace_take(t,"long"); result=U64; }
    }
    if (result!=U8 && trace_is(t,"int")) trace_take(t,"int");
  }
  c_print(&t->c.evidence,"compatible bytes=%u:%u type=%s\n",
          id->start,t->c.tokens[t->c.pos-1].end,c_type(result));
  return result;
}

static Ice *ice_node(C11 *p, CToken *at, IceOp op) {
  Ice *n=allocate(p->unit->c.k,sizeof *n);
  n->op=op;
  n->site=at;
  return n;
}

static Ice *finish(C11 *p, Ice *n, CType type) {
  EffectUnit *t=p->unit;
  Ice *edges[]={n->a,n->b,n->arm[0],n->arm[1],n->arm[2]};
  n->height=1;
  for (unsigned j=0;j<sizeof edges/sizeof edges[0];j++)
    if (edges[j] && edges[j]->height>=n->height) n->height=edges[j]->height+1;
  if (p->count==ICE_NODES || n->height>ICE_DEPTH)
    trace_fail(t,n->site,"CHECK_LIMIT","constant expression size or height");
  n->type=type;
  p->nodes[p->count++]=n;
  n->id=p->count;
  c_print(&t->c.evidence,"node %u at=%u:%u token=%s type=%s inputs=",
          n->id,n->site->line,n->site->col,n->site->word,c_type(type));
  for (unsigned j=0;j<sizeof edges/sizeof edges[0];j++)
    if (edges[j]) c_print(&t->c.evidence," %u",edges[j]->id);
  c_print(&t->c.evidence,"\n");
  return n;
}

static Ice *literal_ice(C11 *p) {
  EffectUnit *t=p->unit;
  CToken *at=trace_at(t);
  const char *s=at->word;
  if (*s<'0' || *s>'9')
    trace_fail(t,at,"C_EXPRESSION","expected closed integer expression");
  if (*s=='0' && s[1]>='0' && s[1]<='9')
    trace_fail(t,at,"C_LITERAL","octal constants excluded");
  uint64_t v=0;
  while (*s>='0' && *s<='9') {
    unsigned digit=(unsigned)(*s++-'0');
    if (v>(UINT32_MAX-digit)/10)
      trace_fail(t,at,"C_LITERAL","decimal outside admitted range");
    v=v*10+digit;
  }
  int uns=*s=='u' || *s=='U';
  if ((uns ? s[1] : *s) || (!uns && v>INT32_MAX))
    trace_fail(t,at,"C_LITERAL","require int or unsigned int decimal");
  trace_take(t,at->word);
  Ice *n=ice_node(p,at,ICE_LITERAL);
  n->value=(int64_t)v;
  return finish(p,n,uns ? U32 : INT32);
}

static Ice *expression(C11 *p, unsigned depth);

static void check_depth(EffectUnit *t, unsigned depth) {
  if (depth>ICE_DEPTH) trace_fail(t,trace_at(t),"CHECK_LIMIT","expression depth");
}

static Ice *emit_arm(C11 *p) {
  EffectUnit *t=p->unit;
  Ice *n=ice_node(p,trace_take(t,"emit ("),ICE_EMIT);
  trace_take(t,"x");
  n->argument=T_X;
  if (trace_is(t,"+")) {
    trace_take(t,"+ y");
    n->argument=T_SUM;
  }
  trace_take(t,")");
  c_print(&t->c.evidence,"call emit argument=%s type=uint64_t\n",
          n->argument==T_X ? "x" : "(add64 x y)");
  return finish(p,n,U64);
}

/* Only the outer selection of the typed wrapper may have a call as
   an arm. Type every association, including any unchosen call. */
static Ice *generic(C11 *p, unsigned depth, int calls) {
  EffectUnit *t=p->unit;
  check_depth(t,depth);
  Ice *n=ice_node(p,trace_take(t,"_Generic ("),ICE_GENERIC);
  n->a=expression(p,depth+1);
  n->chosen=2;
  do {
    trace_take(t,",");
    unsigned index;
    if (trace_is(t,"default")) {
      if (!n->count) trace_fail(t,trace_at(t),"C_GENERIC","typed association first");
      trace_take(t,"default");
      index=2;
    } else {
      if (n->count==2) trace_fail(t,trace_at(t),"C_GENERIC","at most two typed associations");
      CToken *start=trace_at(t);
      index=n->count++;
      CType ty=type_name(t);
      if (index && ty==n->association[0])
        trace_fail(t,start,"GENERIC_TYPES","duplicate compatible types");
      n->association[index]=ty;
      if (ty==n->a->type) n->chosen=index;
    }
    trace_take(t,":");
    n->arm[index]=calls && trace_is(t,"emit") ? emit_arm(p) : expression(p,depth+1);
    if (index==2) break;
  } while (trace_is(t,","));
  trace_take(t,")");
  Ice *selected=n->arm[n->chosen];
  if (!selected) trace_fail(t,n->site,"GENERIC_MATCH","no matching type and no default");
  c_print(&t->c.evidence,"selection control=%u type=%s chosen=%u node=%u\n",
          n->a->id,c_type(n->a->type),n->chosen,selected->id);
  return finish(p,n,selected->type);
}

static Ice *unary(C11 *p, unsigned depth) {
  EffectUnit *t=p->unit;
  check_depth(t,depth);
  CToken *at=trace_at(t);
  if (trace_is(t,"_Generic")) return generic(p,depth,0);
  if (trace_is(t,"_Alignof")) {
    Ice *n=ice_node(p,trace_take(t,"_Alignof ("),ICE_ALIGNMENT);
    n->operand=type_name(t);
    trace_take(t,")");
    return finish(p,n,ULONG64);
  }
  if (trace_is(t,"(")) {
    trace_take(t,"(");
    if (starts_type(t)) {
      CType type=type_name(t);
      trace_take(t,")");
      Ice *n=ice_node(p,at,ICE_CONVERT);
      n->a=unary(p,depth+1);
      return finish(p,n,type);
    }
    Ice *n=expression(p,depth+1);
    trace_take(t,")");
    return n;
  }
  if (trace_is(t,"+") || trace_is(t,"-")) {
    Ice *n=ice_node(p,at,trace_is(t,"+") ? ICE_PLUS : ICE_NEGATIVE);
    trace_take(t,at->word);
    n->a=unary(p,depth+1);
    if (ice_promote(n->a->type)!=INT32)
      trace_fail(t,at,"C_ARITHMETIC","unary operation must promote to int");
    return finish(p,n,INT32);
  }
  return literal_ice(p);
}

static Ice *binary(C11 *p, Ice *a, CToken *at, IceOp op, Ice *b) {
  Ice *n=ice_node(p,at,op);
  n->a=a;
  n->b=b;
  n->operand=ice_common(a->type,b->type);
  c_print(&p->unit->c.evidence,"usual %u %u promoted=%s,%s common=%s\n",a->id,b->id,
          c_type(ice_promote(a->type)),c_type(ice_promote(b->type)),c_type(n->operand));
  if (op!=ICE_EQUAL && op!=ICE_DIFFERENT && n->operand!=INT32)
    trace_fail(p->unit,at,"C_ARITHMETIC","arithmetic requires converted int operands");
  return finish(p,n,INT32);
}

static Ice *product(C11 *p, unsigned depth) {
  EffectUnit *t=p->unit;
  Ice *a=unary(p,depth);
  while (trace_is(t,"*") || trace_is(t,"/") || trace_is(t,"%")) {
    CToken *at=trace_at(t);
    IceOp op=trace_is(t,"*") ? ICE_PRODUCT : trace_is(t,"/") ? ICE_DIVIDE : ICE_REMAINDER;
    trace_take(t,at->word);
    a=binary(p,a,at,op,unary(p,depth));
  }
  return a;
}

static Ice *sum(C11 *p, unsigned depth) {
  EffectUnit *t=p->unit;
  Ice *a=product(p,depth);
  while (trace_is(t,"+") || trace_is(t,"-")) {
    CToken *at=trace_at(t);
    IceOp op=trace_is(t,"+") ? ICE_SUM : ICE_DIFFERENCE;
    trace_take(t,at->word);
    a=binary(p,a,at,op,product(p,depth));
  }
  return a;
}

static Ice *expression(C11 *p, unsigned depth) {
  EffectUnit *t=p->unit;
  Ice *a=sum(p,depth);
  while (trace_is(t,"==") || trace_is(t,"!=")) {
    CToken *at=trace_at(t);
    IceOp op=trace_is(t,"==") ? ICE_EQUAL : ICE_DIFFERENT;
    trace_take(t,at->word);
    a=binary(p,a,at,op,sum(p,depth));
  }
  return a;
}

static void wrapper(C11 *p) {
  EffectUnit *t=p->unit;
  p->wrapper=1;
  t->protocol=T_PAIR;
  trace_service(t);
  trace_begin(t,"static uint64_t","emit");
  trace_arg(t,"uint64_t","value");
  trace_take(t,") { return write_record ( value ) ;");
  trace_end(t,"}");
  trace_begin(t,"uint64_t","selected");
  trace_arg(t,"uint64_t","x");
  trace_arg(t,"uint64_t","y");
  trace_take(t,") { if (");
  p->first=generic(p,1,1);
  trace_take(t,"== 0u ) return 0u ; return");
  p->last=generic(p,1,1);
  trace_take(t,";");
  trace_end(t,"}");
  if (p->first->arm[p->first->chosen]->op!=ICE_EMIT || p->last->arm[p->last->chosen]->op!=ICE_EMIT)
    trace_fail(t,p->first->arm[p->first->chosen]->op!=ICE_EMIT ? p->first->site : p->last->site,
               "C_CALL","both selections must denote calls to emit");
  t->helper.first=p->first->arm[p->first->chosen]->argument;
  t->helper.last=p->last->arm[p->last->chosen]->argument;
  c_print(&t->c.evidence,"guard uint64_t == converted 0u, first failure returns zero\n");
}

void ice_parse(C11 *p) {
  EffectUnit *t=p->unit;
  while (trace_is(t,"_Static_assert")) {
    if (p->assertions==ICE_ASSERTS)
      trace_fail(t,trace_at(t),"CHECK_LIMIT","too many assertions");
    trace_take(t,"_Static_assert (");
    p->asserts[p->assertions++]=expression(p,1);
    trace_take(t,",");
    CToken *q=trace_take(t,"\" ok \"");
    if (q[2].end-q->start!=4 || memcmp(t->c.raw+q->start,"\"ok\"",4))
      trace_fail(t,q,"C_MESSAGE","expected literal message ok");
    trace_take(t,") ;");
  }
  if (trace_is(t,"uint64_t")) wrapper(p);
  else {
    trace_begin(t,"int","constant");
    trace_take(t,"void ) { return");
    p->answer=expression(p,1);
    trace_take(t,";");
    trace_end(t,"}");
  }
}
