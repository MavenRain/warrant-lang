/* M1 integration tests exercise the released checker as a separate
   process. A record can never choose the expected statement. */
#define _DARWIN_C_SOURCE
#define _POSIX_C_SOURCE 200809L
#include <dirent.h>
#include <errno.h>
#include <limits.h>
#include <stdint.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/wait.h>
#include <unistd.h>
#include "m1/cases.h"

#define M1 "build/m1/"
#define FIX "test/m1/"
#define CARRY "profiles/carry.c"
#define GOALS "kernel/goals/m1/"
#define COUNT(xs) (sizeof(xs)/sizeof((xs)[0]))
#define CHECK(c) verify(!!(c),#c,__LINE__)
#define HAS(t) CHECK(strstr(out,(t))!=NULL)
#define DIAG(t) CHECK(strstr(err,(t))!=NULL)
#define RUN(status,...) cli(status,(const char *[]){"build/langc",__VA_ARGS__,NULL})

static char out[4194305], err[32768], dir[]="build/m1-run.XXXXXX";
static char stdout_file[256], stderr_file[256], sample[256];
static const char *work;
static FILE *logfile;
static unsigned calls;

static void verify(int pass, const char *code, int line) {
  if (pass) return;
  fprintf(stderr,"M1:%d: %s after %u in %s\n%.500s\n%.500s\n",line,code,calls,dir,out,err);
  exit(1);
}

static size_t load(const char *path, char *bytes, size_t cap) {
  FILE *file=fopen(path,"rb");
  CHECK(file!=NULL);
  size_t n=fread(bytes,1,cap,file);
  CHECK(n<cap && !ferror(file) && !fclose(file));
  bytes[n]=0;
  return n;
}

static void save(const char *path, const char *data, size_t len) {
  FILE *file=fopen(path,"wb");
  CHECK(file && fwrite(data,1,len,file)==len && !fclose(file));
}

static void cli(int expected, const char *const *argv) {
  fprintf(logfile,"%u",++calls);
  for (unsigned i=0;argv[i];i++) fprintf(logfile," %s",argv[i]);
  fputc('\n',logfile);
  CHECK(!fflush(logfile));
  pid_t pid=fork();
  CHECK(pid>=0);
  if (!pid) {
    if (!freopen(stdout_file,"wb",stdout) || !freopen(stderr_file,"wb",stderr)) _exit(125);
    if (work && chdir(work)) _exit(126);
    execv(argv[0],(char *const *)argv);
    _exit(127);
  }
  int status;
  CHECK(waitpid(pid,&status,0)==pid && WIFEXITED(status));
  size_t n=load(stdout_file,out,sizeof out);
  load(stderr_file,err,sizeof err);
  fprintf(logfile,"exit=%d expected=%d bytes=%zu\n%s%s\n",WEXITSTATUS(status),
          expected,n,n<2048 ? out : "",err);
  CHECK(WEXITSTATUS(status)==expected);
}

static void grammar(void) {
  for (size_t i=0;i<COUNT(refused);i++) {
    const struct rejection *r=&refused[i];
    char source[1024], site[64];
    int n=snprintf(source,sizeof source,"#include <stdint.h>\n%s",r->text);
    CHECK(n>0 && (size_t)n<sizeof source);
    const char *bad=strstr(source+20,r->site);
    CHECK(bad!=NULL);
    int line=1,col=1;
    for (const char *p=source;p<bad;p++) {
      if (*p=='\n') { ++line; col=1; } else ++col;
    }
    snprintf(site,sizeof site,":%d:%d:",line,col);
    save(sample,source,(size_t)n);
    fprintf(logfile,"case %zu %s %s\n",i,r->code,site);
    for (int j=0;j<n;j++) {
      unsigned char c=(unsigned char)source[j];
      if (c=='\n' || (c>=32 && c<=126 && c!='\\')) fputc(c,logfile);
      else fprintf(logfile,"\\x%02x",(unsigned)c);
    }
    fputc('\n',logfile);
    RUN(1,"c-import",sample);
    HAS("UNSUPPORTED ");
    HAS(r->code);
    DIAG(site);
  }
  RUN(1,"c-import",FIX "unknown.c");
  HAS("UNSUPPORTED C_NAME");
  DIAG("after:");
  DIAG(":3:16:");
  RUN(0,"c-import",CARRY);
  HAS("definition after external uint64_t");
  HAS("definition before external uint64_t");
  HAS("UINT64_MAX 18446744073709551615ULL");
  HAS("lt int width=32 range=0..1 site=3:18");
  HAS("gt int width=32 range=0..1 site=6:14");
  HAS("conditional uint32_t");
  HAS("from=uint32_t");
  RUN(0,"c-import",FIX "byte.c");
  HAS("promote int");
  HAS("add int width=32 range=0..510");
  HAS("cast uint8_t");
  RUN(0,"c-import",FIX "promoted.c");
  HAS("add int width=32 range=0..510");
  CHECK(!strstr(out,"cast uint8_t"));
  RUN(0,"c-import",FIX "helpers.c");
  HAS("definition nl_carry static uint64_t");
  HAS("definition nl_le static uint64_t");
  HAS("definition nl_eq static uint64_t");
}

#include "m1/evaluation.h"
#include "m1/ceilings.h"
#include "m1/records.h"
#include "m1/refusals.h"
#include "m1/profile.h"
#include "m1/bindings.h"

/* An extra file is an unchecked case, even if its suffix is wrong. */
static void inventory(const char *folder, int pins) {
  static const char *const files[]={
    "bad-repair.lang","consumer.lang","renamed.lang","unbound.lang",
    "bad-source.c","byte.c","helpers.c","local.c","model.c","promoted.c",
    "rebound.c","respelled.c","surface.c","unknown.c",
    "bindings.h","cases.h","ceilings.h","evaluation.h","profile.h","records.h","refusals.h"
  };
  DIR *stream=opendir(folder);
  CHECK(stream!=NULL);
  size_t seen=0;
  for (;;) {
    errno=0;
    struct dirent *entry=readdir(stream);
    if (!entry) { CHECK(!errno); break; }
    const char *leaf=entry->d_name;
    if (!strcmp(leaf,".") || !strcmp(leaf,"..")) continue;
    int matches=0;
    if (pins) {
      for (size_t i=0;i<COUNT(goals);i++) {
        char expected[128];
        snprintf(expected,sizeof expected,"%s.goal",goals[i].stem);
        if (!strcmp(leaf,expected)) ++matches;
      }
    } else {
      for (size_t i=0;i<COUNT(files);i++) if (!strcmp(leaf,files[i])) ++matches;
      for (size_t i=0;i<COUNT(controls);i++)
        if (!strcmp(leaf,controls[i].path+strlen(FIX))) ++matches;
    }
    if (matches!=1) fprintf(stderr,"M1 inventory %s%s has %d matches\n",folder,leaf,matches);
    CHECK(matches==1);
    ++seen;
  }
  CHECK(!closedir(stream));
  CHECK(seen==(pins ? COUNT(goals) : COUNT(files)+COUNT(controls)));
}

static void remove_scratch(void) {
  static const char *const files[]={"stdout","stderr","sample.c",
                                    "claims.db","snapshot.db","branch.db"};
  static const char *const endings[]={"","-shm","-wal","-journal"};
  for (size_t i=0;i<COUNT(files);i++) {
    size_t count=strstr(files[i],".db") ? COUNT(endings) : 1;
    for (size_t j=0;j<count;j++) {
      char path[256];
      snprintf(path,sizeof path,"%s/%s%s",dir,files[i],endings[j]);
      if (unlink(path)) CHECK(j!=0 && errno==ENOENT);
    }
  }
  CHECK(!rmdir(dir));
}

int main(void) {
  inventory(GOALS,1);
  inventory(FIX,0);
  CHECK(!mkdir("build/m1",0700) || errno==EEXIST);
  CHECK(mkdtemp(dir)!=NULL);
  snprintf(stdout_file,sizeof stdout_file,"%s/stdout",dir);
  snprintf(stderr_file,sizeof stderr_file,"%s/stderr",dir);
  snprintf(sample,sizeof sample,"%s/sample.c",dir);
  logfile=fopen("build/m1-tests.log","wb");
  CHECK(logfile!=NULL);
  grammar();
  ceilings();
  examples();
  exhaustive();
  records();
  corruptions();
  profile_inputs();
  bindings();
  proof_controls();
  CHECK(!fclose(logfile));
  remove_scratch();
  printf("M1: %u commands, %zu grammar refusals, %zu independent goals, "
         "65536 byte pairs, offline proofs and refutation, checked store updates\n",
         calls,COUNT(refused)+1,COUNT(goals));
  return 0;
}
