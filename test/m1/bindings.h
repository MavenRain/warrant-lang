#define DB(status,...) RUN(status,"--db",database,__VA_ARGS__)

static void work_counts(unsigned changed, unsigned typed, unsigned reused,
                        unsigned replayed, unsigned proofs) {
  char expected[192];
  snprintf(expected,sizeof expected," bindings=%u typed=%u reused=%u rehashed=%u "
           "replayed=%u tests=0 specs=0 proofs=%u entries=0 ",
           changed,typed,reused,reused,replayed,proofs);
  HAS(expected);
}

static void checked_root(char into[65]) {
  CHECK(!strncmp(out,"root ",5));
  CHECK(strspn(out+5,"0123456789abcdef")==64);
  memcpy(into,out+5,64);
  into[64]=0;
}

static void unaltered(const char *database, const char *root) {
  DB(0,"root");
  CHECK(strlen(out)==65 && !memcmp(out,root,64) && out[64]=='\n');
}

static void repair_renamed(const char *database, const char *base) {
  char renamed[65], fresh[65];
  DB(0,"rename",base,"carryLaw","carryReport");
  work_counts(1,0,0,0,0);
  checked_root(renamed);
  /* Wrong obligation and renamed-collision refusals must name the offending binding. */
  DB(1,"c-update",renamed,CARRY,"--expect",GOALS "carryEquivalent.goal");
  DIAG("C_CLAIM");
  DIAG("carryLaw:");
  DB(0,"c-update",renamed,REBOUND,"--expect",GOALS "rebound.goal","--repair",FIX "renamed.lang");
  work_counts(279,279,0,0,49);
  checked_root(fresh);
  DB(0,"query",fresh,"c-record","carryReport");
  same_file(M1 "rebound.record");
  DB(0,"query",renamed,"c-record","carryReport");
  same_file(M1 "respelled.record");
  /* Ordinary U64/base64 proofs must also pass under store trace recording. */
  char after_conv[65], after_b64[65], r_node[65], r_after[65], r_dup[65];
  DB(0,"add",fresh,FIX "conversion.lang");
  checked_root(after_conv);
  const char *b64_caller=
    "def idA : (A : Type 0) -> A -> A := fun A x => x\n"
    "def base64Id : (A : Type 0) -> (s : A -> A) -> (z : A) -> "
    "Path A (base64 A s (idA A z)) (base64 A s z) := fun A s z => refl\n";
  save(sample,b64_caller,strlen(b64_caller));
  DB(0,"add",after_conv,sample);
  checked_root(after_b64);
  /* New C member colliding with renamed public name must blame the colliding node. */
  char more_c[256], more_goal[256];
  snprintf(more_c,sizeof more_c,"%s/more.c",dir);
  snprintf(more_goal,sizeof more_goal,"%s/more.goal",dir);
  const char *more_src=
    "#include <stdint.h>\n"
    "uint64_t after(uint64_t a, uint64_t b) {\n"
    "    return (a + b) < a ? (1u) : (0);\n"
    "}\n"
    "uint64_t before(uint64_t a, uint64_t b) {\n"
    "    return a > (UINT64_MAX - b) ? 1u : 0u;\n"
    "}\n";
  save(more_c,more_src,strlen(more_src));
  RUN(0,"c-goal",more_c,"carryLaw");
  save(more_goal,out,strlen(out));
  DB(0,"rename",after_b64,"node1","node22");
  checked_root(r_node);
  DB(1,"c-update",r_node,more_c,"--expect",more_goal);
  DIAG("DUPLICATE");
  DIAG("node22:");
  CHECK(!strstr(err,"node23:"));
  CHECK(!unlink(more_c) && !unlink(more_goal));
  /* Colliding internal name after rename must blame the colliding binding, not '-'. */
  DB(0,"rename",r_node,"after","myAfter");
  checked_root(r_after);
  save(sample,"def after := 0\n",15);
  DB(0,"add",r_after,sample);
  checked_root(r_dup);
  DB(1,"c-update",r_dup,REBOUND,"--expect",GOALS "rebound.goal");
  DIAG("DUPLICATE");
  DIAG("after:");
}

static void bindings(void) {
  char database[256], snapshot[256];
  snprintf(database,sizeof database,"%s/claims.db",dir);
  snprintf(snapshot,sizeof snapshot,"%s/snapshot.db",dir);
  char init[65], base[65], caller[65], same[65], changed[65], renamed[65];
  DB(0,"init");
  checked_root(init);
  DB(1,"c-add",init,MUTANT,"--expect",GOALS "zeroWitness.goal");
  DIAG("C_CLAIM");
  unaltered(database,init);
  DB(0,"c-add",init,CARRY,"--expect",MAIN_GOAL);
  work_counts(276,276,0,0,48);
  checked_root(base);
  DB(0,"query",base,"c-record","carryLaw");
  same_file(MAIN_REC);
  DB(0,"query",base,"evidence","after");
  HAS("role=c-member");
  DB(0,"query",base,"evidence","carryLaw");
  HAS("role=c-root");
  HAS("proof=1");
  DB(0,"query",base,"dependents","after");
  HAS("carryLaw ");
  HAS("carryEquivalent ");
  DB(0,"query",base,"name","after");
  char object[66];
  CHECK(strlen(out)==65);
  strcpy(object,out);
  DB(1,"update",base,FIX "unbound.lang");
  DIAG("C_BOUND");
  unaltered(database,base);
  DB(0,"add",base,FIX "consumer.lang");
  work_counts(2,2,0,0,1);
  checked_root(caller);
  DB(1,"c-update",caller,RESPELLED,"--expect",MAIN_GOAL);
  DIAG("STALE");
  unaltered(database,caller);
  DB(0,"c-update",caller,RESPELLED,"--expect",GOALS "respelled.goal");
  work_counts(278,276,2,23,49);
  checked_root(same);
  CHECK(strcmp(same,caller));
  DB(0,"query",same,"name","after");
  CHECK(!strcmp(out,object));
  DB(0,"query",same,"c-record","carryLaw");
  same_file(M1 "respelled.record");
  char branch[256];
  snprintf(branch,sizeof branch,"%s/branch.db",dir);
  DB(0,"export",same,branch);
  repair_renamed(branch,same);
  DB(1,"c-update",same,REBOUND,"--expect",GOALS "rebound.goal");
  DIAG("REPAIR_REQUIRED");
  DIAG("consumes");
  unaltered(database,same);
  DB(1,"c-update",same,REBOUND,"--expect",GOALS "rebound.goal",
     "--repair",FIX "bad-repair.lang");
  DIAG("TYPE_REFL");
  DIAG("usesCarry");
  unaltered(database,same);
  DB(0,"c-update",same,REBOUND,"--expect",GOALS "rebound.goal","--repair",FIX "consumer.lang");
  work_counts(279,279,0,0,49);
  checked_root(changed);
  DB(0,"query",changed,"c-record","carryLaw");
  same_file(M1 "rebound.record");
  DB(0,"rename",changed,"carryLaw","carryReport");
  checked_root(renamed);
  work_counts(1,0,0,0,0);
  DB(0,"query",renamed,"c-record","carryReport");
  same_file(M1 "rebound.record");
  DB(0,"export",renamed,snapshot);
  RUN(0,"--db",snapshot,"query",renamed,"c-record","carryReport");
  same_file(M1 "rebound.record");
  RUN(0,"--db",snapshot,"query",base,"c-record","carryLaw");
  same_file(MAIN_REC);
  DB(1,"c-update",changed,REBOUND,"--expect",GOALS "rebound.goal");
  DIAG("STALE_ROOT");
  unaltered(database,renamed);
  DB(1,"c-add",renamed,CARRY,"--expect",MAIN_GOAL);
  DIAG("C_BOUND");
  unaltered(database,renamed);
  /* This direction would remove one published conversion node. */
  DB(1,"c-update",renamed,CARRY,"--expect",MAIN_GOAL,"--repair",FIX "renamed.lang");
  DIAG("REPAIR_REQUIRED");
  DIAG("missing member");
  unaltered(database,renamed);
  DB(0,"query",renamed,"c-record","carryReport");
  same_file(M1 "rebound.record");
}
#undef DB
