/* Compare local tools with independent pins and the ordinary CLI. */
#define STAGE "s12"
#include "commands.h"
#include <fcntl.h>

#define MODEL BUILD "checked.lang"
#define PROPOSAL "examples/agent/carry.lang"
#define CARRY "profiles/carry.c"
#define GOAL "kernel/goals/m1/carryLaw.goal"
#define OFFLINE BUILD "proposal.record"
#define TRY(rc,file,dest) CLI(rc,"c-prove",CARRY,"--proof",file,"--expect",GOAL,"-o",dest)
#define PLAY(rc,file,rec) CLI(rc,"c-replay",CARRY,"--proof",file,"--expect",GOAL,"--offline",rec)
#define PINNED "5b42f7856d8bb66faa14eb923e01ade7a682651a2cb889aef8f58c77ad2c0f76"
#define PROFILE "bd297a81fd0d61c44173f5011dc383f8d50bf36d4213a7cc9bd7d701b1cc146c"
#define SOURCE "4f6005ad56436171bc175dbb8a1ad69bcbafb628033300b9b148e2132f54c666"
#define EXAMPLE "examples/agent/step.lang"

static char receipt[512], original[CAP];
static void put(const char *s) { save(temporary,s,strlen(s)); }
static void validate_json(const char *status, int parsed, int typed, int laws);

static void json(const char *path, int rc, const char *status, const char *code,
                 int parsed, int typed, int laws) {
  char expected[192];
  CLI(rc,"check","--json",path);
  CHECK(strchr(out,'\n') && !strchr(out,'\n')[1]);
  HAS("\"schema\":\"warrant-check-v1\"");
  HAS(rc ? "\"ok\":false" : "\"ok\":true");
  snprintf(expected,sizeof expected,"\"status\":\"%s\"",status);
  HAS(expected);
  snprintf(expected,sizeof expected,
           "\"counts\":{\"parsed\":%d,\"typed\":%d,\"laws_discharged\":%d}",
           parsed,typed,laws);
  HAS(expected);
  CHECK(!strstr(out,"\"counts_complete\":false"));
  validate_json(status,parsed,typed,laws);
  if (!code) {
    HAS("\"diagnostics\":[]");
    CHECK(!*err && !strstr(out,"PROVED"));
  } else {
    snprintf(expected,sizeof expected,"\"code\":\"%s\"",code);
    HAS(expected);
    DIAG(code);
    HAS("\"span\":");
    HAS("\"hint\":\"");
    CHECK(!strstr(out,"\"hint\":\"\""));
  }
}

static void counts(void) {
  json(EXAMPLE,0,"CHECKED",NULL,2,2,1);
  json(SRC "conclusions.lang",0,"CHECKED",NULL,6,6,3);
  json("test/kernel/glue.lang",0,"CHECKED",NULL,6,6,3);
  json(SRC "parse.lang",1,"INVALID","PARSE_EXPECT",1,0,0);
  HAS("\"line\":3,\"col\":1,\"end_line\":3,\"end_col\":1");
  json(SRC "progress.lang",1,"INVALID","TYPE_REFL",4,2,1);
  HAS("\"def\":\"wrong\"");
  HAS("\"line\":3,\"col\":31,\"end_line\":3,\"end_col\":35");
  HAS("endpoint");
  json("test/replay/true.lang",0,"CHECKED",NULL,1,1,0);
  json("test/replay/false.lang",0,"CHECKED",NULL,2,2,0);
  put("def P := Path Bit b1 b1\ndef q : P := refl\ndef inferred := q\n"
      "def familyProof : (x : Bit) -> PathP (fun i => Bit) x x := fun x => refl\n"
      "def together : Prod P P := pair q q\ndef unfinished : P := _\n");
  json(temporary,1,"OPEN","MISSING_PROOF",6,5,3);
  put("def x := b1\ndef bad := absent\n");
  json(temporary,1,"INVALID","NAME_UNKNOWN",2,1,0);
  HAS("\"line\":2,\"col\":12,\"end_line\":2,\"end_col\":18");
  put("def x := b1\ndef x := b0\n");
  json(temporary,1,"INVALID","REFUSE_NAME",2,1,0);
  put("def x := b1\ndef never := $\n");
  json(temporary,1,"INVALID","LEX_CHAR",0,0,0);
  HAS("\"line\":2,\"col\":14,\"end_line\":2,\"end_col\":15");
  put("def n := 18446744073709551616\n");
  json(temporary,1,"INVALID","LEX_NAT_RANGE",0,0,0);
  HAS("\"line\":1,\"col\":10,\"end_line\":1,\"end_col\":30");
  save(temporary,"def x := b1\n\0",13);
  json(temporary,1,"INVALID","LEX_CHAR",0,0,0);
  HAS("\"line\":2,\"col\":1,\"end_line\":2,\"end_col\":2");
  put("");
  json(temporary,1,"INVALID","EMPTY",0,0,0);
  json(BUILD "no\"such\\file",2,"ERROR","IO",0,0,0);
  HAS("no\\\"such\\\\file");
  memset(bytes,' ',1048577);
  save(temporary,bytes,1048577);
  json(temporary,1,"UNSUPPORTED","IO_SIZE",0,0,0);
  CLI(2,"check","--json",EXAMPLE,"duplicate");
  CHECK(!*out);
}

static void round_trip(const char *input, const char *goal) {
  CLI(0,"fmt",input);
  CHECK(*out && out[strlen(out)-1]=='\n');
  put(out);
  strcpy(original,out);
  CLI(0,"fmt","--check",temporary);
  CHECK(!*out && !*err);
  CLI(0,"fmt",temporary);
  CHECK(!strcmp(original,out));
  CLI(0,"check",temporary);
  CHECK(!strcmp(out,"ok\n"));
  if (goal) {
    CLI(0,"goal",input,goal);
    strcpy(bytes,out);
    CLI(0,"goal",temporary,goal);
    CHECK(!strcmp(bytes,out));
  }
}

static void formatting(void) {
  CLI(0,"fmt",SRC "layout.lang");
  load(SRC "canonical.lang",bytes,sizeof bytes);
  CHECK(!strcmp(out,bytes));
  CLI(0,"fmt","--check",SRC "canonical.lang");
  CHECK(!*out);
  CLI(1,"fmt","--check",SRC "layout.lang");
  DIAG("FMT_DIFF");
  CHECK(!*out);
  round_trip(EXAMPLE,"bothEnds");
  round_trip(SRC "conclusions.lang",NULL);
  round_trip("test/kernel/paths.lang","varying");
  round_trip("test/kernel/adder.lang","fullAdderStep");
  round_trip("proofs/safe.lang",NULL);
  round_trip("build/r3/contexts.lang","suffixOrder");
  round_trip("build/s11/checked.lang","ligeroView");
  round_trip(MODEL,"pinnedReplay");
  CLI(0,"fmt",SRC "progress.lang");
  put(out);
  CLI(1,"check",temporary);
  DIAG("TYPE_REFL: wrong");
  CLI(0,"fmt","--check",temporary);
  put("def f := fun x => -- keep\n x -- tail\n");
  CLI(0,"fmt",temporary);
  HAS("-- keep");
  HAS("-- tail");
  put(out);
  CLI(0,"fmt","--check",temporary);
  put("def x := 1\naxiom cheat : Bit\n");
  CLI(1,"fmt",temporary);
  CHECK(!*out);
  DIAG("REFUSE_AXIOM");
  CLI(1,"fmt",SRC "parse.lang");
  CHECK(!*out);
  DIAG("PARSE_EXPECT");
  put("def x := b1\n$");
  CLI(1,"fmt","--check",temporary);
  CHECK(!*out);
  DIAG("LEX_CHAR");
  put("def rec f := f\n");
  CLI(1,"fmt",temporary);
  CHECK(!*out);
  DIAG("REFUSE_REC");
  put("family Bogus := test\n");
  CLI(1,"fmt",temporary);
  CHECK(!*out);
  DIAG("REFUSE_DATA");
  CLI(2,"fmt",BUILD "missing.lang");
  CHECK(!*out);
  DIAG("IO");
  FILE *f=fopen(temporary,"wb");
  CHECK(f && fputs("def bad := x",f)>=0);
  for (int i=0;i<50000;i++) CHECK(fputs(" x",f)>=0);
  CHECK(!fclose(f));
  CLI(1,"fmt",temporary);
  DIAG("FMT_DEPTH");
  CHECK(!*out);
  put("def top:=018446744073709551615\r\n-- here \t\r\n");
  CLI(0,"fmt",temporary);
  CHECK(!strcmp(out,"def top := 18446744073709551615\n-- here\n"));
  memset(bytes,'x',1048576);
  memcpy(bytes,"def x:=b1 --",12);
  save(temporary,bytes,1048576);
  CLI(1,"fmt",temporary);
  DIAG("FMT_SIZE");
  CHECK(!*out);
  put("def bad := 18446744073709551616\n");
  CLI(1,"fmt",temporary);
  CHECK(!*out);
  DIAG("LEX_NAT_RANGE");
  put("-- no declarations\n");
  CLI(1,"fmt",temporary);
  DIAG("EMPTY");
  CHECK(!*out);
  CLI(2,"fmt","--check");
  CLI(2,"check","--json");
}

static void models(void) {
  static const char *const names[]={"pinnedReplay","checkedPrefix","firstObligation"};
  static const char *const mutations[][2]={
    {"binding","wrongPeer"},{"progress","countedFailure"},{"answer","lastIssue"}
  };
  FILE *ids=fopen(BUILD "identities","wb");
  CHECK(ids);
  for (size_t i=0;i<SIZE(names);i++) {
    char pin[112], record[112], expected[160];
    snprintf(pin,sizeof pin,PIN "%s.goal",names[i]);
    snprintf(record,sizeof record,BUILD "%s.record",names[i]);
    load(pin,expected,sizeof expected);
    CLI(0,"goal",MODEL,names[i]);
    CHECK(!strcmp(expected,out));
    CLI(0,"prove",MODEL,"--expect",pin,"-o",record);
    HAS("PROVED ");
    CHECK(strlen(out)<sizeof receipt);
    strcpy(receipt,out);
    CLI(0,"replay",MODEL,"--expect",pin,"--offline",record);
    CHECK(!strcmp(out,receipt));
    DIAG("search=0");
    CHECK(fputs(out,ids)>=0);
  }
  CHECK(!fclose(ids));
  size_t n=load(MODEL,bytes,sizeof bytes);
  for (size_t i=0;i<SIZE(mutations);i++) {
    char path[112];
    snprintf(path,sizeof path,SRC "bad-%s.lang",mutations[i][0]);
    size_t add=load(path,bytes+n,sizeof bytes-n);
    save(temporary,bytes,n+add);
    CLI(1,"check",temporary);
    DIAG(mutations[i][1]);
    DIAG(i ? "TYPE_REFL" : "PATH_BOUNDARY");
  }
}

static void proposals(void) {
  CLI(0,"c-goal",CARRY,"carryLaw");
  CHECK(!strcmp(out,"carryLaw " PINNED "\n"));
  TRY(0,PROPOSAL,OFFLINE);
  HAS("PROVED carryLaw theorem=");
  HAS(" goal=" PINNED " ");
  DIAG("search=0");
  CHECK(strlen(out)<sizeof receipt);
  strcpy(receipt,out);
  save(BUILD "proposal.identity",out,strlen(out));
  PLAY(0,PROPOSAL,OFFLINE);
  CHECK(!strcmp(receipt,out));
  DIAG("search=0");
  size_t n=load(OFFLINE,original,sizeof original);
  CHECK(n>200 && strstr(original,"source " SOURCE "\n"));
  CHECK(strstr(original,"profile darwin-arm64-c11 " PROFILE "\n"));
  CHECK(strstr(original,"proposal "));
  CHECK(strstr(original,"fun a b (i : I) => both64 a b @ i"));
  CLI(0,"c-prove",CARRY,"--expect",GOAL,"-o",BUILD "standard.record");
  CHECK(strcmp(out,receipt));
  HAS(" goal=" PINNED " ");
  const char *deps=strstr(receipt," dependencies=");
  CHECK(deps && strstr(out," dependencies="));
  CHECK(!strncmp(out,receipt,(size_t)(deps-receipt)));
  CHECK(strcmp(deps,strstr(out," dependencies=")));
  save(BUILD "standard.identity",out,strlen(out));
  CLI(1,"c-replay",CARRY,"--expect",GOAL,"--offline",OFFLINE);
  HAS("INVALID STALE");
  PLAY(1,PROPOSAL,BUILD "standard.record");
  HAS("INVALID STALE");
  save(temporary,original,n-1);
  PLAY(1,PROPOSAL,temporary);
  HAS("INVALID STALE");
  memcpy(bytes,original,n);
  bytes[n-3]^=1;
  save(temporary,bytes,n);
  PLAY(1,PROPOSAL,temporary);
  HAS("INVALID STALE");
  PLAY(1,SRC "bad-carry.lang",OFFLINE);
  HAS("INVALID STALE");
  TRY(1,SRC "bad-carry.lang",OFFLINE);
  HAS("INVALID TYPE_REFL");
  DIAG("carryLaw");
  DIAG("bad-carry.lang:5:");
  TRY(1,SRC "hole.lang",OFFLINE);
  HAS("OPEN MISSING_PROOF");
  TRY(1,SRC "bad-claim.lang",OFFLINE);
  HAS("INVALID PROPOSAL");
  TRY(1,SRC "other-goal.lang",OFFLINE);
  HAS("INVALID STALE");
  DIAG("statement");
  CLI(1,"c-prove","test/m1/respelled.c","--proof",PROPOSAL,
      "--expect",GOAL,"-o",OFFLINE);
  HAS("INVALID STALE");
  CLI(1,"c-prove",CARRY,"--proof",PROPOSAL,
      "--expect","kernel/goals/m1/carryEquivalent.goal","-o",OFFLINE);
  HAS("INVALID STALE");
  put("carryLaw 0000000000000000000000000000000000000000000000000000000000000000\n");
  CLI(1,"c-prove",CARRY,"--proof",SRC "hole.lang","--expect",temporary,"-o",OFFLINE);
  HAS("INVALID STALE");
  CLI(1,"c-prove",CARRY,"--proof",PROPOSAL,"--expect",GOAL,"-o",OFFLINE,"--fuel","0");
  HAS("OPEN CHECK_BUDGET");
  CLI(2,"c-goal",CARRY,"--proof",PROPOSAL,"carryLaw");
  CLI(2,"c-prove",CARRY,"--proof",PROPOSAL,"--proof",PROPOSAL,"--expect",GOAL,"-o",OFFLINE);
  memset(bytes,' ',32769);
  save(temporary,bytes,32769);
  TRY(1,temporary,OFFLINE);
  CHECK(!strstr(out,"PROVED"));
  put("def carryLaw : Path Bit b0 b0 := refl\n");
  TRY(1,temporary,OFFLINE);
  HAS("INVALID STALE");
  CHECK(load(OFFLINE,bytes,sizeof bytes)==n && !memcmp(bytes,original,n));
  PLAY(0,PROPOSAL,OFFLINE);
  CHECK(!strcmp(receipt,out));
  char run[160], check[160];
  snprintf(run,sizeof run,"%s/replay.run",dir);
  snprintf(check,sizeof check,"%s/check.run",dir);
  CLI(0,"run-goal","-o",run,"c-replay",CARRY,"--proof",PROPOSAL,
      "--expect",GOAL,"--offline",OFFLINE);
  CLI(0,"run-goal","-o",check,"c-prove",CARRY,"--proof",PROPOSAL,
      "--expect",GOAL);
  size_t size=load(run,bytes,sizeof bytes);
  save(BUILD "proposal.run",bytes,size);
  size=load(check,bytes,sizeof bytes);
  save(BUILD "proposal-check.run",bytes,size);
  size_t len=load(PROPOSAL,bytes,sizeof bytes);
  memset(bytes+len,' ',32768-len);
  save(temporary,bytes,32768);
  TRY(0,temporary,BUILD "limit.record");
  PLAY(0,temporary,BUILD "limit.record");
  PLAY(1,PROPOSAL,BUILD "limit.record");
  HAS("INVALID STALE");
  TRY(2,temporary,temporary);
  HAS("ERROR IO");
  CHECK(load(temporary,bytes,sizeof bytes)==32768);
  put("def carryLaw : Path Bit b1 b0 := _\n");
  TRY(1,temporary,OFFLINE);
  HAS("INVALID STALE");
  load(PROPOSAL,bytes,sizeof bytes);
  char *body=strstr(bytes,":= ");
  CHECK(body);
  strcpy(body+3,"fun a b => carryLaw a b\n");
  put(bytes);
  TRY(1,temporary,OFFLINE);
  HAS("UNSUPPORTED REFUSE_REC");
  save(temporary,"\0",1);
  TRY(1,temporary,OFFLINE);
  HAS("INVALID PROPOSAL");
  CHECK(load(OFFLINE,bytes,sizeof bytes)==n && !memcmp(bytes,original,n));
  CLI(1,"c-prove","test/m1/bad-source.c","--expect","kernel/goals/m1/zeroWitness.goal",
      "-o",BUILD "witness.record");
  HAS("REFUTED carryEquivalent witness=zeroWitness inputs=0,0 outputs=1,0 ");
  save(BUILD "witness.identity",out,strlen(out));
}

#include "s12-mcp.h"

int main(void) {
  begin();
  open_reader();
  counts();
  formatting();
  models();
  proposals();
  protocol();
  CHECK(!fclose(logfile));
  clean_dir();
  printf("S12 local gate passed with %u commands\n",commands);
  return 0;
}
