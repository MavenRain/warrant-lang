#define MAIN_GOAL GOALS "carryLaw.goal"
#define MAIN_REC M1 "carryLaw.record"
#define MUTANT FIX "bad-source.c"
#define REBOUND FIX "rebound.c"
#define RESPELLED FIX "respelled.c"

struct target { const char *name,*file,*stem; int refutation; };
static const struct target goals[]={
  {"carryLaw",CARRY,"carryLaw",0},
  {"canonicalFlags",CARRY,"canonicalFlags",0},
  {"carryEquivalent",CARRY,"carryEquivalent",0},
  {"boundaryLaw",CARRY,"boundaryLaw",0},
  {"helperLaw",FIX "helpers.c","helperLaw",0},
  {"zeroWitness",MUTANT,"zeroWitness",1},
  {"carryLaw",RESPELLED,"respelled",0},
  {"carryLaw",REBOUND,"rebound",0}
};

static char data[4194305], other[4194305];

static void same_file(const char *path) {
  size_t n=load(path,data,sizeof data);
  CHECK(n==strlen(out) && !memcmp(data,out,n));
}

static void expected_goal(const struct target *t) {
  char path[128];
  snprintf(path,sizeof path,GOALS "%s.goal",t->stem);
  RUN(0,"c-goal",t->file,t->name);
  CHECK(!strncmp(out,t->name,strlen(t->name)) && out[strlen(t->name)]==' ');
  CHECK(strspn(out+strlen(t->name)+1,"0123456789abcdef")==64);
  CHECK(strlen(out)==strlen(t->name)+66);
  same_file(path);
}

static void round_trip(const struct target *t) {
  char goal[128], record[128], terms[128], identity[128], answer[1024];
  snprintf(goal,sizeof goal,GOALS "%s.goal",t->stem);
  snprintf(record,sizeof record,M1 "%s.record",t->stem);
  snprintf(terms,sizeof terms,M1 "%s.lang",t->stem);
  snprintf(identity,sizeof identity,M1 "%s.identity",t->stem);
  RUN(0,"c-terms",t->file,t->name);
  HAS("def totalReturn ");
  HAS("def uniqueReturn ");
  HAS("def endpoints64 ");
  HAS("def ties64 ");
  HAS("pack (binaryPlan ");
  HAS("pack (choicePlan ");
  HAS("def exactSum ");
  HAS("def decodedCarry ");
  HAS("def exactDifference ");
  HAS("def decodedAtMost ");
  HAS("def decodedEqual ");
  HAS("def maxDifference ");
  HAS("def narrowLow ");
  HAS("def fullAdderStep ");
  HAS("def node1 ");
  save(terms,out,strlen(out));
  RUN(0,"check",terms);
  CHECK(!strcmp(out,"ok\n"));
  RUN(t->refutation,"c-prove",t->file,"--expect",goal,"-o",record);
  DIAG("search=0");
  DIAG("record_bytes=");
  if (t->refutation) {
    HAS("REFUTED carryEquivalent witness=zeroWitness inputs=0,0 outputs=1,0 ");
    CHECK(!strstr(out,"PROVED"));
  } else {
    HAS("PROVED ");
    HAS(t->name);
  }
  HAS(" theorem=");
  HAS(" goal=");
  HAS(" assumptions=");
  HAS(" dependencies=");
  CHECK(strlen(out)<sizeof answer);
  strcpy(answer,out);
  save(identity,out,strlen(out));
  size_t n=load(record,data,sizeof data);
  CHECK(n>0 && !strncmp(data,"warrant-m1 1\n",13));
  CHECK(strstr(data,"profile darwin-arm64-c11 "));
  CHECK(strstr(data,"P darwin-arm64-c11 "));
  CHECK(strstr(data,"H all tuples"));
  CHECK(strstr(data,"E closed expressions"));
  CHECK(strstr(data,"O returned word"));
  CHECK(strstr(data,"inhabited "));
  CHECK(strstr(data,"search=0"));
  CHECK(strstr(data,"manifest profiles/headers.sha256"));
  CHECK(strstr(data,"macros "));
  CHECK(strstr(data,"#define UINT64_MAX "));
  CHECK(strstr(data,"preprocessed "));
  CHECK(strstr(data,"token 0 "));
  CHECK(strstr(data,"binding "));
  CHECK(strstr(data,"module test/kernel/adder.lang"));
  if (!strcmp(t->name,"carryLaw")) {
    CHECK(strstr(data,"\ndependency statement after "));
    CHECK(strstr(data,"\ndependency statement before "));
    CHECK(strstr(data,"\ndependency statement fullAdderStep "));
    CHECK(strstr(data,"\ndependency statement exactSum "));
    CHECK(strstr(data,"\ndependency statement decodedCarry "));
    CHECK(strstr(data,"\ndependency statement carryBit "));
    CHECK(strstr(data,"\ndependency proof comparisons "));
    CHECK(strstr(data,"\ndependency proof both64 "));
  }
  if (!strcmp(t->name,"carryEquivalent")) {
    CHECK(strstr(data,"\ndependency proof carryLaw "));
    CHECK(strstr(data,"\ndependency proof joinProjections "));
    CHECK(strstr(data,"\ndependency proof functionPath2 "));
  }
  if (!strcmp(t->name,"helperLaw")) {
    CHECK(strstr(data,"\ndependency statement nlCarry "));
    CHECK(strstr(data,"\ndependency statement nlEq "));
    CHECK(strstr(data,"\ndependency statement nlLe "));
    CHECK(strstr(data,"\ndependency statement decodedCarry "));
    CHECK(strstr(data,"\ndependency statement decodedAtMost "));
    CHECK(strstr(data,"\ndependency statement decodedEqual "));
    CHECK(strstr(data,"\ndependency statement difference64 "));
    CHECK(strstr(data,"\ndependency statement equalityInput64 "));
    CHECK(strstr(data,"\ndependency statement equalComplete "));
    CHECK(strstr(data,"\ndependency statement equalSound "));
    CHECK(strstr(data,"\ndependency statement eq64 "));
  }
  CHECK(strstr(data,"checked-program "));
  CHECK(strstr(data,"trusted-inputs\n"));
  load(terms,other,sizeof other);
  CHECK(strstr(data,other));
  load(t->file,other,sizeof other);
  CHECK(strstr(data,other));
  RUN(t->refutation,"c-replay",t->file,"--expect",goal,"--offline",record);
  DIAG("search=0");
  CHECK(!strcmp(out,answer));
}

static void records(void) {
  /* No record exists on a clean run when these checks take place. */
  for (size_t i=0;i<COUNT(goals);i++) expected_goal(&goals[i]);
  for (size_t i=0;i<COUNT(goals);i++) round_trip(&goals[i]);
}
