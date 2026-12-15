/* Recheck the measured target, then rerun only preprocessing on the
   submitted bytes. No path, command or option comes from a record. */
#define _DARWIN_C_SOURCE
#define _POSIX_C_SOURCE 200809L
#include <errno.h>
#include <limits.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/utsname.h>
#include <sys/wait.h>
#include <unistd.h>
#include "m1/m1.h"

#define FIX "build/c11/"
#define SRC "evidence/profile/carry.c"
#define RETURN_MARKER "# 2 \"" SRC "\" 2\n"
enum { TOOL_CAP=4*1024*1024, PP_CAP=256*1024 };

static void verify(Kernel *k, const char *path, const char *pin, char *scratch) {
  FILE *f=fopen(path,"rb");
  char h[65];
  if (!f) refuse(k,errno==ENOENT ? "STALE" : "IO",path);
  size_t n=fread(scratch,1,TOOL_CAP+1,f);
  int failed=ferror(f);
  if (fclose(f) || failed) refuse(k,"IO",path);
  if (n>TOOL_CAP) refuse(k,"STALE",path);
  c_hash(k,scratch,n,h);
  if (memcmp(h,pin,64)) refuse(k,"STALE",path);
}

static void manifest(CUnit *u, const char *name, const char *prefix,
                     const char *strip, unsigned expected, char *scratch) {
  Kernel *k=u->k;
  const char *list=c_read(k,name,8192);
  c_print(&u->evidence,"manifest %s\n%s",name,list);
  unsigned count=0;
  for (const char *s=list; *s;) {
    const char *end=strchr(s,'\n');
    size_t n=strlen(strip);
    if (!end || (size_t)(end-s)<=66+n || strncmp(s+64,"  ",2) ||
        strncmp(s+66,strip,n)) refuse(k,"STALE",name);
    const char *start=s+66+n;
    char path[PATH_MAX];
    int z=snprintf(path,sizeof path,"%s%.*s",prefix,(int)(end-start),start);
    if (z<0 || (size_t)z>=sizeof path) refuse(k,"STALE",name);
    verify(k,path,s,scratch);
    s=end+1;
    ++count;
  }
  if (count!=expected) refuse(k,"STALE",name);
}

/* Select the first executable using the host search path, then hash it
   before any invocation and always exec the selected absolute pathname. */
static char *compiler(Kernel *k, const char *pin, char *scratch) {
  const char *p=getenv("PATH");
  char *file=allocate(k,PATH_MAX);
  while (p && *p) {
    size_t n=strcspn(p,":");
    if (*p=='/' && n+5<PATH_MAX) {
      memcpy(file,p,n);
      memcpy(file+n,"/tcc",5);
      struct stat st;
      if (!stat(file,&st) && S_ISREG(st.st_mode) && !access(file,X_OK)) {
        verify(k,file,pin,scratch);
        return file;
      }
    }
    p+=n;
    if (*p) ++p;
  }
  refuse(k,"IO","cannot locate the pinned TinyCC");
  return NULL;
}

/* No shell or inherited include variables. Bound the accepted output.
   All resources acquired here are released before returning an error. */
static int capture(const char *dir, char *const argv[], char *text) {
  FILE *out=tmpfile(), *err=tmpfile();
  int ok=0;
  if (out && err) {
    int o=fileno(out), e=fileno(err);
    pid_t pid=fork();
    if (!pid) {
      char *env[]={NULL};
      if (e==STDOUT_FILENO && (e=dup(e))<0) _exit(126);
      if (chdir(dir) || dup2(o,STDOUT_FILENO)<0 || dup2(e,STDERR_FILENO)<0)
        _exit(126);
      if (o!=STDOUT_FILENO && o!=STDERR_FILENO) close(o);
      if (e!=STDOUT_FILENO && e!=STDERR_FILENO) close(e);
      execve(argv[0],argv,env);
      _exit(127);
    }
    if (pid>0) {
      int status;
      pid_t done;
      do { done=waitpid(pid,&status,0); } while (done<0 && errno==EINTR);
      if (done==pid && WIFEXITED(status) && !WEXITSTATUS(status) &&
          !fseek(err,0,SEEK_SET) && fgetc(err)==EOF && !ferror(err) &&
          !fseek(out,0,SEEK_SET)) {
        size_t n=fread(text,1,PP_CAP+1,out);
        ok=n<=PP_CAP && !ferror(out) && !memchr(text,0,n);
        if (ok) text[n]=0;
      }
    }
  }
  if (out && fclose(out)) ok=0;
  if (err && fclose(err)) ok=0;
  return ok;
}

static void host(CUnit *u, char *tcc, const char *pins, char *scratch) {
  Kernel *k=u->k;
  struct utsname os;
  char *text=allocate(k,PP_CAP+1);
  if (uname(&os) || !capture(".",(char *[]){"/usr/bin/sw_vers",NULL},text))
    refuse(k,"IO","cannot identify host");
  if (strcmp(os.machine,"arm64") || strcmp(os.release,"25.4.0") ||
      strcmp(text,c_read(k,FIX "evidence/logs/p-os.out",1024)))
    refuse(k,"STALE","target OS or CPU");
  if (!capture(".",(char *[]){tcc,"-print-search-dirs",NULL},text))
    refuse(k,"IO","cannot check TinyCC search order");
  const char *end=strchr(text,'\n');
  if (!end || strncmp(text,"install: ",9) || end<=text+9 || end-text>PATH_MAX)
    refuse(k,"STALE","TinyCC installation");
  char includes[2*PATH_MAX], lib[2*PATH_MAX];
  int len=(int)(end-text-9);
  snprintf(includes,sizeof includes,"\ninclude:\n  %.*s/include\n  ",len,text+9);
  if (strncmp(end,includes,strlen(includes)))
    refuse(k,"STALE","first include directory");
  const char *sdk=end+strlen(includes), *next=strchr(sdk,'\n');
  if (!next || strncmp(next,"\nlibraries:\n",12) || next-sdk>=PATH_MAX ||
      strcmp(text,c_read(k,"build/search.dirs",PP_CAP)))
    refuse(k,"STALE","SDK search order");
  char path[PATH_MAX+1];
  memcpy(path,sdk,(size_t)(next-sdk));
  path[next-sdk]='/';
  path[next-sdk+1]=0;
  char actual[PATH_MAX], expected[PATH_MAX];
  if (!realpath(FIX "sdk",actual) || !realpath(path,expected) || strcmp(actual,expected))
    refuse(k,"STALE","SDK link does not resolve to the searched directory");
  snprintf(lib,sizeof lib,"%.*s/libtcc1.a",len,text+9);
  const char *key="\nlibtcc1:\n  ";
  const char *runtime=strstr(next,key);
  if (!runtime || strncmp(runtime+strlen(key),lib,strlen(lib)) ||
      strcmp(runtime+strlen(key)+strlen(lib),"\n"))
    refuse(k,"STALE","TinyCC support archive location");
  verify(k,lib,strchr(pins,'\n')+1,scratch);
  manifest(u,"profiles/headers.sha256",path,"sdk/",20,scratch);
}

static const char *body(Kernel *k, const char *stream, const char *pin) {
  const char *marker=strstr(pin,RETURN_MARKER);
  if (!marker) refuse(k,"STALE","missing return marker in pinned fixture");
  size_t n=(size_t)(marker-pin)+strlen(RETURN_MARKER);
  if (strncmp(stream,pin,n)) refuse(k,"STALE","header traversal or expanded typedefs");
  return stream+n;
}

static void preprocess(CUnit *u, char *tcc) {
  Kernel *k=u->k;
  char *plain=allocate(k,PP_CAP+1), *verbose=allocate(k,PP_CAP+1);
  char *macros=allocate(k,PP_CAP+1);
  /* Keep the logical name used by the original measurement. In particular
     __BASE_FILE__ and the return markers must agree without rewriting. */
  char dir[]="build/cpp.XXXXXX";
  char top[128], sub[128], file[128];
  if (!mkdtemp(dir)) refuse(k,"IO","cannot create preprocessing directory");
  snprintf(top,sizeof top,"%s/evidence",dir);
  snprintf(sub,sizeof sub,"%s/evidence/profile",dir);
  snprintf(file,sizeof file,"%s/" SRC,dir);
  int ok=!mkdir(top,0700) && !mkdir(sub,0700);
  FILE *f=ok ? fopen(file,"wb") : NULL;
  ok=f && fwrite(u->raw,1,u->length,f)==u->length;
  if (f && fclose(f)) ok=0;
  ok=ok && capture(dir,(char *[]){tcc,"-std=c11","-dM","-E",SRC,NULL},macros) &&
     capture(dir,(char *[]){tcc,"-std=c11","-vv","-E",SRC,NULL},verbose) &&
     capture(dir,(char *[]){tcc,"-std=c11","-E",SRC,NULL},plain);
  if (unlink(file)) ok=0;
  if (rmdir(sub)) ok=0;
  if (rmdir(top)) ok=0;
  if (rmdir(dir)) ok=0;
  if (!ok) refuse(k,"IO","preprocessor or scratch I/O failed");
  if (strcmp(macros,c_read(k,FIX "evidence/logs/p-pdefs.out",PP_CAP)))
    refuse(k,"STALE","macro environment changed");
  u->macros=macros;
  u->stream=plain;
  u->expanded=body(k,plain,c_read(k,FIX "evidence/logs/p-stream.out",PP_CAP));
  if (strcmp(u->expanded,body(k,verbose,c_read(k,FIX "evidence/logs/p-search.out",PP_CAP))))
    refuse(k,"STALE","preprocessor disagreement");
  char hash[65];
  c_hash(k,macros,strlen(macros),hash);
  c_print(&u->evidence,"macros %s %lu\n%s\n",hash,(unsigned long)strlen(macros),macros);
  c_hash(k,verbose,strlen(verbose),hash);
  c_print(&u->evidence,"traversal %s\n",hash);
  c_hash(k,plain,strlen(plain),hash);
  c_print(&u->evidence,"preprocessed %s %lu\n%s\n",hash,(unsigned long)strlen(plain),plain);
}

void c_profile(CUnit *u) {
  Kernel *k=u->k;
  char *scratch=allocate(k,TOOL_CAP+1);
  const char *pins=c_read(k,"profiles/compiler.sha256",256);
  if (strlen(pins)!=136 || strncmp(pins+64,"  -\n",4) || strcmp(pins+132,"  -\n"))
    refuse(k,"STALE","compiler pins");
  char *tcc=compiler(k,pins,scratch);
  c_print(&u->evidence,"target arm64-apple-darwin25.4.0\n"
    "TinyCC -std=c11 -E " SRC "\nincludes installation/include sdk\n"
    "defines none\ncompiler and runtime\n%s",pins);
  manifest(u,"profiles/fixture.sha256",FIX,"",14,scratch);
  host(u,tcc,pins,scratch);
  c_print(&u->evidence,"profile-data\n%sobservations\n%s",
    c_read(k,"profiles/darwin-arm64-c11.json",8192),
    c_read(k,FIX "evidence/logs/p-values.out",2048));
  preprocess(u,tcc);
}
