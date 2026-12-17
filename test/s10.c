/* End-to-end receiver. The offline mode reconstructs its own public
   statements and never receives the other machine's W9IN tuples. */
#ifdef TEST_LIGERO
#define STAGE "s11"
#define GATE "S11"
#define PROVE "ligero-prove"
#define VERIFY "ligero-verify"
#define SUFFIX ".lig"
#else
#define STAGE "s10"
#define GATE "S10"
#define PROVE "stark-prove"
#define VERIFY "stark-verify"
#define SUFFIX ".fri"
#endif
#include "commands.h"
#include "s10-laws.h"

/* The same replay source, independent pin and checked record are
   inputs to both protocols. Only the law suite above varies. */
#define LAWS "build/s10/checked.lang"
#define RUN_PIN "kernel/goals/s10/"
#define REPLAY_RECORD "build/s10/friPair.record"

#define NAME "sameStatus"
#define FORMAT "bt:s"
#define M "18446744073709551615"
#define ENTRY "test/s9/entry.lang"
#define MACHINE BUILD "machine.wasm"
#define MANIFEST BUILD "execution.entry"
#define WIRE BUILD "input.bin"
#define CASES BUILD "cases"
#include "scalar-examples.h"

static FILE *receipts;
static unsigned proofs;
static const char *peer;

static void fresh(const char *file) {
  CHECK(!unlink(file) || errno==ENOENT);
}

static void invoke(int status, const char *const *prefix, const char *const *suffix) {
  const char *v[64]={"build/langc"};
  size_t at=1;
  for (unsigned j=0; prefix[j]; ++j) { CHECK(at<63); v[at++]=prefix[j]; }
  for (unsigned j=0; suffix[j]; ++j) { CHECK(at<63); v[at++]=suffix[j]; }
  command(status,v);
}

static void instance(const char *const *args, const char *input, const char *expected) {
  char statement[128], proof[1024], other[1024];
  unsigned id=proofs++;
  snprintf(statement,sizeof statement,CASES "/%03u.run",id);
  const char *base=peer ? peer : CASES;
  CHECK(strlen(base)<900);
  snprintf(proof,sizeof proof,"%s/%03u" SUFFIX,base,id);
  snprintf(other,sizeof other,"%s/%03u.run",base,id);
  fresh(statement);
  invoke(0,(const char *const[]){"run-goal","-o",statement,NULL},args);
  CHECK(!*out && !strstr(err,"executed="));
  size_t n=load(statement,bytes,sizeof bytes);
  CHECK(strstr(bytes,expected) && strstr(bytes,"\nconstraints ") && strstr(bytes,"\nrows "));
  if (peer) {
    CHECK(load(other,out,sizeof out)==n && !memcmp(bytes,out,n));
  } else {
    fresh(proof);
    const char *prove[]={PROVE,"--statement",statement,"-o",proof,
                         input ? "--input" : NULL,input,NULL};
    invoke(0,prove,args);
    HAS("PRODUCED execution "); HAS(" search=0\n");
    if (input) DIAG("executed=");
  }
  invoke(0,(const char *const[]){VERIFY,"--statement",statement,"--offline",proof,NULL},args);
  CHECK(!strstr(err,"executed="));
  HAS("VERIFIED execution "); HAS(" search=0\n");
  const char *hash=strstr(out," statement=");
  CHECK(hash && strspn(hash+11,"0123456789abcdef")==128);
  CHECK(fprintf(receipts,"%03u %s%s",id,args[0],hash)>0 && !fflush(receipts));
#ifdef TEST_LIGERO
  HAS(" protocol=W11LIG01 statement=");
  /* Both verifiers get the same freshly derived local statement.
     Reject the other protocol even when its public answer is right. */
  char fri[128];
  snprintf(fri,sizeof fri,"build/s10/cases/%03u.fri",id);
  snprintf(other,sizeof other,"build/s10/cases/%03u.run",id);
  CHECK(load(other,out,sizeof out)==n && !memcmp(bytes,out,n));
  invoke(1,(const char *const[]){VERIFY,"--statement",statement,"--offline",fri,NULL},args);
  DIAG("RUN_PROOF"); CHECK(!*out && !strstr(err,"executed="));
  invoke(1,(const char *const[]){"stark-verify","--statement",statement,"--offline",proof,NULL},args);
  DIAG("RUN_PROOF"); CHECK(!*out && !strstr(err,"executed="));
#endif
}

static void scalar_case(const Example *x, const char *file) {
  CLI(0,"entry",file,x->name,x->schema,"-o",MANIFEST);
  const char *pack[20]={"build/langc","pack",file,x->name,x->schema,"-o",WIRE};
  const char *args[26]={"launch",file,x->name,x->schema,"--expect",MANIFEST,
                        "--module",MACHINE,"--result",x->result};
  unsigned n=(unsigned)(strchr(x->schema,':')-x->schema);
  CHECK(n>0 && n<=12);
  for (unsigned j=0; j<n; ++j) {
    pack[7+j]=x->args[j];
    args[10+j]=j%2 ? x->args[j] : "private";
  }
  if (!peer) command(0,pack);
  char expected[96];
  const char *kind=x->schema[n+1]=='s' ? (x->result[0]=='0' ? "FAILURE" : "SUCCESS") : "RETURN";
  snprintf(expected,sizeof expected,"\nresult %s %s\nwire ",kind,x->result);
  instance(args,WIRE,expected);
}

static void examples(const Example *cases, size_t count, const char *file) {
  CLI(0,"build",file,"-o",MACHINE);
  for (size_t i=0; i<count; ++i) scalar_case(cases+i,file);
}

static void boundaries(void) {
  static const struct { void (*write)(FILE *,int); const char *name; } limits[]={
    {depth,"chain31"},{operands,"wide"},{steps,"edge"}
  };
  for (size_t i=0; i<SIZE(limits); ++i) {
    const Example edge={limits[i].name,"w:w",M,{M}};
    for (int extra=0; extra<=1; ++extra) {
      FILE *file=fopen(BUILD "limit.lang","wb");
      CHECK(file);
      limits[i].write(file,extra);
      CHECK(!fclose(file));
      if (!extra) {
        examples(&edge,1,BUILD "limit.lang");
        if (i==2) {
          load(CASES "/039.run",bytes,sizeof bytes);
          CHECK(strstr(bytes,"\nrows 2048 live=1341 "));
          fresh(temporary);
          CLI(1,"run-goal","-o",temporary,"--rows","1024","launch",BUILD "limit.lang",
              edge.name,edge.schema,"--expect",MANIFEST,"--module",MACHINE,"--result",M,"private");
          DIAG("RUN_BOUND");
          CHECK(!*out && !strstr(err,"executed=") && access(temporary,F_OK)!=0);
        }
      }
      else {
        fresh(temporary);
        CLI(1,"run-goal","-o",temporary,"launch",BUILD "limit.lang",edge.name,
            edge.schema,"--expect",MANIFEST,"--module",MACHINE,"--result",M,"private");
        DIAG("REFUSE_BOUND");
        CHECK(!*out && !strstr(err,"executed=") && access(temporary,F_OK)!=0);
      }
    }
  }
}

#define RUN(expected,...) instance((const char *const[]){__VA_ARGS__,NULL},NULL,expected)
#define LAW_REPLAY "replay",LAWS,"--expect",RUN_PIN "friPair.goal","--offline",REPLAY_RECORD
#define C_BAD "test/m1/bad-source.c","--expect","kernel/goals/m1/zeroWitness.goal"
#define C_REPLAY "c-replay",C_BAD,"--offline",BUILD "counter.evidence"
#define STRATEGY "trace-eval","test/m6/prefix.c","--spec","test/m6/prefix.spec","helper"
#define EVENTS STRATEGY,"22","9","1","4","history"

static void public_checks(void) {
  RUN("PROVED friPair ",LAW_REPLAY);
  RUN("OPEN CHECK_BUDGET\n",LAW_REPLAY,"--fuel","0");
  RUN("OPEN CONVERSION_LIMIT\n",LAW_REPLAY,"--conversion","0");
  CLI(1,"c-prove",C_BAD,"-o",BUILD "counter.evidence");
  HAS("REFUTED carryEquivalent witness=zeroWitness inputs=0,0 outputs=1,0");
  RUN("REFUTED carryEquivalent witness=zeroWitness inputs=0,0 outputs=1,0",C_REPLAY);
  RUN("OPEN CHECK_BUDGET\n",C_REPLAY,"--fuel","0");
  RUN("events W(1,1,22,1) W(5,1,1,5) return=1 store=5 frame=9\n",EVENTS);
  RUN("events W(1,1,22,1) W(5,0,1,1) return=0 store=1 frame=9\n",STRATEGY,"22","9","1","4","10");
  RUN("events W(1,0,22,22) return=0 store=22 frame=9\n",STRATEGY,"22","9","1","4","00");
  RUN("events R(7,1,22,22) return=1 store=22 frame=9\n","trace-eval","test/m6/read.c",
      "--spec","test/m6/read.spec","probe","22","9","7","1");
  RUN("\nok\n","check",LAWS);
  RUN("\n32\n","eval",ENTRY,"distance","0","32");
  RUN("\n1\n","machine",ENTRY,NAME,"1","1");
  RUN("PROVED reverseEnds ","prove","test/kernel/kan.lang","--expect","kernel/goals/kan.goal");
}

#include "s10-mutations.h"

int main(int argc, char **argv) {
  CHECK(argc==1 || (argc==3 && !strcmp(argv[1],"--offline")));
  if (argc==3) peer=argv[2];
  begin();
  if (!peer) laws();
  receipts=fopen(peer ? BUILD "received" : BUILD "receipts","wb");
  CHECK(receipts);
  examples(entries,SIZE(entries),ENTRY);
  examples(bounded,SIZE(bounded),"proofs/safe.lang");
  examples(arms,SIZE(arms),"test/safety/branches.lang");
  boundaries();
  CHECK(proofs==40);
  public_checks();
  CHECK(proofs==53 && !fclose(receipts));
  if (!peer) refusal_tests();
  CHECK(!fclose(logfile));
  clean_dir();
  printf(GATE " %s gate passed with %u commands and %u execution proofs\n",
         peer ? "offline" : "local",commands,proofs);
  return 0;
}
