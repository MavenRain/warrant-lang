/* A deliberately small annotation language. A name denotes the slot
   visible at this particular loop head. A block-local shadow does not
   acquire permission to stand for the loop counter or the bound. */
#include <string.h>
#include "flow/flow.h"

static unsigned resolve(Flow *f, Routine *r, Site site, const char *word) {
  Loop *l=&r->loop;
  for (unsigned i=l->count;i;i--) {
    unsigned j=l->visible[i-1];
    Slot *s=&r->slots[j];
    if (!strcmp(s->at->word,word)) {
      if (s->type!=U64) spec_fail(f,site,"C_LOOP","need a uint64_t slot");
      return j;
    }
  }
  spec_fail(f,site,"BAD_SPEC","name not visible at the loop head");
  return 0;
}

static void mark(Flow *f, Site *dst, Site at) {
  if (dst->line) spec_fail(f,at,"BAD_SPEC","duplicate loop clause");
  *dst=at;
}

void loop_clause(Flow *f, Routine *r, Site site, unsigned n, char **w) {
  Loop *l=&r->loop;
  CToken *at=l->head->at;
  if (n==3 && !strcmp(w[0],"source")) {
    mark(f,&l->source,site);
    if (strcmp(w[2],f->c.hash)) spec_fail(f,site,"STALE","loop source differs");
    return;
  }
  if (!l->source.line) spec_fail(f,site,"BAD_SPEC","expected source digest first");
  if (n==4 && !strcmp(w[0],"while")) {
    mark(f,&l->location,site);
    if (strcmp(w[2],flow_text(f,"%u",at->line)) || strcmp(w[3],flow_text(f,"%u",at->col)))
      spec_fail(f,site,"STALE","while location differs");
    return;
  }
  if (!l->location.line) spec_fail(f,site,"BAD_SPEC","expected while location");
  if (n==5 && !strcmp(w[0],"invariant") && !strcmp(w[2],"bounds")) {
    mark(f,&l->bounds,site);
    l->index=resolve(f,r,site,w[3]);
    l->limit=resolve(f,r,site,w[4]);
    if (l->limit!=0 || !l->index) spec_fail(f,site,"BAD_SPEC","require local index and input bound");
  } else if (n==5 && !strcmp(w[0],"invariant") && !strcmp(w[2],"prefix")) {
    mark(f,&l->prefix,site);
    l->acc=resolve(f,r,site,w[3]);
    if (!l->bounds.line || l->index!=resolve(f,r,site,w[4]) || l->index==l->acc || !l->acc)
      spec_fail(f,site,"BAD_SPEC","prefix needs accumulator and bounded index");
  } else if (n>=3 && !strcmp(w[0],"writes")) {
    mark(f,&l->writes,site);
    for (unsigned i=2;i<n;i++) {
      unsigned j=resolve(f,r,site,w[i]);
      if (l->may_write[j]) spec_fail(f,site,"BAD_SPEC","duplicate write permission");
      if (j==0) spec_fail(f,site,"FLOW_FRAME","input bound must remain fixed");
      l->may_write[j]=1;
    }
  } else if (n==5 && !strcmp(w[0],"ensures") && !strcmp(w[2],"prefix")) {
    mark(f,&l->post,site);
    unsigned a=resolve(f,r,site,w[3]);
    if (!l->bounds.line || resolve(f,r,site,w[4])!=l->limit || !a || a==l->index)
      spec_fail(f,site,"BAD_SPEC","expected result slot and bound");
    if (!l->prefix.line || l->acc!=a)
      spec_fail(f,site,"FLOW_EXIT","missing accumulator prefix in the invariant");
  } else if (n==5 && !strcmp(w[0],"variant") && !strcmp(w[2],"gap")) {
    mark(f,&l->variant,site);
    if (!l->bounds.line || resolve(f,r,site,w[3])!=l->limit || resolve(f,r,site,w[4])!=l->index)
      spec_fail(f,site,"FLOW_DESCENT","measure must be mathematical bound minus index");
  } else spec_fail(f,site,"BAD_SPEC","unknown loop clause");
}

void loop_check(Flow *f, Routine *r) {
  Loop *l=&r->loop;
  CFunction *fn=r->signature;
  Stmt *s=l->head;
  if (f->c.nfunctions!=1 || fn->nargs!=1 || fn->types[0]!=U64 || fn->result!=U64)
    flow_fail(f,fn->name,"C_LOOP","require one unary uint64_t definition");
  if (!l->source.line || !l->location.line || !l->bounds.line || !l->writes.line || !l->post.line)
    flow_fail(f,s->at,"FLOW_ANNOTATION","need source, while, invariant, writes and postcondition");
  c_print(&f->c.evidence,"loop head=%u site=%u:%u bytes=%u:%u index=%u bound=%u accumulator=%u"
          " bounds=%u prefix=%u writes=%u ensures=%u variant=%u\n",
          s->id,s->at->line,s->at->col,s->at->start,s->end->end,l->index,l->limit,l->acc,
          l->bounds.line,l->prefix.line,l->writes.line,l->post.line,l->variant.line);
  if (l->count!=3 || !s->next || s->next->kind!=EXIT || s->next->next)
    flow_fail(f,s->at,"C_LOOP","require index, accumulator and one immediate return");
  /* The frame is syntactic across the whole routine. Even an undone
     assignment to the bound is a write. Body locals die at the head. */
  for (unsigned i=0;i<f->nstmts;i++) {
    Stmt *w=&f->stmts[i];
    if (w->kind!=ASSIGN) continue;
    if (w->slot==l->limit) flow_fail(f,w->at,"FLOW_FRAME","assignment to the framed bound");
    if (w->at->start<s->yes->at->start || w->at->start>=s->end->end)
      continue;
    int persistent=w->slot==l->index || w->slot==l->acc;
    if (persistent && !l->may_write[w->slot])
      flow_fail(f,w->at,"FLOW_WRITES","slot missing from writes clause");
    c_print(&f->c.evidence,"write stmt=%u slot=%u %s\n",
            w->id,w->slot,persistent ? "permitted" : "body-local");
  }
}

static CToken *last_write(PathState *p, unsigned slot) {
  CToken *t=p->state->last[slot];
  return t ? t : p->r->loop.head->end;
}

/* A successful syntactic match proposes the proof rule. The checker
   subsequently compares its type with the translated state transformer. */
Value loop_endpoint(PathState *p) {
  Flow *f=p->f;
  Loop *l=&p->r->loop;
  const char *i=p->state->locals[l->index].value;
  const char *a=p->state->locals[l->acc].value;
  if (!i || !a) flow_fail(f,l->head->at,"FLOW_INIT","initialize both loop slots");
  if (p->segment==LOOP_ENTRY) {
    if (strcmp(i,"zero64") || strcmp(a,"zero64"))
      flow_fail(f,last_write(p,strcmp(i,"zero64") ? l->index : l->acc),
                "FLOW_BASE","expected zero index and empty prefix");
    if (strcmp(p->state->locals[l->limit].value,"n"))
      flow_fail(f,last_write(p,l->limit),"FLOW_FRAME","bound changed before entry");
  } else {
    int same=!strcmp(i,"(first v)");
    int still=same && !strcmp(a,"(second v)");
    if (same && l->variant.line)
      flow_fail(f,last_write(p,l->index),"FLOW_DESCENT",still ?
        "unchanged index leaves the measure fixed" :
        "unchanged index leaves the measure fixed and preservation unproved");
    if (!same && strcmp(i,"(add64 (first v) one64)"))
      flow_fail(f,last_write(p,l->index),"FLOW_PRESERVE","expected next index");
    if (!still && (same || strcmp(a,"(add64 (second v) (first v))")))
      flow_fail(f,last_write(p,l->acc),"FLOW_PRESERVE","missing next prefix at back edge");
    if (l->edges && l->stutters!=(unsigned)still)
      flow_fail(f,l->head->at,"C_LOOP","different back edge rules");
    l->stutters=(unsigned)still;
    c_print(&f->c.evidence,"back-edge %u guards=%u to=%u rule=%s index=%s accumulator=%s\n",
            ++l->edges,p->state->count,l->head->id,still ? "identity" : "advance",i,a);
  }
  const char *value=flow_text(f,"(pair %s %s)",i,a);
  return (Value){.value=value,.proof=flow_text(f,"(leaf QR %s)",value)};
}

static void phase(CText *s, const char *name, const char *type, Value v, int input, int arm) {
  const char *dom=input ? "U64 -> QR -> " : "U64 -> ";
  const char *args=input ? "n v" : "n";
  const char *bind=input ? "(n : U64) -> (v : QR) -> " : "(n : U64) -> ";
  c_print(s,"def %s0 : %s%s := fun %s => %s\n",name,dom,type,args,v.value);
  c_print(s,"def %sSafe0 : %s",name,bind);
  if (arm>=0) c_print(s,"Path Bit (test0 n v) b%d -> ",arm);
  c_print(s,"Total %s (%s0 %s) := fun %s%s => %s\n",
          type,name,args,args,arm>=0 ? " guard" : "",v.proof);
}

void loop_compile(Flow *f, Routine *r) {
  CUnit *u=&f->c;
  CText *s=&u->terms;
  size_t start=s->len;
  Loop *l=&r->loop;
  Stmt *head=l->head;
  u->k->name=r->signature->name->word;
  State entry={0}, slots={0};
  entry.locals[l->limit].value="n";
  PathState before={f,r,&entry,LOOP_ENTRY};
  Value base=flow_segment(&before,r->body->yes);
  phase(s,"start","QR",base,0,-1);
  slots.locals[l->limit].value="n";
  slots.locals[l->index].value="(first v)";
  slots.locals[l->acc].value="(second v)";
  PathState at={f,r,&slots,LOOP_BODY};
  Value test=flow_value(&at,head->expr);
  if (strcmp(test.value,"(less64 (first v) n)"))
    flow_fail(f,head->expr->site,"FLOW_GUARD","expected strict bound for a representable increment");
  phase(s,"test","Bit",test,1,-1);
  State active=slots;
  active.guards[active.count++]=(Fact){test.value,"guard",1};
  PathState body={f,r,&active,LOOP_BODY};
  Value next=flow_segment(&body,head->yes);
  phase(s,"body","QR",next,1,1);
  slots.guards[slots.count++]=(Fact){test.value,"guard",0};
  Value observed=flow_value(&at,head->next->expr);
  if (strcmp(observed.value,"(second v)"))
    flow_fail(f,head->next->at,"FLOW_EXIT","expected the accumulated prefix");
  phase(s,"observe","U64",observed,1,0);
  c_module(u,"proofs/m3/four.lang");
  c_print(s,"def preserved0 : (n : U64) -> (v : QR) -> Prefix n v -> "
          "Path Bit (test0 n v) b1 -> Prefix n (body0 n v) := %s\n",
          l->stutters ? "fun n v inv h => inv" : "preserve");
  c_module(u,"proofs/m3/checked.lang");
  c_module(u,"proofs/m3/partial.lang");
  c_print(&f->contract,"source steps, no termination assumption\n"
            "%s %s input all U64 witness n=0 emptyRun\n"
          "while %u:%u frame=bound prefix=U64 modular addition guard=index<bound\n"
          "finite safety phases0 exit sumPartial induction invariantRule\n",
          l->variant.line ? "total" : "partial",r->signature->name->word,
          head->at->line,head->at->col);
  if (l->variant.line) {
    c_module(u,"proofs/m3/rank.lang");
    c_module(u,"proofs/m3/boundary.lang");
    c_module(u,"proofs/m3/completion.lang");
    c_module(u,"proofs/m3/total.lang");
    c_print(&f->contract,"measure mathematical bound minus index, exact predecessor\n"
            "termination sumTerminates by terminationRule run sumExecution via reachTarget\n");
    c_print(&u->evidence,"variant line=%u rank0 exact=rankExact0 drop=rankDrops0 "
            "step=predecessor0 well-founded=wellFounded\n",l->variant.line);
  }
  char hash[65];
  c_hash(u->k,s->text+start,s->len-start,hash);
  c_print(&u->evidence,"loop obligations initialized testSafe0 enabledSafety preserved0 "
          "frame=slot%u edges=%u observeSafe0 leaving sha256=%s\n",l->limit,l->edges,hash);
  c_print(&u->evidence,"induction Reaches Exits invariantRule%s\n",
          l->variant.line ? " Halts terminationRule reachTarget" : "");
  u->k->name=NULL;
}
