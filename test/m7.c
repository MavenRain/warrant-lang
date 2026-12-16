#define STAGE "m7"
#define C11_TESTS
#include "memory.h"

#define CONST(f,anchor) {SRC f ".c",NULL,"constantLaw",f,anchor}
#define SCAN SRC "scan.c"
#define PROPOSAL "--cert",SRC "scan.cert"
#define GOAL "--expect",PIN "scan.goal"

static const Subject cases[]={
  CONST("signed","token=% type=int"),
  CONST("alignment","token=_Alignof type=unsigned-long"),
  CONST("conversion","token=( type=uint8_t"),
  CONST("generic","selection control=13 type=int chosen=0 node=15"),
  CONST("independent","token=/ type=int"),
  {SRC "selected.c",SRC "selected.spec","selectedPrefixes","selectedPrefixes","on-success "},
  {SCAN,NULL,"scanCorrect","scan","uint64_t initial=max+1"},
  {SRC "scan-reversed.c",NULL,"scanCorrect","reversed","initialized=y,x"}
};
static const Subject certified[]={
  {SCAN,SRC "scan.cert","scanCorrect","scanCert","initialized=x,y"},
  {SRC "scan-reversed.c",SRC "scan-reversed.cert","scanCorrect","reversedCert","initial=0"}
};

static void change(const char *path, const char *before, const char *after) {
  size_t n=load(path,bytes,sizeof bytes);
  char *spot=strstr(bytes,before);
  CHECK(spot && !strstr(spot+strlen(before),before));
  size_t offset=(size_t)(spot-bytes),end=offset+strlen(before);
  CHECK(n+strlen(after)<sizeof other);
  memcpy(other,bytes,offset);
  memcpy(other+offset,after,strlen(after));
  memcpy(other+offset+strlen(after),bytes+end,n-end);
  save(temporary,other,n-strlen(before)+strlen(after));
}

static void inputs(void) {
  static const struct { const char *file,*status,*site,*why; } bad[]={
    {"false","INVALID STATIC_ASSERT",":2:18:","false integer constant expression"},
    {"bad-align","INVALID STATIC_ASSERT",":2:35:","false integer constant expression"},
    {"nonconstant","UNSUPPORTED C_EXPRESSION",":2:16:","expected closed integer expression"},
    {"duplicate","INVALID GENERIC_TYPES",":3:57:","duplicate compatible types"},
    {"dead-duplicate","INVALID GENERIC_TYPES",":4:50:","duplicate compatible types"},
    {"bad-default","UNSUPPORTED C_GENERIC",":2:41:","typed association first"},
    {"negative-mixed","UNSUPPORTED C_CONVERSION",":2:32:","require value-preserving usual conversions"},
    {"limit","OPEN CHECK_LIMIT",":10:1:","too many assertions"},
    {"no-match","INVALID GENERIC_MATCH",":2:29:","no matching type and no default"},
    {"ill-typed","UNSUPPORTED C_EXPRESSION",":2:58:","expected closed integer expression"},
    {"bad-call","UNSUPPORTED C_EXPRESSION",":2:58:","expected closed integer expression"},
    {"selected-zero","INVALID ZERO_DIVISOR",":2:48:","division or remainder by zero"},
    {"zero-mod","INVALID ZERO_DIVISOR",":2:31:","division or remainder by zero"},
    {"overflow","INVALID INT_OVERFLOW",":2:40:","result outside converted int range"},
    {"minimum","INVALID DIV_OVERFLOW",":2:47:","quotient of minimum by -1 is unrepresentable"},
    {"modulo","INVALID DIV_OVERFLOW",":2:47:","quotient of minimum by -1 is unrepresentable"},
    {"promotion","INVALID INT_OVERFLOW",":2:45:","result outside converted int range"},
    {"underflow","INVALID INT_OVERFLOW",":2:41:","result outside converted int range"},
    {"negate","INVALID INT_OVERFLOW",":2:29:","result outside converted int range"},
    {"mixed","UNSUPPORTED C_ARITHMETIC",":2:32:","arithmetic requires converted int operands"},
    {"unrepresentable","UNSUPPORTED C_CONVERSION",":2:29:","non-exact wider or signed cast"},
    {"split-string","UNSUPPORTED C_SYNTAX",":2:20:","expected ok, found o"},
    {"split-literal","UNSUPPORTED C_SYNTAX",":2:20:","expected ok, found o"},
    {"bad-message","UNSUPPORTED C_MESSAGE",":2:19:","expected literal message ok"}
  };
  for (unsigned i=0;i<SIZE(bad);i++) {
    char file[128],message[128];
    snprintf(file,sizeof file,SRC "%s.c",bad[i].file);
    snprintf(message,sizeof message,"%s\n",bad[i].status);
    refuse_import(file,NULL,message,bad[i].site,bad[i].why);
    DIAG("bytes=");
  }
  change(SRC "selected.c","uint64_t: emit(x + y)","uint64_t: 1");
  refuse_import(temporary,NULL,"UNSUPPORTED C_CALL\n",":11:12:",
                "both selections must denote calls to emit");
  static const struct { const char *code,*status,*site,*why; } extra[]={
    {"#include <stdint.h>\nint constant(void) { return _Alignof(short); }\n",
     "UNSUPPORTED C_TYPE\n",":2:38:","expected an admitted integer type"},
    {"#include <stdint.h>\nint constant(void) { return 01; }\n",
     "UNSUPPORTED C_LITERAL\n",":2:29:","octal constants excluded"},
    {"#include <stdint.h>\nint constant(void) { return 4294967296u; }\n",
     "UNSUPPORTED C_LITERAL\n",":2:29:","decimal outside admitted range"},
    {"#include <stdint.h>\nint constant(void) { return 1ull; }\n",
     "UNSUPPORTED C_LITERAL\n",":2:29:","require int or unsigned int decimal"},
    {"#include <stdint.h>\nint constant(void) { return _Generic(0, int: 1, unsigned int: 2, uint64_t: 3); }\n",
     "UNSUPPORTED C_GENERIC\n",":2:66:","at most two typed associations"},
    {"#include <stdint.h>\nint constant(void) { return -(1u); }\n",
     "UNSUPPORTED C_ARITHMETIC\n",":2:29:","unary operation must promote to int"},
    {"#include <stdint.h>\nint constant(void) { return 2147483648u; }\n",
     "UNSUPPORTED C_CONVERSION\n",":2:29:","return value does not fit int"},
    {"#include <stdint.h>\nint constant(void) { return (((((((((((((((((((((((((1))))))))))))))))))))))))); }\n",
     "OPEN CHECK_LIMIT\n",":2:53:","expression depth"},
    {"#include <stdint.h>\nint constant(void) { return 1+1+1+1+1+1+1+1+1+1+1+1+1+1+1+1+1+1+1+1+1+1+1+1+1; }\n",
     "OPEN CHECK_LIMIT\n",":2:76:","constant expression size or height"}
  };
  for (unsigned i=0;i<SIZE(extra);i++) {
    save(temporary,extra[i].code,strlen(extra[i].code));
    refuse_import(temporary,NULL,extra[i].status,extra[i].site,extra[i].why);
    DIAG("bytes=");
  }
  refuse_import(SRC "scan-bound.c",NULL,"UNSUPPORTED C_SYNTAX\n",":6:14:","expected <");
  refuse_import(SRC "selected.c",NULL,"OPEN TRACE_CONTRACT\n","bytes=","external contract");
  refuse_import(SCAN,SRC "selected.spec","UNSUPPORTED C_SPEC_BINDING\n","bytes=","mismatched source hash");
  const char *surplus_spec=
    "source 245a3551382b846eb166b7e28008862e550ef8d126518386c3f4d264b6a406dd\n"
    "service write_record returns 0 unchanged or 1 replace record attempts preserve frame\n";
  save(temporary,surplus_spec,strlen(surplus_spec));
  refuse_import(SCAN,temporary,"UNSUPPORTED C_SPEC\n","bytes=","mismatched or surplus annotations");
  refuse_import(SRC "signed.c",SRC "selected.spec","UNSUPPORTED C_SPEC_BINDING\n","bytes=","mismatched source hash");
  CLI(1,"c11-goal",SRC "wrong-selection.c","--spec",SRC "wrong-selection.spec","selectedPrefixes");
  HAS("OPEN TRACE_SELECTION"); DIAG("selected call is not the next prefix");
  CLI(1,"c11-replay",SRC "wrong-selection.c","--spec",SRC "wrong-selection.spec",
      "--expect",PIN "selectedPrefixes.goal","--offline",BUILD "selectedPrefixes.record");
  HAS("INVALID STALE"); DIAG("steps=0 ");
  CLI(1,"c11-goal",SRC "signed.c","scanCorrect");
  HAS("UNSUPPORTED C_CLAIM");
  CLI(1,"c11-suggest",SRC "generic.c");
  HAS("UNSUPPORTED C_PROPOSAL");
  CLI(1,"c11-eval",SCAN,"scan_two","0","18446744073709551616");
  HAS("UNSUPPORTED C_ARGUMENT"); DIAG("C_ARGUMENT: scan_two: test/m7/scan.c:1:1: expected decimal uint64_t");
  CLI(1,"c11-eval",SRC "signed.c","constant","1");
  HAS("UNSUPPORTED C_ARGUMENT"); DIAG("C_ARGUMENT: constant: test/m7/signed.c:1:1: expected no arguments");
  CLI(1,"c11-eval",SRC "selected.c","--spec",SRC "selected.spec","selected","0","0","1","1","2");
  HAS("UNSUPPORTED C_ARGUMENT"); DIAG("C_ARGUMENT: selected: test/m7/selected.c:1:1: wrong strategy");
  CLI(1,"c11-eval",SRC "selected.c","--spec",SRC "selected.spec","other");
  HAS("UNSUPPORTED C_FUNCTION"); DIAG("C_FUNCTION: other: test/m7/selected.c:1:1: expected selected");
  CLI(2,"c11-import",SCAN,"--cert");
  CLI(2,"c11-import",SCAN,PROPOSAL,"--cert",SRC "scan.cert");
  CLI(2,"c11-import",SRC "selected.c","--spec",SRC "selected.spec","--cert",SRC "scan.cert");
  CLI(2,"c11-suggest",SCAN,"--cert",SRC "scan.cert");
  CLI(2,"c11-suggest",SCAN,"--steps");
  CLI(2,"c11-suggest",SCAN,"--steps","abc");
  CLI(2,DB,"c11-add","0000000000000000000000000000000000000000000000000000000000000000",
      SCAN,"--cert");
  CLI(2,DB,"c11-add","0000000000000000000000000000000000000000000000000000000000000000",
      SRC "selected.c","--spec",SRC "selected.spec","--cert",SRC "scan.cert",GOAL);
}

static void claims(void) {
  static const struct { const char *name,*decl,*why; } wrong[]={
    {"align-domain","TYPE_REFL: oddAlignment:","bit 0 vs bit 1"},
    {"alignment","TYPE_REFL: wrongAlignment:","2 vs 4"},
    {"arm-domain","TYPE_REFL: fifthArm:","bit 0 vs bit 1"},
    {"assert","TYPE_REFL: falseAssertion:","bit 0 vs bit 1"},
    {"constant","TYPE_REFL: incorrectValue:","bit 1 vs bit 0"},
    {"conversion","TYPE_REFL: fakeCast:","bit 0 vs bit 1"},
    {"divisor","TYPE_REFL: noDivisor:","bit 0 vs bit 1"},
    {"floor","TYPE_REFL: floorDivision:","bit 0 vs bit 1"},
    {"kind-domain","TYPE_REFL: seventhKind:","bit 0 vs bit 1"},
    {"limits","TYPE_REFL: exceedsInt:","bit 0 vs bit 1"},
    {"min","TYPE_REFL: badQuotient:","bit 0 vs bit 1"},
    {"negative-zero","TYPE_REFL: aliasZero:","bit 0 vs bit 1"},
    {"promotion-overflow","TYPE_REFL: promotedOverflow:","bit 0 vs bit 1"},
    {"rank","TYPE_REFL: omittedPromotion:","0 vs 2"},
    {"remainder","TYPE_REFL: excessive:","bit 0 vs bit 1"},
    {"select","TYPE_REFL: chooseDefault:","bit 0 vs bit 1"},
    {"width","TYPE_REFL: sameWidth:","1 vs 0"}
  };
  for (unsigned i=0;i<SIZE(wrong);i++) {
    char file[128];
    snprintf(file,sizeof file,SRC "bad-%s.lang",wrong[i].name);
    refused_term(BUILD "generic.lang",file,wrong[i].decl);
    DIAG(wrong[i].why);
  }
  refused_term(BUILD "selectedPrefixes.lang",SRC "bad-wrapper.lang","TYPE_REFL: secondWrong:");
  DIAG("bit 0 vs bit 1");
  static const struct { const char *name,*decl,*why; } scan[]={
    {"apart","TYPE_REFL: overlapping:","bit 0 vs bit 1"},
    {"branch","TYPE_REFL: thirdIteration:","bit 0 vs bit 1"},
    {"invariant","TYPE_REFL: forgotSum:","elimBit vs first"},
    {"word","TYPE_REFL: badWrap:","bit 0 vs bit 1"}
  };
  for (unsigned i=0;i<SIZE(scan);i++) {
    char file[128];
    snprintf(file,sizeof file,SRC "bad-%s.lang",scan[i].name);
    refused_term(BUILD "scan.lang",file,scan[i].decl);
    DIAG(scan[i].why);
  }
  static const char *const mutations[][2]={
    {"no need13\n","need13\n"},
    {"no need18\n","need18\n"},
    {"allB need15 (allB","allB (no need15) (allB"},
    {"def value15 : Number := (negZ 7)","def value15 : Number := (posZ 7)"},
    {"def kind13 : IntKind := intT","def kind13 : IntKind := uintT"}
  };
  for (unsigned i=0;i<SIZE(mutations);i++) {
    change(BUILD "generic.lang",mutations[i][0],mutations[i][1]);
    CLI(1,"check",temporary);
    DIAG("TYPE_REFL: verifiedPlan");
  }
  change(BUILD "selectedPrefixes.lang","  sequenceOk (localEmit x) (localEmit (add64 x y))",
                                     "  sequenceOk (localEmit x) (localEmit y)");
  CLI(1,"check",temporary);
  DIAG("TYPE_REFL: selectedCall");
  load(SRC "scan-input.lang",bytes,sizeof bytes);
  load(BUILD "scan.lang",other,sizeof other);
  CHECK(strstr(other,bytes));
}

static void compare_field(const char *tag, int equal) {
  const char *a=strstr(bytes,tag),*b=strstr(other,tag);
  CHECK(a && b);
  a+=strlen(tag);
  b+=strlen(tag);
  CHECK(a[64]=='\n' && b[64]=='\n');
  CHECK((memcmp(a,b,64)==0)==equal);
}

static void certificates(void) {
  CLI(0,"c11-suggest",SCAN);
  load(SRC "scan.cert",bytes,sizeof bytes);
  CHECK(!strcmp(out,bytes));
  for (unsigned i=0;i<SIZE(certified);i++) {
    const Subject *s=&certified[i];
    const char *stem=cases[i+6].stem;
    CLI(0,"c11-suggest",s->source,"--steps","4");
    load(s->spec,bytes,sizeof bytes);
    CHECK(!strcmp(out,bytes));
    check_route(s,stem);
    char file[128];
    snprintf(file,sizeof file,BUILD "%s.record",stem);
    load(file,bytes,sizeof bytes);
    snprintf(file,sizeof file,BUILD "%s.record",s->stem);
    load(file,other,sizeof other);
    compare_field("\ntheorem ",1);
    compare_field("\nstatement scanCorrect ",1);
    compare_field("\nassumptions closed-C7 ",1);
    compare_field("\ndependencies ",0);
    /* Both top-level proof bodies refer to scanDerivation. Its checked
       dependencies distinguish the manual and certified routes. */
    compare_field("\nproof ",1);
  }
  load(BUILD "scanCert.lang",bytes,sizeof bytes);
  CHECK(!strstr(bytes,"completeRun") && !strstr(bytes,"manualRun"));
  const char *inv=strstr(bytes,"def certInvariant ");
  CHECK(inv && strstr(inv,"certWords") && strstr(inv,"certBranches"));
  CLI(1,"c11-replay",SCAN,GOAL,"--offline",BUILD "scanCert.record");
  HAS("INVALID STALE"); DIAG("steps=0 ");
  CLI(1,"c11-replay",SCAN,PROPOSAL,GOAL,"--offline",BUILD "scan.record");
  HAS("INVALID STALE"); DIAG("steps=0 ");
  CLI(1,"c11-goal",SRC "signed.c",PROPOSAL,"constantLaw");
  HAS("INVALID BAD_CERT"); DIAG("expected scan_two source");
  CLI(1,"c11-goal",SRC "scan-reversed.c",PROPOSAL,"scanCorrect");
  HAS("INVALID STALE"); DIAG("test/m7/scan.cert:1:1: certificate source differs");
  CLI(1,"c11-goal",SCAN,"--cert",SRC "short.cert","scanCorrect");
  HAS("INVALID BAD_CERT"); DIAG("test/m7/short.cert:1:1: missing row, bad order or separator");
  static const struct { const char *steps,*phase; } budgets[]={
    {"0","proposal budget before word normalization"},
    {"1","proposal budget before branch simplification"},
    {"2","proposal budget before invariant"},
    {"3","proposal budget before separation"}
  };
  for (unsigned i=0;i<SIZE(budgets);i++) {
    CLI(1,"c11-suggest",SCAN,"--steps",budgets[i].steps);
    CHECK(!strcmp(out,"OPEN CHECK_LIMIT\n"));
    DIAG(budgets[i].phase);
  }
  static const char *const wrong[][3]={
    {"word 012","word 011","certWords"},
    {"branch 11010","branch 11110","certBranches"},
    {"zxy xzy szz","zxy xzx szz","certInvariant"},
    {"apart 01","apart 00","certApart"}
  };
  for (unsigned i=0;i<SIZE(wrong);i++) {
    change(SRC "scan.cert",wrong[i][0],wrong[i][1]);
    CLI(1,"c11-prove",SCAN,"--cert",temporary,GOAL,"-o",BUILD "invalid.record");
    HAS("INVALID TYPE_MISMATCH");
    DIAG(wrong[i][2]);
    CHECK(access(BUILD "invalid.record",F_OK)<0 && errno==ENOENT);
  }
  change(SRC "scan.cert","word 012","word 013");
  CLI(1,"c11-import",SCAN,"--cert",temporary);
  HAS("INVALID BAD_CERT"); DIAG(temporary); DIAG("unknown certificate atom");
  save(temporary,"source 245",10);
  CLI(1,"c11-import",SCAN,"--cert",temporary);
  HAS("INVALID BAD_CERT"); DIAG(temporary); DIAG("unknown certificate atom");
  change(SRC "scan.cert","245a3551","245A3551");
  CLI(1,"c11-import",SCAN,"--cert",temporary);
  HAS("INVALID BAD_CERT"); DIAG(temporary); DIAG("unknown certificate atom");
  change(SRC "scan.cert","word 012","word 012\ndef forged : Bit := b0");
  CLI(1,"c11-import",SCAN,"--cert",temporary);
  HAS("INVALID BAD_CERT"); DIAG(temporary); DIAG("missing row, bad order or separator");
  change(SRC "scan.cert","apart 01","apart 01\nextra");
  CLI(1,"c11-import",SCAN,"--cert",temporary);
  HAS("INVALID BAD_CERT"); DIAG(temporary); DIAG("trailing proposal bytes");
  save(temporary,"",0);
  CLI(1,"c11-import",SCAN,"--cert",temporary);
  HAS("INVALID BAD_CERT"); DIAG(temporary); DIAG("empty or binary certificate");
  size_t n=load(SRC "scan.cert",bytes,sizeof bytes);
  save(temporary,bytes,n+1);
  CLI(1,"c11-import",SCAN,"--cert",temporary);
  HAS("INVALID BAD_CERT"); DIAG(temporary); DIAG("empty or binary certificate");
}

static void check_headers(const Subject *s, const char *statement) {
  static const char *const header_keys[]={"source ","annotations ","submission "};
  char file[192],goal[192];
  snprintf(file,sizeof file,BUILD "%s.record",s->stem);
  snprintf(goal,sizeof goal,PIN "%s.goal",statement);
  size_t len=load(file,bytes,sizeof bytes);
  for (unsigned i=0;i<SIZE(header_keys);i++) {
    char *p=strstr(bytes,header_keys[i]);
    CHECK(p);
    p+=strlen(header_keys[i]);
    CHECK(*p);
    char was=*p;
    *p=was=='a' ? 'b' : 'a';
    save(temporary,bytes,len);
    *p=was;
    FLOW(1,"c11-replay",s->source,s->spec,"--expect",goal,"--offline",temporary);
    HAS("INVALID STALE"); DIAG("steps=0 ");
  }
}

static void records(void) {
  static const char *const fields[]={
    "source ","annotations ","submission ","assumptions closed-C7 ","theorem ","proof ",
    "dependencies ","binding ","semantic-rules ","E sequential","O termination",
    "def sourceChecks ","selection control=","def constantLaw "
  };
  static const char *const selected_fields[]={
    "source ","annotations ","submission ","service write_record ",
    "def sourceSelected ","def selectedPrefixes "
  };
  static const char *const scan_fields[]={
    "source ","annotations ","submission ","def sourceIndex ",
    "def scanDerivation ","def scanCorrect "
  };
  static const char *const cert_fields[]={
    "source ","annotations ","submission ","def certWords ","def certBranches ",
    "def certInvariant ","def certApart ","def scanDerivation ","def scanCorrect "
  };
  check_headers(&cases[3],"generic");
  check_headers(&cases[5],"selectedPrefixes");
  check_headers(&cases[6],"scan");
  check_headers(&certified[0],"scan");
  replay_tests(&cases[3],fields,SIZE(fields));
  replay_tests(&cases[5],selected_fields,SIZE(selected_fields));
  replay_tests(&cases[6],scan_fields,SIZE(scan_fields));
  replay_route(&certified[0],"scan",cert_fields,SIZE(cert_fields));
  CLI(1,"c11-replay",SRC "signed.c","--expect",PIN "generic.goal",
      "--offline",BUILD "signed.record");
  HAS("INVALID STALE"); DIAG("steps=0 ");
  CLI(1,"trace-replay",SCAN,GOAL,"--offline",BUILD "scan.record");
  HAS("INVALID STALE"); DIAG("steps=0 ");
}

static void transactions(void) {
  char a[65],b[65],c[65],d[65],key[65],copy[192];
  char db2[192],db3[192],caller[192],repaired[192],alt_c[192],alt_spec[192],alt_goal[192];
  snprintf(copy,sizeof copy,"%s/copy.db",dir);
  snprintf(db2,sizeof db2,"%s/repair.db",dir);
  snprintf(db3,sizeof db3,"%s/selected.db",dir);
  snprintf(caller,sizeof caller,"%s/caller.lang",dir);
  snprintf(repaired,sizeof repaired,"%s/repaired.lang",dir);
  snprintf(alt_c,sizeof alt_c,"%s/selected-v2.c",dir);
  snprintf(alt_spec,sizeof alt_spec,"%s/selected-v2.spec",dir);
  snprintf(alt_goal,sizeof alt_goal,"%s/selected-v2.goal",dir);
  CLI(0,DB,"init");
  root(a);
  CLI(0,DB,"c11-add",a,SCAN,GOAL);
  root(b);
  CHECK(strcmp(a,b));
  CLI(0,DB,"query",b,"c-record","scanCorrect");
  load(BUILD "scan.record",bytes,sizeof bytes);
  CHECK(!strcmp(out,bytes));
  CLI(1,DB,"c11-update",b,SCAN,"--cert",SRC "bad-proof.cert",GOAL);
  DIAG("TYPE_MISMATCH");
  fault_key(key);
  unchanged(b);
  CLI(0,DB,"query",b,"obligation",key);
  HAS("TYPE_MISMATCH");
  CLI(0,DB,"c11-update",b,SCAN,PROPOSAL,GOAL);
  root(c);
  CHECK(strcmp(b,c));
  CLI(0,DB,"query",b,"c-record","scanCorrect");
  CHECK(!strcmp(out,bytes));
  CLI(0,DB,"query",c,"c-record","scanCorrect");
  load(BUILD "scanCert.record",other,sizeof other);
  CHECK(!strcmp(out,other));
  CLI(1,DB,"c11-update",c,SCAN,GOAL);
  DIAG("REPAIR_REQUIRED"); DIAG("missing member of the C submission");
  unchanged(c);
  CLI(0,DB,"rename",c,"scanCorrect","arraySum");
  root(d);
  CHECK(strcmp(c,d));
  CLI(0,DB,"export",d,copy);
  CLI(0,"--db",copy,"query",d,"c-record","arraySum");
  CHECK(!strcmp(out,other));
  save(temporary,out,strlen(out));
  CLI(0,"c11-replay",SCAN,PROPOSAL,GOAL,"--offline",temporary);
  HAS("PROVED scanCorrect"); DIAG("search=0");
  unchanged(d);

  /* Caller dependency repair across scan.c -> scan-reversed.c. */
  CLI(0,"--db",db2,"init");
  CLI(0,"--db",db2,"root");
  CHECK(strlen(out)==65);
  memcpy(a,out,64);
  a[64]=0;
  CLI(0,"--db",db2,"c11-add",a,SCAN,GOAL);
  CLI(0,"--db",db2,"root");
  memcpy(b,out,64);
  b[64]=0;
  CHECK(strcmp(a,b));
  const char *scan_caller=
    "def usesScan : (x y : U64) -> Path ScanEvidence "
    "(observations (add64 max64 one64) x y) (requirements x y) := scanCorrect\n";
  const char *rev_caller=
    "def usesScan : (x y : U64) -> Path ScanEvidence "
    "(observations zero64 y x) (requirements y x) := scanCorrect\n";
  save(caller,scan_caller,strlen(scan_caller));
  save(repaired,rev_caller,strlen(rev_caller));
  CLI(0,"--db",db2,"add",b,caller);
  CLI(0,"--db",db2,"root");
  memcpy(c,out,64);
  c[64]=0;
  CHECK(strcmp(b,c));
  CLI(1,"--db",db2,"c11-update",c,SRC "scan-reversed.c","--expect",PIN "reversed.goal");
  DIAG("REPAIR_REQUIRED: usesScan"); DIAG("an input type changed");
  CLI(0,"--db",db2,"root");
  CHECK(!strncmp(out,c,64));
  CLI(0,"--db",db2,"c11-update",c,SRC "scan-reversed.c","--expect",PIN "reversed.goal",
      "--repair",repaired);
  CLI(0,"--db",db2,"root");
  memcpy(d,out,64);
  d[64]=0;
  CHECK(strcmp(c,d));
  CLI(0,"--db",db2,"query",b,"c-record","scanCorrect");
  CHECK(!strcmp(out,bytes));
  CLI(0,"--db",db2,"query",d,"c-record","scanCorrect");
  load(BUILD "reversed.record",other,sizeof other);
  CHECK(!strcmp(out,other));

  /* c11-add and c11-update with --spec on selected.c. */
  CLI(0,"--db",db3,"init");
  CLI(0,"--db",db3,"root");
  memcpy(a,out,64);
  a[64]=0;
  CLI(0,"--db",db3,"c11-add",a,SRC "selected.c","--spec",SRC "selected.spec",
      "--expect",PIN "selectedPrefixes.goal");
  CLI(0,"--db",db3,"root");
  memcpy(b,out,64);
  b[64]=0;
  CHECK(strcmp(a,b));
  CLI(0,"--db",db3,"query",b,"c-record","selectedPrefixes");
  load(BUILD "selectedPrefixes.record",bytes,sizeof bytes);
  CHECK(!strcmp(out,bytes));
  size_t sn=load(SRC "selected.c",other,sizeof other);
  const char *tag="/* revised */\n";
  CHECK(sn+strlen(tag)<sizeof other);
  memcpy(other+sn,tag,strlen(tag));
  save(alt_c,other,sn+strlen(tag));
  const char *spec_v2=
    "source c9ebe7cd763614f6ef6e12d2b24d80509e55bb5e6de5c8f545b93592ef7ddaf7\n"
    "service write_record returns 0 unchanged or 1 replace record attempts preserve frame\n";
  save(alt_spec,spec_v2,strlen(spec_v2));
  CLI(0,"c11-goal",alt_c,"--spec",alt_spec,"selectedPrefixes");
  save(alt_goal,out,strlen(out));
  CLI(0,"--db",db3,"c11-update",b,alt_c,"--spec",alt_spec,"--expect",alt_goal);
  CLI(0,"--db",db3,"root");
  memcpy(c,out,64);
  c[64]=0;
  CHECK(strcmp(b,c));
  CLI(0,"--db",db3,"query",b,"c-record","selectedPrefixes");
  CHECK(!strcmp(out,bytes));
  CLI(0,"--db",db3,"query",c,"c-record","selectedPrefixes");
  CHECK(strcmp(out,bytes));
  save(temporary,out,strlen(out));
  CLI(0,"c11-replay",alt_c,"--spec",alt_spec,"--expect",alt_goal,"--offline",temporary);
  HAS("PROVED selectedPrefixes"); DIAG("search=0");
}

int main(void) {
  begin();
  corpus(cases,SIZE(cases));
  inputs();
  claims();
  certificates();
  records();
  transactions();
  models(cases,SIZE(cases),180);
  CHECK(proofs==SIZE(cases));
  printf("m7 checked %u additional certificate routes\n",(unsigned)SIZE(certified));
  finish();
  return 0;
}
