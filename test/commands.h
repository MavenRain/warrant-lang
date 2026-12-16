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

static char out[CAP],err[65536],bytes[CAP],dir[]="build/" STAGE "-run.XXXXXX";
static char output[160],diagnostic[160],temporary[160],database[160];
static FILE *logfile;
static unsigned commands;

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
