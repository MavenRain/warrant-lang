/* Exercise only this checkout's released CLI. Never write an expected goal. */
#define _DARWIN_C_SOURCE
#define _POSIX_C_SOURCE 200809L
#include <dirent.h>
#include <errno.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/wait.h>
#include <unistd.h>

#define CHECK(c) verify((c),#c,__LINE__)
#define RUN(status,...) cli(status,__VA_ARGS__,(const char *)NULL)
#define DB(status,...) RUN(status,"--db",db,__VA_ARGS__)
#define R3 "build/r3/"
#define GOALS "kernel/goals/r3/"
#define FIX "test/r3/"
#define CELL R3 "cell.lang"
#define DUAL R3 "dual.lang"
#define CONTEXTS R3 "contexts.lang"
#define HAS(s) CHECK(strstr(out,(s))!=NULL)
#define ERROR(s) CHECK(strstr(err,(s))!=NULL)
static char dir[]="build/s4-run.XXXXXX", capture[256], diagnostic[256];
static char out[8*1024*1024], err[16384];
static FILE *logfile;
static unsigned calls, proofs, negatives, preserved;

static void verify(int ok, const char *what, int line) {
  if (!ok) {
    fprintf(stderr,"s4:%d: %s after command %u in %s\n%.600s\n%.600s\n",
            line,what,calls,dir,out,err);
    exit(1);
  }
}

#include "s4-model.h"

static void path(char *dest, size_t cap, const char *base, const char *name,
                 const char *suffix) {
  int n=snprintf(dest,cap,"%s/%s%s",base,name,suffix);
  CHECK(n>0 && (size_t)n<cap);
}

static size_t load(const char *file, char *buf, size_t cap) {
  CHECK(cap>0);
  FILE *f=fopen(file,"rb");
  CHECK(f!=NULL);
  size_t n=fread(buf,1,cap,f);
  CHECK(n<cap && !ferror(f) && !fclose(f));
  buf[n]=0;
  return n;
}

static void write_file(const char *file, const char *data) {
  FILE *f=fopen(file,"wb");
  CHECK(f && fputs(data,f)>=0 && !fclose(f));
}

static void same_file(const char *first, const char *second) {
  FILE *f=fopen(first,"rb"), *g=fopen(second,"rb");
  CHECK(f && g);
  struct stat sa, sb;
  CHECK(!fstat(fileno(f),&sa) && !fstat(fileno(g),&sb));
  CHECK(sa.st_dev!=sb.st_dev || sa.st_ino!=sb.st_ino);
  char a[8192], b[8192];
  size_t n;
  do {
    n=fread(a,1,sizeof a,f);
    CHECK(n==fread(b,1,sizeof b,g) && !memcmp(a,b,n));
  } while (n);
  CHECK(feof(f) && feof(g) && !ferror(f) && !ferror(g));
  CHECK(!fclose(f) && !fclose(g));
}

static void cli(int expected, ...) {
  char *args[24]={"build/langc"};
  int n=1, status;
  const char *s;
  va_list ap;
  va_start(ap,expected);
  fprintf(logfile,"%u %s",++calls,args[0]);
  while ((s=va_arg(ap,const char *))) {
    CHECK(n<23);
    args[n++]=(char *)s;
    fprintf(logfile," %s",s);
  }
  va_end(ap);
  args[n]=NULL;
  fputc('\n',logfile);
  fflush(logfile);
  pid_t pid=fork();
  CHECK(pid>=0);
  if (!pid) {
    if (!freopen(capture,"wb",stdout) || !freopen(diagnostic,"wb",stderr)) _exit(125);
    execv(args[0],args);
    _exit(126);
  }
  CHECK(waitpid(pid,&status,0)==pid && WIFEXITED(status));
  size_t bytes=load(capture,out,sizeof out);
  load(diagnostic,err,sizeof err);
  fprintf(logfile,"exit=%d bytes=%lu\n",WEXITSTATUS(status),(unsigned long)bytes);
  if (bytes<16384) fputs(out,logfile);
  fputs(err,logfile);
  fflush(logfile);
  CHECK(WEXITSTATUS(status)==expected);
}

static const struct {
  const char *source;
  const char *names[48];
} suites[]={
  {CELL,{"bitSet","eliminate","codesSet","rowsAt","covers","distinct","identify",
    "reflect","onlyFactor","tableCovers","tableIndex","leftUnit","rightUnit",
    "associate","mapAsBind","foldLeaf","foldNode","sequencing","foldUnique",
    "tableLeft","tableRight","tableAssoc","stops","reachable","requests",
    "continuations","maps","interpreter","checkedCell","passCell","afterPassing",
    "thirteen","slots","slotInjective","numberedRows",NULL}},
  {DUAL,{"emptyAndAppend","appendAssoc","headStep","walkAppend","summaryEmpty",
    "summaryAppend","twUnits","twAssoc","swapped","reversal","actionUnit",
    "actionProduct","now","contextual","multiplyRelated","xorUnits","xorAssoc",
    "countWitness","impossibleCount","separateLogs","counits","coassociate",
    "produces","uniquePrefix","work","twoSteps","initial","addHistory","advance",
    "contextLaw","parityBoth","recoverParity","noChange","evolves","residuals",
    "stable","delayedWitness","impossibleFuture","checkedDual","byClass",
    "passDual","afterDual",NULL}},
  {CONTEXTS,{"stateTables","stateCodes","timesTable","contextTable","projectTable",
    "recovers","allContexts","congruent","hideOnlyFlag","oneSide","separated",
    "suffixOrder","classUnits","classAssoc","onClasses","finiteHistory",
    "classEmpty","classAppend","classAction","checkedContexts","passContexts","afterContexts",
    "simulate","probeWalk","probeAnswers","recoverProbes","checkedProbes",NULL}}
};

/* No unchecked goal files and no duplicates across programs. Missing
 * files fail when the checker reads each expected statement. */
static void goal_inventory(void) {
  DIR *d=opendir(GOALS);
  CHECK(d!=NULL);
  struct dirent *entry;
  while ((entry=readdir(d))) {
    const char *file=entry->d_name;
    if (!strcmp(file,".") || !strcmp(file,"..")) continue;
    const char *ext=strrchr(file,'.');
    CHECK(ext && !strcmp(ext,".goal"));
    size_t n=(size_t)(ext-file);
    int matches=!strcmp(file,"countClaim.goal");
    for (size_t i=0;i<sizeof suites/sizeof suites[0];i++) {
      for (int j=0;suites[i].names[j];j++) {
        const char *name=suites[i].names[j];
        if (strlen(name)==n && !strncmp(file,name,n)) matches++;
      }
    }
    if (matches!=1) fprintf(stderr,"S4 goal %s occurs %d times\n",file,matches);
    CHECK(matches==1);
  }
  CHECK(!closedir(d));
}

static void digest(char dest[65], const char *p) {
  CHECK(p && strspn(p,"0123456789abcdef")==64);
  memcpy(dest,p,64);
  dest[64]=0;
}

static void result(const char *name, const char *pin) {
  char goal[160], hex[65];
  load(pin,goal,sizeof goal);
  size_t length=strlen(name);
  CHECK(!strncmp(goal,name,length) && goal[length]==' ');
  digest(hex,goal+length+1);
  CHECK(!strcmp(goal+length+65,"\n"));
  CHECK(!strncmp(out,"PROVED ",7) && !strncmp(out+7,name,length));
  const char *p=out+7+length;
  const char *labels[]={" theorem="," goal="," assumptions="," dependencies="};
  for (int i=0;i<4;i++) {
    CHECK(!strncmp(p,labels[i],strlen(labels[i])));
    p+=strlen(labels[i]);
    digest(hex,p);
    if (i==1) CHECK(!strncmp(hex,goal+length+1,64));
    p+=64;
  }
  CHECK(!strcmp(p,"\n"));
  ERROR("search=0\n");
}

static void record_inventory(const char *external) {
  struct stat se, sl;
  CHECK(!stat(external,&se) && S_ISDIR(se.st_mode));
  CHECK(!stat("build/r3",&sl) && S_ISDIR(sl.st_mode));
  CHECK(se.st_dev!=sl.st_dev || se.st_ino!=sl.st_ino);
  DIR *d=opendir(external);
  CHECK(d!=NULL);
  struct dirent *entry;
  while ((entry=readdir(d))) {
    const char *file=entry->d_name;
    if (!strcmp(file,".") || !strcmp(file,"..")) continue;
    const char *ext=strrchr(file,'.');
    CHECK(ext && !strcmp(ext,".record"));
    size_t n=(size_t)(ext-file);
    int matches=0;
    for (size_t i=0;i<sizeof suites/sizeof suites[0];i++) {
      for (int j=0;suites[i].names[j];j++) {
        const char *name=suites[i].names[j];
        if (strlen(name)==n && !strncmp(file,name,n)) matches++;
      }
    }
    if (matches!=1) fprintf(stderr,"S4 record %s occurs %d times\n",file,matches);
    CHECK(matches==1);
  }
  CHECK(!closedir(d));
}

static void records(const char *external) {
  if (external) record_inventory(external);
  const char *ids=external ? R3 "offline" : R3 "identities";
  FILE *f=fopen(ids,"wb");
  CHECK(f!=NULL);
  for (size_t i=0;i<sizeof suites/sizeof suites[0];i++) {
    const char *source=suites[i].source;
    for (int j=0;suites[i].names[j];j++) {
      const char *name=suites[i].names[j];
      char pin[256], local[256], record[4096], verdict[512]={0};
      path(pin,sizeof pin,"kernel/goals/r3",name,".goal");
      path(local,sizeof local,"build/r3",name,".record");
      path(record,sizeof record,external ? external : "build/r3",name,".record");
      if (!external) {
        RUN(0,"prove",source,"--expect",pin,"-o",local);
        result(name,pin);
        CHECK(strlen(out)<sizeof verdict);
        strcpy(verdict,out);
      }
      RUN(0,"replay",source,"--expect",pin,"--offline",record);
      result(name,pin);
      if (external) same_file(local,record);
      else CHECK(!strcmp(verdict,out));
      CHECK(fputs(out,f)>=0);
      proofs++;
    }
  }
  CHECK(!fclose(f));
  if (external) same_file(ids,R3 "identities");
}

static void proof_controls(void) {
  char dest[256];
  path(dest,sizeof dest,dir,"false",".record");
  RUN(1,"prove",R3 "counter.lang","--expect",GOALS "countClaim.goal","-o",dest);
  CHECK(!strcmp(out,"REFUTED BIT_WITNESS\n"));
  ERROR("BIT_WITNESS: countClaim:");
  ERROR("b0 and b1");
  CHECK(access(dest,F_OK) && errno==ENOENT);
  RUN(1,"replay",DUAL,"--expect",GOALS "checkedDual.goal",
      "--offline",R3 "checkedDual.record","--conversion","1");
  HAS("OPEN CONVERSION_LIMIT");
  RUN(1,"replay",DUAL,"--expect",GOALS "checkedDual.goal",
      "--offline",R3 "passDual.record");
  HAS("INVALID STALE");
  RUN(1,"replay",R3 "counter.lang","--expect",GOALS "checkedDual.goal",
      "--offline",R3 "checkedDual.record");
  HAS("INVALID STALE");
}

#define UNEQUAL(file,decl) {FIX "bad-" file ".lang","TYPE_REFL: " #decl ":"}
#define MISTYPED(file,decl) {FIX "bad-" file ".lang","TYPE_MISMATCH: " #decl ":"}
struct refusal { const char *suffix, *why; };
static const struct refusal cells[]={
  UNEQUAL("bit",unequal), UNEQUAL("global",allSets), UNEQUAL("size",smaller),
  UNEQUAL("invariance",arbitrary), MISTYPED("set-target",unrestricted),
  MISTYPED("tree",naked), UNEQUAL("right",forget), MISTYPED("reply",wrongReply),
  UNEQUAL("row",missed), UNEQUAL("code",duplicateCode), UNEQUAL("bind",changeArm),
  UNEQUAL("fail",swallow), UNEQUAL("reach",missingRow), UNEQUAL("mixed",future),
  UNEQUAL("image",sample), UNEQUAL("missing-child",justLeaves), UNEQUAL("cost",justRoot),
  UNEQUAL("index",tooFew), UNEQUAL("roundtrip",wrongIndex),
  {NULL,NULL}
};
static const struct refusal duals[]={
  MISTYPED("word",bareWord), UNEQUAL("action",wrongStep),
  UNEQUAL("duplicate",forgetFirst), UNEQUAL("work",tooShort),
  UNEQUAL("unit",notUnit), UNEQUAL("assoc",notAssoc), UNEQUAL("swap",sameOrder),
  UNEQUAL("parity",oneExtra), MISTYPED("update",erasedEvent),
  UNEQUAL("count",exactOnParity), UNEQUAL("count-bit",countEquality),
  UNEQUAL("log",eraseLog), UNEQUAL("tally",lengthTable), UNEQUAL("later",sameFuture),
  UNEQUAL("residual",sameStream), MISTYPED("transition",forgetState),
  MISTYPED("dual",staleObserver), UNEQUAL("section",omitOdd), {NULL,NULL}
};
static const struct refusal contexts[]={
  UNEQUAL("left",onlyPrefix), UNEQUAL("right-only",onlySuffix),
  UNEQUAL("suffix",forwardSuffix), UNEQUAL("flag",leak),
  MISTYPED("contexts",constantView), UNEQUAL("probe",staleReply),
  MISTYPED("probe-package",forgetSecond), {NULL,NULL}
};

static void fixture_inventory(void) {
  const struct refusal *groups[]={cells,duals,contexts};
  const char *controls[]={"counter.lang","change.lang","break.lang",
    "dual-change.lang","dual-break.lang","context-change.lang","context-break.lang"};
  size_t prefix=strlen(FIX);
  DIR *d=opendir(FIX);
  CHECK(d!=NULL);
  struct dirent *entry;
  while ((entry=readdir(d))) {
    const char *file=entry->d_name;
    if (!strcmp(file,".") || !strcmp(file,"..")) continue;
    const char *ext=strrchr(file,'.');
    CHECK(ext && !strcmp(ext,".lang"));
    int matches=0;
    for (size_t i=0;i<sizeof groups/sizeof groups[0];i++) {
      for (const struct refusal *r=groups[i];r->suffix;r++) {
        CHECK(!strncmp(r->suffix,FIX,prefix));
        if (!strcmp(file,r->suffix+prefix)) matches++;
      }
    }
    for (size_t i=0;i<sizeof controls/sizeof controls[0];i++)
      if (!strcmp(file,controls[i])) matches++;
    if (matches!=1) fprintf(stderr,"S4 fixture %s occurs %d times\n",file,matches);
    CHECK(matches==1);
  }
  CHECK(!closedir(d));
}

static void check_source(const char *source, const struct refusal *items) {
  char file[256], module[256], sentinel[32];
  static char text[128*1024];
  path(file,sizeof file,dir,"bad",".lang");
  path(module,sizeof module,dir,"never",".wasm");
  RUN(0,"check",source);
  CHECK(!strcmp(out,"ok\n"));
  size_t n=load(source,text,sizeof text);
  CHECK(n && text[n-1]=='\n');
  for (;items->suffix;items++) {
    fprintf(logfile,"append %s to %s\n",items->suffix,source);
    load(items->suffix,text+n,sizeof text-n);
    write_file(file,text);
    RUN(1,"check",file);
    ERROR(items->why);
    negatives++;
  }
  CHECK(!unlink(file));
  RUN(1,"build",source,"-o",module);
  ERROR("REFUSE_LOWER: SetAt:");
  CHECK(access(module,F_OK) && errno==ENOENT);
  write_file(module,"preserve\n");
  RUN(1,"build",source,"-o",module);
  ERROR("REFUSE_LOWER: SetAt:");
  load(module,sentinel,sizeof sentinel);
  CHECK(!strcmp(sentinel,"preserve\n") && !unlink(module));
}

/* Every call reopens the database. Compare complete views, even after a
 * failed repair with a durable obligation outside the root. */
static void get_root(char root[65]) {
  CHECK(!strncmp(out,"root ",5));
  digest(root,out+5);
}

static char *snapshot(const char *db, const char *root) {
  DB(0,"query",root,"dump");
  char *s=strdup(out);
  CHECK(s && *s);
  return s;
}

static void compare_view(const char *db, const char *root, const char *view) {
  DB(0,"root");
  CHECK(!strncmp(out,root,64));
  DB(0,"query",root,"dump");
  CHECK(!strcmp(view,out));
}

static void failed_update(const char *db, const char *root, const char *view,
                          const char *file, const char *code, const char *name) {
  DB(1,"update",root,file);
  ERROR(code);
  ERROR(name);
  char detail[65];
  const char *p=strstr(err,"detail=");
  CHECK(p!=NULL);
  digest(detail,p+7);
  DB(0,"query",root,"obligation",detail);
  HAS(code);
  HAS(name);
  HAS("source=");
  HAS("site=");
  compare_view(db,root,view);
  preserved++;
}

struct transaction {
  const char *id, *file, *bundle, *spec, *test, *change, *bad, *code, *blame;
  const char *add_counts, *update_counts;
  int replayed;
};

static void inspect(const char *db, const char *root, const struct transaction *t,
                    char key[65]) {
  DB(0,"query",root,"name",t->bundle);
  digest(key,out);
  DB(0,"query",root,"evidence",t->bundle);
  HAS("proof=1 ");
  DB(0,"query",root,"evidence",t->spec);
  HAS("role=spec proof=1 ");
  HAS(t->bundle);
  DB(0,"query",root,"evidence",t->test);
  HAS("role=test ");
  if (!strcmp(t->id,"contexts")) {
    DB(0,"query",root,"evidence","checkedProbes");
    HAS("proof=1 ");
    HAS("checkedContexts");
  }
}

static void transaction(const struct transaction *t) {
  char db[256], copy[256], root[65], next[65], old[65], key[65];
  path(db,sizeof db,dir,t->id,".db");
  path(copy,sizeof copy,dir,t->id,"-copy.db");
  DB(0,"init");
  get_root(root);
  DB(0,"add",root,t->file,"--spec",t->spec,"--test",t->test);
  get_root(root);
  HAS(t->add_counts);
  HAS("tests=1 specs=1 ");
  inspect(db,root,t,old);
  DB(0,"query",root,"hash",old);
  CHECK(!strncmp(out,"hash ",5) && !strncmp(out+5,old,64));
  char *object=strdup(out);
  CHECK(object!=NULL);
  char *before=snapshot(db,root);
  if (!strcmp(t->id,"dual"))
    failed_update(db,root,before,FIX "dual-change.lang","REPAIR_REQUIRED","noChange:");
  DB(0,"update",root,t->change);
  get_root(next);
  HAS(t->update_counts);
  if (t->replayed) { HAS("replayed="); CHECK(!strstr(out,"replayed=0 ")); }
  HAS("tests=1 specs=1 ");
  CHECK(strcmp(root,next)!=0);
  inspect(db,next,t,key);
  CHECK(strcmp(key,old)!=0);
  char *after=snapshot(db,next);
  CHECK(strcmp(before,after)!=0);
  DB(0,"query",root,"dump");
  CHECK(!strcmp(before,out));
  DB(0,"query",next,"hash",old);
  CHECK(!strcmp(object,out));
  free(object);
  failed_update(db,next,after,t->bad,t->code,t->blame);
  DB(0,"export",next,copy);
  compare_view(copy,next,after);
  inspect(copy,next,t,old);
  CHECK(!strcmp(key,old));
  free(before);
  free(after);
}

static void check_store(void) {
  const struct transaction cases[]={
    {"cell",CELL,"checkedCell","afterPassing","failureTest",FIX "change.lang",
     FIX "break.lang","TYPE_MISMATCH","checkedCell:",
     "bindings=128 typed=128 reused=0 rehashed=0 replayed=0 ",
     "bindings=4 typed=1 reused=3 rehashed=3 ",1},
    {"dual",DUAL,"checkedDual","afterDual","dualTest",R3 "repair.lang",
     FIX "dual-break.lang","TYPE_MISMATCH","advance:",
     "bindings=181 typed=181 reused=0 rehashed=0 replayed=0 ",
     "bindings=37 typed=37 reused=0 rehashed=0 replayed=0 ",0},
    {"contexts",CONTEXTS,"checkedContexts","afterContexts","contextTest",
     FIX "context-change.lang",FIX "context-break.lang","TYPE_REFL","finiteHistory:",
     "bindings=219 typed=219 reused=0 rehashed=0 replayed=0 ",
     "bindings=6 typed=1 reused=5 rehashed=5 ",1}
  };
  for (size_t i=0;i<sizeof cases/sizeof cases[0];i++) transaction(&cases[i]);
}

static void finish(void) {
  DIR *d=opendir(dir);
  CHECK(d!=NULL);
  struct dirent *entry;
  while ((entry=readdir(d))) {
    if (!strcmp(entry->d_name,".") || !strcmp(entry->d_name,"..")) continue;
    char file[512];
    path(file,sizeof file,dir,entry->d_name,"");
    CHECK(!unlink(file));
  }
  CHECK(!closedir(d) && !rmdir(dir));
}

int main(int argc, char **argv) {
  if (argc!=1 && (argc!=3 || strcmp(argv[1],"--offline") || !*argv[2])) {
    fprintf(stderr,"usage: build/s4-tests [--offline RECORD_DIRECTORY]\n");
    return 2;
  }
  const char *external=argc==3 ? argv[2] : NULL;
  CHECK(mkdtemp(dir)!=NULL);
  path(capture,sizeof capture,dir,"stdout","");
  path(diagnostic,sizeof diagnostic,dir,"stderr","");
  logfile=fopen(external ? "build/s4-offline.log" : "build/s4-tests.log","wb");
  CHECK(logfile!=NULL);
  goal_inventory();
  if (!external) {
    fixture_inventory();
    check_commands();
    check_contexts();
    check_source(CELL,cells);
    check_source(DUAL,duals);
    check_source(CONTEXTS,contexts);
    check_store();
  }
  records(external);
  if (!external) proof_controls();
  CHECK(!fclose(logfile));
  finish();
  if (external) printf("S4 offline: %u records and identities matched\n",proofs);
  else printf("S4: %u commands, %u proofs replayed, %u rejected terms, "
              "%u preserved roots, 1 refutation\n",calls,proofs,negatives,preserved);
  return 0;
}
