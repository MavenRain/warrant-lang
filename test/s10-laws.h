#define MODEL BUILD "checked.lang"
#ifdef TEST_LIGERO
static const char *const names[]={
  "ligeroPacked","ligeroProducts","ligeroRemainder","ligeroProjection",
  "ligeroLinear","ligeroOpening","ligeroView"
};
static const struct { const char *file,*name; } mutations[]={
  {"packed","swapLanes"},{"blind","dropShareMask"},{"gate","ignoreProduct"},
  {"output","ignoreOutput"},{"batch","omitScale"},{"block","dropLastBlock"},
  {"residue","omitFourth"},{"mix","ignoreWeight"},{"offset","loseOffset"},
  {"constant","dropConstant"},{"balance","unbalanced"},{"root","leakAtRoot"},
  {"earlier","shiftEarlier"},{"pivot","missPivot"},{"view","crossMasks"}
};
#else
static const char *const names[]={
  "traceEndpoint","latestWrite","responseStep","paddedScalar","verdictSeparation",
  "friPair","maskRows","cyclicSum"
};
static const struct { const char *file,*name; } mutations[]={
  {"run","falseEnd"},{"memory","oldCell"},{"order","wrongSlot"},{"slot","slotZeroClobber"},
  {"frame","calleeLeak"},{"pad","changedPad"},{"response","failedWrite"},{"read","mutatingRead"},
  {"halt","liveEnd"},{"verdict","openIsProved"},{"witness","counterIsProof"},
  {"open","openIsWitness"},{"refuted","refutedIsOpen"},{"mask","revealMask"},
  {"fri","dropMix"},{"cycle","omitWrap"}
};
#endif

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
  for (size_t i=0; i<4; ++i) {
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

static void inventory(const char *path, size_t expected) {
  DIR *folder=opendir(path);
  CHECK(folder);
  struct dirent *e;
  size_t count=0;
  for (;;) {
    errno=0;
    e=readdir(folder);
    if (!e) break;
    if (strcmp(e->d_name,".") && strcmp(e->d_name,"..")) ++count;
  }
  CHECK(!errno && !closedir(folder) && count==expected);
}

static void laws(void) {
  inventory(PIN,SIZE(names));
  inventory(SRC,SIZE(mutations));
  CLI(0,"check",MODEL);
  CHECK(!strcmp(out,"ok\n"));
  size_t n=load(MODEL,bytes,sizeof bytes);
  for (size_t i=0; i<SIZE(mutations); ++i) {
    char path[128], expect[128];
    snprintf(path,sizeof path,SRC "bad-%s.lang",mutations[i].file);
    snprintf(expect,sizeof expect,"%s: %s:",
             !strcmp(mutations[i].file,"cycle") ? "TYPE_MISMATCH" : "TYPE_REFL",
             mutations[i].name);
    size_t extra=load(path,bytes+n,sizeof bytes-n);
    save(temporary,bytes,n+extra);
    CLI(1,"check",temporary);
    CHECK(!*out);
    DIAG(expect);
  }
  CHECK(!unlink(temporary));
  FILE *identities=fopen(BUILD "identities","wb");
  CHECK(identities);
  for (size_t i=0; i<SIZE(names); ++i) {
    char pin[160],record[160],id[520];
    snprintf(pin,sizeof pin,PIN "%s.goal",names[i]);
    snprintf(record,sizeof record,BUILD "%s.record",names[i]);
    CLI(0,"prove",MODEL,"--expect",pin,"-o",record);
    verify_receipt(names[i],pin);
    CHECK(strlen(out)<sizeof id);
    strcpy(id,out);
    CLI(0,"replay",MODEL,"--expect",pin,"--offline",record);
    verify_receipt(names[i],pin);
    CHECK(!strcmp(out,id) && fputs(id,identities)>=0);
  }
  CHECK(!fclose(identities));
}
