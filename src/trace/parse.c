#include <string.h>
#include "trace/trace.h"

const char *trace_assumption(Protocol protocol) {
  if (protocol==T_EMPTY) return NULL;
  if (protocol==T_READ)
    return "service read_flag returns 0 or 1 unchanged record attempts preserve frame\n";
  return "service write_record returns 0 unchanged or 1 replace record attempts preserve frame\n";
}

void trace_service(EffectUnit *t) {
  int read=t->protocol==T_READ;
  trace_begin(t,"uint64_t",read ? "read_flag" : "write_record");
  trace_arg(t,"uint64_t",read ? "key" : "value");
  trace_take(t,")");
  trace_end(t,";");
}

void trace_observer(EffectUnit *t) {
  CText *c=&t->contract;
  c_print(c,"H initial store and disjoint frame arbitrary uint64_t, empty slots\n");
  if (t->protocol!=T_EMPTY) {
    c_print(c,"E sequential, each call returns once, no callbacks or other effects\n"
              "common total strategy (store, frame, full history, tag, argument) -> 0 or 1\n");
    if (t->protocol==T_READ)
      c_print(c,"read_flag(key) returns a bit as uint64_t, both replies leave memory unchanged\n"
                "input key=one64 old=frame=zero64 alwaysYes or alwaysNo\n");
    else c_print(c,"write_record(value) returns uint64_t, 1 stores value, 0 retains old\n"
                 "input x=y=one64 old=frame=zero64 alwaysYes, alwaysNo or secondFails\n");
  } else c_print(c,"E no calls, constant controlling expression\ninput old=frame=zero64\n");
  c_print(c,"O ordered tag, argument, reply, before and after for every attempt including failure\n"
            "termination, status on return, final store and frame, at most two calls\n"
            "no allocations or renaming, internal steps, timing and resource use hidden\n");
}

/* One side-effecting call per full expression. The sum uses two pure
   uint64_t operands. The comparison converts unsigned zero to uint64_t. */
static const char *form(Argument a) {
  return a==T_X ? "x" : a==T_Y ? "y" : "(add64 x y)";
}

static Argument call(EffectUnit *t, const char *callee) {
  CToken *site=trace_take(t,callee);
  trace_take(t,"(");
  Argument a;
  if (trace_is(t,"y")) {
    trace_take(t,"y");
    a=T_Y;
  } else {
    trace_take(t,"x");
    a=T_X;
    if (trace_is(t,"+")) {
      trace_take(t,"+ y");
      a=T_SUM;
    }
  }
  CToken *end=trace_take(t,")");
  c_print(&t->c.evidence,"call %s argument=%s type=uint64_t bytes=%u:%u\n",
          callee,form(a),site->start,end->end);
  return a;
}

static void emitter(EffectUnit *t, int helper) {
  Emitter *e=helper ? &t->helper : &t->inlined;
  const char *callee=helper ? "emit" : "write_record";
  trace_begin(t,"uint64_t",helper ? "helper" : "inlined");
  trace_arg(t,"uint64_t","x");
  trace_arg(t,"uint64_t","y");
  trace_take(t,") { if (");
  e->first=call(t,callee);
  trace_take(t,"== 0u )");
  e->continues=trace_is(t,"{");
  if (e->continues) {
    trace_take(t,"{");
    e->extra=call(t,callee);
    trace_take(t,";");
  }
  trace_take(t,"return 0u ;");
  if (e->continues) trace_take(t,"}");
  trace_take(t,"return");
  e->last=call(t,callee);
  trace_take(t,";");
  trace_end(t,"}");
  c_print(&t->c.evidence,"guard uint64_t == converted 0u, failure=%s, success=return call\n",
          e->continues ? "call then return 0" : "return 0");
  CText *s=&t->code;
  const char *op=helper ? "sourceEmit" : "sourceWrite";
  c_print(s,"def %s : U64 -> U64 -> Command :=\n  fun x y => ",
          helper ? "sourceHelper" : "sourceInline");
  if (e->continues)
    c_print(s,"thenCall (%s %s) (keepGoing (%s %s) (%s %s))\n",
            op,form(e->first),op,form(e->extra),op,form(e->last));
  else c_print(s,"sequenceOk (%s %s) (%s %s)\n",op,form(e->first),op,form(e->last));
}

static void pair_program(EffectUnit *t) {
  t->protocol=T_PAIR;
  trace_service(t);
  trace_begin(t,"static uint64_t","emit");
  trace_arg(t,"uint64_t","value");
  trace_take(t,") { return write_record ( value ) ;");
  trace_end(t,"}");
  c_print(&t->code,"def sourceWrite : U64 -> Command := fun v => ask (writeOp v)\n"
          "def sourceEmit : U64 -> Command := fun v => thenCall (sourceWrite v) retCall\n");
  emitter(t,1);
  emitter(t,0);
}

static void read_program(EffectUnit *t) {
  t->protocol=T_READ;
  trace_service(t);
  trace_begin(t,"uint64_t","probe");
  trace_arg(t,"uint64_t","key");
  trace_take(t,") { return read_flag ( key ) ;");
  trace_end(t,"}");
  c_print(&t->code,"def sourceProbe : U64 -> Command := fun k => ask (readOp k)\n");
}

static void empty_program(EffectUnit *t) {
  t->protocol=T_EMPTY;
  trace_begin(t,"uint64_t","empty");
  trace_take(t,"void ) { return 1u ;");
  trace_end(t,"}");
  trace_begin(t,"uint64_t","silent");
  trace_take(t,"void ) { while ( 1u ) { } return 1u ;");
  trace_end(t,"}");
  c_print(&t->c.evidence,"loop constant true, empty body, silent back edge\n");
  c_print(&t->code,"def sourceEmpty : Command := retCall b1\n"
          "def sourceStep : Outcome -> Outcome := fun q => pick Outcome b1 q "
          "(returned b1 (second (second q)))\n");
}

static int usual(Emitter *e) {
  return !e->continues && e->first==T_X && e->last==T_SUM;
}

static void select_claim(EffectUnit *t, const char *name) {
  CUnit *u=&t->c;
  if (t->protocol==T_READ && !strcmp(name,"probeLaw"))
    { c_module(u,"proofs/m6/probe.lang"); return; }
  if (t->protocol==T_EMPTY && !strcmp(name,"silentContrast"))
    { c_module(u,"proofs/m6/empty.lang"); return; }
  if (t->protocol==T_PAIR) {
    Emitter *p=&t->inlined;
    if (!strcmp(name,"emitEquivalent") || !strcmp(name,"emitExamples")) {
      if (!usual(&t->helper) || !usual(p))
        refuse(u->k,"TRACE_AGREEMENT","first-error prefix proof does not cover these calls");
      c_module(u,!strcmp(name,"emitEquivalent") ? "proofs/m6/emit.lang" : "proofs/m6/replies.lang");
      return;
    }
    if (usual(&t->helper) && !p->continues && p->first==T_SUM && p->last==T_X &&
        !strcmp(name,"swappedWitness")) { c_module(u,"proofs/m6/swap.lang"); return; }
    if (usual(&t->helper) && !p->continues && p->first==T_X && p->last==T_X &&
        !strcmp(name,"duplicateWitness")) { c_module(u,"proofs/m6/duplicate.lang"); return; }
    if (usual(&t->helper) && p->continues && p->first==T_X && p->extra==T_SUM &&
        p->last==T_SUM && !strcmp(name,"continueWitness"))
      { c_module(u,"proofs/m6/continue.lang"); return; }
  }
  refuse(u->k,"C_CLAIM","unknown trace claim or signature");
}

EffectUnit *trace_import(Kernel *k, Replay *r) {
  EffectUnit *t=trace_open(k,r,"trace");
  trace_library(t);
  if (!trace_is(t,"uint64_t")) trace_fail(t,trace_at(t),"C_SYNTAX","expected uint64_t");
  const char *name=t->c.tokens[1].word;
  if (!strcmp(name,"empty")) empty_program(t);
  else if (!strcmp(name,"read_flag")) read_program(t);
  else pair_program(t);
  trace_bind(t,trace_assumption(t->protocol));
  trace_observer(t);
  if (r->name) select_claim(t,r->name);
  trace_close(t);
  return t;
}
