/* C99 host tests. Each command is a new checker process. The runner
   gets independent statements and never asks a record for a goal. */
#define _DARWIN_C_SOURCE
#define _POSIX_C_SOURCE 200809L
#include <dirent.h>
#include <errno.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/wait.h>
#include <unistd.h>

#define SIZE(a) (sizeof(a)/sizeof *(a))
#define CHECK(c) verify(!!(c),#c,__FILE__,__LINE__)
#define HAS(s) CHECK(strstr(out,s)!=NULL)
#define DIAG(s) CHECK(strstr(err,s)!=NULL)
#define CLI(code,...) command(code,(const char *const[]){"build/langc",__VA_ARGS__,NULL})
#define SRC "test/" STAGE "/"
#define BUILD "build/" STAGE "/"
#define PIN "kernel/goals/" STAGE "/"
#define DB "--db",database
#define CAP 4194305

#ifdef MEMORY_TESTS
#define FAMILY "mem-"
#define RECEIPT "warrant-mm 1\n"
#else
#define FAMILY "flow-"
#define RECEIPT "warrant-cf 1\n"
#endif
static char out[CAP],err[65536],bytes[CAP],other[CAP],dir[]="build/" STAGE "-run.XXXXXX";
static char output[160],diagnostic[160],temporary[160],database[160];
static FILE *logfile;
static unsigned commands,comparisons,proofs;

typedef struct {
  const char *source, *spec, *claim, *stem, *anchor;
} Subject;

static void verify(int ok, const char *message, const char *file, int line) {
  if (ok) return;
  fprintf(stderr,"%s:%d: %s after command %u in %s\n%.420s\n%.720s\n",
          file,line,message,commands,dir,out,err);
  exit(1);
}

static size_t load(const char *path, char *target, size_t cap) {
  FILE *f=fopen(path,"rb");
  CHECK(f);
  size_t n=fread(target,1,cap,f);
  CHECK(n<cap && !ferror(f) && !fclose(f));
  target[n]=0;
  return n;
}

static void save(const char *path, const char *data, size_t n) {
  FILE *f=fopen(path,"wb");
  CHECK(f && fwrite(data,1,n,f)==n && !fclose(f));
}

static void command(int status, const char *const *args) {
  fprintf(logfile,"%u",++commands);
  for (unsigned i=0;args[i];i++) fprintf(logfile," %s",args[i]);
  fputc('\n',logfile);
  CHECK(!fflush(logfile));
  pid_t pid=fork();
  CHECK(pid>=0);
  if (!pid) {
    if (!freopen(output,"wb",stdout) || !freopen(diagnostic,"wb",stderr)) _exit(126);
    execv(args[0],(char *const *)args);
    _exit(127);
  }
  int got;
  CHECK(waitpid(pid,&got,0)==pid && WIFEXITED(got));
  size_t n=load(output,out,sizeof out);
  size_t en=load(diagnostic,err,sizeof err);
  fprintf(logfile,"exit=%d bytes=%lu\n%.400s\n%s",WEXITSTATUS(got),(unsigned long)n,out,err);
  CHECK(!fflush(logfile));
  CHECK(WEXITSTATUS(got)==status && !memchr(out,0,n) && !memchr(err,0,en));
}

static void begin(void) {
  CHECK(mkdtemp(dir));
  snprintf(output,sizeof output,"%s/out",dir);
  snprintf(diagnostic,sizeof diagnostic,"%s/err",dir);
  snprintf(temporary,sizeof temporary,"%s/test",dir);
  snprintf(database,sizeof database,"%s/state.db",dir);
  logfile=fopen(BUILD "commands.log","wb");
  CHECK(logfile);
}

static void clean_dir(void) {
  DIR *d=opendir(dir);
  CHECK(d);
  struct dirent *e;
  for (;;) {
    errno=0;
    e=readdir(d);
    if (!e) break;
    if (!strcmp(e->d_name,".") || !strcmp(e->d_name,"..")) continue;
    char path[256];
    int n=snprintf(path,sizeof path,"%s/%s",dir,e->d_name);
    CHECK(n>0 && (size_t)n<sizeof path && !unlink(path));
  }
  CHECK(!errno && !closedir(d) && !rmdir(dir));
}

static void finish(void) {
  CHECK(!fclose(logfile));
  clean_dir();
  printf("%s ok: %u commands, %u independent goals, %u defined C cases\n",
    STAGE,commands,proofs,comparisons);
}

static void run_flow(int status, const char *op, const char *src, const char *spec,
                     const char *const *tail) {
  const char *args[530]={"build/langc",op,src};
  unsigned n=3;
  if (spec) { args[n++]="--spec"; args[n++]=spec; }
  while (*tail) {
    CHECK(n+1<SIZE(args));
    args[n++]=*tail++;
  }
  args[n]=NULL;
  command(status,args);
}
#define FLOW(rc,op,c,sp,...) run_flow(rc,op,c,sp,(const char *const[]){__VA_ARGS__,NULL})

static void check_subject(const Subject *s) {
  char goal[192],record[192],terms[192],receipt[1024],evidence[192];
  snprintf(goal,sizeof goal,PIN "%s.goal",s->stem);
  snprintf(record,sizeof record,BUILD "%s.record",s->stem);
  snprintf(terms,sizeof terms,BUILD "%s.lang",s->stem);
  snprintf(evidence,sizeof evidence,BUILD "%s.translation",s->stem);
  FLOW(0,FAMILY "goal",s->source,s->spec,s->claim);
  load(goal,bytes,sizeof bytes);
  CHECK(!strcmp(out,bytes));
  FLOW(0,FAMILY "import",s->source,s->spec,NULL);
  HAS(s->anchor);
  HAS("profile darwin-arm64-c11 ");
  save(evidence,out,strlen(out));
  FLOW(0,FAMILY "terms",s->source,s->spec,s->claim);
  HAS(s->claim);
  save(terms,out,strlen(out));
  CLI(0,"check",terms);
  CHECK(!strcmp(out,"ok\n"));
  FLOW(0,FAMILY "prove",s->source,s->spec,"--expect",goal,"-o",record);
  CHECK(!strncmp(out,"PROVED ",7) && strlen(out)<sizeof receipt);
  HAS(s->claim); HAS(" theorem="); HAS(" goal="); HAS(" assumptions="); HAS(" dependencies=");
  DIAG("record_bytes="); DIAG("steps="); DIAG("conversions="); DIAG("arena_bytes="); DIAG("search=0");
  strcpy(receipt,out);
  load(record,bytes,sizeof bytes);
  CHECK(!strncmp(bytes,RECEIPT,13));
  const char *ann=strstr(bytes,"\nannotations ");
  CHECK(ann!=NULL);
  if (s->spec) CHECK(strspn(ann+13,"0123456789abcdef")==64 && ann[13+64]=='\n');
  else CHECK(!strncmp(ann,"\nannotations none\n",18));
  load(terms,other,sizeof other);
  CHECK(strstr(bytes,other));
  load(evidence,other,sizeof other);
  CHECK(strstr(bytes,other));
  FLOW(0,FAMILY "replay",s->source,s->spec,"--expect",goal,"--offline",record);
  CHECK(!strcmp(out,receipt));
  DIAG("search=0");
  ++proofs;
}

static void corpus(const Subject *cases, unsigned count) {
  DIR *d=opendir(PIN);
  CHECK(d);
  struct dirent *e;
  unsigned n=0;
  for (;;) {
    errno=0;
    e=readdir(d);
    if (!e) break;
    if (!strcmp(e->d_name,".") || !strcmp(e->d_name,"..")) continue;
    ++n;
    unsigned hits=0;
    for (unsigned i=0;i<count;i++) {
      char goal[128];
      snprintf(goal,sizeof goal,"%s.goal",cases[i].stem);
      hits+=!strcmp(e->d_name,goal);
    }
    CHECK(hits==1);
  }
  CHECK(!errno && !closedir(d) && n==count);
  for (unsigned i=0;i<count;i++) check_subject(&cases[i]);
}

static void refuse_import(const char *src, const char *spec, const char *status,
                          const char *position, const char *why) {
  FLOW(1,FAMILY "import",src,spec,NULL);
  CHECK(!strcmp(out,status));
  DIAG(position); DIAG(why);
}

static void refused_term(const char *program, const char *suffix, const char *code) {
  size_t n=load(program,bytes,sizeof bytes);
  n+=load(suffix,bytes+n,sizeof bytes-n);
  save(temporary,bytes,n);
  CLI(1,"check",temporary);
  DIAG(code);
}

static void root(char *id) {
  CHECK(!strncmp(out,"root ",5) && strlen(out)>69 && out[69]==' ');
  memcpy(id,out+5,64);
  id[64]=0;
}

static void unchanged(const char *id) {
  CLI(0,DB,"root");
  CHECK(!strncmp(out,id,64) && !strcmp(out+64,"\n"));
}

static void fault_key(char key[65]) {
  const char *p=strstr(err,"detail=");
  CHECK(p && strspn(p+7,"0123456789abcdef")==64 && p[7+64]=='\n');
  memcpy(key,p+7,64);
  key[64]=0;
}
