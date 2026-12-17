/* Only change private copies. The source, executable and independent
   goal are identical throughout these provenance tests. */
static void link_input(const char *path) {
  char source[PATH_MAX], dst[PATH_MAX];
  CHECK(realpath(path,source)!=NULL);
  int n=snprintf(dst,sizeof dst,"%s/%s",dir,path);
  CHECK(n>0 && (size_t)n<sizeof dst && !symlink(source,dst));
}

/* Check both raw layout observations and the accepted copy in the
   same private tree. Never write a shared profile or build product. */
static void memory_probes(void) {
  static const char *const names[]={"build/layout.tcc","build/layout.clang","build/layout.txt"};
  char path[PATH_MAX], probe[256];
  size_t n=load("memory/layout.txt",probe,sizeof probe);
  CHECK(n>5);
  for (size_t i=0;i<COUNT(names);i++) {
    snprintf(path,sizeof path,"%s/%s",dir,names[i]);
    save(path,probe,n);
  }
  RUN(0,"mem-import","test/m4/local.c");
  HAS("layout-probe c11");
  for (size_t i=0;i<COUNT(names);i++) {
    snprintf(path,sizeof path,"%s/%s",dir,names[i]);
    probe[5]^=1;
    save(path,probe,n);
    RUN(1,"mem-import","test/m4/local.c");
    HAS("INVALID STALE");
    DIAG("layout disagreement");
    probe[5]^=1;
    save(path,probe,n);
  }
  RUN(0,"mem-import","test/m5/end.c","--spec","test/m5/end.spec");
  HAS("offset=n limit=n");
  for (size_t i=0;i<COUNT(names);i++) {
    snprintf(path,sizeof path,"%s/%s",dir,names[i]);
    CHECK(!unlink(path));
  }
}

static void profile_inputs(void) {
  static const char *const folders[]={
    "build","build/c11","build/c11/evidence","build/c11/evidence/logs",
    "proofs","proofs/m1","fakebin","fakebin/tcc"
  };
  static const char *const links[]={
    "Makefile","PIN","LICENSE-MIT","LICENSE-APACHE","src","docs","vendor","gen",
    "proofs/m2","proofs/m3","proofs/m4","proofs/m5","proofs/m6","proofs/m7",
    "proofs/r3","proofs/s9","proofs/s10","proofs/s11","proofs/s12","memory",
    "profiles","test","kernel","build/langc","build/inputs.c","build/prelude.c",
    "build/inputs.sha256","build/c11/sdk","build/c11/evidence/profile",
    "build/c11/evidence/logs/p-cpu.out","build/c11/evidence/logs/p-os.out",
    "build/c11/evidence/logs/p-mode.out","build/c11/evidence/logs/p-default.out",
    "build/c11/evidence/logs/p-search.out","build/c11/evidence/logs/p-values.out",
    "build/c11/evidence/logs/p-stream2.out","build/c11/evidence/logs/p-tcc.out"
  };
  static const char *const private_files[]={
    "build/search.dirs","build/c11/evidence/logs/p-pdefs.out","build/c11/evidence/logs/p-stream.out",
    "proofs/m1/boundaries.lang"
  };
  char path[PATH_MAX], proof_links[64][128];
  size_t proof_count=0;
  for (size_t i=0;i<COUNT(folders);i++) {
    snprintf(path,sizeof path,"%s/%s",dir,folders[i]);
    CHECK(!mkdir(path,0755));
  }
  for (size_t i=0;i<COUNT(links);i++) link_input(links[i]);
  DIR *ps=opendir("proofs/m1");
  CHECK(ps!=NULL);
  for (;;) {
    errno=0;
    struct dirent *e=readdir(ps);
    if (!e) { CHECK(!errno); break; }
    if (!strcmp(e->d_name,".") || !strcmp(e->d_name,"..") ||
        !strcmp(e->d_name,"boundaries.lang")) continue;
    CHECK(proof_count<COUNT(proof_links));
    int pn=snprintf(proof_links[proof_count],sizeof proof_links[0],"proofs/m1/%s",e->d_name);
    CHECK(pn>0 && (size_t)pn<sizeof proof_links[0]);
    link_input(proof_links[proof_count++]);
  }
  CHECK(!closedir(ps));
  for (size_t i=0;i<COUNT(private_files);i++) {
    snprintf(path,sizeof path,"%s/%s",dir,private_files[i]);
    size_t n=load(private_files[i],data,sizeof data);
    save(path,data,n);
  }
  /* A directory named tcc earlier on PATH must be skipped rather than failing with IO. */
  const char *old_path=getenv("PATH");
  CHECK(old_path!=NULL);
  char abs_fake[PATH_MAX], *saved_path=strdup(old_path), new_path[PATH_MAX+4096];
  CHECK(saved_path!=NULL);
  snprintf(path,sizeof path,"%s/fakebin",dir);
  CHECK(realpath(path,abs_fake)!=NULL);
  int pl=snprintf(new_path,sizeof new_path,"%s:%s",abs_fake,saved_path);
  CHECK(pl>0 && (size_t)pl<sizeof new_path && !setenv("PATH",new_path,1));
  RUN(0,"c-import",CARRY);
  CHECK(!setenv("PATH",saved_path,1));
  free(saved_path);
  work=dir;
  memory_probes();
  RUN(0,"c-replay",CARRY,"--expect",MAIN_GOAL,"--offline","../../" MAIN_REC);
  same_file(M1 "carryLaw.identity");
  for (size_t i=0;i<COUNT(private_files);i++) {
    snprintf(path,sizeof path,"%s/%s",dir,private_files[i]);
    size_t n=load(private_files[i],data,sizeof data);
    CHECK(n>5);
    data[5]^=1;
    save(path,data,n);
    stale_record(CARRY,MAIN_GOAL,"../../" MAIN_REC,1);
    DIAG(i ? private_files[i] : "SDK search order");
    data[5]^=1;
    save(path,data,n);
  }
  RUN(0,"c-replay",CARRY,"--expect",MAIN_GOAL,"--offline","../../" MAIN_REC);
  same_file(M1 "carryLaw.identity");
  work=NULL;
  for (size_t i=0;i<proof_count;i++) {
    snprintf(path,sizeof path,"%s/%s",dir,proof_links[i]);
    CHECK(!unlink(path));
  }
  for (size_t i=0;i<COUNT(links);i++) {
    snprintf(path,sizeof path,"%s/%s",dir,links[i]);
    CHECK(!unlink(path));
  }
  for (size_t i=0;i<COUNT(private_files);i++) {
    snprintf(path,sizeof path,"%s/%s",dir,private_files[i]);
    CHECK(!unlink(path));
  }
  for (size_t i=COUNT(folders);i>0;i--) {
    snprintf(path,sizeof path,"%s/%s",dir,folders[i-1]);
    CHECK(!rmdir(path));
  }
}
