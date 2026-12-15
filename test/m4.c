#define STAGE "m4"
#include "memory.h"

#define UNIT(name) SRC name ".c",SRC name ".spec"
#define ITEM(file,law,anchor) {UNIT(file),#law,#law,anchor}
#define LOCAL(law) {SRC "local.c",NULL,#law,#law,"zero-fill=3"}
#define LOOP "choice index=i guard=i<n premise=n<=4"
#define PREFIX SRC "prefix.c","--spec",SRC "prefix.spec"
static const Subject claims[]={
  ITEM("fields",layoutLaw,"padding 1 7 tail 0"),
  ITEM("fields",fieldLaw,"read-tag id=2"),
  LOCAL(localLaw), LOCAL(accessLaw), LOCAL(maskLaw),
  ITEM("update",quadUpdate,"exactly-one-write"),
  ITEM("update",slotRoundTrip,"index=3 bound=4 offset=32"),
  ITEM("update",updateLaw,"write-case id=1"),
  ITEM("prefix",blockExecution,LOOP),
  ITEM("prefix",blockPrefix,"loop site=9:5"),
  ITEM("prefix",blockEdges,LOOP),
  {SRC "alternate.c",NULL,"localLaw","alternate","name=b"}
};

static void refusals(void) {
  refuse_import(SRC "missing.c",NULL,"OPEN MEM_UNINITIALIZED\n",":5:12:","uninitialized word");
  refuse_import(SRC "unset.c",NULL,"OPEN MEM_UNINITIALIZED\n",":3:25:","uninitialized word");
  refuse_import(SRC "dead.c",NULL,"OPEN MEM_LIFETIME\n",":6:12:","no live declaration");
  refuse_import(SRC "too-far.c",NULL,"OPEN MEM_BOUNDS\n",":4:5:","outside declared");
  refuse_import(SRC "fields.c",SRC "offset.spec","OPEN MEM_LAYOUT\n",":6:1:","mismatched");
  refuse_import(SRC "update.c",SRC "missing-bound.spec","OPEN MEM_BOUND_REQUIRED\n",
                ":6:65:","memory contract");
  refuse_import(UNIT("weak"),"OPEN MEM_BOUNDS\n",":10:21:","read b.words[i] index=4 n=4");
  refuse_import(UNIT("stuck"),"OPEN MEM_VARIANT\n",":11:9:","unchanged");
  refuse_import(SRC "union.c",NULL,"UNSUPPORTED C_UNION\n",":2:1:","unions");
  refuse_import(SRC "bits.c",NULL,"UNSUPPORTED C_BITFIELD\n",":3:17:","bit-fields");
  refuse_import(SRC "punning.c",NULL,"UNSUPPORTED C_PUNNING\n",":7:22:","reinterpretation");
  refuse_import(SRC "bytes.c",NULL,"UNSUPPORTED C_BYTEWISE\n",":7:12:","representations");
  refuse_import(SRC "vla.c",NULL,"UNSUPPORTED C_EXTENT\n",":3:16:","fixed decimal");
  refuse_import(SRC "empty.c",NULL,"UNSUPPORTED C_EXTENT\n",":3:16:","one through four");
  refuse_import(SRC "over.c",NULL,"UNSUPPORTED C_INITIALIZER\n",":3:29:","too many elements");
  refuse_import(SRC "update.c",SRC "prefix.spec","UNSUPPORTED C_SPEC_BINDING\n",":2:1:","mismatched");
  CLI(1,"mem-goal",SRC "other-word.c","localLaw");
  DIAG("TYPE_REFL"); DIAG("localLaw:");
  CLI(1,"mem-goal",SRC "wrong-term.c","--spec",SRC "wrong-term.spec","blockEdges");
  DIAG("TYPE_MISMATCH"); DIAG("fullBlock:");
  CLI(1,"mem-goal",PREFIX,"localLaw");
  HAS("UNSUPPORTED C_CLAIM");
  CLI(1,"mem-eval",PREFIX,"sum_block","42","0","0","0","0","5");
  HAS("OPEN MEM_BOUNDS"); DIAG("prefix exceeds four");
  CLI(1,"mem-eval",PREFIX,"sum_block","256","0","0","0","0","1");
  HAS("UNSUPPORTED C_ARGUMENT"); DIAG("arity or tag");
  CLI(1,"mem-eval",PREFIX,"sum_four","1","-1","0","0","0");
  HAS("UNSUPPORTED C_ARGUMENT"); DIAG("out of range decimal word");
  CLI(1,"mem-eval",SRC "update.c","--spec",SRC "update.spec","replace_word",
      "1","0","0","0","0","4","0");
  HAS("OPEN MEM_BOUNDS"); DIAG("index must be below four");
  /* Dangling or repeated --spec returns usage (exit 2). */
  CLI(2,"mem-goal",SRC "local.c","--spec"); DIAG("usage:");
  CLI(2,"mem-terms",SRC "local.c","--spec"); DIAG("usage:");
  CLI(2,"mem-eval",SRC "local.c","--spec"); DIAG("usage:");
  CLI(2,"mem-goal",PREFIX,"--spec"); DIAG("usage:");
  CLI(2,"mem-eval",PREFIX,"--spec",SRC "prefix.spec","sum_block","0","0","0","0","0","0");
  DIAG("usage:");
  /* Unsupported local_ syntax is C_*, not OPEN MEM_LIFETIME. */
  static const struct { const char *code, *status, *why; } syntax[]={
    {"#include <stdint.h>\nuint64_t local_a(uint64_t x) { uint64_t a[4] = {}; return 0u; }\n",
     "UNSUPPORTED C_INITIALIZER\n","only constants and the input word"},
    {"#include <stdint.h>\nuint64_t local_a(uint64_t x) { uint64_t a[4]; a[0] = 2u; return a[0]; }\n",
     "UNSUPPORTED C_INITIALIZER\n","only constants and the input word"},
    {"#include <stdint.h>\nuint64_t local_a(uint64_t x) { if (x) return 1u; return 0u; }\n",
     "UNSUPPORTED C_MEMORY\n","expected local array assignment"},
    {"#include <stdint.h>\nuint64_t local_a(uint64_t x) { return a[0]; }\n",
     "UNSUPPORTED C_BINDING\n","undeclared local array"}
  };
  for (unsigned i=0;i<SIZE(syntax);i++) {
    save(temporary,syntax[i].code,strlen(syntax[i].code));
    FLOW(1,"mem-import",temporary,NULL,NULL);
    CHECK(!strcmp(out,syntax[i].status));
    DIAG(syntax[i].why);
  }
  /* Sidecar supplied to locals is refused immediately, before body errors. */
  const char *local_spec="source 44d59dd01c17c5a5bb76dc1114941177ed0967907883afca8d5146d8bcb7f739\n";
  save(temporary,local_spec,strlen(local_spec));
  FLOW(1,"mem-import",SRC "local.c",temporary,NULL);
  CHECK(!strcmp(out,"UNSUPPORTED C_MEMORY_SPEC\n"));
  DIAG("locals take no sidecar");
  const char *missing_spec="source e95c457defc028309ba879f0bae64226bcfe24d11fb5ab169e6021a92e1c6da5\n";
  save(temporary,missing_spec,strlen(missing_spec));
  FLOW(1,"mem-import",SRC "missing.c",temporary,NULL);
  CHECK(!strcmp(out,"UNSUPPORTED C_MEMORY_SPEC\n"));
  DIAG("locals take no sidecar");
  /* Surplus trailing sidecar line is refused as C_MEMORY_SPEC. */
  size_t flen=load(SRC "fields.spec",bytes,sizeof bytes);
  memcpy(bytes+flen,"extra\n",6);
  save(temporary,bytes,flen+6);
  FLOW(1,"mem-import",SRC "fields.c",temporary,NULL);
  CHECK(!strcmp(out,"UNSUPPORTED C_MEMORY_SPEC\n"));
  DIAG("incomplete or surplus annotation");
  /* Documented source, sidecar, scope and object limits. */
  memset(bytes,' ',32769);
  save(temporary,bytes,32769);
  FLOW(1,"mem-import",temporary,NULL,NULL);
  CHECK(!strcmp(out,"OPEN CHECK_LIMIT\n"));
  DIAG("32768");
  FLOW(1,"mem-import",SRC "fields.c",temporary,NULL);
  CHECK(!strcmp(out,"OPEN CHECK_LIMIT\n"));
  DIAG("32768");
  size_t pos=(size_t)snprintf(bytes,sizeof bytes,
    "#include <stdint.h>\nuint64_t local_deep(uint64_t x) {\n");
  for (unsigned i=0;i<50;i++) bytes[pos++]='{';
  pos+=(size_t)snprintf(bytes+pos,sizeof bytes-pos," return x; ");
  for (unsigned i=0;i<50;i++) bytes[pos++]='}';
  pos+=(size_t)snprintf(bytes+pos,sizeof bytes-pos,"}\n");
  save(temporary,bytes,pos);
  FLOW(1,"mem-import",temporary,NULL,NULL);
  CHECK(!strcmp(out,"OPEN CHECK_LIMIT\n"));
  pos=(size_t)snprintf(bytes,sizeof bytes,
    "#include <stdint.h>\nuint64_t local_many(uint64_t x) {\n");
  for (unsigned i=0;i<129;i++)
    pos+=(size_t)snprintf(bytes+pos,sizeof bytes-pos,"{ uint64_t a[1] = {0u}; }\n");
  pos+=(size_t)snprintf(bytes+pos,sizeof bytes-pos,"return x;\n}\n");
  save(temporary,bytes,pos);
  FLOW(1,"mem-import",temporary,NULL,NULL);
  CHECK(!strcmp(out,"OPEN CHECK_LIMIT\n"));
}

static void records(void) {
  load(BUILD "localLaw.translation",bytes,sizeof bytes);
  CHECK(strstr(bytes,"open id=6 depth=1 name=a ") && strstr(bytes,"open id=7 depth=2 name=a "));
  const char *end=strstr(bytes,"retire id=7 at=16:5 mask=1 live=0\n");
  CHECK(end && strstr(end,"read id=6 at=17:12 ") && strstr(end,"retire id=6 "));
  CHECK(strstr(bytes,"index=2 bound=4 offset=16 align=8 mask=0->4\n"));
  load(BUILD "updateLaw.record",bytes,sizeof bytes);
  CHECK(strstr(bytes,"dependency proof slotRoundTrip ") &&
        strstr(bytes,"dependency statement auto1V0 "));
  load(BUILD "blockPrefix.record",bytes,sizeof bytes);
  CHECK(strstr(bytes,"dependency proof blockPartial ") &&
        strstr(bytes,"dependency statement BlockState "));
  load(BUILD "blockEdges.record",bytes,sizeof bytes);
  CHECK(strstr(bytes,"dependency statement slotRoundTrip ") &&
        strstr(bytes,"dependency statement wellFounded ") &&
        strstr(bytes,"dependency statement reachTarget ") &&
        strstr(bytes,"dependency proof evaluateFour "));
  static const char *const bad[]={
    "annotations ", "layout-probe ", "padding ", "mask=", "conversion=array-",
    "def blockTest ", "def blockStep ", "def fourExpression ", "def blockExecution ",
    "retire id=", "dependency statement slotRoundTrip ", "dependency proof evaluateFour "
  };
  replay_tests(&claims[10],bad,SIZE(bad));
  CLI(1,"mem-replay",PREFIX,"--expect",PIN "blockEdges.goal","--offline",BUILD "blockPrefix.record");
  HAS("INVALID STALE"); DIAG("steps=0 ");
  static const struct { const char *file, *decl, *why; } mutations[]={
    {"layout.lang","TYPE_REFL: wrongOffset:","8 vs 1"},
    {"bad-life.lang","TYPE_REFL: stillLive:","bit 0 vs bit 1"},
    {"bad-bound.lang","TYPE_REFL: outOfExtent:","bit 0 vs bit 1"},
    {"bad-dead.lang","TYPE_REFL: deadRead:","bit 0 vs bit 1"},
    {"bad-frame.lang","TYPE_REFL: lostFrame:","cannot convert var to var"},
    {"bad-index.lang","TYPE_REFL: truncateIndex:","bit 0 vs bit 1"},
    {"bad-mask.lang","TYPE_REFL: lostMask:","bit 1 vs bit 0"},
    {"bad-unset.lang","TYPE_REFL: unsetRead:","bit 0 vs bit 1"},
    {"bad-prefix.lang","TYPE_REFL: skippedRead:","bit 1 vs bit 0"},
    {"bad-state.lang","TYPE_REFL: lostBlockFrame:","bit 1 vs bit 0"}
  };
  for (unsigned i=0;i<SIZE(mutations);i++) {
    char path[80];
    snprintf(path,sizeof path,SRC "%s",mutations[i].file);
    refused_term(BUILD "blockPrefix.lang",path,mutations[i].decl);
    DIAG(mutations[i].why);
  }
}

static void transactions(void) {
  char a[65],b[65],c[65],d[65],key[65],copied[180];
  snprintf(copied,sizeof copied,"%s/export.db",dir);
  CLI(0,DB,"init");
  root(a);
  CLI(0,DB,"mem-add",a,SRC "local.c","--expect",PIN "localLaw.goal");
  root(b);
  CLI(0,DB,"query",b,"c-record","localLaw");
  load(BUILD "localLaw.record",bytes,sizeof bytes);
  CHECK(!strcmp(bytes,out));
  CLI(1,DB,"mem-update",b,SRC "missing.c","--expect",PIN "localLaw.goal");
  DIAG("MEM_UNINITIALIZED");
  fault_key(key);
  unchanged(b);
  CLI(0,DB,"query",b,"obligation",key);
  HAS("site=5:12");
  CLI(1,DB,"mem-update",b,SRC "alternate.c","--expect",PIN "localLaw.goal");
  DIAG("STALE");
  unchanged(b);
  CLI(0,DB,"mem-update",b,SRC "alternate.c","--expect",PIN "alternate.goal");
  root(c);
  CHECK(strcmp(b,c));
  CLI(0,DB,"query",b,"c-record","localLaw");
  CHECK(!strcmp(bytes,out));
  CLI(0,DB,"query",c,"c-record","localLaw");
  load(BUILD "alternate.record",other,sizeof other);
  CHECK(!strcmp(out,other) && strcmp(bytes,other));
  CLI(0,DB,"rename",c,"localLaw","localReport");
  root(d);
  CHECK(strcmp(c,d));
  CLI(0,DB,"export",d,copied);
  CLI(0,"--db",copied,"query",d,"c-record","localReport");
  CHECK(!strcmp(out,other));
  save(temporary,out,strlen(out));
  CLI(0,"mem-replay",SRC "alternate.c","--expect",PIN "alternate.goal","--offline",temporary);
  HAS("PROVED localLaw"); DIAG("search=0");
  unchanged(d);
}

int main(void) {
  begin();
  corpus(claims,SIZE(claims));
  models(claims,SIZE(claims),68);
  refusals();
  records();
  transactions();
  finish();
  return 0;
}
