/* All S10 outputs have creation-only semantics. Check that pre-entry
   refusals produce neither a new file nor a guest execution receipt. */
#define PIN0 CASES "/000.run"
#define PROOF0 CASES "/000.fri"
#define CHECK_PROOF(s,p) "stark-verify","--statement",s,"--offline",p
#define PUBLISH(s,p,w) "stark-prove","--statement",s,"-o",p,"--input",w
#define PROGRAM(f,m,w) "launch",f,NAME,FORMAT,"--expect",m,"--module",w,"--result"
#define CLAIM PROGRAM(ENTRY,MANIFEST,MACHINE),"0","private","15"
#define EXACT CHECK_PROOF(PIN0,PROOF0)
#define PRE(code,...) do { CLI(1,__VA_ARGS__); CHECK(!*out && !strstr(err,"executed=")); DIAG(code); } while (0)
#define SYNTAX(...) do { CLI(2,__VA_ARGS__); CHECK(!*out && !strstr(err,"executed=")); DIAG("usage:"); } while (0)

static void replace_byte(const char *file, const char *marker) {
  size_t size=load(file,bytes,sizeof bytes);
  char *where=strstr(bytes,marker);
  CHECK(where);
  *where^=1;
  save(temporary,bytes,size);
}

static void rejection_bytes(void) {
  static const char *const parts[]={"definition ","machine ","private","result FAILURE",
    "wire ","constraints ","semantics ","rows ","live=","fuel="};
  for (size_t i=0; i<SIZE(parts); ++i) {
    replace_byte(PIN0,parts[i]);
    PRE("RUN_STATEMENT",CHECK_PROOF(temporary,PROOF0),CLAIM);
  }
  size_t n=load(PROOF0,bytes,sizeof bytes);
  CHECK(n>100000 && n<sizeof bytes-1);
  size_t sites[]={0,16,80,144,208,272,n/2,n-1};
  for (size_t i=0; i<SIZE(sites); ++i) {
    bytes[sites[i]]^=1;
    save(temporary,bytes,n);
    PRE("RUN_PROOF",CHECK_PROOF(PIN0,temporary),CLAIM);
    bytes[sites[i]]^=1;
  }
  save(temporary,bytes,n-1);
  PRE("RUN_PROOF",CHECK_PROOF(PIN0,temporary),CLAIM);
  save(temporary,bytes,n+1);
  PRE("RUN_PROOF",CHECK_PROOF(PIN0,temporary),CLAIM);
  char resolved[4096];
  CHECK(realpath(PROOF0,resolved));
  fresh(temporary);
  CHECK(!symlink(resolved,temporary));
  PRE("RUN_PROOF",CHECK_PROOF(PIN0,temporary),CLAIM);
  CHECK(realpath(PIN0,resolved));
  fresh(temporary);
  CHECK(!symlink(resolved,temporary));
  PRE("RUN_STATEMENT",CHECK_PROOF(temporary,PROOF0),CLAIM);
  fresh(temporary);
  CHECK(!mkfifo(temporary,0600));
  PRE("RUN_STATEMENT",CHECK_PROOF(temporary,PROOF0),CLAIM);
  PRE("RUN_PROOF",CHECK_PROOF(PIN0,temporary),CLAIM);
  fresh(temporary);
  save(temporary,bytes,0);
  PRE("RUN_PROOF",CHECK_PROOF(PIN0,temporary),CLAIM);
  CHECK(!truncate(temporary,65536));
  PRE("RUN_STATEMENT",CHECK_PROOF(temporary,PROOF0),CLAIM);
  DIAG("public statement differs");
  CHECK(!truncate(temporary,65537));
  PRE("RUN_STATEMENT",CHECK_PROOF(temporary,PROOF0),CLAIM);
  DIAG("need a bounded public statement");
  CHECK(!truncate(temporary,32*1024*1024));
  PRE("RUN_PROOF",CHECK_PROOF(PIN0,temporary),CLAIM);
  CHECK(!truncate(temporary,32*1024*1024+1));
  PRE("RUN_PROOF",CHECK_PROOF(PIN0,temporary),CLAIM);
  fresh(temporary);
}

static void checked_limits(void) {
  const char *const opts[]={"memory","stack","fuel","native_ops"};
  const char *const labels[]={" memory="," stack="," fuel="," native_ops="};
  const char *const argv[]={"--memory","--stack","--fuel","--native"};
  load(MANIFEST,bytes,sizeof bytes);
  for (unsigned j=0; j<4; ++j) {
    const char *p=strstr(bytes,labels[j]);
    CHECK(p && !strncmp(p+1,opts[j],strlen(opts[j])));
    unsigned long long bound=strtoull(p+strlen(labels[j]),NULL,10);
    char offer[32];
    CHECK(bound);
    snprintf(offer,sizeof offer,"%llu",bound);
    fresh(temporary);
    CLI(0,"run-goal","-o",temporary,CLAIM,argv[j],offer);
    CHECK(!*out);
    PRE("RUN_STATEMENT",EXACT,CLAIM,argv[j],offer);
    fresh(temporary);
    snprintf(offer,sizeof offer,"%llu",bound-1);
    PRE("ENTRY_CAPACITY",PUBLISH(PIN0,temporary,WIRE),CLAIM,argv[j],offer);
    CHECK(access(temporary,F_OK)!=0);
  }
  const char *const bad[]={"0","01024","1023","1025","32769","65536","4294967296"};
  for (size_t i=0; i<SIZE(bad); ++i) {
    SYNTAX("run-goal","-o",temporary,"--rows",bad[i],CLAIM);
    CHECK(access(temporary,F_OK)!=0);
  }
  CLI(0,EXACT,"--rows","1024",CLAIM);
  PRE("RUN_STATEMENT",EXACT,"--rows","2048",CLAIM);
  CLI(0,"run-goal","-o",temporary,"--rows","32768",CLAIM);
  load(temporary,bytes,sizeof bytes);
  CHECK(strstr(bytes,"\nrows 32768 live="));
  fresh(temporary);
}

static void refusal_tests(void) {
  CLI(0,"build",ENTRY,"-o",MACHINE);
  CLI(0,"entry",ENTRY,NAME,FORMAT,"-o",MANIFEST);
  CLI(0,"pack",ENTRY,NAME,FORMAT,"-o",WIRE,"1","15");
  CLI(0,EXACT,CLAIM);
  char definition[128];
  load(PIN0,bytes,sizeof bytes);
  const char *p=strstr(bytes,"\ndefinition ");
  CHECK(p && strlen(p)>=140);
  memcpy(definition,p+12,128);
  load(CASES "/051.run",bytes,sizeof bytes);
  p=strstr(bytes,"\ndefinition ");
  CHECK(p && strlen(p)>=140 && !memcmp(definition,p+12,128));
  CHECK(strstr(bytes,"\nchecker_machine "));
  rejection_bytes();
  checked_limits();
  PRE("RUN_STATEMENT",EXACT,PROGRAM(ENTRY,MANIFEST,MACHINE),"1","private","15");
  PRE("RUN_STATEMENT",EXACT,PROGRAM(ENTRY,MANIFEST,MACHINE),"0","1","15");
  PRE("RUN_STATEMENT",EXACT,PROGRAM(ENTRY,MANIFEST,MACHINE),"0","private","14");
  PRE("RUN_PROOF",CHECK_PROOF(PIN0,CASES "/001.fri"),CLAIM);
  char stmt14[160];
  snprintf(stmt14,sizeof stmt14,"%s/stmt14.run",dir);
  fresh(stmt14);
  CLI(0,"run-goal","-o",stmt14,PROGRAM(ENTRY,MANIFEST,MACHINE),"0","private","14");
  CHECK(!*out);
  fresh(temporary);
  PRE("RUN_INPUT",PUBLISH(stmt14,temporary,WIRE),PROGRAM(ENTRY,MANIFEST,MACHINE),"0","private","14");
  DIAG("RUN_INPUT: " NAME ":");
  DIAG("public argument differs");
  CHECK(access(temporary,F_OK)!=0);
  fresh(stmt14);
  CLI(0,"pack",ENTRY,NAME,FORMAT,"-o",BUILD "different.bin","0","1");
  CLI(1,PUBLISH(CASES "/001.run",temporary,BUILD "different.bin"),
      PROGRAM(ENTRY,MANIFEST,MACHINE),"1","private","1");
  DIAG("executed=");
  DIAG("RUN_RESULT");
  CHECK(!*out && access(temporary,F_OK)!=0);
  SYNTAX(EXACT,"--input",WIRE,CLAIM);
  SYNTAX("stark-prove","--statement",PIN0,"-o",temporary,CLAIM);
  CHECK(access(temporary,F_OK)!=0);
  SYNTAX("run-goal","-o",temporary,"--input",WIRE,CLAIM);
  CHECK(access(temporary,F_OK)!=0);
  SYNTAX("stark-prove","--statement",CASES "/049.run","-o",temporary,"--input",WIRE,"check",LAWS);
  CHECK(access(temporary,F_OK)!=0);
  SYNTAX("run-goal","-o",temporary,"--db","build/unrelated","init");
  SYNTAX("run-goal","-o",temporary,"eval",ENTRY,NAME,"--expect","15");
  SYNTAX("run-goal","-o",temporary,"c-eval","test/m1/carry.c","--spec","0");
  SYNTAX("run-goal","-o",temporary,"prove",LAWS,"--expect",PIN "friPair.goal","-o",WIRE);
  SYNTAX("run-goal","-o",temporary,"check",LAWS,"extra");
  CHECK(!strstr(err,"RUN_INPUT") && !strstr(err,"RUN_OUTPUT"));
  SYNTAX("run-goal","-o",temporary,"goal",LAWS);
  SYNTAX("run-goal","-o",temporary,"goal",LAWS,"friPair","extra");
  SYNTAX("run-goal","-o",temporary,"eval",ENTRY);
  SYNTAX("run-goal","-o",temporary,"machine",ENTRY);
  SYNTAX("run-goal","-o",temporary,"prove",LAWS);
  SYNTAX("run-goal","-o",temporary,"prove",LAWS,"--expect",PIN "friPair.goal","--fuel","abc");
  SYNTAX("run-goal","-o",temporary,"replay",LAWS,"--expect",PIN "friPair.goal");
  SYNTAX("run-goal","-o",temporary,"replay",LAWS,"--expect",PIN "friPair.goal",
         "--offline",BUILD "friPair.record","--conversion","4000001");
  SYNTAX("run-goal","-o",temporary,"build",ENTRY,"-o",WIRE);
  SYNTAX("run-goal","-o",temporary,"c11-suggest","test/m7/scan.c");
  SYNTAX("run-goal","-o",temporary,"flow-eval","test/m2/divide.c","--cert",WIRE,"f");
  SYNTAX("run-goal","-o");
  SYNTAX("stark-verify","--statement",BUILD "no-such.run","--offline",PROOF0,"prove",LAWS);
  CHECK(access(temporary,F_OK)!=0);
  save(temporary,"sentinel",8);
  SYNTAX("run-goal","-o",temporary,"check",LAWS,"extra");
  CHECK(!strstr(err,"RUN_OUTPUT") && load(temporary,bytes,sizeof bytes)==8 &&
        !memcmp(bytes,"sentinel",8));
  fresh(temporary);
  size_t n=load(MACHINE,bytes,sizeof bytes);
  bytes[n-1]^=1;
  save(temporary,bytes,n);
  PRE("ENTRY_MODULE",EXACT,PROGRAM(ENTRY,MANIFEST,temporary),"0","private","15");
  n=load(ENTRY,bytes,sizeof bytes);
  bytes[n++]='\n';
  save(temporary,bytes,n);
  PRE("ENTRY_MANIFEST",EXACT,PROGRAM(temporary,MANIFEST,MACHINE),"0","private","15");
  replace_byte(MANIFEST,"signature");
  PRE("ENTRY_MANIFEST",EXACT,PROGRAM(ENTRY,temporary,MACHINE),"0","private","15");
  save(temporary,"sentinel",8);
  PRE("RUN_OUTPUT",PUBLISH(PIN0,temporary,WIRE),CLAIM);
  DIAG("need an unused destination");
  CHECK(load(temporary,bytes,sizeof bytes)==8 && !memcmp(bytes,"sentinel",8));
  PRE("RUN_OUTPUT","run-goal","-o",temporary,CLAIM);
  DIAG("need an unused destination");
  CHECK(load(temporary,bytes,sizeof bytes)==8 && !memcmp(bytes,"sentinel",8));
  fresh(temporary);
  PRE("RUN_OUTPUT","run-goal","-o","",CLAIM);
  DIAG("need an unused destination");
  PRE("RUN_OUTPUT",PUBLISH(PIN0,"",WIRE),CLAIM);
  DIAG("need an unused destination");
  {
    char link_path[160], target_path[160], missing_dir[160], missing_file[160], fifo_path[160];
    struct stat st;
    snprintf(link_path,sizeof link_path,"%s/out-link",dir);
    snprintf(target_path,sizeof target_path,"%s/out-target",dir);
    snprintf(missing_dir,sizeof missing_dir,"%s/no-such-dir/",dir);
    snprintf(missing_file,sizeof missing_file,"%s/no-such-file",dir);
    snprintf(fifo_path,sizeof fifo_path,"%s/input.fifo",dir);
    PRE("RUN_OUTPUT",PUBLISH(PIN0,missing_dir,WIRE),CLAIM);
    DIAG("need an unused destination");
    fresh(link_path); fresh(target_path);
    CHECK(!symlink(target_path,link_path));
    PRE("RUN_OUTPUT","run-goal","-o",link_path,CLAIM);
    DIAG("need an unused destination");
    PRE("RUN_OUTPUT",PUBLISH(PIN0,link_path,WIRE),CLAIM);
    DIAG("need an unused destination");
    CHECK(!lstat(link_path,&st) && S_ISLNK(st.st_mode) && access(target_path,F_OK)!=0);
    save(target_path,"sentinel",8);
    PRE("RUN_OUTPUT","run-goal","-o",link_path,CLAIM);
    DIAG("need an unused destination");
    PRE("RUN_OUTPUT",PUBLISH(PIN0,link_path,WIRE),CLAIM);
    DIAG("need an unused destination");
    CHECK(!lstat(link_path,&st) && S_ISLNK(st.st_mode) &&
          load(target_path,bytes,sizeof bytes)==8 && !memcmp(bytes,"sentinel",8));
    fresh(link_path); fresh(target_path);
    PRE("RUN_STATEMENT",CHECK_PROOF(missing_file,PROOF0),CLAIM);
    PRE("RUN_PROOF",CHECK_PROOF(PIN0,missing_file),CLAIM);
    PRE("ENTRY_INPUT",PUBLISH(PIN0,temporary,missing_file),CLAIM);
    CHECK(access(temporary,F_OK)!=0);
    fresh(fifo_path);
    CHECK(!mkfifo(fifo_path,0600));
    PRE("RUN_INPUT","run-goal","-o",temporary,"check",fifo_path);
    DIAG("IO");
    CHECK(access(temporary,F_OK)!=0);
    PRE("RUN_INPUT","run-goal","-o",temporary,"prove",LAWS,"--expect",fifo_path);
    DIAG("IO");
    CHECK(access(temporary,F_OK)!=0);
    PRE("RUN_INPUT","run-goal","-o",temporary,"replay",LAWS,"--expect",PIN "friPair.goal",
        "--offline",fifo_path);
    DIAG("IO");
    CHECK(access(temporary,F_OK)!=0);
    PRE("RUN_INPUT","run-goal","-o",temporary,"trace-eval","test/m6/prefix.c",
        "--spec",fifo_path,"helper","22","9","1","4","history");
    DIAG("IO");
    CHECK(access(temporary,F_OK)!=0);
    fresh(fifo_path);
  }
  n=load(WIRE,bytes,sizeof bytes);
  bytes[n-1]=16;
  save(BUILD "bad.bin",bytes,n);
  PRE("ENTRY_INPUT",PUBLISH(PIN0,temporary,BUILD "bad.bin"),CLAIM);
  CHECK(access(temporary,F_OK)!=0);

  replace_byte(CASES "/041.run","OPEN");
  PRE("RUN_STATEMENT",CHECK_PROOF(temporary,CASES "/041.fri"),LAW_REPLAY,"--fuel","0");
  PRE("RUN_STATEMENT",CHECK_PROOF(CASES "/041.run",CASES "/041.fri"),LAW_REPLAY);
  replace_byte(CASES "/045.run","W(5,1,1,5)");
  PRE("RUN_STATEMENT",CHECK_PROOF(temporary,CASES "/045.fri"),EVENTS);
  PRE("RUN_STATEMENT",CHECK_PROOF(CASES "/045.run",CASES "/045.fri"),
      STRATEGY,"22","9","1","4","10");
  n=load(BUILD "friPair.record",bytes,sizeof bytes);
  bytes[n-1]^=1;
  save(temporary,bytes,n);
  PRE("RUN_STATEMENT",CHECK_PROOF(CASES "/040.run",CASES "/040.fri"),
      "replay",LAWS,"--expect",PIN "friPair.goal","--offline",temporary);
  PRE("RUN_INPUT",CHECK_PROOF(CASES "/040.run",CASES "/040.fri"),
      "replay",LAWS,"--expect",PIN "cyclicSum.goal","--offline",BUILD "friPair.record");
  DIAG("STALE");
  DIAG("source, goal, build or limits changed");
  {
    char heavy[160], hstmt[160];
    snprintf(heavy,sizeof heavy,"%s/near-fuel.lang",dir);
    snprintf(hstmt,sizeof hstmt,"%s/near-fuel.run",dir);
    FILE *hf=fopen(heavy,"wb");
    CHECK(hf);
    fputs("def a0 : Nat -> Nat := fun x => 0\n",hf);
    for (unsigned k=1; k<=6; ++k)
      fprintf(hf,"def a%u : Nat -> Nat := fun x => natAdd (a%u x) (a%u x)\n",k,k-1,k-1);
    for (unsigned k=0; k<2632; ++k)
      fprintf(hf,"def f%u : Nat -> Nat := fun x => natAdd (a6 x) 0\n",k);
    CHECK(!fclose(hf));
    CLI(0,"eval",heavy,"a0","0");
    CHECK(!strcmp(out,"0\n"));
    fresh(hstmt);
    CLI(0,"run-goal","-o",hstmt,"eval",heavy,"a0","0");
    CHECK(!*out);
    const char *tag="\ncheck fuel=4000000 conversion=4000000 steps=";
    load(hstmt,bytes,sizeof bytes);
    const char *st=strstr(bytes,tag);
    CHECK(st && strtoull(st+strlen(tag),NULL,10)>3992000 && strtoull(st+strlen(tag),NULL,10)<4000000);
    CHECK(strstr(bytes,"\nexit 0\nresponse_bytes 2\n0\n") && !strstr(bytes,"\ndiagnostic "));
    fresh(hstmt);
    CLI(0,"run-goal","-o",hstmt,"machine",heavy,"a0","0");
    CHECK(!*out);
    load(hstmt,bytes,sizeof bytes);
    st=strstr(bytes,tag);
    CHECK(st && strtoull(st+strlen(tag),NULL,10)>3992000 && strtoull(st+strlen(tag),NULL,10)<4000000);
    CHECK(strstr(bytes,"\nexit 0\nresponse_bytes 2\n0\n") && !strstr(bytes,"\ndiagnostic "));
    fresh(hstmt);
    fresh(heavy);
  }
  fresh(temporary);
}
