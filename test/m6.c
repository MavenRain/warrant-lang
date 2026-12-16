#define STAGE "m6"
#define TRACE_TESTS
#include "memory.h"

#define ITEM(file,name,anchor) {SRC file ".c",SRC file ".spec",#name,#name,anchor}
#define PROGRAM SRC "prefix.c","--spec",SRC "prefix.spec"
#define EXPECT "--expect",PIN "emitEquivalent.goal"
static const Subject cases[]={
  ITEM("prefix",emitEquivalent,"guard uint64_t == converted 0u"),
  ITEM("read",probeLaw,"service read_flag returns"),
  {SRC "empty.c",NULL,"silentContrast","silentContrast","silent back edge"},
  ITEM("swap",swappedWitness,"call write_record argument=(add64 x y)"),
  ITEM("duplicate",duplicateWitness,"call write_record argument=x"),
  ITEM("continue",continueWitness,"failure=call then return 0"),
  ITEM("prefix",emitExamples,"service write_record returns")
};

static void refusals(void) {
  refuse_import(SRC "bad-spin.c",NULL,"UNSUPPORTED C_SYNTAX\n",":4:12:","expected 1u");
  refuse_import(SRC "bad-state.c",NULL,"UNSUPPORTED C_SYNTAX\n",":4:26:","expected )");
  refuse_import(SRC "prefix.c",NULL,"OPEN TRACE_CONTRACT\n","bytes=","external contract");
  refuse_import(SRC "prefix.c",SRC "read.spec","UNSUPPORTED C_SPEC_BINDING\n",
                ":2:1:","mismatched source hash");
  size_t n=load(SRC "prefix.spec",bytes,sizeof bytes);
  char *old=strstr(bytes,"unchanged");
  CHECK(old);
  *old='x';
  save(temporary,bytes,n);
  refuse_import(SRC "prefix.c",temporary,"UNSUPPORTED C_SPEC\n","bytes=","annotations");
  *old='u';
  bytes[n]='\n';
  save(temporary,bytes,n+1);
  refuse_import(SRC "prefix.c",temporary,"UNSUPPORTED C_SPEC\n","bytes=","annotations");
  CLI(1,"trace-goal",PROGRAM,"swappedWitness");
  HAS("UNSUPPORTED C_CLAIM");
  CLI(1,"trace-eval",PROGRAM,"helper","1","1","1","1","2");
  HAS("UNSUPPORTED C_ARGUMENT"); DIAG("C_ARGUMENT: helper: test/m6/prefix.c:1:1: wrong strategy");
  CLI(1,"trace-eval",PROGRAM,"helper","1","1","18446744073709551616","1","10");
  HAS("UNSUPPORTED C_ARGUMENT"); DIAG("C_ARGUMENT: helper: test/m6/prefix.c:1:1: expected decimal word");
  CLI(1,"trace-eval",PROGRAM,"other","0","1","1","0","01");
  HAS("UNSUPPORTED C_FUNCTION"); DIAG("C_FUNCTION: other: test/m6/prefix.c:1:1: helper or inlined");
  CLI(1,"trace-eval",PROGRAM,"emit","0","0","1","1");
  HAS("UNSUPPORTED C_FUNCTION"); DIAG("C_FUNCTION: emit: test/m6/prefix.c:1:1: helper or inlined");
  CLI(1,"trace-eval",SRC "empty.c","silent","0");
  HAS("UNSUPPORTED C_ARGUMENT"); DIAG("C_ARGUMENT: silent: test/m6/empty.c:1:1: wrong trace arity");
  CLI(1,"trace-eval",SRC "empty.c","unknown");
  HAS("UNSUPPORTED C_FUNCTION"); DIAG("C_FUNCTION: unknown: test/m6/empty.c:1:1: empty or silent");
  CLI(2,"trace-import",SRC "prefix.c","--spec");
  CLI(2,"trace-import",PROGRAM,"--spec",SRC "prefix.spec");
  CLI(2,"trace-import",SRC "prefix.c","--cert",SRC "prefix.spec");
  CLI(2,DB,"trace-add","0000000000000000000000000000000000000000000000000000000000000000",
      SRC "prefix.c","--spec");
  CLI(2,DB,"trace-add","0000000000000000000000000000000000000000000000000000000000000000",
      SRC "prefix.c","--cert",SRC "prefix.spec",EXPECT);
  for (unsigned i=3;i<=5;i++) {
    const Subject *s=&cases[i];
    FLOW(1,"trace-goal",s->source,s->spec,"emitEquivalent");
    HAS("OPEN TRACE_AGREEMENT");
    char program[128];
    snprintf(program,sizeof program,BUILD "%s.lang",s->stem);
    refused_term(program,"proofs/m6/emit.lang","PATH_BOUNDARY: emitAgreement");
    FLOW(1,"trace-replay",s->source,s->spec,EXPECT,"--offline",BUILD "emitEquivalent.record");
    HAS("INVALID STALE");
  }
  static const struct { const char *name, *decl, *why; } bad[]={
    {"frame","TYPE_REFL: frameChanged:","bit 0 vs bit 1"},
    {"hidden","TYPE_REFL: hiddenFailure:","bit 1 vs bit 0"},
    {"history","TYPE_REFL: collapsed:","bit 0 vs bit 1"},
    {"read","TYPE_REFL: readWrites:","bit 0 vs bit 1"},
    {"read-fail","TYPE_REFL: readFailWrites:","bit 0 vs bit 1"},
    {"write","TYPE_REFL: failedWrite:","bit 0 vs bit 1"},
    {"guard","TYPE_REFL: forgotGuard:","bit 0 vs bit 1"},
    {"cap","TYPE_REFL: lostThird:","bit 0 vs bit 1"},
    {"order","TYPE_REFL: commutes:","bit 0 vs first"},
    {"swap","TYPE_REFL: statusOnly:","bit 0 vs bit 1"},
    {"duplicate","TYPE_REFL: duplicateHidden:","bit 0 vs bit 1"},
    {"continue","TYPE_REFL: continueHidden:","bit 0 vs bit 1"},
    {"second","TYPE_REFL: forgotSecond:","bit 0 vs bit 1"},
    {"silent","TYPE_REFL: sameEmpty:","bit 0 vs bit 1"},
    {"return","TYPE_REFL: confusingFailure:","bit 1 vs bit 0"},
    {"claim","TYPE_REFL: wrongSum:","elimBit vs first"}
  };
  for (unsigned i=0;i<SIZE(bad);i++) {
    char suffix[96];
    snprintf(suffix,sizeof suffix,SRC "bad-%s.lang",bad[i].name);
    refused_term(BUILD "emitEquivalent.lang",suffix,bad[i].decl);
    DIAG(bad[i].why);
  }
  size_t sn=load(BUILD "silentContrast.lang",bytes,sizeof bytes);
  const char *bad_step="\ndef badPrefix : (old f : U64) -> (q : Outcome) -> "
    "Prefix (fun t => returned b1 (second (second t))) (running (start old f)) q -> "
    "Path Outcome q (running (start old f)) := fun old f => "
    "silentInvariant (fun t => returned b1 (second (second t))) (start old f) refl\n";
  CHECK(sn+strlen(bad_step)<sizeof bytes);
  memcpy(bytes+sn,bad_step,strlen(bad_step));
  save(temporary,bytes,sn+strlen(bad_step));
  CLI(1,"check",temporary);
  DIAG("TYPE_REFL: badPrefix:"); DIAG("bit 1 vs bit 0");
}

static void records(void) {
  static const char *const header_keys[]={"source ","annotations ","submission "};
  size_t elen=load(BUILD "emitEquivalent.record",bytes,sizeof bytes);
  for (unsigned i=0;i<SIZE(header_keys);i++) {
    char *p=strstr(bytes,header_keys[i]);
    CHECK(p);
    p+=strlen(header_keys[i]);
    CHECK(*p);
    char was=*p;
    *p=was=='a' ? 'b' : 'a';
    save(temporary,bytes,elen);
    *p=was;
    CLI(1,"trace-replay",PROGRAM,EXPECT,"--offline",temporary);
    HAS("INVALID STALE"); DIAG("steps=0 ");
  }
  static const char *const fields[]={
    "source ","annotations ","submission ","assumptions closed-TR ","theorem ","proof ",
    "dependencies ","binding ","semantic-rules ","E sequential","O ordered",
    "def sourceInline ","service write_record ","def emitEquivalent "
  };
  replay_tests(&cases[0],fields,SIZE(fields));
  CLI(1,"trace-replay",PROGRAM,"--expect",PIN "emitExamples.goal",
      "--offline",BUILD "emitEquivalent.record");
  HAS("INVALID STALE"); DIAG("steps=0 ");
  CLI(1,"mem-replay",PROGRAM,EXPECT,"--offline",BUILD "emitEquivalent.record");
  HAS("INVALID STALE"); DIAG("steps=0 ");
}

static void transactions(void) {
  char a[65],b[65],c[65],d[65],e[65],key[65];
  char caller[192],bad_caller[192],alt_c[192],alt_spec[192],alt_goal[192],copy[192];
  snprintf(caller,sizeof caller,"%s/caller.lang",dir);
  snprintf(bad_caller,sizeof bad_caller,"%s/bad-caller.lang",dir);
  snprintf(alt_c,sizeof alt_c,"%s/prefix-v2.c",dir);
  snprintf(alt_spec,sizeof alt_spec,"%s/prefix-v2.spec",dir);
  snprintf(alt_goal,sizeof alt_goal,"%s/prefix-v2.goal",dir);
  snprintf(copy,sizeof copy,"%s/copy.db",dir);
  CLI(0,DB,"init");
  root(a);
  CLI(0,DB,"trace-add",a,PROGRAM,EXPECT);
  root(b);
  CHECK(strcmp(a,b));
  CLI(0,DB,"query",b,"c-record","emitEquivalent");
  load(BUILD "emitEquivalent.record",bytes,sizeof bytes);
  CHECK(!strcmp(bytes,out));
  CLI(1,DB,"trace-update",b,SRC "continue.c","--spec",SRC "continue.spec",EXPECT);
  DIAG("TRACE_AGREEMENT");
  fault_key(key);
  unchanged(b);
  CLI(0,DB,"query",b,"obligation",key);
  HAS("TRACE_AGREEMENT");
  CLI(1,DB,"trace-update",b,SRC "prefix.c","--spec",SRC "swap.spec",EXPECT);
  DIAG("C_SPEC_BINDING");
  unchanged(b);
  const char *consumer=
    "def usesEmit : (e : Strategy) -> (old f x y : U64) -> "
    "Complete (execute e (sourceHelper x y) (start old f)) := "
    "fun e old f x y => first (second (payload (emitEquivalent e old f x y)))\n";
  save(caller,consumer,strlen(consumer));
  CLI(0,DB,"add",b,caller);
  root(c);
  CHECK(strcmp(b,c));
  size_t pn=load(SRC "prefix.c",other,sizeof other);
  const char *tag="/* revised */\n";
  CHECK(pn+strlen(tag)<sizeof other);
  memcpy(other+pn,tag,strlen(tag));
  save(alt_c,other,pn+strlen(tag));
  const char *spec_v2=
    "source d922384a66aa3b30ac7b7674d90d3a5d18978d941578ec43ef440c4bb7905176\n"
    "service write_record returns 0 unchanged or 1 replace record attempts preserve frame\n";
  save(alt_spec,spec_v2,strlen(spec_v2));
  CLI(0,"trace-goal",alt_c,"--spec",alt_spec,"emitEquivalent");
  save(alt_goal,out,strlen(out));
  const char *broken=
    "def usesEmit : Path Bit b0 b1 := refl\n";
  save(bad_caller,broken,strlen(broken));
  CLI(1,DB,"trace-update",c,alt_c,"--spec",alt_spec,"--expect",alt_goal,"--repair",bad_caller);
  DIAG("TYPE_REFL");
  unchanged(c);
  CLI(0,DB,"trace-update",c,alt_c,"--spec",alt_spec,"--expect",alt_goal,"--repair",caller);
  root(d);
  CHECK(strcmp(c,d));
  CLI(0,DB,"query",b,"c-record","emitEquivalent");
  CHECK(!strcmp(bytes,out));
  CLI(0,DB,"query",d,"c-record","emitEquivalent");
  CHECK(strcmp(bytes,out));
  strcpy(other,out);
  CLI(0,DB,"rename",d,"emitEquivalent","twoWrites");
  root(e);
  CHECK(strcmp(d,e));
  CLI(0,DB,"export",e,copy);
  CLI(0,"--db",copy,"query",e,"c-record","twoWrites");
  CHECK(!strcmp(other,out));
  save(temporary,out,strlen(out));
  CLI(0,"trace-replay",alt_c,"--spec",alt_spec,"--expect",alt_goal,"--offline",temporary);
  HAS("PROVED emitEquivalent"); DIAG("search=0");
  unchanged(e);
}

int main(void) {
  begin();
  corpus(cases,SIZE(cases));
  refusals();
  records();
  transactions();
  models(cases,SIZE(cases),164);
  finish();
  return 0;
}
