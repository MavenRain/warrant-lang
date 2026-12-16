/* Every node gets a type judgment. Propagate demand from roots to
   leaves separately from computing values. A skipped operation must
   have a checked zero demand, even inside a skipped selection. */
#include "c11/c11.h"

const char *ice_type(CType type) {
  static const char *const names[]={"ucharT","ushortT","intT","uintT","ulongT","ullT"};
  return names[type];
}

static void number(CText *s, int64_t v) {
  c_print(s,"(%s %lld)",v<0 ? "negZ" : "posZ",(long long)(v<0 ? -v : v));
}

static const char *arm(unsigned slot) {
  return slot==0 ? "firstArm" : slot==1 ? "secondArm" : "defaultArm";
}

static void associations(CText *s, Ice *n) {
  c_print(s,"kind%u %s %s b%d b%d",n->a->id,ice_type(n->association[0]),
          ice_type(n->association[n->count-1]),n->count==2,n->arm[2]!=NULL);
}

static void typing(CText *s, Ice *n) {
  unsigned id=n->id;
  c_print(s,"def kind%u : IntKind := %s\n",id,ice_type(n->type));
  if (n->op==ICE_GENERIC) {
    c_print(s,"def chosen%u : Arm := selection ",id);
    associations(s,n);
    c_print(s,"\n");
  }
  c_print(s,"def typed%u : Bit := ",id);
  switch (n->op) {
    case ICE_LITERAL:
      c_print(s,"allB (sameT kind%u %s) (fitsT kind%u ",id,ice_type(n->type),id);
      number(s,n->value);
      c_print(s,")");
      break;
    case ICE_ALIGNMENT: case ICE_EMIT:
      c_print(s,"sameT kind%u %s",id,n->op==ICE_ALIGNMENT ? "ulongT" : "ullT");
      break;
    case ICE_CONVERT:
      c_print(s,"sameT kind%u %s",id,ice_type(n->type));
      break;
    case ICE_PLUS: case ICE_NEGATIVE:
      c_print(s,"allB (sameT kind%u intT) (sameT kind%u (promoteT kind%u))",id,id,n->a->id);
      break;
    case ICE_SUM: case ICE_DIFFERENCE: case ICE_PRODUCT: case ICE_DIVIDE: case ICE_REMAINDER:
    case ICE_EQUAL: case ICE_DIFFERENT:
      c_print(s,"allB (sameT kind%u intT) (sameT %s (usualT kind%u kind%u))",
              id,n->op==ICE_EQUAL || n->op==ICE_DIFFERENT ? ice_type(n->operand) : "intT",
              n->a->id,n->b->id);
      break;
    case ICE_GENERIC:
      c_print(s,"allB (armOK ");
      associations(s,n);
      c_print(s," %s) (sameT kind%u kind%u)",arm(n->chosen),id,n->arm[n->chosen]->id);
      break;
  }
  c_print(s,"\n");
}

static void ice_demand(CText *s, Ice *n) {
  if (n->op==ICE_GENERIC) {
    c_print(s,"def need%u : Bit := b0\n",n->a->id);
    for (unsigned j=0;j<3;j++) if (n->arm[j])
      c_print(s,"def need%u : Bit := allB need%u (sameArm chosen%u %s)\n",
              n->arm[j]->id,n->id,n->id,arm(j));
  } else {
    if (n->a) c_print(s,"def need%u : Bit := need%u\n",n->a->id,n->id);
    if (n->b) c_print(s,"def need%u : Bit := need%u\n",n->b->id,n->id);
  }
}

static void relation(CText *s, Ice *n) {
  unsigned a=n->a ? n->a->id : 0, b=n->b ? n->b->id : 0, id=n->id;
  switch (n->op) {
    case ICE_LITERAL:
      c_print(s,"eqZ value%u (posZ %lld)",id,(long long)n->value);
      break;
    case ICE_ALIGNMENT:
      c_print(s,"eqZ value%u (posZ (witness (alignT %s)))",id,ice_type(n->operand));
      break;
    case ICE_CONVERT:
      c_print(s,"castOK kind%u value%u value%u %lld",id,a,id,(long long)n->quotient);
      break;
    case ICE_PLUS: case ICE_NEGATIVE:
      c_print(s,"allB (fitsInt value%u) (eqZ value%u ",a,id);
      if (n->op==ICE_PLUS) c_print(s,"value%u)",a);
      else c_print(s,"(negateZ value%u))",a);
      break;
    case ICE_SUM: case ICE_DIFFERENCE: case ICE_PRODUCT: case ICE_DIVIDE: case ICE_REMAINDER:
      c_print(s,"allB (binaryOK kind%u kind%u kind%u value%u value%u value%u) (",
              id,a,b,a,b,id);
      if (n->op==ICE_DIVIDE || n->op==ICE_REMAINDER) {
        c_print(s,"dividesZ value%u value%u ",a,b);
        if (n->op==ICE_DIVIDE) {
          c_print(s,"value%u ",id);
          number(s,n->residue);
        } else {
          number(s,n->quotient);
          c_print(s," value%u",id);
        }
      } else c_print(s,"eqZ value%u (%s value%u value%u)",id,
                     n->op==ICE_SUM ? "addZ" : n->op==ICE_DIFFERENCE ? "subZ" : "mulZ",a,b);
      c_print(s,")");
      break;
    case ICE_EQUAL: case ICE_DIFFERENT:
      c_print(s,"allB (convertedOK %s kind%u kind%u value%u value%u) ",
              ice_type(n->operand),a,b,a,b);
      c_print(s,"(eqZ value%u (resultZ (%s value%u value%u)%s))",id,
              n->op==ICE_EQUAL ? "eqZ" : "no (eqZ",a,b,n->op==ICE_EQUAL ? "" : ")");
      break;
    case ICE_GENERIC:
      c_print(s,"eqZ value%u value%u",id,n->arm[n->chosen]->id);
      break;
    case ICE_EMIT: refuse(s->k,"CHECK_INTERNAL","expected integer evidence");
  }
}

static void step(CText *s, Ice *n) {
  if (n->evaluated==1) {
    c_print(s,"def value%u : Number := ",n->id);
    number(s,n->value);
    c_print(s,"\n");
  }
  c_print(s,"def checked%u : Bit := ",n->id);
  if (n->evaluated==1) {
    c_print(s,"allB need%u (allB (fitsT kind%u value%u) (",n->id,n->id,n->id);
    relation(s,n);
    c_print(s,"))");
  } else if (n->evaluated) {
    c_print(s,"allB need%u (sameT kind%u ullT)",n->id,n->id);
  } else c_print(s,"no need%u",n->id);
  c_print(s,"\n");
}

/* Balanced conjunction avoids spending kernel depth on the list of
   judgments. The syntax tree itself has a separate height bound. */
static void conjunction(CText *s, const char *name, unsigned lo, unsigned hi) {
  if (lo==hi) {
    c_print(s,"%s%u",name,lo);
    return;
  }
  unsigned mid=(lo+hi)/2;
  c_print(s,"(allB ");
  conjunction(s,name,lo,mid);
  c_print(s," ");
  conjunction(s,name,mid+1,hi);
  c_print(s,")");
}

static const char *argument(Argument a) {
  return a==T_X ? "x" : "(add64 x y)";
}

void ice_terms(C11 *p) {
  CText *s=&p->unit->code;
  for (unsigned i=0;i<p->count;i++) typing(s,p->nodes[i]);
  for (unsigned i=0;i<p->assertions;i++)
    c_print(s,"def need%u : Bit := b1\n",p->asserts[i]->id);
  if (p->answer) c_print(s,"def need%u : Bit := b1\n",p->answer->id);
  else c_print(s,"def need%u : Bit := b1\ndef need%u : Bit := b1\n",
               p->first->id,p->last->id);
  for (unsigned i=p->count;i;i--) ice_demand(s,p->nodes[i-1]);
  for (unsigned i=0;i<p->count;i++) step(s,p->nodes[i]);
  c_print(s,"def sourceChecks : W2 := pair ");
  conjunction(s,"typed",1,p->count);
  c_print(s,"\n  ");
  for (unsigned i=0;i<p->assertions;i++)
    c_print(s,"(allB (truthZ value%u) ",p->asserts[i]->id);
  if (p->answer) c_print(s,"(allB (fitsInt value%u) ",p->answer->id);
  conjunction(s,"checked",1,p->count);
  if (p->answer) c_print(s,")");
  for (unsigned i=0;i<p->assertions;i++) c_print(s,")");
  c_print(s,"\n");
  if (p->answer) {
    c_print(s,"def sourceAnswer : Number := value%u\ndef claimedAnswer : Number := ",
            p->answer->id);
    number(s,p->answer->value);
    c_print(s,"\n");
  } else {
    Emitter *e=&p->unit->helper;
    c_print(s,"def sourceSelected : U64 -> U64 -> Command := fun x y =>\n"
            "  sequenceOk (localEmit %s) (localEmit %s)\n",argument(e->first),argument(e->last));
  }
}
