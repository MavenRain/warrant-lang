#define STAGE "m5"
#include "memory.h"

#define UNIT(name) SRC name ".c",SRC name ".spec"
#define ITEM(file,law,anchor) {UNIT(file),#law,#law,anchor}
#define CLIENT SRC "client.c","--spec",SRC "client.spec"
#define SUM SRC "sum.c","--spec",SRC "sum.spec"
#define COPY SRC "copy.c","--spec",SRC "copy.spec"
#define END SRC "end.c","--spec",SRC "end.spec"
static const Subject claims[]={
  ITEM("end",provenanceLaw,"pointer"),
  ITEM("end",endLaw,"offset=n limit=n no-dereference"),
  ITEM("end",endZero,"n=0 form=0 access=0"),
  ITEM("sum",shareLaw,"shared-read initialized=1"),
  ITEM("sum",loadLaw,"heap-load xs[i] at=5:21"),
  ITEM("sum",wordsExecution,"while sum_words at=4:5"),
  ITEM("sum",wordsLaw,"arithmetic=same-span offset=i guard=i<n"),
  ITEM("sum",wordsZero,"entry=0 step=1 test=i<n"),
  ITEM("copy",storeLaw,"heap-store dst[i] at=6:9"),
  ITEM("copy",regionCall,"separate dst src by live allocation identity"),
  ITEM("copy",copyExecution,"exclusive establishes uint64_t initialized"),
  ITEM("copy",copyLaw,"heap-load src[i] at=6:18"),
  ITEM("copy",copyZero,"n=0 form=0 access=0"),
  ITEM("client",byteGuard,"guard=n>0,n>>61==0"),
  ITEM("client",exactBytes,"bytes=n*8"),
  ITEM("client",freshLaw,"success=fresh-identity"),
  ITEM("client",reserveLaw,"offset=0 raw exclusive"),
  ITEM("client",releaseLaw,"base=dst live=0 key=spent escape=none"),
  ITEM("client",clientZero,"external reserve_words release_words by contract"),
  ITEM("client",clientOverflow,"n>>61==0"),
  ITEM("client",clientFailure,"null=return0"),
  ITEM("client",clientSuccess,"effective-type=uint64_t src=unchanged frame=unchanged")
};

static void refusals(void) {
  refuse_import(UNIT("one-past"),"OPEN MEM_ONE_PAST\n",":5:21:","offset n");
  refuse_import(UNIT("past"),"OPEN MEM_RANGE\n",":4:19:","one-past limit");
  refuse_import(UNIT("null-add"),"OPEN MEM_ZERO_RETURN\n",":3:5:","derived pointers");
  refuse_import(UNIT("integer"),"UNSUPPORTED C_POINTER_CAST\n",":4:12:","casts");
  refuse_import(UNIT("weak"),"OPEN MEM_ONE_PAST\n",":4:14:","guard admits i=n");
  refuse_import(SRC "compare.c",NULL,"UNSUPPORTED C_POINTER_COMPARE\n",":3:15:","ordering");
  refuse_import(UNIT("overlap"),"OPEN MEM_UNINITIALIZED\n",":6:18:","raw storage");
  refuse_import(UNIT("write-src"),"OPEN MEM_WRITE\n",":6:9:","shared source");
  refuse_import(UNIT("wrong-copy"),"OPEN MEM_PREFIX\n",":6:18:","loop index");
  refuse_import(UNIT("no-return"),"OPEN MEM_ZERO_RETURN\n",":3:5:","storage at zero");
  refuse_import(UNIT("use-after"),"OPEN MEM_AFTER_RELEASE\n",":19:12:","use after release");
  refuse_import(UNIT("twice"),"OPEN MEM_DOUBLE_RELEASE\n",":19:5:","double release");
  refuse_import(UNIT("leak"),"OPEN MEM_CLEANUP\n",":18:5:","exit without releasing");
  refuse_import(UNIT("early"),"OPEN MEM_CLEANUP\n",":18:5:","exit without releasing");
  refuse_import(UNIT("pre-copy"),"OPEN MEM_CLEANUP\n",":17:9:","exit with a live allocation");
  refuse_import(UNIT("no-failure"),"OPEN MEM_NULL\n",":16:5:","unchecked allocation");
  refuse_import(UNIT("no-check"),"OPEN MEM_BYTE_COUNT\n",":14:5:","overflow guard");
  refuse_import(UNIT("weak-shift"),"OPEN MEM_BYTE_COUNT\n",":14:14:","test all three high bits");
  refuse_import(UNIT("bad-size"),"OPEN MEM_BYTE_COUNT\n",":15:39:","stride");
  refuse_import(UNIT("bad-release"),"OPEN MEM_RELEASE\n",":18:23:","allocation base");
  refuse_import(UNIT("before-copy"),"OPEN MEM_UNINITIALIZED\n",":17:9:","raw storage");
  refuse_import(SRC "copy.c",SRC "alias.spec","OPEN MEM_SEPARATION\n",":3:5:","contract");
  refuse_import(SRC "copy.c",SRC "shared.spec","OPEN MEM_WRITE\n",":3:5:","contract");
  refuse_import(SRC "sum.c",SRC "raw.spec","OPEN MEM_READ\n",":3:5:","contract");
  refuse_import(SRC "sum.c",SRC "location.spec","OPEN MEM_LOOP_SITE\n",":4:12:","contract");
  refuse_import(SRC "sum.c",SRC "frame.spec","OPEN MEM_FRAME\n",":4:12:","contract");
  refuse_import(SRC "sum.c",SRC "gap.spec","OPEN MEM_VARIANT\n",":4:12:","contract");
  refuse_import(SRC "client.c",SRC "misaligned.spec","OPEN MEM_ALIGNMENT\n",":11:1:","contract");
  refuse_import(SRC "client.c",SRC "escape.spec","OPEN MEM_ESCAPE\n",":13:5:","contract");
  size_t elen=load(SRC "end.spec",bytes,sizeof bytes);
  memcpy(bytes+elen,"extra\n",6);
  save(temporary,bytes,elen+6);
  FLOW(1,"mem-import",SRC "end.c",temporary,NULL);
  CHECK(!strcmp(out,"UNSUPPORTED C_MEMORY_SPEC\n"));
  DIAG("incomplete or surplus annotation");
  CLI(1,"mem-goal",COPY,"clientSuccess");
  HAS("UNSUPPORTED C_CLAIM");
  CLI(1,"mem-eval",SUM,"sum_words","2","7");
  HAS("UNSUPPORTED C_ARGUMENT"); DIAG("C_ARGUMENT: sum_words:"); DIAG("expected n source words");
  CLI(1,"mem-eval",COPY,"copy_words","0","4");
  HAS("UNSUPPORTED C_ARGUMENT"); DIAG("expected n source words");
  CLI(1,"mem-eval",END,"end_words","2305843009213693952");
  HAS("OPEN MEM_BYTE_COUNT"); DIAG("span exceeds size_t");
  CLI(1,"mem-eval",END,"end_words","2305843009213693952","99");
  HAS("UNSUPPORTED C_ARGUMENT"); DIAG("expected length only");
  CLI(1,"mem-eval",CLIENT,"copy_client","1","1");
  HAS("UNSUPPORTED C_ARGUMENT"); DIAG("expected source words only on allocation success");
  CLI(1,"mem-eval",CLIENT,"copy_client","1","2");
  HAS("UNSUPPORTED C_ARGUMENT"); DIAG("allocation choice must be a bit");
  CLI(1,"mem-eval",CLIENT,"release_words","0");
  HAS("UNSUPPORTED C_ARGUMENT"); DIAG("C_ARGUMENT: release_words:"); DIAG("external prototype");
  CLI(1,"mem-eval",CLIENT,"release_words");
  HAS("UNSUPPORTED C_ARGUMENT"); DIAG("C_ARGUMENT: release_words:"); DIAG("external prototype");
  CLI(1,"mem-eval",CLIENT,"reserve_words");
  HAS("UNSUPPORTED C_ARGUMENT"); DIAG("C_ARGUMENT: reserve_words:"); DIAG("external prototype");
}

static void records(void) {
  load(BUILD "provenanceLaw.record",bytes,sizeof bytes);
  CHECK(strstr(bytes,"dependency statement attached ") &&
        strstr(bytes,"dependency proof equalComplete "));
  load(BUILD "shareLaw.record",bytes,sizeof bytes);
  CHECK(strstr(bytes,"dependency statement MayWrite ") &&
        strstr(bytes,"dependency statement MayRead "));
  load(BUILD "clientSuccess.record",bytes,sizeof bytes);
  CHECK(strstr(bytes,"declaration reserve_words bytes="));
  CHECK(strstr(bytes,"declaration release_words bytes="));
  CHECK(!strstr(bytes,"definition reserve_words bytes="));
  CHECK(!strstr(bytes,"definition release_words bytes="));
  CHECK(strstr(bytes,"E sequential wrapper contract"));
  CHECK(strstr(bytes,"input clientExample"));
  CHECK(strstr(bytes,"when=n>0"));
  CHECK(strstr(bytes,"when=reserve-success"));
  CHECK(strstr(bytes,"dependency statement untouched "));
  static const char *const header_keys[]={"source ","annotations ","submission "};
  size_t clen=load(BUILD "clientSuccess.record",bytes,sizeof bytes);
  for (unsigned i=0;i<SIZE(header_keys);i++) {
    char *p=strstr(bytes,header_keys[i]);
    CHECK(p);
    p+=strlen(header_keys[i]);
    CHECK(*p);
    char was=*p;
    *p=was=='a' ? 'b' : 'a';
    save(temporary,bytes,clen);
    *p=was;
    FLOW(1,"mem-replay",SRC "client.c",SRC "client.spec","--expect",PIN "clientSuccess.goal",
         "--offline",temporary);
    HAS("INVALID STALE"); DIAG("steps=0 ");
  }
  static const char *const success[]={
    "heap-load ", "heap-store ", "separate dst src ", "success=fresh-", "base=dst live=",
    "call reserve_words ", "call release_words ", "guard=n>0,", "key=spent",
    "declaration reserve_words ", "E sequential wrapper ", "def clientExample ",
    "def copyTest ", "def copyStep ", "def clientRoute ", "def clientSuccess ",
    "dependency statement wellFounded ", "dependency proof regionCall ",
    "dependency proof copyLaw ", "dependency proof exactBytes ", "dependency proof releaseLaw "
  };
  static const char *const failure[]={
    "allocator reserve_words ", "null=return", "def failedReserve ", "def failedClient ",
    "def failureRoute ", "def clientFailure "
  };
  replay_tests(&claims[21],success,SIZE(success));
  replay_tests(&claims[20],failure,SIZE(failure));
  CLI(1,"mem-replay",CLIENT,"--expect",PIN "clientSuccess.goal","--offline",
      BUILD "clientFailure.record");
  HAS("INVALID STALE"); DIAG("steps=0 ");
  CLI(1,"mem-replay",CLIENT,"--expect",PIN "clientFailure.goal","--offline",
      BUILD "clientSuccess.record");
  HAS("INVALID STALE"); DIAG("steps=0 ");
  refused_term(BUILD "wordsLaw.lang",SRC "bad-sum.lang","TYPE_REFL: nullLoad:");
  DIAG("bit 0 vs bit 1");
  refused_term(BUILD "copyLaw.lang",SRC "bad-alias.lang","TYPE_MISMATCH: aliasSeparate:");
  DIAG("bit 1 vs bit 0");
  static const struct { const char *base, *name, *decl, *why; } mutations[]={
    {"provenanceLaw","past","TYPE_REFL: takeEnd:","bit 0 vs bit 1"},
    {"provenanceLaw","null","TYPE_REFL: liveNull:","bit 0 vs bit 1"},
    {"provenanceLaw","reuse","TYPE_REFL: reuseOld:","bit 0 vs bit 1"},
    {"provenanceLaw","attach","TYPE_REFL: attachStale:","bit 0 vs bit 1"},
    {"provenanceLaw","retired","TYPE_REFL: attachDead:","bit 0 vs bit 1"},
    {"copyLaw","raw","TYPE_REFL: readRaw:","bit 0 vs bit 1"},
    {"copyLaw","shared","TYPE_REFL: sharedWrite:","bit 0 vs bit 1"},
    {"copyLaw","copy","TYPE_REFL: skipsWrite:","bit 1 vs bit 0"},
    {"copyLaw","cell","TYPE_REFL: writeUninitialized:","bit 1 vs bit 0"},
    {"copyLaw","permit","TYPE_REFL: readBorrowWrites:","bit 0 vs bit 1"},
    {"exactBytes","overflow","TYPE_REFL: maxAllocation:","bit 1 vs bit 0"},
    {"exactBytes","bytes","TYPE_REFL: wrongScale:","bit 0 vs bit 1"},
    {"exactBytes","free","TYPE_REFL: freeAgain:","bit 0 vs bit 1"},
    {"exactBytes","failure","TYPE_REFL: failedSuccess:","bit 0 vs bit 1"},
    {"exactBytes","leak","TYPE_REFL: stillOwned:","bit 0 vs bit 1"},
    {"exactBytes","history","TYPE_REFL: recycled:","bit 1 vs bit 0"},
    {"clientSuccess","post-history","PATH_BOUNDARY: wipedHistory:","bit 1 vs bit 0"}
  };
  for (unsigned i=0;i<SIZE(mutations);i++) {
    char base[80], path[80];
    snprintf(base,sizeof base,BUILD "%s.lang",mutations[i].base);
    snprintf(path,sizeof path,SRC "bad-%s.lang",mutations[i].name);
    refused_term(base,path,mutations[i].decl);
    DIAG(mutations[i].why);
  }
}

static void transactions(void) {
  char a[65],b[65],c[65],d[65],e[65],key[65];
  char caller[180],alt_goal[180],copied[180],exported[180];
  snprintf(caller,sizeof caller,"%s/caller.lang",dir);
  snprintf(alt_goal,sizeof alt_goal,"%s/alt.goal",dir);
  snprintf(copied,sizeof copied,"%s/export.db",dir);
  snprintf(exported,sizeof exported,"%s/exported.record",dir);
  CLI(0,DB,"init");
  root(a);
  CLI(0,DB,"mem-add",a,CLIENT,"--expect",PIN "clientSuccess.goal");
  root(b);
  CHECK(strcmp(a,b));
  CLI(0,DB,"query",b,"c-record","clientSuccess");
  load(BUILD "clientSuccess.record",bytes,sizeof bytes);
  CHECK(!strcmp(bytes,out));
  CLI(1,DB,"mem-update",b,SRC "leak.c","--spec",SRC "leak.spec",
      "--expect",PIN "clientSuccess.goal");
  DIAG("MEM_CLEANUP");
  fault_key(key);
  unchanged(b);
  CLI(0,DB,"query",b,"obligation",key);
  HAS("site=18:5");
  CLI(1,DB,"mem-update",b,SRC "client.c","--spec",SRC "misaligned.spec",
      "--expect",PIN "clientSuccess.goal");
  DIAG("MEM_ALIGNMENT");
  unchanged(b);
  CLI(0,DB,"query",b,"c-record","clientSuccess");
  CHECK(!strcmp(bytes,out));
  const char *consumer=
    "def usesClient : (h : Heap) -> (used : History) -> (d s : Key) -> (n : U64) -> "
    "(ok : ClientInputs h used d s n) -> (frame : U64) -> Separate (first d) frame -> "
    "ByteCheck n := fun h used d s n ok frame apart => "
    "witness (clientSuccess h used d s n ok frame apart)\n";
  save(caller,consumer,strlen(consumer));
  CLI(0,DB,"add",b,caller);
  root(c);
  CHECK(strcmp(b,c));
  CLI(0,"mem-goal",SRC "client-alt.c","--spec",SRC "client-alt.spec","clientSuccess");
  save(alt_goal,out,strlen(out));
  CLI(0,DB,"mem-update",c,SRC "client-alt.c","--spec",SRC "client-alt.spec",
      "--expect",alt_goal,"--repair",caller);
  root(d);
  CHECK(strcmp(c,d));
  CLI(0,DB,"query",b,"c-record","clientSuccess");
  CHECK(!strcmp(bytes,out));
  CLI(0,DB,"query",d,"c-record","clientSuccess");
  CHECK(strcmp(bytes,out));
  strcpy(other,out);
  CLI(0,DB,"rename",d,"clientSuccess","clientReport");
  root(e);
  CHECK(strcmp(d,e));
  CLI(0,DB,"export",e,copied);
  CLI(0,"--db",copied,"query",e,"c-record","clientReport");
  CHECK(!strcmp(out,other));
  save(exported,out,strlen(out));
  CLI(0,"mem-replay",SRC "client-alt.c","--spec",SRC "client-alt.spec",
      "--expect",alt_goal,"--offline",exported);
  HAS("PROVED clientSuccess"); DIAG("search=0");
  unchanged(e);
}

int main(void) {
  begin();
  corpus(claims,SIZE(claims));
  models(claims,SIZE(claims),82);
  refusals();
  records();
  transactions();
  finish();
  return 0;
}
