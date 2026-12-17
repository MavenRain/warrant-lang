/* Exercise the local driver as shipped. No shell and no installed checker.
   Only the existing sample client and the independent Wasm validator run
   through PATH. A failure keeps all diagnostics under build/. */
#define _DARWIN_C_SOURCE 1
#include <errno.h>
#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/wait.h>
#include <unistd.h>
#include "kernel/digest.h"

#define COUNT(a) (sizeof(a)/sizeof((a)[0]))
#define LANG "build/langc"
#define ROOT "build/m0/"
#define RECORD ROOT "current.record"
#define MODULE ROOT "entry.wasm"
#define RUN(status,prefix,code,...) \
  execute(NULL,status,prefix,code,(char *[]){__VA_ARGS__,NULL})

/* Exercise full replay records, including the embedded input manifest.
   Match src/kernel/replay.c's record limit plus a string terminator. */
enum { RECORD_SPACE=4*1024*1024+1 };
static char output[32768], diagnostic[32768];
static char original[RECORD_SPACE], altered[RECORD_SPACE];
static unsigned checks, failures;
static FILE *logfile;

static void require(int ok, const char *what) {
  if (!ok) {
    fprintf(stderr,"M0 test setup failed at %s\n",what);
    exit(2);
  }
}

static size_t load(const char *path, char *b, size_t cap) {
  FILE *f=fopen(path,"rb");
  require(f!=NULL,path);
  size_t n=fread(b,1,cap,f);
  require(n<cap && !ferror(f) && !fclose(f),path);
  b[n]=0;
  return n;
}

static void store(const char *path, const char *b, size_t n) {
  FILE *f=fopen(path,"wb");
  require(f && fwrite(b,1,n,f)==n && !fclose(f),path);
}

static void expect(int ok, const char *law) {
  checks++;
  if (!ok) { failures++; fprintf(stderr,"M0 failed %s\n",law); }
}

static void execute(const char *dir, int status, const char *prefix, const char *code, char **args) {
  for (size_t i=0;args[i];++i) fprintf(logfile,"%s%s",i ? " " : "",args[i]);
  fputc('\n',logfile);
  fflush(logfile);
  pid_t pid=fork();
  require(pid>=0,"fork");
  if (!pid) {
    int out=open(ROOT "stdout",O_WRONLY|O_TRUNC|O_CREAT,0600);
    int err=open(ROOT "stderr",O_WRONLY|O_TRUNC|O_CREAT,0600);
    if (out<0 || err<0 || dup2(out,1)<0 || dup2(err,2)<0 || (dir && chdir(dir))) _exit(126);
    close(out);
    close(err);
    execvp(args[0],args);
    _exit(127);
  }
  int w=0;
  require(waitpid(pid,&w,0)==pid,"waitpid");
  load(ROOT "stdout",output,sizeof output);
  load(ROOT "stderr",diagnostic,sizeof diagnostic);
  int rc=WIFEXITED(w) ? WEXITSTATUS(w) : -1;
  fprintf(logfile,"exit=%d\n%s%s",rc,output,diagnostic);
  int ok=rc==status && (!prefix || !strncmp(output,prefix,strlen(prefix))) &&
         (!code || strstr(diagnostic,code)) && (!status || !strstr(output,"PROVED"));
  if (!ok) {
    fprintf(stderr,"expected %d %s %s, got %d %s%s",status,prefix ? prefix : "",
            code ? code : "",rc,output,diagnostic);
    for (size_t i=0;args[i];i++) fprintf(stderr," %s",args[i]);
    fputc('\n',stderr);
  }
  expect(ok,"driver result");
}

typedef struct { const char *source, *code; } Rejection;

static void kernel_cases(void) {
  static const char *const good[]={
    "adder","bit","conversion","edge","glue","kan","paths","twists","ua","univalence","univalence1","words"
  };
  static const Rejection bad[]={
    {"bad-axiom","REFUSE_AXIOM"}, {"bad-rec","REFUSE_REC"},
    {"bad-level","TYPE_MISMATCH"}, {"bad-universe","TYPE_MISMATCH"},
    {"bad-end","PATH_BOUNDARY"}, {"bad-start","PATH_BOUNDARY"},
    {"bad-refl","TYPE_REFL"}, {"bad-overlap","FACE_OVERLAP"},
    {"bad-dependent","TYPE_MISMATCH"}, {"bad-discrete","TYPE_REFL"},
    {"bad-face","DIM_SORT"}, {"bad-cap","HCOMP_CAP"},
    {"bad-transp-face","TRANSP_CONST"}, {"bad-transport","TRANSP_CONST"},
    {"vary-fin","TYPE_REFL"}, {"bad-ua-refl","TYPE_REFL"},
    {"bad-equiv","TYPE_REFL"}, {"bad-contraction","TYPE_REFL"},
    {"bad-glue","TYPE_MISMATCH"}, {"bad-glue-cap","GLUE_BOUNDARY"},
    {"bad-glue-cover","GLUE_COVER"}, {"bad-glue-overlap","FACE_OVERLAP"},
    {"bad-glue-level","UNIVERSE"}, {"bad-unglue","GLUE_TYPE"},
    {"bad-mixed-sort","DIM_SORT"}, {"bad-mixed-overlap","FACE_OVERLAP"},
    {"bad-reverse","DIM_MAP"}, {"bad-step-constant","DIM_MAP"},
    {"bad-step-end","STEP_BOUNDARY"}, {"bad-twist","DIM_MAP"},
    {"bad-path-step","STEP_EVIDENCE"}, {"bad-function-step","STEP_EVIDENCE"},
    {"bad-edge-swap","DIM_MAP"}, {"bad-edge-constant","DIM_MAP"},
    {"bad-edge-end","STEP_BOUNDARY"}, {"bad-edge-equality","TYPE_MISMATCH"},
    {"bad-edge-sort","DIM_SORT"},
    {"bad-capture","TYPE_REFL"}, {"bad-eta","TYPE_REFL"},
    {"bad-external","UNIVERSE"}, {"bad-edge-congruence","TYPE_REFL"},
    {"bad-edge-path","DIM_SORT"}, {"bad-edge-pair","UNIVERSE"},
    {"bad-cross","TYPE_REFL"}, {"bad-direction","DIM_SORT"},
    {"bad-complement","DIM_MAP"}, {"bad-future","NAME_UNKNOWN"},
    {"bad-bit-input","TYPE_MISMATCH"}, {"bad-bit-neutral","TYPE_REFL"},
    {"bad-bit-motive","UNIVERSE"}, {"bad-bit-case","TYPE_REFL"},
    {"bad-bit-cong","TYPE_REFL"}, {"bad-bit-result","TYPE_REFL"},
    {"bad-width","TYPE_MISMATCH"}, {"bad-sum","TYPE_REFL"}, {"bad-carry","TYPE_REFL"}
  };
  char path[256];
  for (size_t i=0;i<COUNT(good);i++) {
    snprintf(path,sizeof path,"test/kernel/%s.lang",good[i]);
    RUN(0,"ok\n",NULL,LANG,"check",path);
  }
  for (size_t i=0;i<COUNT(bad);i++) {
    snprintf(path,sizeof path,"test/kernel/%s.lang",bad[i].source);
    RUN(1,NULL,bad[i].code,LANG,"check",path);
  }
  /* Keep all eight rows intact and remove one carry tick from the
     independent symbolic interpretation. The explicit split must fail. */
  load("test/kernel/adder.lang",original,sizeof original);
  char *part=strstr(original,"(tick A s (second w) z)");
  require(part!=NULL,"symbolic mutation");
  memmove(part+1,part+strlen("(tick A s (second w) z)"),
          strlen(part+strlen("(tick A s (second w) z)"))+1);
  *part='z';
  store(ROOT "one-tick.lang",original,strlen(original));
  RUN(1,NULL,"TYPE_REFL: byCases:",LANG,"check",ROOT "one-tick.lang");
  load("test/kernel/adder.lang",original,sizeof original);
  unsigned weights=0;
  for (char *p=original;(p=strstr(p,"natMul 2 "));++p) {
    p[7]='1';
    ++weights;
  }
  require(weights==2,"numeric weight mutation");
  store(ROOT "weight.lang",original,strlen(original));
  RUN(1,NULL,"TYPE_REFL: byCases:",LANG,"check",ROOT "weight.lang");
  const char *fin_pair="def bad : (n : Nat) -> (p : Path Nat n n) -> (x : Fin n) ->\n"
                       "  Path (Prod (Fin n) Nat)\n"
                       "    (pair (transp (fun (i : I) => Fin (p @ i)) bot x) 0)\n"
                       "    (pair (transp (fun (i : I) => Fin (p @ (i /\\ i1))) bot x) 1) :=\n"
                       "  fun n p x => refl\n";
  store(ROOT "fin-pair.lang",fin_pair,strlen(fin_pair));
  RUN(1,NULL,"(0 vs 1)",LANG,"check",ROOT "fin-pair.lang");
  printf("kernel %lu accepted, %lu refusals, two symbolic mutations\n",
         (unsigned long)COUNT(good),(unsigned long)COUNT(bad));
}

static void refusals(void) {
  static const Rejection bad[]={
    {"test/safety/overflow.lang","REFUSE_TRAP"},
    {"test/safety/multiply.lang","REFUSE_TRAP"},
    {"test/safety/const.lang","REFUSE_TRAP"},
    {"test/safety/proof.lang","REFUSE_TRAP"},
    {"test/safety/unsafe-type.lang","REFUSE_TRAP"},
    {"test/safety/left.lang","REFUSE_TRAP"},
    {"test/safety/right.lang","REFUSE_TRAP"},
    {"test/safety/late.lang","REFUSE_TRAP"},
    {"test/safety/empty.lang","EMPTY"},
    {"test/safety/absent.lang","MISSING_PROOF"},
    {"test/safety/totality.lang","REFUSE_REC"},
    {"test/safety/partial.lang","REFUSE_PARTIAL"},
    {"test/safety/untrusted.lang","REFUSE_AXIOM"},
    {"test/safety/no-bound.lang","REFUSE_BOUND"},
    {"test/safety/limit.lang","REFUSE_BOUND"},
    {"test/safety/bound-overflow.lang","BOUND_OVERFLOW"},
    {"test/safety/unsupported.lang","REFUSE_LOWER"},
    {"test/safety/unused-unsupported.lang","REFUSE_LOWER"},
    {"examples/entries.lang","REFUSE_TRAP"},
    {"test/ir/proof-trap.lang","REFUSE_PROOF"}
  };
  const char *sentinel="unchanged\n";
  for (size_t i=0;i<COUNT(bad);i++) {
    char *src=(char *)bad[i].source;
    if (unlink(MODULE)) require(errno==ENOENT,"remove old test output");
    RUN(1,NULL,bad[i].code,LANG,"build",src,"-o",MODULE);
    expect(access(MODULE,F_OK) && errno==ENOENT,"refusal created a file");
    store(MODULE,sentinel,strlen(sentinel));
    RUN(1,NULL,bad[i].code,LANG,"build",src,"-o",MODULE);
    load(MODULE,original,sizeof original);
    expect(!strcmp(original,sentinel),"refusal clobbered an existing file");
    RUN(1,NULL,bad[i].code,LANG,"bounds",src);
    expect(!*output,"partial bound report");
  }
  RUN(2,NULL,"usage",LANG,"build","examples/entries.lang","-o",MODULE,"--runtime");
  RUN(2,NULL,"IO",LANG,"check",ROOT "nonexistent.lang");
  RUN(2,NULL,"IO",LANG,"bounds",ROOT "nonexistent.lang");
  RUN(2,NULL,"IO",LANG,"eval",ROOT "nonexistent.lang","cap","0");
  size_t sn=load("proofs/safe.lang",original,sizeof original);
  store(ROOT "alias.lang",original,sn);
  RUN(2,NULL,"IO",LANG,"build",ROOT "alias.lang","-o",ROOT "alias.lang");
  expect(load(ROOT "alias.lang",altered,sizeof altered)==sn &&
         !memcmp(altered,original,sn),"preserve aliased source");
  printf("safety %lu programs refused before emission, absent and existing output checked\n",
         (unsigned long)COUNT(bad));
}

#define SAFE "proofs/safe.lang"
#define BRANCH "test/safety/branches.lang"
#define MAXWORD "18446744073709551615"

static void compare(char *src, char *name, char *x, char *y, char *expected) {
  RUN(0,expected,NULL,LANG,"eval",src,name,x,y);
  expect(!strcmp(output,expected),"source result");
  RUN(0,expected,NULL,"node","test/run-wasm.mjs",MODULE,name,x,y);
  expect(!strcmp(output,expected),"Wasm result");
}

/* Count the actual instructions of both validated test modules via
   WABT. This audit does not include the compiler's instruction nodes. */
static void audit(char *file, unsigned functions) {
  struct Cost {
    char name[64];
    unsigned args, frames, work, slots, stack, allocation;
  } fn[16]={0};
  char bounds[8192], hash[65];
  size_t length=load(MODULE,original,sizeof original);
  require(digest(original,length,hash),"module digest");
  RUN(0,NULL,NULL,LANG,"bounds",file);
  require(strlen(output)<sizeof bounds,"bounds length");
  strcpy(bounds,output);
  RUN(0,NULL,NULL,"wasm-objdump","-d",MODULE);
  unsigned count=0, height=0;
  struct Cost *f=NULL;
  for (char *s=strtok(output,"\n");s;s=strtok(NULL,"\n")) {
    char *head=strstr(s," func["), *op=strstr(s,"| ");
    if (head) {
      require(!f && count<COUNT(fn),"function order");
      f=&fn[count];
      unsigned index;
      require(sscanf(head," func[%u] <%63[^>]>",&index,f->name)==2 && index==count,
              "function name");
      f->frames=1;
      height=0;
    } else if (op) {
      require(f!=NULL,"instruction in function");
      op+=2;
      unsigned end, child;
      if (sscanf(op,"local[%u..%u]",&f->args,&end)==2) {
        require(end==f->args+1,"two temporaries");
        continue;
      }
      f->work++;
      if (sscanf(op,"call %u",&child)==1) {
        require(child<count && height>=fn[child].args,"call to earlier function");
        struct Cost *g=&fn[child];
        f->work+=g->work;
        f->allocation+=g->allocation;
        if (g->frames>=f->frames) f->frames=1+g->frames;
        if (g->stack>f->stack) f->stack=g->stack;
        height=height-g->args+1;
      } else if (!strncmp(op,"i64.const ",10) || !strncmp(op,"local.get ",10)) {
        ++height;
      } else if (!strncmp(op,"local.set ",10) || !strcmp(op,"i64.add") ||
                 !strcmp(op,"i64.sub") || !strcmp(op,"i64.mul") ||
                 !strcmp(op,"i64.eq") || !strcmp(op,"i64.le_u")) {
        --height;
      } else if (!strcmp(op,"select")) {
        height-=2;
      } else if (!strcmp(op,"end")) {
        require(height==1,"single result");
        unsigned frame=8*(f->args+6+f->slots);
        f->stack+=frame;
        f->allocation+=frame;
        unsigned data=24+16*f->args;
        char expected[1024];
        snprintf(expected,sizeof expected,
                 "%s arity=%u input_bytes=%u decode=%u wasm_steps=%u total_steps=%u "
                 "frames=%u operand_slots=%u stack_bytes=%u peak_bytes=%u allocated_bytes=%u ",
                 f->name,f->args,8*f->args,2+33*f->args,f->work,f->work+35+33*f->args,
                 f->frames,f->slots,f->stack,f->stack+data,f->allocation+data);
        const char *row=strstr(bounds,expected);
        expect(row!=NULL,"compiled costs match the disassembly");
        snprintf(expected,sizeof expected,"io_addresses=%u max_io_offset=%u module_bytes=%lu "
                 "resident_bytes=%lu module_sha256=%s\n",8*f->args+8,8*f->args-1,
                 (unsigned long)length,(unsigned long)length+f->stack+data,hash);
        const char *tail=row ? strstr(row,expected) : NULL;
        expect(tail && strchr(row,'\n')==strchr(tail,'\n'),"buffer offsets and exact module bytes");
        f=NULL;
        count++;
        continue;
      } else {
        require(!strcmp(op,"i64.extend_i32_u") || !strcmp(op,"i32.wrap_i64"),
                "unexpected operation");
      }
      require(height<=128,"operand stack limit");
      if (height>f->slots) f->slots=height;
    }
  }
  expect(count==functions && !f,"all functions audited");
}

static void accepted(void) {
  RUN(0,"cap ",NULL,LANG,"bounds",SAFE);
  expect(strstr(output,"choose arity=2 input_bytes=16 decode=68 wasm_steps=92 total_steps=193 "
         "frames=3 operand_slots=4 stack_bytes=272 peak_bytes=328 allocated_bytes=520 "
         "heap_bytes=0 wasm_addresses=0 output_bytes=8 max=300 ")!=NULL,"full entry cost");
  RUN(0,NULL,NULL,LANG,"build",SAFE,"-o",MODULE);
  RUN(0,NULL,NULL,"wasm-validate",MODULE);
  audit(SAFE,4);
  RUN(0,NULL,NULL,"wasm-objdump","-x",MODULE);
  expect(strstr(output,"Export[4]") && !strstr(output,"Start") &&
         !strstr(output,"Import[") && !strstr(output,"Memory["),"closed module");
  compare(SAFE,"cap","0",NULL,"0\n");
  compare(SAFE,"cap","99",NULL,"99\n");
  compare(SAFE,"cap","101",NULL,"100\n");
  compare(SAFE,"addPrice",MAXWORD,MAXWORD,"200\n");
  compare(SAFE,"choose",MAXWORD,"1","300\n");
  compare(SAFE,"choose","7","12","19\n");
  compare(SAFE,"choose","4","4","8\n");
  compare(SAFE,"high",MAXWORD,NULL,MAXWORD "\n");
  RUN(1,NULL,"INPUT",LANG,"eval",SAFE,"choose","0");
  RUN(1,NULL,"INPUT: -: proofs/safe.lang:1:1: unknown entry",LANG,"eval",SAFE,"absent","1");
  RUN(1,NULL,"INPUT",LANG,"eval",SAFE,"high","18446744073709551616");
  RUN(1,NULL,"INPUT",LANG,"eval",SAFE,"high","-1");
  RUN(1,NULL,"INPUT",LANG,"eval",SAFE,"high","01");
  RUN(1,NULL,"INPUT",LANG,"eval",SAFE,"high","3x");
  RUN(0,NULL,NULL,LANG,"build",BRANCH,"-o",MODULE);
  RUN(0,NULL,NULL,"wasm-validate",MODULE);
  audit(BRANCH,6);
  compare(BRANCH,"nested","7","5","12\n");
  compare(BRANCH,"nested","7","0","88\n");
  compare(BRANCH,"nested","0","0","10\n");
  compare(BRANCH,"byEqual","0",MAXWORD,"0\n");
  compare(BRANCH,"byEqual",MAXWORD,"1","18446744073709551614\n");
  compare(BRANCH,"maximum","1",NULL,MAXWORD "\n");
  compare(BRANCH,"maxProduct","1",NULL,MAXWORD "\n");
  compare(BRANCH,"identity",MAXWORD,NULL,MAXWORD "\n");
  compare(BRANCH,"zero",MAXWORD,NULL,"0\n");
}

#define CHAIN "test/replay/chain.lang"
#define PIN "kernel/goals/proof.goal"
#define REPLAY(file) LANG,"replay",file,"--expect",PIN,"--offline",RECORD
#define PROVE(file,pin) LANG,"prove",file,"--expect",pin,"-o",RECORD

static void replay_laws(void) {
  static const struct { char *file, *goal; } cases[]={
    {"test/kernel/kan.lang","kan"},
    {"test/kernel/univalence.lang","univalence"},
    {"test/kernel/adder.lang","rows"},
    {"test/kernel/adder.lang","adder"},
    {"test/kernel/paths.lang","paths"},
    {"test/kernel/paths.lang","pathp"},
    {"test/kernel/twists.lang","twists"},
    {"test/kernel/edge.lang","edge"},
    {"test/kernel/words.lang","bits"},
    {CHAIN,"proof"}
  };
  for (size_t i=0;i<COUNT(cases);i++) {
    char pin[256];
    snprintf(pin,sizeof pin,"kernel/goals/%s.goal",cases[i].goal);
    RUN(0,"PROVED ","search=0",PROVE(cases[i].file,pin));
    memcpy(original,output,strlen(output)+1);
    RUN(0,"PROVED ","search=0",LANG,"replay",cases[i].file,"--expect",pin,"--offline",RECORD);
    expect(!strcmp(output,original),"theorem, goal, assumptions and dependencies");
  }
  expect(strstr(diagnostic,"proof_bytes=13 ")!=NULL,"body byte range");
  RUN(1,"OPEN CONVERSION_LIMIT","conversion",REPLAY(CHAIN),"--conversion","1");
  RUN(0,"PROVED ","conversions=",REPLAY(CHAIN),"--conversion","4000000");
  RUN(1,"OPEN CHECK_BUDGET","CHECK_BUDGET",REPLAY(CHAIN),"--fuel","1");
  RUN(1,"INVALID STALE","STALE",REPLAY("test/replay/other-proof.lang"));
  RUN(1,"INVALID STALE","STALE",REPLAY("test/replay/other-goal.lang"));
  RUN(1,"INVALID STALE","STALE",REPLAY("test/replay/missing.lang"));
  RUN(1,"INVALID STALE","STALE",REPLAY("test/replay/other-dependency.lang"));
  RUN(0,NULL,NULL,LANG,"check","test/replay/same-signature.lang");
  RUN(1,"INVALID STALE","STALE",REPLAY("test/replay/same-signature.lang"));
  RUN(1,"INVALID STALE","STALE",PROVE("test/replay/same-signature.lang",PIN));
  RUN(1,"INVALID STALE","STALE",PROVE("test/replay/other-goal.lang",PIN));
  RUN(1,"INVALID STALE","STALE",PROVE("test/replay/other-dependency.lang",PIN));
  RUN(1,"INVALID NAME_UNKNOWN","get",PROVE("test/replay/missing.lang",PIN));
  RUN(1,"INVALID REFUSE_AXIOM","REFUSE_AXIOM",PROVE("test/kernel/bad-axiom.lang",PIN));
  RUN(1,"OPEN MISSING_PROOF","MISSING_PROOF",PROVE("test/replay/hole.lang",PIN));
  RUN(1,"UNSUPPORTED REFUSE_PARTIAL","REFUSE_PARTIAL",PROVE("test/safety/partial.lang",PIN));
  RUN(1,"REFUTED BIT_WITNESS","b0 and b1",PROVE("test/replay/false.lang","kernel/goals/false.goal"));
  RUN(1,"OPEN MISSING_PROOF","MISSING_PROOF",PROVE("test/replay/true.lang","kernel/goals/true.goal"));
  RUN(1,"INVALID STALE","STALE: nonexistent: " CHAIN ":1:1: expected theorem is missing",
      LANG,"goal",CHAIN,"nonexistent");
  RUN(2,"ERROR IO","cannot open program",PROVE(ROOT "nonexistent.lang",PIN));
  RUN(2,NULL,"usage",LANG,"replay",CHAIN,"--expect",PIN,RECORD);
  RUN(2,NULL,"usage",REPLAY(CHAIN),"--fuel","4000001");
  RUN(0,"PROVED ",NULL,REPLAY(CHAIN));
  RUN(0,"PROVED ",NULL,PROVE("test/replay/other-proof.lang",PIN));
  RUN(0,"PROVED ",NULL,PROVE(CHAIN,PIN));
  printf("replay %lu independent goals checked twice, all six verdicts observed\n",
         (unsigned long)COUNT(cases));
}

static void mutations(void) {
  size_t n=load(RECORD,original,sizeof original);
  static char manifest[RECORD_SPACE];
  char hash[65], field[128];
  load("build/inputs.sha256",manifest,sizeof manifest);
  size_t bytes=0, entries=0;
  for (const char *p=manifest;*p;) {
    const char *end=strchr(p,'\n');
    require(end && end-p>66,"inventory entry");
    size_t len=(size_t)(end+1-p);
    if (!strncmp(p+64,"  profiles/",11)) {
      require(bytes+len<sizeof altered,"profile size");
      memcpy(altered+bytes,p,len);
      bytes+=len;
      ++entries;
    }
    p=end+1;
  }
  require(entries==7 && digest(altered,bytes,hash),"profile identity");
  snprintf(field,sizeof field,"profile darwin-arm64-c11 %s\n",hash);
  expect(strstr(original,field)!=NULL,"bind all profile inputs in order");
  const char *fields[]={"source ","statement proof ","checker ","inputs ","rules ",
    "prelude ","profile darwin-arm64-c11 ","search=","assumptions ","theorem ",
    "\nproof ","dependencies ","dependency statement get ","trusted-inputs\n"};
  for (size_t i=0;i<COUNT(fields);i++) {
    memcpy(altered,original,n+1);
    char *p=strstr(altered,fields[i]);
    require(p!=NULL,fields[i]);
    p+=strlen(fields[i]);
    *p=*p=='1' ? '0' : '1';
    store(RECORD,altered,n);
    RUN(1,"INVALID STALE","STALE",REPLAY(CHAIN));
  }
  const char *line=strstr(original,"dependency statement get ");
  require(line!=NULL,"transitive get");
  const char *next=strchr(line,'\n')+1;
  memcpy(altered,original,(size_t)(line-original));
  strcpy(altered+(line-original),next);
  store(RECORD,altered,strlen(altered));
  RUN(1,"INVALID STALE","STALE",REPLAY(CHAIN));
  store(RECORD,original,n-1);
  RUN(1,"INVALID STALE","STALE",REPLAY(CHAIN));
  store(RECORD,original,n+1);
  RUN(1,"INVALID STALE","STALE",REPLAY(CHAIN));
  store(RECORD,original,n);
  const char *common=strstr(original,"checker "), *tail=strstr(original,"assumptions ");
  require(common && tail && tail>common,"header prefix");
  static const struct { char *file, *goal; } bare_cases[]={
    {"test/replay/false.lang","kernel/goals/false.goal"},
    {"test/replay/true.lang","kernel/goals/true.goal"}
  };
  for (size_t i=0;i<COUNT(bare_cases);i++) {
    char src_buf[4096], goal_buf[256], src_hash[65];
    size_t src_len=load(bare_cases[i].file,src_buf,sizeof src_buf);
    size_t goal_len=load(bare_cases[i].goal,goal_buf,sizeof goal_buf);
    require(digest(src_buf,src_len,src_hash) && goal_len>0,"bare record inputs");
    int prefix_len=snprintf(altered,sizeof altered,"warrant-m0 1\nsource %s\nstatement %.*s%.*s",
                            src_hash,(int)goal_len,goal_buf,(int)(tail-common),common);
    require(prefix_len>0 && (size_t)prefix_len+16<sizeof altered,"bare prefix");
    store(ROOT "bare.record",altered,(size_t)prefix_len);
    RUN(1,"INVALID STALE","STALE",LANG,"replay",bare_cases[i].file,
        "--expect",bare_cases[i].goal,"--offline",ROOT "bare.record");
    memcpy(altered+prefix_len,"garbage\n",8);
    store(ROOT "bare.record",altered,(size_t)prefix_len+8);
    RUN(1,"INVALID STALE","STALE",LANG,"replay",bare_cases[i].file,
        "--expect",bare_cases[i].goal,"--offline",ROOT "bare.record");
  }
  store(ROOT "bad.goal","proof x\n",8);
  RUN(1,"INVALID STALE","malformed",PROVE(CHAIN,ROOT "bad.goal"));
  n=load(PIN,original,sizeof original);
  store(ROOT "collision.goal",original,n);
  RUN(2,"ERROR IO","destination",LANG,"prove",CHAIN,"--expect",ROOT "collision.goal",
      "-o",ROOT "collision.goal");
  expect(load(ROOT "collision.goal",altered,sizeof altered)==n &&
         !memcmp(altered,original,n),"preserve expected goal");
  RUN(0,"PROVED ",NULL,REPLAY(CHAIN));
}

/* Only alter the temporary prelude and private inventory links. */
static void stale_prelude(void) {
  char dir[]="build/check.XXXXXX", path[300], target[300];
  require(mkdtemp(dir)!=NULL,"mkdtemp");
  const char *folders[]={"kernel","build"};
  for (size_t i=0;i<COUNT(folders);i++) {
    snprintf(path,sizeof path,"%s/%s",dir,folders[i]);
    require(!mkdir(path,0700),path);
  }
  const char *files[]={"Makefile","PIN","LICENSE-MIT","LICENSE-APACHE","docs","src",
    "gen","profiles","memory","test","proofs","build/langc","build/inputs.c","build/inputs.sha256",
    "build/prelude.c","kernel/LOCK.sha256"};
  for (size_t i=0;i<COUNT(files);i++) {
    snprintf(path,sizeof path,"%s/%s",dir,files[i]);
    snprintf(target,sizeof target,"%s%s",strchr(files[i],'/') ? "../../../" : "../../",files[i]);
    require(!symlink(target,path),path);
  }
  char *args[]={LANG,"replay","../../" CHAIN,"--expect","../../" PIN,"--offline","../../" RECORD,NULL};
  snprintf(path,sizeof path,"%s/kernel/prelude.lang",dir);
  size_t n=load("kernel/prelude.lang",original,sizeof original);
  store(path,original,n);
  execute(dir,1,"INVALID STALE","vendor/sqlite/README.md",args);
  snprintf(target,sizeof target,"%s/vendor",dir);
  require(!symlink("../../vendor",target),target);
  execute(dir,0,"PROVED ",NULL,args);
  snprintf(path,sizeof path,"%s/memory",dir);
  require(!unlink(path),path);
  execute(dir,1,"INVALID STALE","memory/layout.c",args);
  require(!symlink("../../memory",path),path);
  snprintf(path,sizeof path,"%s/kernel/prelude.lang",dir);
  original[n]='\n';
  store(path,original,n+1);
  execute(dir,1,"INVALID STALE","kernel/prelude.lang",args);
  require(!unlink(path),path);
  execute(dir,1,"INVALID STALE","kernel/prelude.lang",args);
  require(!unlink(target),target);
  for (size_t i=0;i<COUNT(files);i++) {
    snprintf(path,sizeof path,"%s/%s",dir,files[i]);
    require(!unlink(path),path);
  }
  for (size_t i=0;i<COUNT(folders);i++) {
    snprintf(path,sizeof path,"%s/%s",dir,folders[i]);
    require(!rmdir(path),path);
  }
  require(!rmdir(dir),dir);
}

static void abbreviated_regression(void) {
  const char *prog=
    "def comp : (A : Type 0) -> (A -> A) -> (A -> A) -> A -> A := fun A f g x => f (g x)\n"
    "def dup1 : (A : Type 0) -> (A -> A) -> A -> A := fun A f => comp A f f\n"
    "def dup2 : (A : Type 0) -> (A -> A) -> A -> A := fun A f => comp A (dup1 A f) (dup1 A f)\n"
    "def dup3 : (A : Type 0) -> (A -> A) -> A -> A := fun A f => comp A (dup2 A f) (dup2 A f)\n"
    "def dup4 : (A : Type 0) -> (A -> A) -> A -> A := fun A f => comp A (dup3 A f) (dup3 A f)\n"
    "def dup5 : (A : Type 0) -> (A -> A) -> A -> A := fun A f => comp A (dup4 A f) (dup4 A f)\n"
    "def dup6 : (A : Type 0) -> (A -> A) -> A -> A := fun A f => comp A (dup5 A f) (dup5 A f)\n"
    "def flip : Prod Bit Bit -> Prod Bit Bit := fun p => elimBit (fun _ => Prod Bit Bit) (pair b1 b0) (pair b0 b1) (first p)\n"
    "def idP : Prod Bit Bit -> Prod Bit Bit := fun p => p\n"
    "def badFn : Bit -> Bit := elimBit (fun _ => Bit -> Bit) (fun x => x) (fun x => x) (first (dup4 (Prod Bit Bit) flip (pair b0 b1)))\n"
    "def ignore : Bit -> Bit := fun x => b0\n"
    "def lawDepth : Path Bit (ignore (first (dup4 (Prod Bit Bit) flip (pair b0 b1)))) (ignore b0) := refl\n"
    "def lawBudget : Path Bit (ignore (first (dup6 (Prod Bit Bit) idP (pair b0 b1)))) (ignore b0) := refl\n"
    "def lawApp : Path Bit (ignore (badFn b0)) (ignore b0) := refl\n";
  store(ROOT "abbreviated.lang",prog,strlen(prog));
  RUN(0,"ok\n",NULL,LANG,"check",ROOT "abbreviated.lang");
}

int main(void) {
  logfile=fopen(ROOT "tests.log","w");
  require(logfile!=NULL,"tests.log");
  kernel_cases();
  abbreviated_regression();
  refusals();
  accepted();
  replay_laws();
  mutations();
  stale_prelude();
  require(!fclose(logfile),"close tests.log");
  printf("M0 %u checks, %u failures\n",checks,failures);
  return failures!=0;
}
