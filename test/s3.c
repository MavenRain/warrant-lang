/* Exercise the released CLI. A separate process owns every transaction. */
#define _DARWIN_C_SOURCE
#define _POSIX_C_SOURCE 200809L
#include <dirent.h>
#include <errno.h>
#include <signal.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/wait.h>
#include <unistd.h>
#include "kernel/digest.h"
#include "sqlite3.h"

#define FIX "test/store/"
#define RUN(...) run_cli(__VA_ARGS__, (const char *)NULL)
#define CHECK(cond) verify((cond),#cond,__LINE__)
#define HAS(text) CHECK(strstr(output,(text))!=NULL)
static char dir[]="build/s3-run.XXXXXX", db[256], input[256], capture[256];
static char root[65], output[8*1024*1024];
static FILE *logfile;
static pid_t crash_pid;
static unsigned assertions, calls, refusals, snapshots;

static void reap_crash(void) {
  if (crash_pid>0) {
    kill(crash_pid,SIGKILL);
    waitpid(crash_pid,NULL,0);
    crash_pid=0;
  }
}

static void verify(int cond, const char *what, int line) {
  if (!cond) {
    reap_crash();
    fprintf(stderr,"s3:%d: %s after command %u\n%.1200s\n",line,what,calls,output);
    exit(1);
  }
  assertions++;
}

static void write_text(const char *path, const char *data) {
  FILE *f=fopen(path,"wb");
  CHECK(f && fputs(data,f)>=0 && !fclose(f));
}

static void run_cli(int exit_code, const char *verb, ...) {
  char *args[32]={"build/langc","--db",db,(char *)verb};
  va_list ap;
  va_start(ap,verb);
  int n=4;
  const char *arg;
  while ((arg=va_arg(ap,const char *))) {
    CHECK(n<31);
    args[n++]=(char *)arg;
  }
  va_end(ap);
  args[n]=NULL;
  ++calls;
  fprintf(logfile,"%u %s",calls,verb);
  for (int i=4;i<n;i++) fprintf(logfile," %s",args[i]);
  fputc('\n',logfile);
  fflush(logfile);
  pid_t pid=fork();
  CHECK(pid>=0);
  if (!pid) {
    if (!freopen(capture,"wb",stdout) || dup2(1,2)<0) _exit(125);
    execv(args[0],args);
    _exit(126);
  }
  int status;
  CHECK(waitpid(pid,&status,0)==pid);
  FILE *f=fopen(capture,"rb");
  CHECK(f!=NULL);
  size_t bytes=fread(output,1,sizeof output-1,f);
  CHECK(!ferror(f) && feof(f) && !fclose(f));
  output[bytes]=0;
  fprintf(logfile,"status %d bytes %lu\n",status,(unsigned long)bytes);
  if (bytes<16384 || exit_code) fputs(output,logfile);
  fflush(logfile);
  CHECK(WIFEXITED(status) && WEXITSTATUS(status)==exit_code);
}

static void get_key(char key[65], const char *p) {
  CHECK(p && strspn(p,"0123456789abcdef")==64);
  memcpy(key,p,64);
  key[64]=0;
}

static void advance(void) {
  CHECK(!strncmp(output,"root ",5));
  get_key(root,output+5);
}

static void start(const char *name) {
  snprintf(db,sizeof db,"%s/%s.db",dir,name);
  RUN(0,"init");
  advance();
}

static void query(const char *form, const char *arg) {
  RUN(0,"query",root,form,arg);
}

static void identity(const char *name, char key[65]) {
  query("name",name);
  get_key(key,output);
}

static char *dump(void) {
  RUN(0,"query",root,"dump");
  char *p=strdup(output);
  CHECK(p!=NULL);
  return p;
}

static void unchanged(char *before) {
  RUN(0,"root");
  CHECK(!strncmp(output,root,64));
  RUN(0,"query",root,"dump");
  CHECK(!strcmp(before,output));
  free(before);
  snapshots++;
}

static void failed(char *before, const char *code, const char *blame) {
  HAS(code);
  HAS(blame);
  char key[65];
  const char *p=strstr(output,"detail=");
  CHECK(p!=NULL);
  get_key(key,p+7);
  query("obligation",key);
  HAS(code);
  HAS(blame);
  HAS("source=");
  const char *span=strstr(output,"span="), *site=strstr(output,"site=");
  int l1=0, c1=0, l2=0, c2=0, sl=0, sc=0;
  CHECK(span && sscanf(span,"span=%d:%d-%d:%d",&l1,&c1,&l2,&c2)==4 &&
        l1>=1 && c1>=1 && l2>=l1 && c2>=1 && (l2>l1 || c2>=c1));
  CHECK(site && sscanf(site,"site=%d:%d",&sl,&sc)==2 && sl>=1 && sc>=1);
  if (!strcmp(blame,"staysZero:")) {
    HAS("span=1:1-1:37 site=1:33");
    HAS("1 vs 0");
    const char *source=strstr(output,"source="), *change=strstr(output,"submission=");
    char a[65], b[65];
    CHECK(source && change);
    get_key(a,source+7);
    get_key(b,change+11);
    CHECK(strcmp(a,b)!=0);
  }
  if (!strcmp(code,"REFUSE_LOWER") && !strcmp(blame,"high:")) {
    const char *source=strstr(output,"source="), *change=strstr(output,"submission=");
    CHECK(source && change && !strncmp(source+7,change+11,64));
    HAS("span=1:1-1:");
  }
  if (!strcmp(code,"REFUSE_AXIOM") && !strcmp(blame,"unsound:"))
    HAS("span=1:1-1:20 site=1:17");
  if (!strcmp(code,"REFUSE_DATA") && !strcmp(blame,"Bad:"))
    HAS("span=2:1-2:16 site=2:1");
  if (!strcmp(code,"ROLE") && !strcmp(blame,"bumpTest:"))
    HAS("span=6:1-6:32 site=6:");
  refusals++;
  unchanged(before);
}

static void reject(const char *verb, const char *file, const char *code, const char *blame) {
  char *before=dump();
  RUN(1,verb,root,file);
  failed(before,code,blame);
}

static void submit(const char *verb, const char *text) {
  write_text(input,text);
  RUN(0,verb,root,input);
  CHECK(!unlink(input));
  advance();
}

static void bad(const char *verb, const char *text, const char *code, const char *blame) {
  write_text(input,text);
  reject(verb,input,code,blame);
  CHECK(!unlink(input));
}

static void base(const char *file) {
  start(file);
  RUN(0,"add",root,FIX "base.lang","--test","bumpTest","--spec","limitSpec");
  advance();
  HAS("typed=7 ");
  HAS("tests=1 ");
  HAS("specs=1 ");
  HAS("proofs=1 ");
}

static void reuse(void) {
  base("reuse");
  char n[65], mid[65], leaf[65], steady[65], newer[65], old[65];
  strcpy(old,root);
  identity("n",n);
  identity("middle",mid);
  identity("leaf",leaf);
  identity("steady",steady);
  query("type","middle");
  CHECK(!strcmp(output,"Nat\n"));
  query("hash",mid);
  HAS(n);
  HAS("type Nat\n");
  query("callers","n");
  HAS("middle ");
  HAS("agrees ");
  HAS("bumpTest ");
  CHECK(!strstr(output,"leaf ") && !strstr(output,"limitSpec "));
  query("dependents","n");
  HAS("middle ");
  HAS("leaf ");
  HAS("limitSpec ");
  HAS("bumpTest ");
  HAS("agrees ");
  CHECK(!strstr(output,"steady "));
  query("signature","Nat");
  HAS("middle ");
  HAS("leaf ");
  HAS("steady ");
  CHECK(!strstr(output,"agrees "));
  query("evidence","agrees");
  HAS("unfold middle ");
  HAS("unfold leaf ");
  HAS("unfold n ");
  reject("add",FIX "base.lang","DUPLICATE","n:");
  bad("update","def n := b1\n","REPAIR_REQUIRED","middle:");
  bad("update","def n := 3\n","SPEC_FAILED","limitSpec:");
  bad("update","def n := natAdd 18446744073709551615 1\n","REFUSE_TRAP","n:");
  bad("update","def n := leaf\n","REFUSE_REC","n:");
  bad("add","def wrong : Bit := n\n","TYPE_MISMATCH","wrong:");
  bad("add","def gone := nowhere\n","NAME_UNKNOWN","gone:");
  bad("add","def unknown := _\n","MISSING_PROOF","unknown:");
  bad("add","axiom unsound : Nat\n","REFUSE_AXIOM","unsound:");
  bad("add","def okLine := 0\nfamily Bad := C\n","REFUSE_DATA","Bad:");
  RUN(2,"query",root,"bogusForm","nonexistent");
  RUN(0,"update",root,FIX "one.lang");
  advance();
  HAS("typed=1 ");
  HAS("reused=5 ");
  HAS("rehashed=5 ");
  HAS("tests=1 ");
  HAS("specs=1 ");
  HAS("proofs=1 ");
  CHECK(!strstr(output,"replayed=0 "));
  identity("n",newer);
  CHECK(strcmp(n,newer)!=0);
  identity("middle",newer);
  CHECK(strcmp(mid,newer)!=0);
  identity("leaf",newer);
  CHECK(strcmp(leaf,newer)!=0);
  identity("steady",newer);
  CHECK(!strcmp(steady,newer));
  query("hash",mid);
  HAS(n);
  RUN(0,"query",old,"name","middle");
  HAS(mid);
  char *before=dump();
  RUN(1,"update",old,FIX "one.lang");
  HAS("STALE_ROOT");
  unchanged(before);
  query("type","leaf");
  CHECK(!strcmp(output,"Nat\n"));
}

static void invalidations(void) {
  base("direct");
  RUN(0,"add",root,FIX "zero-law.lang");
  advance();
  reject("update",FIX "one.lang","TYPE_REFL","staysZero:");
  base("indirect");
  RUN(0,"add",root,FIX "hidden.lang");
  advance();
  query("evidence","indirect");
  HAS("unfold n ");
  reject("update",FIX "one.lang","TYPE_REFL","indirect:");
  start("test");
  write_text(input,"def n := 0\ndef smoke : Bit := natEq n 0\n");
  RUN(0,"add",root,input,"--test","smoke");
  advance();
  CHECK(!unlink(input));
  reject("update",FIX "one.lang","TEST_FAILED","smoke:");
  bad("update","def smoke := 1\n","ROLE_TYPE","smoke:");
  start("safety");
  submit("add","def n := 0\ndef total := natAdd 18446744073709551615 n\n");
  reject("update",FIX "one.lang","REFUSE_TRAP","total:");
  start("index");
  submit("add","def n := 2\ndef index : Fin n := 1\n");
  reject("update",FIX "one.lang","REFUSE_INDEX","index:");
  submit("update","def n := 3\n");
  HAS("typed=1 ");
  HAS("reused=1 ");
  start("entry");
  RUN(0,"add",root,"proofs/safe.lang","--entries");
  advance();
  HAS("entries=4 ");
  bad("update","def cap : Nat -> Nat := fun n => n\n","REFUSE_TRAP","addPrice:");
  submit("add","def unrelated := b1\n");
  bad("update","def high : Nat -> Nat := fun n => (fun (k : Nat) => k) n\n",
      "REFUSE_LOWER","high:");
  start("faces");
  RUN(0,"add",root,"test/kernel/adder.lang");
  advance();
  query("type","fullAdderStep");
  HAS("PathP");
  RUN(0,"add",root,"test/replay/chain.lang");
  advance();
  bad("update","def get : Bit -> Bit := fun x => b1\n","TYPE_REFL","proof:");
}

static void repairs(void) {
  start("inferred");
  RUN(0,"add",root,FIX "inferred.lang");
  advance();
  query("signature","Nat -> Nat");
  HAS("seed ");
  HAS("forward ");
  reject("update",FIX "partial.lang","REPAIR_REQUIRED","last:");
  reject("update",FIX "bad-repair.lang","TYPE_REFL","result:");
  RUN(0,"update",root,FIX "repair.lang");
  advance();
  HAS("typed=4 ");
  HAS("reused=0 ");
  query("signature","Nat -> Bit");
  HAS("seed ");
  HAS("forward ");
  query("type","last");
  CHECK(!strcmp(output,"Bit\n"));
  start("shield");
  submit("add","def key := 0\ndef linked : Nat := key\ndef far := linked\n");
  bad("update","def key := b0\ndef linked : Nat := 1\n","REPAIR_REQUIRED","far:");
  submit("update","def key := b0\ndef linked : Nat := 1\ndef far := linked\n");
  HAS("typed=3 ");
  start("interface");
  submit("add","def size := 2\ndef index : Fin size := 0\ndef use := index\n");
  bad("update","def size := 3\n","REPAIR_REQUIRED","use:");
  submit("update","def size := 3\ndef use := index\n");
  HAS("typed=2 ");
  HAS("reused=1 ");
}

static void check_rename(const char *count);

static void aliases(void) {
  start("names");
  submit("add","def firstId := fun (x : Nat) => x\n"
               "def secondId := fun (hidden : Nat) => hidden\n"
               "def local := fun (firstId : Nat) => firstId\n"
               "def a := firstId 7\ndef b := secondId 7\n");
  char x[65], y[65], a[65], b[65], old[65];
  identity("firstId",x);
  identity("secondId",y);
  CHECK(!strcmp(x,y));
  identity("local",y);
  CHECK(!strcmp(x,y));
  identity("a",a);
  identity("b",b);
  CHECK(!strcmp(a,b));
  query("callers","firstId");
  HAS("a ");
  CHECK(!strstr(output,"\nb ") && !strstr(output,"local "));
  char *before=dump();
  RUN(1,"rename",root,"firstId","secondId");
  HAS("DUPLICATE");
  unchanged(before);
  before=dump();
  RUN(1,"rename",root,"firstId","Nat");
  HAS("REFUSE_NAME");
  unchanged(before);
  strcpy(old,root);
  RUN(0,"rename",root,"firstId","renamed");
  advance();
  check_rename("5");
  HAS("bindings=1 ");
  HAS("typed=0 ");
  HAS("rehashed=0 ");
  identity("renamed",y);
  CHECK(!strcmp(x,y));
  identity("a",y);
  CHECK(!strcmp(a,y));
  RUN(0,"query",old,"name","firstId");
  HAS(x);
  RUN(1,"query",root,"name","firstId");
  HAS("NOT_FOUND");
  submit("update","def renamed := fun (x : Nat) => 9\n");
  HAS("reused=1 ");
  identity("b",y);
  CHECK(!strcmp(b,y));
  identity("a",y);
  CHECK(strcmp(a,y)!=0);
  submit("add","def firstId := 3\ndef later := renamed 3\n");
  query("callers","renamed");
  HAS("a ");
  HAS("later ");
  query("callers","firstId");
  CHECK(!*output);

  start("many");
  FILE *f=fopen(input,"wb");
  CHECK(f && fputs("def source := 0\n",f)>=0);
  for (unsigned i=0;i<512;i++) fprintf(f,"def caller%u := source\n",i);
  CHECK(!fclose(f));
  RUN(0,"add",root,input);
  advance();
  CHECK(!unlink(input));
  identity("caller511",x);
  RUN(0,"rename",root,"source","pivot");
  advance();
  check_rename("513");
  HAS("bindings=1 ");
  HAS("typed=0 ");
  HAS("rehashed=0 ");
  identity("caller511",y);
  CHECK(!strcmp(x,y));
  query("callers","pivot");
  unsigned hits=0;
  for (char *p=output;*p;p++) hits+=*p=='\n';
  CHECK(hits==512);
  RUN(0,"rename",root,"pivot","source");
  advance();
  HAS("bindings=1 ");
  identity("caller511",y);
  CHECK(!strcmp(x,y));
  query("refs","caller511");
  HAS("source ");
}

static sqlite3 *connect_db(void);
static void expect_row(sqlite3 *conn, const char *statement, const char *value);

/* Two equal types can name distinct bindings. A later divergence must
   leave inferred results following the selected interface. */
static void alias_rewire(void) {
  start("rewire");
  submit("add","def leftType : Type 0 := Nat\ndef rightType : Type 0 := Nat\n"
               "def item : leftType := 0\ndef copy := item\n"
               "def wrap := pair copy item\n");
  char hash[65], prior[65];
  identity("wrap",prior);
  submit("update","def item : rightType := 0\n");
  HAS("typed=1 ");
  HAS("reused=2 ");
  identity("wrap",hash);
  CHECK(!strcmp(prior,hash));
  query("evidence","copy");
  HAS("core rightType ");
  CHECK(!strstr(output,"core leftType "));
  submit("update","def leftType : Type 0 := Bit\n");
  HAS("reused=0 ");
  identity("wrap",hash);
  CHECK(!strcmp(prior,hash));
  query("signature","rightType");
  HAS("copy ");
  bad("add","def falseBit : Bit := copy\n","TYPE_MISMATCH","falseBit:");

  /* Inherited reference in saved evidence rewires cleanly across Kahn slot order. */
  start("evidence-rewire");
  submit("add","def k : Nat -> Type 0 := fun x => Nat\ndef f : Nat := 0\n"
               "def c : Nat := f\ndef b := 2\ndef a := 2\n");
  submit("update","def f : k a := 0\ndef c : Nat := f\n");
  submit("update","def f : k b := 0\n");
  HAS("typed=1 ");
  HAS("reused=1 ");
  HAS("rehashed=1 ");

  /* Non-inherited reference appearing only in saved evidence keeps Kahn order
     and refuses with REUSE_SHAPE rather than STORE_INVALID. */
  start("evidence-edge");
  submit("add","def P : Type 0 := Path (Nat -> Nat) (fun x => 0) (fun x => 0)\n"
               "def q : P := refl\ndef A : Type 0 := Nat\n");
  submit("update","def P : Type 0 := Path (Nat -> A) (fun x => 0) (fun x => 0)\n"
                  "def q : P := refl\n");
  bad("update","def P : Type 0 := Path (Nat -> Nat) (fun x => 0) (fun x => 0)\n",
      "REUSE_SHAPE","q:");

  /* Role flag errors: USAGE exits 2 without writing faults; ROLE blames the named binding. */
  start("role-diag");
  char *clean=dump();
  RUN(2,"add",root,FIX "base.lang","--bogus");
  HAS("USAGE");
  CHECK(!strstr(output,"agrees"));
  CHECK(!strstr(output,"detail="));
  sqlite3 *rc=connect_db();
  expect_row(rc,"SELECT count(*) FROM faults","0");
  CHECK(!sqlite3_close(rc));
  unchanged(clean);
  clean=dump();
  RUN(1,"add",root,FIX "base.lang","--test","bumpTest","--spec","bumpTest");
  failed(clean,"ROLE","bumpTest:");
}

/* Reopen all successful M0 inputs. Signature lookup forces a second
   process to decode the entire environment, including local binders. */
static void kernel_round_trips(void) {
  const char *names[]={"adder","bit","conversion","edge","glue","kan",
                       "paths","twists","ua","univalence","univalence1","words"};
  for (size_t i=0;i<sizeof names/sizeof *names;i++) {
    char file[96];
    snprintf(file,sizeof file,"test/kernel/%s.lang",names[i]);
    start(names[i]);
    RUN(0,"add",root,file);
    advance();
    query("signature","Nat");
    submit("add","def storeProbe : Nat := 13\n");
    HAS("typed=1 ");
    query("type","storeProbe");
    CHECK(!strcmp(output,"Nat\n"));
  }
  start("library");
  submit("add","def neg := bitNot b0\ndef negCopy := neg\n");
  query("refs","neg");
  CHECK(!strncmp(output,"bitNot ",7));
  char key[65], alias[65];
  get_key(key,output+7);
  query("hash",key);
  HAS(key);
  HAS("syntax ");
  HAS("body ");
  identity("bitNot",alias);
  CHECK(!strcmp(key,alias));
  query("type","bitNot");
  HAS("Pi");
  query("signature","Bit -> Bit");
  HAS("bitNot ");
  query("callers","bitNot");
  HAS("neg ");
  query("dependents","bitNot");
  HAS("negCopy ");
  query("evidence","bitNot");
  HAS("role=prelude ");
  HAS("release=");
  bad("update","def bitNot : Bit -> Bit := fun x => x\n","REFUSE_NAME","bitNot:");
}

/* The same object can be reached along two different live routes. */
static void reads(void) {
  start("reads");
  submit("add","def leftValue := 0\ndef rightValue := 0\n"
               "def fetch := leftValue\ndef proxy := fetch\n"
               "def readLaw : Path Nat proxy 0 := refl\n");
  query("evidence","readLaw");
  HAS("unfold leftValue ");
  CHECK(!strstr(output,"unfold rightValue "));
  submit("update","def fetch := rightValue\n");
  HAS("typed=1 ");
  HAS("reused=2 ");
  query("evidence","readLaw");
  HAS("unfold rightValue ");
  CHECK(!strstr(output,"unfold leftValue "));
  submit("update","def leftValue := 1\n");
  HAS("reused=0 ");
  bad("update","def rightValue := 1\n","TYPE_REFL","readLaw:");
  start("shape");
  submit("add","def itemType : Type 0 := Nat\ndef itemHere : itemType := 0\n");
  bad("update","def itemType : Type 0 := Bit\n","REUSE_SHAPE","itemHere:");
  submit("update","def itemType : Type 0 := Bit\ndef itemHere : itemType := b1\n");
  HAS("typed=2 ");
}

static void changed_contracts(void) {
  start("contracts");
  write_text(input,"def value := 0\ndef caseCheck := natEq value 0\n"
                   "def bound := natLe value 2\ndef exact : Path Nat value 0 := refl\n");
  RUN(0,"add",root,input,"--test","caseCheck","--spec","bound");
  advance();
  CHECK(!unlink(input));
  bad("update","def value := b1\ndef caseCheck := b0\ndef bound := value\n"
               "def exact : Path Bit value b1 := refl\n","TEST_FAILED","caseCheck:");
  bad("update","def value := b1\ndef caseCheck := value\ndef bound := b0\n"
               "def exact : Path Bit value b1 := refl\n","SPEC_FAILED","bound:");
  bad("update","def value := b1\ndef caseCheck := value\ndef bound := value\n"
               "def exact : Path Bit value b0 := refl\n","TYPE_REFL","exact:");
  submit("update","def value := b1\ndef caseCheck := value\ndef bound := value\n"
                  "def exact : Path Bit value b1 := refl\n");
  HAS("typed=4 ");
  HAS("tests=1 ");
  HAS("specs=1 ");
  HAS("proofs=1 ");

  start("universal");
  RUN(0,"add",root,"test/replay/chain.lang","--spec","proof");
  advance();
  HAS("specs=1 ");
  HAS("proofs=1 ");
  submit("update","def get : Bit -> Bit := fun x => (fun (y : Bit) => y) x\n");
  HAS("typed=1 ");
  HAS("reused=2 ");
  HAS("specs=1 ");
  HAS("proofs=1 ");
  bad("update","def get : Bit -> Bit := fun x => b0\n","TYPE_REFL","proof:");
  bad("update","def proof := 1\n","ROLE_TYPE","proof:");
  start("named-goal");
  write_text(input,"def n := 0\ndef goalType : Type 0 := Path Nat n 0\n"
                   "def observeGoal : goalType := refl\n");
  RUN(0,"add",root,input,"--spec","observeGoal");
  advance();
  HAS("specs=1 ");
  HAS("proofs=1 ");
  CHECK(!unlink(input));
  query("evidence","observeGoal");
  HAS("role=spec proof=1 ");
  reject("update",FIX "one.lang","TYPE_REFL","observeGoal:");
}

static sqlite3 *connect_db(void) {
  sqlite3 *conn=NULL;
  CHECK(sqlite3_open_v2(db,&conn,SQLITE_OPEN_READWRITE,NULL)==SQLITE_OK);
  return conn;
}

static void sql(sqlite3 *conn, const char *statement) {
  if (sqlite3_exec(conn,statement,NULL,NULL,NULL)!=SQLITE_OK) {
    fprintf(stderr,"%s\n",sqlite3_errmsg(conn));
    verify(0,statement,__LINE__);
  }
}

static void expect_row(sqlite3 *conn, const char *statement, const char *value) {
  sqlite3_stmt *q;
  CHECK(sqlite3_prepare_v2(conn,statement,-1,&q,NULL)==SQLITE_OK);
  CHECK(sqlite3_step(q)==SQLITE_ROW && sqlite3_column_type(q,0)!=SQLITE_NULL);
  CHECK(!strcmp((const char *)sqlite3_column_text(q,0),value));
  CHECK(sqlite3_step(q)==SQLITE_DONE && sqlite3_finalize(q)==SQLITE_OK);
}

static void check_rename(const char *count) {
  sqlite3 *conn=connect_db();
  expect_row(conn,"SELECT count(*) FROM history WHERE seq=2","1");
  expect_row(conn,"SELECT count(*) FROM live",count);
  expect_row(conn,"SELECT count(*) FROM editions",count);
  expect_row(conn,"SELECT count(*) FROM editions WHERE seq=2","0");
  expect_row(conn,"SELECT count(*) FROM objects WHERE born=2","0");
  expect_row(conn,"SELECT count(*) FROM edges WHERE seq=2","0");
  CHECK(!sqlite3_close(conn));
}

static void corruption(void) {
  base("redirect");
  sqlite3 *editor=connect_db();
  sql(editor,"UPDATE live SET name='forged' WHERE name='n'");
  CHECK(!sqlite3_close(editor));
  RUN(1,"rename",root,"forged","nextName");
  HAS("STORE_INVALID");
  editor=connect_db();
  expect_row(editor,"SELECT hash FROM roots ORDER BY seq DESC LIMIT 1",root);
  expect_row(editor,"SELECT count(*) FROM history WHERE seq=2","0");
  CHECK(!sqlite3_close(editor));
  base("missing-destination");
  editor=connect_db();
  sql(editor,"DELETE FROM live WHERE name='steady'");
  CHECK(!sqlite3_close(editor));
  RUN(1,"rename",root,"n","steady");
  HAS("STORE_INVALID");
  editor=connect_db();
  expect_row(editor,"SELECT hash FROM roots ORDER BY seq DESC LIMIT 1",root);
  expect_row(editor,"SELECT count(*) FROM faults","0");
  CHECK(!sqlite3_close(editor));
  base("missing-source");
  editor=connect_db();
  sql(editor,"DELETE FROM live WHERE name='n'");
  CHECK(!sqlite3_close(editor));
  RUN(1,"rename",root,"n","nextName");
  HAS("STORE_INVALID");
  editor=connect_db();
  expect_row(editor,"SELECT hash FROM roots ORDER BY seq DESC LIMIT 1",root);
  expect_row(editor,"SELECT count(*) FROM faults","0");
  CHECK(!sqlite3_close(editor));
  /* Unsealed objects.born tampering cannot leak future objects or hide superseded objects,
     and superseded editions must still verify against their root-authenticated seal. */
  base("born-check");
  char empty_root[65], seq1_obj[65], seq2_root[65], seq2_obj[65], seq3_obj[65];
  identity("n",seq1_obj);
  editor=connect_db();
  expect_row(editor,"SELECT count(*) FROM roots","2");
  sqlite3_stmt *rq=NULL;
  CHECK(sqlite3_prepare_v2(editor,"SELECT hash FROM roots WHERE seq=0",-1,&rq,NULL)==SQLITE_OK &&
        sqlite3_step(rq)==SQLITE_ROW);
  get_key(empty_root,(const char *)sqlite3_column_text(rq,0));
  CHECK(sqlite3_finalize(rq)==SQLITE_OK && !sqlite3_close(editor));
  RUN(0,"update",root,FIX "one.lang");
  advance();
  strcpy(seq2_root,root);
  identity("n",seq2_obj);
  submit("update","def n := 2\n");
  identity("n",seq3_obj);
  editor=connect_db();
  char born_sql[256];
  snprintf(born_sql,sizeof born_sql,"UPDATE objects SET born=0 WHERE hash='%s'",seq2_obj);
  sql(editor,born_sql);
  snprintf(born_sql,sizeof born_sql,"UPDATE objects SET born=999 WHERE hash='%s'",seq1_obj);
  sql(editor,born_sql);
  CHECK(!sqlite3_close(editor));
  RUN(1,"query",empty_root,"hash",seq2_obj);
  HAS("NOT_FOUND");
  RUN(1,"query",seq2_root,"hash",seq1_obj);
  HAS("STORE_INVALID");
  editor=connect_db();
  snprintf(born_sql,sizeof born_sql,"UPDATE objects SET born=0 WHERE hash='%s'",seq3_obj);
  sql(editor,born_sql);
  snprintf(born_sql,sizeof born_sql,"UPDATE editions SET hash='%s' WHERE slot=17 AND seq=1",seq3_obj);
  sql(editor,born_sql);
  CHECK(!sqlite3_close(editor));
  RUN(1,"query",seq2_root,"hash",seq3_obj);
  HAS("STORE_INVALID");
  start("born-future");
  editor=connect_db();
  snprintf(born_sql,sizeof born_sql,
           "INSERT INTO objects(hash,syntax,type,body,born) VALUES('%s','_ N1;','Nat','(number:0:1:0;)',999)",
           seq2_obj);
  sql(editor,born_sql);
  CHECK(!sqlite3_close(editor));
  RUN(1,"add",root,FIX "one.lang");
  HAS("STORE_INVALID");
  /* Crafted self-consistent DBs with out-of-range DIGIT val or inconsistent face
     must pass seal checks and fail in decode_node/next_premise with STORE_INVALID. */
  start("bad-codec");
  char r0[65], rel[65], src[65];
  strcpy(r0,root);
  submit("add","def b : Bit := elimBit (fun x => Bit) b0 b1 b0\n");
  editor=connect_db();
  CHECK(sqlite3_prepare_v2(editor,"SELECT release FROM roots WHERE seq=0",-1,&rq,NULL)==SQLITE_OK &&
        sqlite3_step(rq)==SQLITE_ROW);
  get_key(rel,(const char *)sqlite3_column_text(rq,0));
  CHECK(sqlite3_finalize(rq)==SQLITE_OK);
  CHECK(sqlite3_prepare_v2(editor,"SELECT source,syntax,type,evidence FROM editions WHERE slot=17 AND seq=1",
                           -1,&rq,NULL)==SQLITE_OK && sqlite3_step(rq)==SQLITE_ROW);
  get_key(src,(const char *)sqlite3_column_text(rq,0));
  char *syn=strdup((const char *)sqlite3_column_text(rq,1));
  char *typ=strdup((const char *)sqlite3_column_text(rq,2));
  char *ev=strdup((const char *)sqlite3_column_text(rq,3));
  CHECK(syn && typ && ev && sqlite3_finalize(rq)==SQLITE_OK);
  const char *bad_body="(elimBit:0:0:4; (fun:0:0:3;0; Bit Bit) (bit:0:0:0;) (bit:0:1:0;) (bit:0:1000000000:0;))";
  char buf[2048], obj_h[65], h_syn[65], h_typ[65], h_bod[65], h_ev[65], seal_h[65], root_h[65];
  int blen=snprintf(buf,sizeof buf,"warrant-object-1 syntax-1 core-1 db0-1 sha256-1\n%lu:%s%lu:%s%lu:%s",
                    (unsigned long)strlen(syn),syn,(unsigned long)strlen(typ),typ,
                    (unsigned long)strlen(bad_body),bad_body);
  CHECK(blen>0 && (size_t)blen<sizeof buf && digest(buf,(size_t)blen,obj_h));
  CHECK(digest(syn,strlen(syn),h_syn) && digest(typ,strlen(typ),h_typ) &&
        digest(bad_body,strlen(bad_body),h_bod) && digest(ev,strlen(ev),h_ev));
  blen=snprintf(buf,sizeof buf,"edition-1 17 1 %s %s 1 1 1 47 0 0 1\n%s %s %s %s\n",
                obj_h,src,h_syn,h_typ,h_bod,h_ev);
  CHECK(blen>0 && (size_t)blen<sizeof buf && digest(buf,(size_t)blen,seal_h));
  blen=snprintf(buf,sizeof buf,"warrant-root-1 %s 1 %s\n17 1:b 1 %s\n",rel,r0,seal_h);
  CHECK(blen>0 && (size_t)blen<sizeof buf && digest(buf,(size_t)blen,root_h));
  sql(editor,"PRAGMA foreign_keys=OFF");
  CHECK(sqlite3_prepare_v2(editor,"INSERT INTO objects VALUES(?,?,?,?,1)",-1,&rq,NULL)==SQLITE_OK &&
        sqlite3_bind_text(rq,1,obj_h,-1,SQLITE_STATIC)==SQLITE_OK &&
        sqlite3_bind_text(rq,2,syn,-1,SQLITE_STATIC)==SQLITE_OK &&
        sqlite3_bind_text(rq,3,typ,-1,SQLITE_STATIC)==SQLITE_OK &&
        sqlite3_bind_text(rq,4,bad_body,-1,SQLITE_STATIC)==SQLITE_OK &&
        sqlite3_step(rq)==SQLITE_DONE && sqlite3_finalize(rq)==SQLITE_OK);
  snprintf(buf,sizeof buf,"UPDATE editions SET hash='%s',body='%s' WHERE slot=17 AND seq=1",obj_h,bad_body);
  sql(editor,buf);
  snprintf(buf,sizeof buf,"UPDATE history SET seal='%s' WHERE seq=1 AND slot=17",seal_h);
  sql(editor,buf);
  snprintf(buf,sizeof buf,"UPDATE live SET seal='%s' WHERE slot=17",seal_h);
  sql(editor,buf);
  snprintf(buf,sizeof buf,"UPDATE roots SET hash='%s' WHERE seq=1",root_h);
  sql(editor,buf);
  CHECK(!sqlite3_close(editor));
  free(syn); free(typ); free(ev);
  RUN(1,"query",root_h,"signature","Bit");
  HAS("STORE_INVALID");
  HAS("bad stored arity");

  start("bad-face");
  strcpy(r0,root);
  submit("add","def n := 0\ndef p : Path Nat n n := refl\n");
  editor=connect_db();
  CHECK(sqlite3_prepare_v2(editor,"SELECT hash,source,line,col,end_line,end_col,role,proof,annotated,"
                           "syntax,type,body FROM editions WHERE slot=18 AND seq=1",
                           -1,&rq,NULL)==SQLITE_OK && sqlite3_step(rq)==SQLITE_ROW);
  get_key(obj_h,(const char *)sqlite3_column_text(rq,0));
  get_key(src,(const char *)sqlite3_column_text(rq,1));
  int el=sqlite3_column_int(rq,2), ec=sqlite3_column_int(rq,3),
      eel=sqlite3_column_int(rq,4), eec=sqlite3_column_int(rq,5),
      erole=sqlite3_column_int(rq,6), eproof=sqlite3_column_int(rq,7), eann=sqlite3_column_int(rq,8);
  syn=strdup((const char *)sqlite3_column_text(rq,9));
  typ=strdup((const char *)sqlite3_column_text(rq,10));
  char *bod=strdup((const char *)sqlite3_column_text(rq,11));
  CHECK(syn && typ && bod && sqlite3_finalize(rq)==SQLITE_OK);
  char s17[65];
  CHECK(sqlite3_prepare_v2(editor,"SELECT seal FROM history WHERE seq=1 AND slot=17",-1,&rq,NULL)==SQLITE_OK &&
        sqlite3_step(rq)==SQLITE_ROW);
  get_key(s17,(const char *)sqlite3_column_text(rq,0));
  CHECK(sqlite3_finalize(rq)==SQLITE_OK);
  const char *bad_ev="checks-1 1\n0;TYPE_REFL;2;27;1;1;0;1;@17; _ (endpoint:0:0:0;) (endpoint:0:1:0;)\n";
  CHECK(digest(syn,strlen(syn),h_syn) && digest(typ,strlen(typ),h_typ) &&
        digest(bod,strlen(bod),h_bod) && digest(bad_ev,strlen(bad_ev),h_ev));
  int edge17=0;
  CHECK(sqlite3_prepare_v2(editor,"SELECT kind FROM edges WHERE slot=18 AND seq=1 AND target=17",
                           -1,&rq,NULL)==SQLITE_OK && sqlite3_step(rq)==SQLITE_ROW);
  edge17=sqlite3_column_int(rq,0);
  CHECK(sqlite3_finalize(rq)==SQLITE_OK);
  blen=snprintf(buf,sizeof buf,"edition-1 18 1 %s %s %d %d %d %d %d %d %d\n%s %s %s %s\n17:%d;",
                obj_h,src,el,ec,eel,eec,erole,eproof,eann,h_syn,h_typ,h_bod,h_ev,edge17);
  CHECK(blen>0 && (size_t)blen<sizeof buf && digest(buf,(size_t)blen,seal_h));
  blen=snprintf(buf,sizeof buf,"warrant-root-1 %s 1 %s\n17 1:n 1 %s\n18 1:p 1 %s\n",rel,r0,s17,seal_h);
  CHECK(blen>0 && (size_t)blen<sizeof buf && digest(buf,(size_t)blen,root_h));
  sql(editor,"PRAGMA foreign_keys=OFF");
  snprintf(buf,sizeof buf,"UPDATE editions SET evidence='%s' WHERE slot=18 AND seq=1",bad_ev);
  sql(editor,buf);
  snprintf(buf,sizeof buf,"UPDATE history SET seal='%s' WHERE seq=1 AND slot=18",seal_h);
  sql(editor,buf);
  snprintf(buf,sizeof buf,"UPDATE live SET seal='%s' WHERE slot=18",seal_h);
  sql(editor,buf);
  snprintf(buf,sizeof buf,"UPDATE roots SET hash='%s' WHERE seq=1",root_h);
  sql(editor,buf);
  CHECK(!sqlite3_close(editor));
  free(syn); free(typ); free(bod);
  RUN(1,"update",root_h,FIX "one.lang");
  HAS("STORE_INVALID");
  HAS("invalid saved face");
  /* Crafted self-consistent DBs with omitted dependency edge or invalid C
     edition payloads must fail load_edition/validate_object with STORE_INVALID. */
  start("bad-edge");
  strcpy(r0,root);
  submit("add","def n := 0\ndef m : Nat := n\n");
  editor=connect_db();
  CHECK(sqlite3_prepare_v2(editor,"SELECT hash,source,line,col,end_line,end_col,role,proof,annotated,"
                           "syntax,type,body,evidence FROM editions WHERE slot=18 AND seq=1",
                           -1,&rq,NULL)==SQLITE_OK && sqlite3_step(rq)==SQLITE_ROW);
  get_key(obj_h,(const char *)sqlite3_column_text(rq,0));
  get_key(src,(const char *)sqlite3_column_text(rq,1));
  el=sqlite3_column_int(rq,2); ec=sqlite3_column_int(rq,3);
  eel=sqlite3_column_int(rq,4); eec=sqlite3_column_int(rq,5);
  erole=sqlite3_column_int(rq,6); eproof=sqlite3_column_int(rq,7); eann=sqlite3_column_int(rq,8);
  syn=strdup((const char *)sqlite3_column_text(rq,9));
  typ=strdup((const char *)sqlite3_column_text(rq,10));
  bod=strdup((const char *)sqlite3_column_text(rq,11));
  ev=strdup((const char *)sqlite3_column_text(rq,12));
  CHECK(syn && typ && bod && ev && sqlite3_finalize(rq)==SQLITE_OK);
  CHECK(sqlite3_prepare_v2(editor,"SELECT seal FROM history WHERE seq=1 AND slot=17",-1,&rq,NULL)==SQLITE_OK &&
        sqlite3_step(rq)==SQLITE_ROW);
  get_key(s17,(const char *)sqlite3_column_text(rq,0));
  CHECK(sqlite3_finalize(rq)==SQLITE_OK);
  CHECK(digest(syn,strlen(syn),h_syn) && digest(typ,strlen(typ),h_typ) &&
        digest(bod,strlen(bod),h_bod) && digest(ev,strlen(ev),h_ev));
  blen=snprintf(buf,sizeof buf,"edition-1 18 1 %s %s %d %d %d %d %d %d %d\n%s %s %s %s\n",
                obj_h,src,el,ec,eel,eec,erole,eproof,eann,h_syn,h_typ,h_bod,h_ev);
  CHECK(blen>0 && (size_t)blen<sizeof buf && digest(buf,(size_t)blen,seal_h));
  blen=snprintf(buf,sizeof buf,"warrant-root-1 %s 1 %s\n17 1:n 1 %s\n18 1:m 1 %s\n",rel,r0,s17,seal_h);
  CHECK(blen>0 && (size_t)blen<sizeof buf && digest(buf,(size_t)blen,root_h));
  sql(editor,"PRAGMA foreign_keys=OFF");
  sql(editor,"DELETE FROM edges WHERE slot=18 AND seq=1");
  snprintf(buf,sizeof buf,"UPDATE history SET seal='%s' WHERE seq=1 AND slot=18",seal_h);
  sql(editor,buf);
  snprintf(buf,sizeof buf,"UPDATE live SET seal='%s' WHERE slot=18",seal_h);
  sql(editor,buf);
  snprintf(buf,sizeof buf,"UPDATE roots SET hash='%s' WHERE seq=1",root_h);
  sql(editor,buf);
  CHECK(!sqlite3_close(editor));
  free(syn); free(typ); free(bod); free(ev);
  RUN(1,"query",root_h,"signature","Nat");
  HAS("STORE_INVALID");
  HAS("missing dependency edge");

  char cf_trunc[512], cf_badann[1024];
  const char *z64="0000000000000000000000000000000000000000000000000000000000000000";
  blen=snprintf(cf_trunc,sizeof cf_trunc,
    "m1-member-1 croot\nwarrant-cf 1\nsource %s\nstatement croot %s\nchecker %s\ninputs %s\nend\n",
    z64,z64,z64,rel);
  CHECK(blen>0 && (size_t)blen<sizeof cf_trunc);
  blen=snprintf(cf_badann,sizeof cf_badann,
    "m1-member-1 croot\nwarrant-cf 1\nsource %s\nstatement croot %s\nchecker %s\ninputs %s\n"
    "rules %s\nprelude %s\nprofile darwin-arm64-c11 %s\nannotations bad\nend\n",
    z64,z64,z64,rel,z64,z64,z64);
  CHECK(blen>0 && (size_t)blen<sizeof cf_badann);
  const struct { const char *name, *ev, *why; int role; } cbad[]={
    {"bad-c-root","m1-member-1 croot\nwarrant-m1 1\n","incomplete C record",5},
    {"bad-cf-trunc",cf_trunc,"incomplete C record",5},
    {"bad-cf-ann",cf_badann,"incomplete C record",5},
    {"bad-c-tail","m1-member-1 cmem\ntrailing","unexpected C member payload",4},
    {"bad-c-name","m1-member-1 bad name!\n","invalid C member label",4}
  };
  for (size_t ci=0;ci<sizeof cbad/sizeof *cbad;ci++) {
    start(cbad[ci].name);
    strcpy(r0,root);
    submit("add","def n := 0\n");
    editor=connect_db();
    CHECK(sqlite3_prepare_v2(editor,"SELECT hash,line,col,end_line,end_col,proof,annotated,syntax,type,body "
                             "FROM editions WHERE slot=17 AND seq=1",-1,&rq,NULL)==SQLITE_OK &&
          sqlite3_step(rq)==SQLITE_ROW);
    get_key(obj_h,(const char *)sqlite3_column_text(rq,0));
    el=sqlite3_column_int(rq,1); ec=sqlite3_column_int(rq,2);
    eel=sqlite3_column_int(rq,3); eec=sqlite3_column_int(rq,4);
    eproof=sqlite3_column_int(rq,5); eann=sqlite3_column_int(rq,6);
    syn=strdup((const char *)sqlite3_column_text(rq,7));
    typ=strdup((const char *)sqlite3_column_text(rq,8));
    bod=strdup((const char *)sqlite3_column_text(rq,9));
    CHECK(syn && typ && bod && sqlite3_finalize(rq)==SQLITE_OK);
    const char *rec_body=strchr(cbad[ci].ev,'\n')+1;
    CHECK(digest(rec_body,strlen(rec_body),src));
    CHECK(digest(syn,strlen(syn),h_syn) && digest(typ,strlen(typ),h_typ) &&
          digest(bod,strlen(bod),h_bod) && digest(cbad[ci].ev,strlen(cbad[ci].ev),h_ev));
    blen=snprintf(buf,sizeof buf,"edition-1 17 1 %s %s %d %d %d %d %d %d %d\n%s %s %s %s\n",
                  obj_h,src,el,ec,eel,eec,cbad[ci].role,eproof,eann,h_syn,h_typ,h_bod,h_ev);
    CHECK(blen>0 && (size_t)blen<sizeof buf && digest(buf,(size_t)blen,seal_h));
    blen=snprintf(buf,sizeof buf,"warrant-root-1 %s 1 %s\n17 1:n 1 %s\n",rel,r0,seal_h);
    CHECK(blen>0 && (size_t)blen<sizeof buf && digest(buf,(size_t)blen,root_h));
    sql(editor,"PRAGMA foreign_keys=OFF");
    snprintf(buf,sizeof buf,"UPDATE editions SET role=%d,source='%s',evidence='%s' WHERE slot=17 AND seq=1",
             cbad[ci].role,src,cbad[ci].ev);
    sql(editor,buf);
    snprintf(buf,sizeof buf,"UPDATE history SET seal='%s' WHERE seq=1 AND slot=17",seal_h);
    sql(editor,buf);
    snprintf(buf,sizeof buf,"UPDATE live SET seal='%s' WHERE slot=17",seal_h);
    sql(editor,buf);
    snprintf(buf,sizeof buf,"UPDATE roots SET hash='%s' WHERE seq=1",root_h);
    sql(editor,buf);
    CHECK(!sqlite3_close(editor));
    free(syn); free(typ); free(bod);
    RUN(1,"query",root_h,"dump");
    HAS("STORE_INVALID");
    HAS(cbad[ci].why);
  }
  static const char *damage[]={
    "UPDATE editions SET evidence='' WHERE slot=(SELECT slot FROM live WHERE name='agrees')",
    "DELETE FROM edges WHERE slot=(SELECT slot FROM live WHERE name='middle')",
    "UPDATE objects SET body='bogus' WHERE hash=(SELECT hash FROM editions LIMIT 1)",
    "UPDATE live SET name='forged' WHERE name='n'",
    "UPDATE roots SET release=lower(hex(zeroblob(32))) WHERE seq=1",
    "UPDATE editions SET source=lower(hex(zeroblob(32))) WHERE slot=(SELECT slot FROM live WHERE name='leaf')",
    "UPDATE history SET name='different' WHERE seq=1 AND name='n'"
  };
  for (size_t i=0;i<sizeof damage/sizeof *damage;i++) {
    char name[40];
    snprintf(name,sizeof name,"damage%u",(unsigned)i);
    base(name);
    sqlite3 *conn=connect_db();
    sql(conn,damage[i]);
    CHECK(sqlite3_changes(conn)>0 && !sqlite3_close(conn));
    RUN(1,"update",root,FIX "one.lang");
    HAS("STORE_INVALID");
    RUN(1,"root");
    HAS("STORE_INVALID");
    RUN(1,"query",root,"dump");
    HAS("STORE_INVALID");
    conn=connect_db();
    expect_row(conn,"SELECT hash FROM roots ORDER BY seq DESC LIMIT 1",root);
    CHECK(!sqlite3_close(conn));
  }
  /* Reserve the digest of a valid proposal with different bytes. */
  start("collision");
  submit("add","def n := 1\n");
  char key[65], statement[512];
  identity("n",key);
  start("collision-target");
  sqlite3 *conn=connect_db();
  snprintf(statement,sizeof statement,
           "INSERT INTO objects(hash,syntax,type,body,born) VALUES('%s','wrong','Nat','wrong',0)",key);
  sql(conn,statement);
  CHECK(!sqlite3_close(conn));
  reject("add",FIX "one.lang","HASH_COLLISION","n:");
}

static int count_files(const char *path) {
  DIR *d=opendir(path);
  CHECK(d!=NULL);
  int n=0;
  struct dirent *entry;
  while ((entry=readdir(d)))
    if (strcmp(entry->d_name,".") && strcmp(entry->d_name,"..")) n++;
  CHECK(!closedir(d));
  return n;
}

static void copy_file(const char *from, const char *to) {
  FILE *a=fopen(from,"rb"), *b=fopen(to,"wb");
  CHECK(a && b);
  unsigned char buf[32768];
  size_t n;
  while ((n=fread(buf,1,sizeof buf,a))) CHECK(fwrite(buf,1,n,b)==n);
  CHECK(!ferror(a) && !fclose(a) && !fclose(b));
}

/* Compare every binding's query set and the records behind those bindings. */
static void transcript(FILE *f, const char *ancestor, const char *key) {
  static const char *names[]={"n","middle","leaf","steady","limitSpec","bumpTest","agrees"};
  static const char *forms[]={"name","type","refs","callers","dependents","evidence"};
  RUN(0,"query",root,"dump");
  fputs(output,f);
  for (size_t i=0;i<sizeof names/sizeof *names;i++) {
    for (size_t j=0;j<sizeof forms/sizeof *forms;j++) {
      query(forms[j],names[i]);
      fprintf(f,"%s %s\n%s",names[i],forms[j],output);
    }
    char hash[65];
    identity(names[i],hash);
    query("hash",hash);
    fputs(output,f);
  }
  query("signature","Nat");
  fputs(output,f);
  query("signature","Bit");
  fputs(output,f);
  query("signature","Path (Prod Nat Nat) (pair leaf middle) (pair n n)");
  HAS("agrees ");
  fputs(output,f);
  RUN(0,"query",ancestor,"dump");
  fputs(output,f);
  RUN(0,"query",ancestor,"obligation",key);
  HAS("SPEC_FAILED");
  HAS("limitSpec:");
  fputs(output,f);
  RUN(1,"query",root,"obligation",key);
  HAS("NOT_FOUND");
  fputs(output,f);
  CHECK(!ferror(f));
  rewind(f);
}

static void transactions(void) {
  char sidecar[300];
  snprintf(db,sizeof db,"%s/unused.db",dir);
  snprintf(sidecar,sizeof sidecar,"%s-wal",db);
  write_text(sidecar,"unrelated file");
  RUN(1,"init");
  HAS("EXISTS");
  struct stat st;
  CHECK(stat(db,&st) && errno==ENOENT);
  CHECK(!stat(sidecar,&st) && st.st_size==14);
  /* Non-ENOENT lstat failure (ENOTDIR under regular file) exits 2 with IO. */
  snprintf(db,sizeof db,"%s/notdir.db",sidecar);
  RUN(2,"init");
  HAS("IO");
  base("wal");
  char key[65];
  char *checked=dump();
  write_text(input,"def n := 3\n");
  RUN(1,"update",root,input);
  const char *detail=strstr(output,"detail=");
  CHECK(detail!=NULL);
  get_key(key,detail+7);
  failed(checked,"SPEC_FAILED","limitSpec:");
  CHECK(!unlink(input));
  char live[256], wal[300], copy[256], folder[120], path[256], stale[256], first[65];
  strcpy(live,db);
  strcpy(first,root);
  snprintf(wal,sizeof wal,"%s-wal",live);
  snprintf(copy,sizeof copy,"%s/export.db",dir);
  snprintf(stale,sizeof stale,"%s/stale.db",dir);
  snprintf(folder,sizeof folder,"%s/portable",dir);
  snprintf(path,sizeof path,"%s/only.db",folder);
  CHECK(!mkdir(folder,0700) && !count_files(folder));
  char *original=dump();

  sqlite3 *reader=connect_db();
  sql(reader,"PRAGMA wal_checkpoint(TRUNCATE)");
  sql(reader,"BEGIN");
  const char *head="SELECT hash FROM roots ORDER BY seq DESC LIMIT 1";
  expect_row(reader,head,first);
  int ready[2];
  CHECK(!pipe(ready));
  pid_t pid=fork();
  CHECK(pid>=0);
  if (!pid) {
    close(ready[0]);
    if (dup2(ready[1],1)<0) _exit(122);
    close(ready[1]);
    execl("build/s3-crash","build/s3-crash","--db",live,"update",first,FIX "one.lang",(char *)NULL);
    _exit(123);
  }
  crash_pid=pid;
  close(ready[1]);
  char signal;
  CHECK(read(ready[0],&signal,1)==1 && signal=='!');
  close(ready[0]);
  CHECK(!stat(wal,&st) && st.st_size>32);
  char *before=dump();
  CHECK(!strcmp(original,before));
  RUN(1,"update",root,FIX "one.lang");
  HAS("BUSY");
  expect_row(reader,head,first);
  unchanged(before);
  /* Close the pinned reader before SIGKILL so no live handle preserves -shm,
     forcing a fresh reopen to run SQLite WAL crash recovery on uncommitted frames. */
  sql(reader,"COMMIT");
  CHECK(!sqlite3_close(reader));
  CHECK(!kill(pid,SIGKILL));
  int status;
  CHECK(waitpid(pid,&status,0)==pid && WIFSIGNALED(status) && WTERMSIG(status)==SIGKILL);
  crash_pid=0;
  CHECK(!stat(wal,&st) && st.st_size>32);
  reader=connect_db();
  expect_row(reader,"PRAGMA integrity_check","ok");
  expect_row(reader,head,first);
  expect_row(reader,"SELECT count(*) FROM roots","2");
  expect_row(reader,"SELECT count(*) FROM history","7");
  expect_row(reader,"SELECT count(*) FROM editions","7");
  expect_row(reader,"SELECT count(*) FROM edges","7");
  expect_row(reader,"SELECT count(*) FROM objects WHERE born=0","16");
  expect_row(reader,"SELECT count(*) FROM objects WHERE born>0","7");
  unchanged(original);
  sql(reader,"PRAGMA wal_checkpoint(TRUNCATE)");
  sql(reader,"BEGIN");
  expect_row(reader,head,first);
  char *snapshot=dump();
  RUN(0,"update",root,FIX "one.lang");
  advance();
  CHECK(strcmp(first,root)!=0);
  expect_row(reader,head,first);
  RUN(0,"query",first,"dump");
  CHECK(!strcmp(snapshot,output));
  free(snapshot);
  sql(reader,"COMMIT");
  expect_row(reader,head,root);
  CHECK(!stat(wal,&st) && st.st_size>0);
  copy_file(live,stale);
  strcpy(db,stale);
  RUN(0,"root");
  CHECK(!strncmp(first,output,64) && strncmp(root,output,64)!=0);
  sqlite3 *control=connect_db();
  expect_row(control,"PRAGMA integrity_check","ok");
  CHECK(!sqlite3_close(control));
  strcpy(db,live);
  CHECK(!stat(wal,&st) && st.st_size>0);
  before=dump();
  snprintf(sidecar,sizeof sidecar,"%s-shm",copy);
  write_text(sidecar,"unrelated file");
  RUN(1,"export",root,copy);
  HAS("EXISTS");
  CHECK(stat(copy,&st) && errno==ENOENT);
  CHECK(!stat(sidecar,&st) && st.st_size==14);
  CHECK(!unlink(sidecar));
  unchanged(before);
  RUN(0,"export",root,copy);
  CHECK(!stat(wal,&st) && st.st_size>0);
  before=dump();
  RUN(1,"export",root,copy);
  HAS("EXISTS");
  unchanged(before);
  before=dump();
  RUN(1,"export",first,path);
  HAS("STALE_ROOT");
  unchanged(before);
  CHECK(!count_files(folder));
  copy_file(copy,path);
  CHECK(count_files(folder)==1);
  FILE *a=tmpfile(), *b=tmpfile();
  CHECK(a && b);
  transcript(a,first,key);
  CHECK(!sqlite3_close(reader));
  strcpy(db,path);
  RUN(0,"root");
  CHECK(!strncmp(root,output,64));
  transcript(b,first,key);
  int byte;
  do {
    byte=fgetc(a);
    CHECK(byte==fgetc(b));
  } while (byte!=EOF);
  CHECK(!ferror(a) && !ferror(b) && !fclose(a) && !fclose(b));
  CHECK(count_files(folder)==1);
  sqlite3 *portable=NULL;
  CHECK(sqlite3_open_v2(db,&portable,SQLITE_OPEN_READONLY,NULL)==SQLITE_OK);
  expect_row(portable,"PRAGMA journal_mode","delete");
  expect_row(portable,"PRAGMA integrity_check","ok");
  expect_row(portable,head,root);
  CHECK(!sqlite3_close(portable) && count_files(folder)==1);
  strcpy(db,live);
  RUN(0,"root");
  CHECK(!strncmp(root,output,64));
}

static void remove_tree(const char *path) {
  DIR *d=opendir(path);
  CHECK(d!=NULL);
  struct dirent *entry;
  while ((entry=readdir(d))) {
    if (!strcmp(entry->d_name,".") || !strcmp(entry->d_name,"..")) continue;
    char child[512];
    int n=snprintf(child,sizeof child,"%s/%s",path,entry->d_name);
    CHECK(n>0 && (size_t)n<sizeof child);
    struct stat st;
    CHECK(!lstat(child,&st));
    if (S_ISDIR(st.st_mode)) remove_tree(child);
    else CHECK(!unlink(child));
  }
  CHECK(!closedir(d) && !rmdir(path));
}

int main(void) {
  CHECK(!atexit(reap_crash));
  CHECK(mkdtemp(dir)!=NULL);
  snprintf(capture,sizeof capture,"%s/capture",dir);
  snprintf(input,sizeof input,"%s/submit.lang",dir);
  logfile=fopen("build/s3-tests.log","w");
  CHECK(logfile!=NULL);
  reuse();
  invalidations();
  repairs();
  aliases();
  alias_rewire();
  reads();
  changed_contracts();
  kernel_round_trips();
  corruption();
  transactions();
  CHECK(!fclose(logfile));
  remove_tree(dir);
  printf("store: %u commands, %u obligation refusals, %u unchanged views, %u checks\n",
         calls,refusals,snapshots,assertions);
  puts("store: interrupted candidate, busy writer, pinned reader, stale copy and standalone export passed");
  return 0;
}
