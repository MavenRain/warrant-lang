#define STAGE "m2"
#include "flow.h"
#include "m2/grid.h"

#define DIV SRC "divide.c"
#define CALLS SRC "calls.c"
#define SPEC SRC "calls.spec"
#define UPDATE SRC "updated.c"
#define NARROW SRC "narrow.spec"
#define DIVISION(name) {DIV,NULL,#name,#name,"(Path Bit (equal64 a1 zero64) b0) by "}
static const Subject claims[]={
  {SRC "blocks.c",NULL,"blockLaw","blockLaw"," slot="},
  DIVISION(divideLaw), DIVISION(divideEquivalent), DIVISION(divideZero),
  DIVISION(divideNonzero), DIVISION(divideSmall), DIVISION(divideEuclidean),
  {SRC "short.c",NULL,"shortLaw","shortLaw","shift-right"},
  {SRC "compound.c",NULL,"compoundLaw","compoundLaw","neither "},
  {CALLS,SPEC,"callLaw","callLaw","callee=0"},
  {UPDATE,SPEC,"callLaw","updated","initialize "},
  {SRC "wide.c",NULL,"wideLaw","wideLaw","by (zeroExtend "},
  {SRC "promotions.c",NULL,"mixedLaw","mixedLaw","by (under64 "},
  {SRC "arguments.c",NARROW,"argsLaw","argsLaw","arg2=#"}
};

static void defined_cases(void) {
  static const struct { const char *file,*name,*spec; } grid[]={
#define CASE(f,n,s) {SRC #f ".c",#n,s},
    FIXED_CASES(CASE)
  };
  const char *xs[514];
  char number[SIZE(inputs)][24];
  for (unsigned j=0;j<SIZE(inputs);j++)
    snprintf(number[j],sizeof number[j],"%llu",(unsigned long long)inputs[j]);
  unsigned n=1;
  for (unsigned a=0;a<SIZE(inputs);a++)
    for (unsigned b=0;b<SIZE(inputs);b++) {
      CHECK(n+2<SIZE(xs));
      xs[n++]=number[a];
      xs[n++]=number[b];
    }
  xs[n]=NULL;
  command(0,(const char *const[]){BUILD "model-tcc",NULL});
  strcpy(bytes,out);
  command(0,(const char *const[]){BUILD "model-clang",NULL});
  CHECK(!strcmp(bytes,out));
  save(BUILD "grid.txt",out,strlen(out));
  const char *p=bytes;
  for (unsigned i=0;i<SIZE(grid);i++) {
    xs[0]=grid[i].name;
    run_flow(0,"flow-eval",grid[i].file,grid[i].spec,xs);
    const char *end=p;
    for (unsigned j=0;j<SIZE(inputs)*SIZE(inputs);j++) {
      end=strchr(end,'\n');
      CHECK(end);
      ++end;
      ++comparisons;
    }
    CHECK(strlen(out)==(size_t)(end-p) && !memcmp(out,p,(size_t)(end-p)));
    p=end;
  }
  CHECK(!*p);
  /* Clang diagnoses the literal contradiction. Check the original here
     and the equivalent version with a local copy in both compilers. */
  CLI(0,"flow-eval",SRC "conflict.c","conflict","1","0","2","1","3","18446744073709551615");
  CHECK(!strcmp(out,"0\n0\n0\n"));
  CLI(0,"flow-eval",SRC "complements.c","exhaustive","7","0","8","3");
  CHECK(!strcmp(out,"0\n2\n"));
  CLI(0,"flow-eval",SRC "complements.c","reverse","7","0","8","3");
  CHECK(!strcmp(out,"0\n2\n"));
  CLI(0,"flow-eval",SRC "wide.c","widened","7","0","18446744073709551615","4294967295");
  CHECK(!strcmp(out,"0\n4294967297\n"));
  CLI(0,"flow-eval",SRC "dead.c","never","0","1","18446744073709551615");
  CHECK(!strcmp(out,"0\n1\n18446744073709551615\n"));
  CLI(1,"flow-eval",CALLS,"--spec",SPEC,"ratio","7","0");
  CHECK(!strcmp(out,"OPEN FLOW_PRE\n"));
  DIAG("ratio:"); CHECK(!strstr(err,"flow2:"));
  CLI(1,"flow-eval",SRC "arguments.c","--spec",NARROW,"small","1","4294967296");
  CHECK(!strcmp(out,"UNSUPPORTED C_INPUT\n"));
  DIAG("small:"); CHECK(!strstr(err,"flow2:"));
  CLI(1,"flow-eval",CALLS,"--spec",SPEC,"ratio","6","2","7","0");
  CHECK(!strcmp(out,"OPEN FLOW_PRE\n"));
  DIAG("ratio:");
  CLI(1,"flow-eval",SRC "arguments.c","--spec",NARROW,"small","1","2","1","bad");
  CHECK(!strcmp(out,"UNSUPPORTED C_INPUT\n"));
  DIAG("small:");
}

/* Exercise the per-function and per-unit budgets independently of
   theorem selection. A resource refusal is never a refutation. */
static void repeated(const char *line, unsigned n) {
  size_t off=0;
  const char *start="#include <stdint.h>\nuint64_t limited(uint64_t x) {\n";
  const char *end="return x;\n}\n";
  memcpy(bytes,start,strlen(start));
  off+=strlen(start);
  for (unsigned j=0;j<n;j++) {
    int m=snprintf(bytes+off,sizeof bytes-off,line,j);
    CHECK(m>0 && (size_t)m<sizeof bytes-off);
    off+=(size_t)m;
  }
  CHECK(off+strlen(end)<sizeof bytes);
  memcpy(bytes+off,end,strlen(end));
  save(temporary,bytes,off+strlen(end));
}

static void limits(void) {
  CLI(2,"flow-import",CALLS,"--spec",SRC "does-not-exist.spec");
  CHECK(!strcmp(out,"ERROR IO\n")); DIAG("sidecar");
  memset(bytes,'x',32769);
  save(temporary,bytes,32769);
  CLI(1,"flow-import",CALLS,"--spec",temporary);
  HAS("OPEN CHECK_LIMIT"); DIAG("sidecar");
  save(temporary,bytes,32768);
  refuse_import(CALLS,temporary,"INVALID BAD_SPEC\n",":1:1:","final LF");
  save(temporary,"",0);
  CLI(1,"flow-import",CALLS,"--spec",temporary);
  HAS("INVALID BAD_SPEC"); DIAG("empty");
  save(temporary,"requires ratio\0nonzero d\n",25);
  CLI(1,"flow-import",CALLS,"--spec",temporary);
  HAS("INVALID BAD_SPEC"); DIAG("binary");
  const char *missing="requires ratio nonzero d";
  save(temporary,missing,strlen(missing));
  refuse_import(CALLS,temporary,"INVALID BAD_SPEC\n",":1:1:","final LF");
  repeated("uint64_t v%u;\n",63);
  CLI(0,"flow-import",temporary);
  repeated("uint64_t v%u;\n",64);
  refuse_import(temporary,NULL,"OPEN CHECK_LIMIT\n",":66:10:","slot bound");
  repeated("{ /* %u */ }\n",254);
  CLI(0,"flow-import",temporary);
  repeated("{ /* %u */ }\n",255);
  refuse_import(temporary,NULL,"OPEN CHECK_LIMIT\n",":258:1:","statement count");
  repeated("if (x == %uu) return x;\n",33);
  refuse_import(temporary,NULL,"OPEN CHECK_LIMIT\n",":35:1:","branch premises");
  repeated("if (x == %uu) {}\n",14);
  CLI(1,"flow-import",temporary);
  HAS("OPEN CHECK_LIMIT"); DIAG("path expansion");
}

static void failures(void) {
  refuse_import(SRC "early-divide.c",NULL,"OPEN FLOW_DIVISOR\n",":3:20: bytes=81:82","nonzero");
  refuse_import(SRC "bad-rem.c",NULL,"OPEN FLOW_DIVISOR\n",":3:28: bytes=87:88","nonzero");
  refuse_import(SRC "wrong-arm.c",NULL,"OPEN FLOW_DIVISOR\n",":3:32: bytes=94:95","nonzero");
  refuse_import(SRC "bad-shift.c",NULL,"OPEN FLOW_SHIFT\n",":3:28: bytes=87:89","promoted");
  refuse_import(SRC "wrong-width.c",NULL,"OPEN FLOW_SHIFT\n",":4:24: bytes=112:114","promoted");
  refuse_import(SRC "lost-bits.c",NULL,"OPEN FLOW_DIVISOR\n",":3:21: bytes=85:86","nonzero");
  refuse_import(SRC "uninitialized.c",NULL,"OPEN FLOW_INIT\n",":5:12: bytes=95:96","initialized");
  refuse_import(SRC "self.c",NULL,"OPEN FLOW_INIT\n",":4:22: bytes=77:78","initialized");
  refuse_import(SRC "missing-return.c",NULL,"OPEN FLOW_RETURN\n",":4:1: bytes=73:74","return");
  refuse_import(SRC "bad-call.c",SPEC,"OPEN FLOW_PRE\n",":6:12: bytes=142:147","nonzero d");
  refuse_import(SRC "narrow.c",NARROW,"OPEN FLOW_PRE\n",":7:12: bytes=168:173","conversion");
  refuse_import(CALLS,SRC "bad-post.spec","OPEN FLOW_POST\n","bad-post.spec:2:1: bytes=25:51","result");
  refuse_import(CALLS,NULL,"OPEN FLOW_DIVISOR\n",":3:14:","nonzero");
  refuse_import(SRC "scope.c",NULL,"UNSUPPORTED C_SCOPE\n",":4:12:","outside");
  refuse_import(SRC "order.c",NULL,"UNSUPPORTED C_ORDER\n",":6:18:","full expressions");
  refuse_import(SRC "recursive.c",NULL,"UNSUPPORTED C_RECURSION\n",":3:12:","recursive");
  refuse_import(SRC "external.c",NULL,"UNSUPPORTED C_EXTERNAL\n",":3:12:","earlier");
  refuse_import(SRC "arity.c",NULL,"UNSUPPORTED C_ARITY\n",":6:12:","argument");
  refuse_import(SRC "shadow.c",NULL,"UNSUPPORTED C_CALL\n",":6:12:","hides");
  const char *program=BUILD "divideLaw.lang";
  refused_term(program,SRC "bad-branch.lang","TYPE_MISMATCH");
  refused_term(program,SRC "bad-count.lang","TYPE_REFL");
  refused_term(BUILD "mixedLaw.lang",SRC "bad-limit.lang","TYPE_MISMATCH");
  refused_term(BUILD "divideEuclidean.lang",SRC "bad-block.lang","TYPE_MISMATCH");
  refused_term(program,SRC "bad-result.lang","TYPE_REFL");
  refused_term(program,SRC "bad-premise.lang","TYPE_REFL");
  refused_term(program,SRC "bad-order.lang","TYPE_REFL");
  refused_term(program,SRC "no-narrow.lang","TYPE_MISMATCH");
  CLI(0,"flow-terms",SRC "complements.c");
  size_t n=strlen(out);
  memcpy(bytes,out,n);
  n+=load(SRC "guard-joins.lang",bytes+n,sizeof bytes-n);
  n+=load(SRC "widened-guards.lang",bytes+n,sizeof bytes-n);
  save(temporary,bytes,n);
  CLI(0,"check",temporary);
  /* Regression: nested bitNot and negated-constant guards never suppress both arms. */
  const char *neg0="#include <stdint.h>\nuint64_t f(uint64_t x) {\n"
    "  if (!0u) { return x; } else { if (0u) return x; return x; }\n}\n";
  save(temporary,neg0,strlen(neg0));
  CLI(0,"flow-import",temporary);
  CLI(0,"flow-eval",temporary,"f","9");
  CHECK(!strcmp(out,"9\n"));
  const char *neg1="#include <stdint.h>\nuint64_t f(uint64_t x, uint64_t d) {\n"
    "  if (d == 0u) { if (!d) return x; if (d) return 1u; return 2u; }\n  return 0u;\n}\n";
  save(temporary,neg1,strlen(neg1));
  CLI(0,"flow-import",temporary);
  CLI(0,"flow-eval",temporary,"f","7","0","7","1");
  CHECK(!strcmp(out,"7\n0\n"));
  const char *neg2="#include <stdint.h>\nuint64_t f(uint64_t x) {\n"
    "  if (!1u) { if (1u) return 1u; return 2u; }\n  return x;\n}\n";
  save(temporary,neg2,strlen(neg2));
  CLI(0,"flow-import",temporary);
  CLI(0,"flow-eval",temporary,"f","11");
  CHECK(!strcmp(out,"11\n"));
  /* Regression: singleton-interval neutral pick never emits ill-typed refl. */
  const char *pick_div="#include <stdint.h>\nuint64_t f(uint64_t x, uint64_t c) {\n"
    "  return x / (c ? (1ULL + 1ULL) : 2ULL);\n}\n";
  save(temporary,pick_div,strlen(pick_div));
  refuse_import(temporary,NULL,"OPEN FLOW_DIVISOR\n",":3:12:","nonzero");
  const char *pick_div_ok="#include <stdint.h>\nuint64_t f(uint64_t x, uint64_t d) {\n"
    "  if ((d ? 1ULL : 1ULL + 0ULL) == 0u) return 0u;\n"
    "  return x / (d ? 1ULL : 1ULL + 0ULL);\n}\n";
  save(temporary,pick_div_ok,strlen(pick_div_ok));
  CLI(0,"flow-import",temporary);
  CLI(0,"flow-eval",temporary,"f","9","0","9","1");
  CHECK(!strcmp(out,"9\n9\n"));
  const char *pick_sh="#include <stdint.h>\nuint64_t f(uint64_t x, uint64_t c) {\n"
    "  return x << (c ? (1u + 1u) : 2u);\n}\n";
  save(temporary,pick_sh,strlen(pick_sh));
  refuse_import(temporary,NULL,"OPEN FLOW_SHIFT\n",":3:12:","promoted");
  const char *pick_sh_ok="#include <stdint.h>\nuint64_t f(uint64_t x, uint64_t d) {\n"
    "  if ((d ? 1u : 1u + 0u) < 64u) return x << (d ? 1u : 1u + 0u);\n  return 0u;\n}\n";
  save(temporary,pick_sh_ok,strlen(pick_sh_ok));
  CLI(0,"flow-import",temporary);
  CLI(0,"flow-eval",temporary,"f","3","0","3","1");
  CHECK(!strcmp(out,"6\n6\n"));
  /* Regression: select_claim checks callee signatures before loading claim proofs. */
  char extra_spec[192];
  snprintf(extra_spec,sizeof extra_spec,"%s/extra.spec",dir);
  const char *bad_args="#include <stdint.h>\n"
    "static uint64_t small(uint64_t d) { return 1ULL / d; }\n"
    "static uint64_t join3(uint64_t a) { return a; }\n"
    "uint64_t many(uint64_t x, uint64_t d) { return x + d; }\n";
  const char *bad_args_spec="requires small nonzero d\n";
  save(temporary,bad_args,strlen(bad_args));
  save(extra_spec,bad_args_spec,strlen(bad_args_spec));
  CLI(1,"flow-goal",temporary,"--spec",extra_spec,"argsLaw");
  CHECK(!strcmp(out,"UNSUPPORTED C_SIGNATURE\n"));
  const char *bad_call="#include <stdint.h>\n"
    "static uint64_t ratio(uint64_t x, uint64_t d, uint64_t z) { return x / d; }\n"
    "uint64_t wrapper(uint64_t x, uint64_t d) { return x + d; }\n"
    "uint64_t outer(uint64_t x, uint64_t d) { return x + d; }\n";
  save(temporary,bad_call,strlen(bad_call));
  CLI(1,"flow-goal",temporary,"--spec",SPEC,"callLaw");
  CHECK(!strcmp(out,"UNSUPPORTED C_SIGNATURE\n"));
}

#define G PIN "callLaw.goal"
#define R BUILD "callLaw.record"
#define OLD CALLS,"--spec",SPEC,"--expect",G
#define NEW UPDATE,"--spec",SPEC,"--expect",PIN "updated.goal"

static void mutations(void) {
  static const char *const edits[]={
    "source ", "statement ", "profile ", "annotations ", "submission ",
    "assumptions closed-CF ", "proof ", "dependencies ", "O returned ",
    "callee=0 sha256=", "def safe1 ", "nonzero #", "return x / d;"
  };
  size_t n=load(R,bytes,sizeof bytes);
  for (unsigned i=0;i<SIZE(edits);i++) {
    char *p=strstr(bytes,edits[i]);
    CHECK(p);
    p+=strlen(edits[i]);
    char keep=*p;
    *p=keep=='0' ? '1' : '0';
    save(temporary,bytes,n);
    *p=keep;
    CLI(1,"flow-replay",OLD,"--offline",temporary);
    HAS("INVALID STALE");
  }
  save(temporary,bytes,n-1);
  CLI(1,"flow-replay",OLD,"--offline",temporary);
  HAS("INVALID STALE");
  CLI(1,"flow-replay",NEW,"--offline",R);
  HAS("INVALID STALE"); DIAG("steps=0 ");
  CLI(1,"flow-replay",CALLS,"--expect",G,"--offline",R);
  HAS("INVALID STALE"); DIAG("steps=0 ");
  CLI(1,"flow-replay",CALLS,"--spec",SRC "bad-post.spec","--expect",G,"--offline",R);
  HAS("INVALID STALE"); DIAG("steps=0 ");
  CLI(1,"flow-replay",OLD,"--offline",R,"--fuel","1");
  HAS("OPEN CHECK_BUDGET");
  CLI(1,"flow-replay",OLD,"--offline",R,"--conversion","1");
  HAS("OPEN CONVERSION_LIMIT");
  save(temporary,"keep",4);
  CLI(1,"flow-prove",OLD,"-o",temporary,"--conversion","1");
  HAS("OPEN CONVERSION_LIMIT");
  CLI(1,"flow-prove",UPDATE,"--spec",SPEC,"--expect",G,"-o",temporary);
  HAS("INVALID STALE");
  CHECK(load(temporary,other,sizeof other)==4 && !strcmp(other,"keep"));
  CHECK(!unlink(temporary));
  CLI(1,"flow-prove",SRC "bad-call.c","--spec",SPEC,"--expect",G,"-o",temporary);
  HAS("OPEN FLOW_PRE");
  CHECK(access(temporary,F_OK)<0 && errno==ENOENT);
  CHECK(!link(SPEC,temporary));
  CLI(2,"flow-prove",OLD,"-o",temporary);
  HAS("ERROR IO"); DIAG("distinct");
  CHECK(!unlink(temporary));
  const char *dup="requires ratio nonzero d\nrequires ratio nonzero d\n";
  save(temporary,dup,strlen(dup));
  refuse_import(CALLS,temporary,"INVALID BAD_SPEC\n",":2:1:","duplicate");
}

static void transactions(void) {
  char a[65],b[65],c[65],d[65],e[65],key[65];
  char caller[192],copied[192],plain[192],p0[65],p1[65];
  snprintf(caller,sizeof caller,"%s/caller.lang",dir);
  snprintf(copied,sizeof copied,"%s/export.db",dir);
  snprintf(plain,sizeof plain,"%s/plain.db",dir);
  CLI(0,DB,"init");
  root(a);
  CLI(2,DB,"flow-add",a,CALLS,"--spec",SRC "does-not-exist.spec","--expect",G);
  DIAG("IO");
  unchanged(a);
  CLI(0,DB,"flow-add",a,OLD);
  root(b);
  CLI(1,DB,"flow-add",b,DIV,"--expect",PIN "divideLaw.goal");
  DIAG("C_BOUND");
  unchanged(b);
  CLI(0,DB,"query",b,"refs","safe1");
  HAS("post0 "); HAS("safe0 "); HAS("value0 ");
  CLI(0,DB,"query",b,"callers","post0");
  HAS("safe1 ");
  CLI(0,DB,"query",b,"dependents","safe0");
  HAS("safe2 "); HAS("callLaw ");
  CLI(0,DB,"query",b,"c-record","callLaw");
  load(R,bytes,sizeof bytes);
  CHECK(!strcmp(out,bytes));
  CLI(1,DB,"flow-update",b,CALLS,"--spec",SRC "bad-post.spec","--expect",G);
  DIAG("FLOW_POST");
  fault_key(key);
  unchanged(b);
  CLI(0,DB,"query",b,"obligation",key);
  HAS("site=2:1");
  CLI(1,DB,"flow-update",b,UPDATE,"--spec",SPEC,"--expect",G);
  DIAG("STALE");
  unchanged(b);
  const char *consumer=
    "def usesCall : (x d : U64) -> Path (Prod U64 U64) "
    "(pair (eval flow1 x d) (eval flow2 x d)) "
    "(pair (guardedQuotient x d) (guardedQuotient x d)) := fun x d => callLaw x d\n";
  save(caller,consumer,strlen(consumer));
  CLI(0,DB,"add",b,caller);
  root(d);
  const char *unbound="def flow1 : U64 -> U64 -> Result U64 := flow1\n";
  save(temporary,unbound,strlen(unbound));
  CLI(1,DB,"update",d,temporary);
  DIAG("C_BOUND");
  unchanged(d);
  CLI(0,DB,"flow-update",d,NEW,"--repair",caller);
  root(c);
  CHECK(strcmp(d,c));
  CLI(0,DB,"query",c,"c-record","callLaw");
  load(BUILD "updated.record",other,sizeof other);
  CHECK(strcmp(bytes,other) && !strcmp(out,other));
  CLI(0,DB,"query",b,"c-record","callLaw");
  CHECK(!strcmp(out,bytes));
  CLI(0,DB,"query",c,"callers","post0");
  HAS("safe1 ");
  CLI(0,DB,"rename",c,"callLaw","callReport");
  root(e);
  CLI(0,DB,"export",e,copied);
  CLI(0,"--db",copied,"query",e,"c-record","callReport");
  CHECK(!strcmp(out,other));
  unchanged(e);
  /* Sidecar-less flow-add in a separate store. */
  CLI(0,"--db",plain,"init");
  root(p0);
  CLI(0,"--db",plain,"flow-add",p0,DIV,"--expect",PIN "divideLaw.goal");
  root(p1);
  CLI(0,"--db",plain,"query",p1,"c-record","divideLaw");
  load(BUILD "divideLaw.record",other,sizeof other);
  CHECK(!strcmp(out,other));
}

int main(void) {
  begin();
  limits();
  corpus(claims,SIZE(claims));
  defined_cases();
  failures();
  mutations();
  transactions();
  finish();
  return 0;
}
