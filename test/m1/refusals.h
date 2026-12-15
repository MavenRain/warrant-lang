/* The old proof can still check in isolation. Only a fresh reconstruction
   against the supplied C program and independent goal can certify it. */
static void stale_record(const char *file, const char *pin, const char *record, int early) {
  RUN(1,"c-replay",file,"--expect",pin,"--offline",record);
  CHECK(!strcmp(out,"INVALID STALE\n"));
  DIAG("search=0");
  if (early) DIAG("measured steps=0 conversions=0");
}

static void corruptions(void) {
  static const char *const fields[]={
    "source ","statement ","checker ","inputs ","rules ","prelude ","profile ",
    "limits ","submission ","assumptions ","theorem ","proof ","dependencies ","dependency ",
    "binding ","semantic-rules ","P ","H ","E ","O ","inhabited ","claim ",
    "m1-translation ","manifest profiles/headers.sha256\n","macros ","preprocessed ",
    "token 0 ","definition after ","node 1 ","module test/kernel/adder.lang ",
    "binding after ","checked-program ","def carryLaw ","trusted-inputs\n"
  };
  size_t n=load(MAIN_REC,data,sizeof data);
  for (size_t i=0;i<COUNT(fields);i++) {
    char key[128];
    snprintf(key,sizeof key,"\n%s",fields[i]);
    char *where=strstr(data,key);
    CHECK(where!=NULL);
    where+=strlen(key);
    CHECK(*where);
    fprintf(logfile,"edit %zu %s at %lu\n",i,fields[i],(unsigned long)(where-data));
    char old=*where;
    *where=(old=='a' ? 'b' : 'a');
    save(sample,data,n);
    stale_record(CARRY,MAIN_GOAL,sample,i<9);
    *where=old;
  }
  save(sample,data,0);
  stale_record(CARRY,MAIN_GOAL,sample,1);
  save(sample,data,n-1);
  stale_record(CARRY,MAIN_GOAL,sample,0);
  save(sample,data,n+1);
  stale_record(CARRY,MAIN_GOAL,sample,0);
  save(sample,"carryLaw invalid\n",17);
  stale_record(CARRY,sample,MAIN_REC,1);
  stale_record(MUTANT,MAIN_GOAL,MAIN_REC,1);
  stale_record(REBOUND,MAIN_GOAL,MAIN_REC,1);
  stale_record(RESPELLED,MAIN_GOAL,MAIN_REC,1);
  stale_record(CARRY,GOALS "carryEquivalent.goal",MAIN_REC,1);
  stale_record(CARRY,MAIN_GOAL,M1 "zeroWitness.record",1);
  stale_record(MUTANT,GOALS "zeroWitness.goal",MAIN_REC,1);
  n=load(CARRY,data,sizeof data);
  save(sample,data,n);
  stale_record(sample,MAIN_GOAL,MAIN_REC,1);
  save(sample,"previous",8);
  RUN(1,"c-prove",RESPELLED,"--expect",MAIN_GOAL,"-o",sample);
  HAS("INVALID STALE");
  DIAG("statement differs");
  RUN(1,"c-prove",CARRY,"--expect",MAIN_GOAL,"-o",sample,"--fuel","0");
  HAS("OPEN CHECK_BUDGET");
  RUN(1,"c-replay",CARRY,"--expect",MAIN_GOAL,"--offline",MAIN_REC,"--conversion","0");
  HAS("OPEN CONVERSION_LIMIT");
  RUN(2,"c-replay",CARRY,"--expect",MAIN_GOAL,"--offline",MAIN_REC,"--search","1");
  DIAG("usage:");
  DIAG("c-add | c-update");
  RUN(1,"c-goal",CARRY,"helperLaw");
  HAS("UNSUPPORTED C_SIGNATURE");
  RUN(1,"c-goal",CARRY,"zeroWitness");
  HAS("INVALID STALE");
  RUN(1,"c-goal",CARRY,"notApproved");
  HAS("UNSUPPORTED C_CLAIM");
  RUN(1,"c-goal",FIX "byte.c","carryLaw");
  HAS("UNSUPPORTED C_SIGNATURE");
  RUN(1,"c-prove",CARRY,"--expect",GOALS "zeroWitness.goal","-o",sample);
  HAS("INVALID STALE");
  CHECK(load(sample,data,sizeof data)==8 && !strcmp(data,"previous"));
  RUN(1,"c-prove",CARRY,"--expect",MAIN_GOAL,"-o",sample,"--conversion","0");
  HAS("OPEN CONVERSION_LIMIT");
  CHECK(load(sample,data,sizeof data)==8 && !strcmp(data,"previous"));
}

/* Repair precisely one subterm in the appended declaration. The same
   source must then pass at the same budget, including the two open
   attempts whose byte counterparts check the mismatches directly. */
static const struct control { const char *path,*why,*wrong,*right; } controls[]={
  {FIX "conversion.lang",NULL,NULL,NULL},
  {FIX "bad-conversion.lang","TYPE_REFL: changeLast:","f b1 x","f b0 x"},
  {FIX "bad-common.lang","TYPE_REFL: badShared:","alias b1","alias b0"},
  {FIX "bad-carry.lang","TYPE_MISMATCH: wrongCarry:","zero64","(carryBit a b)"},
  {FIX "bad-order.lang","TYPE_MISMATCH: wrongOrder:","bitXor x x","bitXor x y"},
  {FIX "bad-run.lang","TYPE_REFL: omitted:","fun x => x","fun x => b0"},
  {FIX "bad-rule.lang","TYPE_MISMATCH: differentOperator:","bitOr","bitAnd"},
  {FIX "bad-pick.lang","TYPE_MISMATCH: wrongPick:","Total Bit b1","Total Bit b0"},
  {FIX "bad-digit.lang","TYPE_REFL: badTie:",") b0 := refl",") b1 := refl"},
  {FIX "bad-decoding.lang","TYPE_REFL: droppedCarry:",")) b0 :=", ")) (overflow a b) :="},
  {FIX "bad-radix.lang","TYPE_REFL: badScale:","240 :=","0 :="},
  {FIX "bad-tie.lang","CHECK_BUDGET: tieDiscarded:","a b0)","a c)"},
  {FIX "bad-weight.lang","CHECK_DEPTH: wrongWeight:","base32","base64"}
};

static void proof_controls(void) {
  size_t n=load(M1 "carryLaw.lang",data,sizeof data);
  for (size_t i=0;i<COUNT(controls);i++) {
    const struct control *c=&controls[i];
    size_t m=load(c->path,data+n,sizeof data-n);
    fprintf(logfile,"proof control %s\n",c->path);
    if (c->why) {
      save(sample,data,n+m);
      RUN(1,"check",sample);
      DIAG(c->why);
      char *p=strstr(data+n,c->wrong);
      size_t a=strlen(c->wrong), b=strlen(c->right);
      CHECK(p && !strstr(p+a,c->wrong) && n+m-a+b<sizeof data);
      fprintf(logfile,"repair %s -> %s\n",c->wrong,c->right);
      memmove(p+b,p+a,strlen(p+a)+1);
      memcpy(p,c->right,b);
      m=m-a+b;
    }
    save(sample,data,n+m);
    RUN(0,"check",sample);
    CHECK(!strcmp(out,"ok\n"));
  }
  /* choicePlan demands a schedule and Defined proof only for the chosen arm. */
  const char *dead_arm=
    "\ndef deadArm : Execution U64 := pack (Path Bit b0 b1) (pair (fun q => one64) (fun q => Path Bit b0 b1))\n"
    "def chosenExec : Execution U64 := choicePlan U64 (constantPlan Bit b1) (constantPlan U64 zero64) deadArm\n"
    "def chosenSchedule : Schedule U64 chosenExec := pack b0 b0\n"
    "def chosenReturn : Returns U64 chosenExec chosenSchedule zero64 := pair (pair refl refl) refl\n";
  size_t dm=strlen(dead_arm);
  CHECK(n+dm<sizeof data);
  memcpy(data+n,dead_arm,dm);
  save(sample,data,n+dm);
  RUN(0,"check",sample);
  CHECK(!strcmp(out,"ok\n"));
}
