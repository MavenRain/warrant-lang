#define STAGE "m3"
#include "flow.h"
#include "kernel/digest.h"

#define SUM SRC "sum.c"
#define TOTAL SRC "sum.spec"
#define PARTIAL SRC "partial.spec"
#define BRANCH SRC "branches.c"
#define TWO SRC "branches.spec"
#define G PIN "sumLaw.goal"
#define R BUILD "sumLaw.record"
#define BOUND SUM,"--spec",TOTAL,"--expect",G
#define LAW(name,anchor) {SUM,TOTAL,#name,#name,anchor}
static const Subject claims[]={
  LAW(sumLaw,"terminationRule reachTarget"),
  LAW(sumTerminates,"well-founded=wellFounded"),
  LAW(sumExecution,"induction Reaches Exits"),
  LAW(sumEmpty,"initialized testSafe0"),
  LAW(largestBound,"guard"),
  LAW(rankExact0,"exact=rankExact0"),
  LAW(rankDrops0,"drop=rankDrops0"),
  {SUM,TOTAL,"sumPartial","pairedPartial","preserved0"},
  {SUM,PARTIAL,"sumPartial","sumPartial","variant=0"},
  {SRC "stutter.c",SRC "still.spec","sumPartial","still","rule=identity"},
  {BRANCH,TWO,"sumLaw","branches","edges=2"}
};

static void defined_cases(void) {
  command(0,(const char *const[]){BUILD "model-tcc",NULL});
  strcpy(bytes,out);
  command(0,(const char *const[]){BUILD "model-clang",NULL});
  CHECK(!strcmp(bytes,out));
  save(BUILD "grid.txt",out,strlen(out));
  char values[256][12];
  const char *args[258];
  for (unsigned i=0;i<256;i++) {
    snprintf(values[i],sizeof values[i],"%u",i);
    args[i+1]=values[i];
  }
  args[257]=NULL;
  args[0]="sum";
  run_flow(0,"flow-eval",SUM,TOTAL,args);
  CHECK(!strcmp(bytes,out));
  comparisons+=256;
  args[0]="series";
  run_flow(0,"flow-eval",BRANCH,TWO,args);
  CHECK(!strcmp(bytes,out));
  comparisons+=256;
  /* A concrete interpreter has a limit. Neither proof depends on it. */
  CLI(1,"flow-eval",SUM,"--spec",TOTAL,"sum","18446744073709551615");
  CHECK(!strcmp(out,"OPEN CHECK_LIMIT\n"));
  DIAG("sum:"); CHECK(!strstr(err,"sumEmpty:"));
  CLI(1,"flow-eval",SUM,"--spec",TOTAL,"sum","0","1","18446744073709551615");
  CHECK(!strcmp(out,"OPEN CHECK_LIMIT\n"));
  DIAG("sum:");
  CLI(1,"flow-eval",SRC "stutter.c","--spec",SRC "still.spec","sum","1");
  CHECK(!strcmp(out,"OPEN CHECK_LIMIT\n"));
  DIAG("sum:"); CHECK(!strstr(err,"sumPartial:"));
}

static void refusals(void) {
#define BAD(stem,code,span,reason) \
  refuse_import(SRC stem ".c",SRC stem ".spec","OPEN " code "\n",span,reason)
  BAD("base","FLOW_BASE",":4:5: bytes=72:80","empty prefix");
  BAD("bad-guard","FLOW_GUARD",":5:14: bytes=104:106","strict bound");
  BAD("bad-edge","FLOW_PRESERVE",":9:13: bytes=190:193","back edge");
  BAD("frame","FLOW_FRAME",":6:9: bytes=119:120","framed bound");
  BAD("unsafe","FLOW_DIVISOR",":6:28: bytes=138:139","nonzero");
  BAD("exit","FLOW_EXIT",":9:5: bytes=164:170","accumulated prefix");
  BAD("missing","FLOW_DESCENT",":7:5: bytes=138:139","preservation unproved");
  BAD("stutter","FLOW_DESCENT",":6:9: bytes=119:120","measure fixed");
  refuse_import(SUM,NULL,"OPEN FLOW_ANNOTATION\n",":5:5: bytes=95:100","invariant");
  refuse_import(SUM,SRC "writes.spec","OPEN FLOW_WRITES\n",":6:9: bytes=119:122","writes");
  refuse_import(SUM,SRC "weak.spec","OPEN FLOW_EXIT\n","weak.spec:5:1: bytes=132:156","missing accumulator");
  refuse_import(SUM,SRC "wrong-gap.spec","OPEN FLOW_DESCENT\n","wrong-gap.spec:7:1:","minus index");
  refuse_import(SUM,SRC "wrong-site.spec","INVALID STALE\n","wrong-site.spec:2:1:","location differs");
  refuse_import(BRANCH,TOTAL,"INVALID BAD_SPEC\n","sum.spec:1:1:","unknown definition");
  refuse_import(SRC "missing.c",TOTAL,"INVALID STALE\n","sum.spec:1:1:","source differs");
  refuse_import(SRC "break.c",NULL,"UNSUPPORTED C_CONTROL\n",":3:15:","control transfer");
  refuse_import(SRC "continue.c",NULL,"UNSUPPORTED C_CONTROL\n",":3:15:","control transfer");
  refuse_import(SRC "early.c",NULL,"UNSUPPORTED C_CONTROL\n",":3:15:","early loop exit");
  refuse_import(SRC "nested.c",NULL,"UNSUPPORTED C_LOOP\n",":3:15:","outer while");
  refuse_import(SRC "other.c",NULL,"UNSUPPORTED C_CONTROL\n",":3:5:","control transfer");
  CLI(1,"flow-goal",SUM,"--spec",PARTIAL,"sumLaw");
  HAS("OPEN FLOW_DESCENT"); DIAG("checked variant");
  CLI(1,"flow-goal",SRC "stutter.c","--spec",SRC "still.spec","sumTerminates");
  HAS("OPEN FLOW_DESCENT");
  load(BUILD "still.record",bytes,sizeof bytes);
  CHECK(strstr(bytes,"source steps, no termination assumption") && strstr(bytes,"partial sum input"));
  load(BUILD "still.lang",bytes,sizeof bytes);
  CHECK(strstr(bytes,"def sumPartial ") && !strstr(bytes,"def returned0 ") &&
        !strstr(bytes,"def halt0 ") && !strstr(bytes,"def ranking0 "));
  const char *p=BUILD "sumLaw.lang";
  refused_term(p,SRC "bad-preserve.lang","TYPE_MISMATCH");
  refused_term(p,SRC "false-rank.lang","PATH_BOUNDARY");
  DIAG("bit 1 vs bit 0");
  refused_term(p,SRC "unroll.lang","TYPE_REFL");
  refused_term(p,SRC "weak-exit.lang","TYPE_REFL");
  refused_term(p,SRC "no-progress.lang","TYPE_REFL");
  refused_term(p,SRC "nontermination.lang","TYPE_MISMATCH");
  /* Attempt to attach the actual rank proof to an unchanged body. */
  refused_term(BUILD "still.lang","proofs/m3/rank.lang","TYPE_REFL");
  DIAG("indexStep0");
  /* Regression: nested bitNot inside while never aborts flow_select with CHECK_INTERNAL. */
  char loop_spec[192], h[65], spec_buf[512];
  snprintf(loop_spec,sizeof loop_spec,"%s/loop.spec",dir);
  const char *neg_loop=
    "#include <stdint.h>\n"
    "uint64_t sum(uint64_t n) {\n"
    "    uint64_t i = 0u;\n"
    "    uint64_t acc = 0u;\n"
    "    while (i < n) {\n"
    "        if (!!(i < n)) { acc = acc + i; i = i + 1u; }\n"
    "        else { if (!(i < n)) { acc = acc + i; i = i + 1u; } else { acc = acc + i; i = i + 1u; } }\n"
    "    }\n"
    "    return acc;\n"
    "}\n";
  save(temporary,neg_loop,strlen(neg_loop));
  CHECK(digest(neg_loop,strlen(neg_loop),h));
  int slen=snprintf(spec_buf,sizeof spec_buf,
    "source sum %s\nwhile sum 5 5\ninvariant sum bounds i n\n"
    "invariant sum prefix acc i\nwrites sum i acc\nensures sum prefix acc n\n"
    "variant sum gap n i\n",h);
  CHECK(slen>0 && (size_t)slen<sizeof spec_buf);
  save(loop_spec,spec_buf,(size_t)slen);
  CLI(0,"flow-import",temporary,"--spec",loop_spec);
  CLI(0,"flow-eval",temporary,"--spec",loop_spec,"sum","5");
  CHECK(!strcmp(out,"10\n"));
  /* Regression: undone write to bound before while is refused with FLOW_FRAME. */
  const char *pre_write=
    "#include <stdint.h>\n"
    "uint64_t sum(uint64_t n) {\n"
    "    uint64_t i = 0u;\n"
    "    uint64_t acc = 0u;\n"
    "    n = n;\n"
    "    while (i < n) {\n"
    "        acc = acc + i;\n"
    "        i = i + 1u;\n"
    "    }\n"
    "    return acc;\n"
    "}\n";
  save(temporary,pre_write,strlen(pre_write));
  CHECK(digest(pre_write,strlen(pre_write),h));
  slen=snprintf(spec_buf,sizeof spec_buf,
    "source sum %s\nwhile sum 6 5\ninvariant sum bounds i n\n"
    "invariant sum prefix acc i\nwrites sum i acc\nensures sum prefix acc n\n"
    "variant sum gap n i\n",h);
  CHECK(slen>0 && (size_t)slen<sizeof spec_buf);
  save(loop_spec,spec_buf,(size_t)slen);
  refuse_import(temporary,loop_spec,"OPEN FLOW_FRAME\n",":5:5:","framed bound");
}

static void records(void) {
  load(BUILD "sumPartial.record",bytes,sizeof bytes);
  CHECK(strstr(bytes,"dependency statement SafePhases ")!=NULL);
  load(BUILD "still.record",bytes,sizeof bytes);
  CHECK(strstr(bytes,"dependency statement SafePhases ")!=NULL);
  load(BUILD "largestBound.record",bytes,sizeof bytes);
  CHECK(strstr(bytes,"dependency statement test0 ") &&
        strstr(bytes,"dependency statement body0 ") &&
        strstr(bytes,"dependency statement rank0 "));
  size_t len=load(R,bytes,sizeof bytes);
  CHECK(strstr(bytes,"dependency proof invariantRule ") &&
        strstr(bytes,"dependency statement reachTarget ") &&
        strstr(bytes,"dependency statement wellFounded ") &&
        strstr(bytes,"dependency statement rankDrops0 "));
  static const char *const corrupt[]={
    "source steps, no termination assumption",
    "annotations ", "invariant sum prefix ", "writes sum ", "variant sum gap ",
    "loop head=", "back-edge ", "terminationRule run ", "def rankDrops0 ",
    "def preserve ", "def invariantRule ", "def complete0 ", "def emptyRun ",
    "dependency statement reachTarget "
  };
  for (unsigned i=0;i<SIZE(corrupt);i++) {
    char *p=strstr(bytes,corrupt[i]);
    CHECK(p);
    p+=strlen(corrupt[i]);
    char was=*p;
    *p=was=='a' ? 'b' : 'a';
    save(temporary,bytes,len);
    *p=was;
    CLI(1,"flow-replay",BOUND,"--offline",temporary);
    HAS("INVALID STALE");
  }
  save(temporary,bytes,len-5);
  CLI(1,"flow-replay",BOUND,"--offline",temporary);
  HAS("INVALID STALE");
  CLI(1,"flow-replay",BOUND,"--offline",BUILD "sumPartial.record");
  HAS("INVALID STALE"); DIAG("steps=0 ");
  CLI(1,"flow-replay",SUM,"--spec",PARTIAL,"--expect",G,"--offline",R);
  HAS("INVALID STALE"); DIAG("steps=0 ");
  CLI(1,"flow-replay",BOUND,"--offline",R,"--conversion","1");
  HAS("OPEN CONVERSION_LIMIT");
  CLI(1,"flow-replay",BOUND,"--offline",R,"--fuel","5");
  HAS("OPEN CHECK_BUDGET");
  save(temporary,"keep",4);
  CLI(1,"flow-prove",SUM,"--spec",SRC "weak.spec","--expect",G,"-o",temporary);
  HAS("OPEN FLOW_EXIT");
  CHECK(load(temporary,other,sizeof other)==4 && !strcmp(other,"keep"));
}

static void transactions(void) {
  char a[65],b[65],c[65],key[65];
  CLI(0,DB,"init");
  root(a);
  CLI(0,DB,"flow-add",a,BOUND);
  root(b);
  CLI(0,DB,"query",b,"refs","complete0");
  HAS("reachTarget "); HAS("preserved0 "); HAS("halt0 ");
  CLI(0,DB,"query",b,"c-record","sumLaw");
  load(R,bytes,sizeof bytes);
  CHECK(!strcmp(bytes,out));
  CLI(1,DB,"flow-update",b,SUM,"--spec",SRC "weak.spec","--expect",G);
  DIAG("FLOW_EXIT");
  unchanged(b);
  CLI(1,DB,"flow-update",b,SRC "missing.c","--spec",SRC "missing.spec","--expect",G);
  DIAG("FLOW_DESCENT");
  fault_key(key);
  unchanged(b);
  CLI(0,DB,"query",b,"obligation",key);
  HAS("site=7:5");
  CLI(0,DB,"flow-update",b,BRANCH,"--spec",TWO,"--expect",PIN "branches.goal");
  root(c);
  CHECK(strcmp(b,c));
  CLI(0,DB,"query",b,"c-record","sumLaw");
  CHECK(!strcmp(bytes,out));
  CLI(0,DB,"query",c,"c-record","sumLaw");
  load(BUILD "branches.record",other,sizeof other);
  CHECK(!strcmp(out,other) && strcmp(bytes,other));
  HAS("back-edge 2 "); HAS("edges=2 ");
  unchanged(c);
}

int main(void) {
  begin();
  corpus(claims,SIZE(claims));
  defined_cases();
  refusals();
  records();
  transactions();
  finish();
  return 0;
}
