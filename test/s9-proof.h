/* Use checked statements as inputs only. No goal extraction here. */
#define LAWS BUILD "checked.lang"
static const char *const laws[]={
  "wireRoundTrip","statusRoundTrip","tableRoundTrip",
  "subtractSafe","compareBits","sumFits","productFits",
  "pushCorrect","binaryCorrect","selectCorrect","callCorrect","eraseChoice",
  "chunkRoundTrip","emission","reserveSplit","observerWire","compilerAgreement","statusProgram"
};

static const struct { const char *stem,*decl; } changes[]={
  {"add","unsafeAdd"},{"product","unsafeProduct"},{"compare","wrongCompare"},
  {"bound","missingFuel"},{"call","missedCall"},{"chunk","missingContinuation"},
  {"cost","missedEnd"},{"erase","changedMotive"},{"frame","lostFrame"},
  {"op","wrongInstruction"},{"operand","changedImmediate"},{"order","reversedBytes"},
  {"select","wrongSelect"},{"status","reversedStatus"},{"sub","unsafeSub"},
  {"table","badTable"},{"observer","wrongRow"},{"program","badProgram"},
  {"sample","omittedReturn"}
};

static void s9_goal_inventory(void) {
  DIR *d=opendir(PIN);
  CHECK(d);
  size_t total=0;
  struct dirent *entry;
  for (;;) {
    errno=0;
    entry=readdir(d);
    if (!entry) break;
    const char *file=entry->d_name;
    if (!strcmp(file,".") || !strcmp(file,"..")) continue;
    const char *ext=strrchr(file,'.');
    CHECK(ext && !strcmp(ext,".goal"));
    size_t n=(size_t)(ext-file);
    unsigned matches=0;
    for (size_t i=0;i<SIZE(laws);i++)
      if (strlen(laws[i])==n && !strncmp(file,laws[i],n)) matches++;
    CHECK(matches==1);
    total++;
  }
  CHECK(!errno && !closedir(d) && total==SIZE(laws));
}

static void s9_fixture_inventory(void) {
  DIR *d=opendir(SRC);
  CHECK(d);
  size_t total=0;
  struct dirent *entry;
  for (;;) {
    errno=0;
    entry=readdir(d);
    if (!entry) break;
    const char *file=entry->d_name;
    if (!strcmp(file,".") || !strcmp(file,"..")) continue;
    unsigned matches=!strcmp(file,"entry.lang");
    if (!strncmp(file,"bad-",4)) {
      const char *ext=strrchr(file,'.');
      CHECK(ext && !strcmp(ext,".lang") && ext>file+4);
      size_t n=(size_t)(ext-(file+4));
      for (size_t i=0;i<SIZE(changes);i++)
        if (strlen(changes[i].stem)==n && !strncmp(file+4,changes[i].stem,n)) matches++;
    }
    CHECK(matches==1);
    total++;
  }
  CHECK(!errno && !closedir(d) && total==SIZE(changes)+1);
}

static void hex64(const char *p) {
  CHECK(p && strspn(p,"0123456789abcdef")==64);
}

static void verify_receipt(const char *name, const char *pin) {
  char goal[160];
  size_t gl=load(pin,goal,sizeof goal);
  size_t nl=strlen(name);
  CHECK(gl==nl+66 && !strncmp(goal,name,nl) && goal[nl]==' ' && goal[nl+65]=='\n');
  hex64(goal+nl+1);
  CHECK(!strncmp(out,"PROVED ",7) && !strncmp(out+7,name,nl));
  const char *p=out+7+nl;
  static const char *const labels[]={
    " theorem="," goal="," assumptions="," dependencies="
  };
  for (size_t i=0;i<4;i++) {
    size_t ll=strlen(labels[i]);
    CHECK(!strncmp(p,labels[i],ll));
    p+=ll;
    hex64(p);
    if (i==1) CHECK(!strncmp(p,goal+nl+1,64));
    p+=64;
  }
  CHECK(!strcmp(p,"\n"));
  DIAG("search=0\n");
}

static void proof_tests(void) {
  s9_goal_inventory();
  s9_fixture_inventory();
  CLI(0,"check",LAWS);
  CHECK(!strcmp(out,"ok\n"));
  size_t n=load(LAWS,bytes,sizeof bytes);
  for (size_t i=0;i<SIZE(changes);i++) {
    char name[160],expect[160];
    snprintf(name,sizeof name,SRC "bad-%s.lang",changes[i].stem);
    snprintf(expect,sizeof expect,"TYPE_REFL: %s:",changes[i].decl);
    size_t m=load(name,bytes+n,sizeof bytes-n);
    save(temporary,bytes,n+m);
    CLI(1,"check",temporary);
    CHECK(!out[0]);
    DIAG(expect);
  }
  CHECK(!unlink(temporary));
  FILE *ids=fopen(BUILD "identities","wb");
  CHECK(ids);
  for (size_t i=0;i<SIZE(laws);i++) {
    char pin[160],record[160],proof[512];
    snprintf(pin,sizeof pin,PIN "%s.goal",laws[i]);
    snprintf(record,sizeof record,BUILD "%s.record",laws[i]);
    CLI(0,"prove",LAWS,"--expect",pin,"-o",record);
    verify_receipt(laws[i],pin);
    CHECK(strlen(out)<sizeof proof);
    strcpy(proof,out);
    CLI(0,"replay",LAWS,"--expect",pin,"--offline",record);
    verify_receipt(laws[i],pin);
    CHECK(!strcmp(out,proof));
    CHECK(fputs(proof,ids)>=0);
  }
  CHECK(!fclose(ids));

  /* Negative replay controls on S9 records: swapped goal, truncated record,
     modified source, and conversion budget exhaustion. */
  CLI(1,"replay",LAWS,"--expect",PIN "wireRoundTrip.goal",
      "--offline",BUILD "compilerAgreement.record");
  CHECK(!strcmp(out,"INVALID STALE\n"));
  DIAG("langc:");

  size_t rn=load(BUILD "compilerAgreement.record",bytes,sizeof bytes);
  CHECK(rn>1);
  save(temporary,bytes,rn-1);
  CLI(1,"replay",LAWS,"--expect",PIN "compilerAgreement.goal","--offline",temporary);
  CHECK(!strncmp(out,"INVALID ",8));
  DIAG("langc:");

  n=load(LAWS,bytes,sizeof bytes);
  bytes[n++]='\n';
  save(temporary,bytes,n);
  CLI(1,"replay",temporary,"--expect",PIN "compilerAgreement.goal",
      "--offline",BUILD "compilerAgreement.record");
  CHECK(!strcmp(out,"INVALID STALE\n"));
  DIAG("langc:");
  CHECK(!unlink(temporary));

  CLI(1,"replay",LAWS,"--expect",PIN "compilerAgreement.goal",
      "--offline",BUILD "compilerAgreement.record","--conversion","1");
  CHECK(!strncmp(out,"OPEN ",5));
  DIAG("langc:");
}
