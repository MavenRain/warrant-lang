/* Internal proof terms and the bounded entry fragment share a checker. */
#define _POSIX_C_SOURCE 200809L
#include <errno.h>
#include <fcntl.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>
#include "front/front.h"
#include "kernel/entry.h"
#include "kernel/replay.h"
#include "launch/launch.h"
#include "m1/m1.h"
#include "flow/flow.h"
#include "mem/mem.h"
#include "trace/trace.h"
#include "c11/c11.h"
#include "store/store.h"
#include "run/command.h"
#include "agent/agent.h"

static int aliases(const struct stat *out, const char *path) {
  struct stat in;
  return path && !stat(path,&in) && in.st_dev==out->st_dev && in.st_ino==out->st_ino;
}

/* Rename only a complete file. Preserve the inputs on success or failure. */
void publish_file(Kernel *k, const char *path, const void *bytes, size_t n) {
  struct stat out;
  if (!lstat(path,&out)) {
    if (!S_ISREG(out.st_mode) || aliases(&out,k->file) ||
        aliases(&out,k->goal_file) || aliases(&out,k->spec_file))
      refuse(k,"IO","need a regular destination distinct from the inputs");
  } else if (errno!=ENOENT) {
    refuse(k,"IO","cannot inspect result destination");
  }
  size_t len=strlen(path);
  char *tmp=allocate(k,len+sizeof ".XXXXXX");
  memcpy(tmp,path,len);
  memcpy(tmp+len,".XXXXXX",sizeof ".XXXXXX");
  int fd=mkstemp(tmp);
  if (fd<0) refuse(k,"IO","cannot create result file");
  size_t written=0;
  while (written<n) {
    ssize_t chunk=write(fd,(const unsigned char *)bytes+written,n-written);
    if (chunk<0) {
      if (errno==EINTR) continue;
      break;
    }
    if (!chunk) break;
    written+=(size_t)chunk;
  }
  if (close(fd) || written!=n || rename(tmp,path)) {
    unlink(tmp);
    refuse(k,"IO","cannot finish result file");
  }
}

static void read_source(Kernel *k, int regular_only) {
  char *buf = allocate(k,SOURCE_MAX_BYTES+1);
  size_t n = 0;
  if (regular_only) {
    int fd = open(k->file,O_RDONLY|O_NONBLOCK);
    if (fd<0) refuse(k,"IO","cannot open program");
    struct stat info;
    if (fstat(fd,&info) || !S_ISREG(info.st_mode) || info.st_size<0) {
      (void)close(fd);
      refuse(k,"IO","need a bounded regular program file");
    }
    if ((uint64_t)info.st_size>SOURCE_MAX_BYTES) {
      (void)close(fd);
      refuse(k,"IO_SIZE","file exceeds 1 MiB");
    }
    int ok = 1;
    while (ok && n<=SOURCE_MAX_BYTES) {
      ssize_t got = read(fd,buf+n,SOURCE_MAX_BYTES+1-n);
      if (got<0) {
        if (errno==EINTR) continue;
        ok = 0;
        break;
      }
      if (!got) break;
      n += (size_t)got;
    }
    if (close(fd) || !ok || n!=(size_t)info.st_size) {
      if (n>SOURCE_MAX_BYTES) refuse(k,"IO_SIZE","file exceeds 1 MiB");
      refuse(k,"IO","cannot read complete regular program");
    }
  } else {
    FILE *f = fopen(k->file,"rb");
    if (!f) refuse(k,"IO","cannot open program");
    n = fread(buf,1,SOURCE_MAX_BYTES+1,f);
    int failed = ferror(f);
    if (fclose(f) || failed) refuse(k,"IO","cannot read program");
    if (n > SOURCE_MAX_BYTES) refuse(k,"IO_SIZE","file exceeds 1 MiB");
  }
  const char *nul=memchr(buf,0,n);
  if (nul) {
    int line=1,col=1;
    for (const char *p=buf;p<nul;p++) {
      if (*p=='\n') { ++line; col=1; }
      else ++col;
    }
    diag_span(&k->diag,line,col,1);
    refuse(k,"LEX_CHAR","embedded NUL");
  }
  k->source = buf;
  k->source_len = n;
}

static void parse_program(Kernel *k, const Replay *r) {
  TokenList tokens;
  const char *prelude = "kernel/prelude.lang";
  if (!lex_source(&k->arena,prelude,(const char *)domain_source,domain_source_len,&tokens,&k->diag) ||
      !parse_source(&k->arena,prelude,ORIGIN_DOMAIN,&tokens,&k->decls,&k->diag))
    longjmp(*k->abort,1);
  k->prelude_count = k->decls.count;
  size_t n=k->source_len;
  if (r && r->proposal) n-=strlen(r->proof_input);
  if (!lex_source(&k->arena,k->file,k->source,n,&k->tokens,&k->diag) ||
      !parse_source(&k->arena,k->file,ORIGIN_PROGRAM,&k->tokens,&k->decls,&k->diag))
    longjmp(*k->abort,1);
  if (r && r->proposal) parse_proposal(k,r);
  if (k->decls.count == k->prelude_count) refuse(k,"EMPTY","no definitions");
  if (k->decls.count > MAX_DECLS) refuse(k,"CHECK_LIMIT","too many definitions");
}

static const char *operation(const Replay *r, const char *command) {
  return command+(r->trace ? 6 : r->memory || r->c11 ? 4 : r->flow ? 5 : r->c_source ? 2 : 0);
}

static int run(Kernel *k, int argc, char **argv, Replay *r) {
  jmp_buf failure;
  k->abort = &failure;
  if (setjmp(failure)) {
    /* Lexer, parser and kernel share this arena. A configured ceiling
       leaves a goal open. A host allocator failure invalidates the run. */
    if (k->arena.host_failure) {
      diag_init(&k->diag);
      diag_fail(&k->diag,"HOST_MEMORY",k->name,"%s: host allocation failed",k->file);
    }
    if (r && !r->agent) return verdict(k);
    int tool_error = k->arena.host_failure || !k->diag.set ||
                     !strcmp(k->diag.code,"IO") || !strcmp(k->diag.code,"CHECK_INTERNAL");
    return tool_error ? 2 : 1;
  }
  k->local=r && (r->proposal || r->agent);
  read_source(k,k->local || k->execution || (!r && entry_syntax(argc,argv)));
  if (k->execution) execution_source(k->execution,k);
  if (r) preflight(k,r);
  if (r && r->c_source) {
    Flow *f=r->flow ? flow_import(k,r) : NULL;
    Memory *m=r->memory ? mem_import(k,r) : NULL;
    C11 *p=r->c11 ? c11_import(k,r) : NULL;
    EffectUnit *t=p ? p->unit : r->trace ? trace_import(k,r) : NULL;
    CUnit *u=f ? &f->c : m ? &m->c : t ? &t->c : c_import(k,r);
    if (r->proposal) replace_proof(k,r);
    if (r->offline) check_submission(k,r);
    parse_program(k,r);
    program(k);
    const char *op=operation(r,argv[1]);
    if (!strcmp(op,"import")) fputs(u->evidence.text,stdout);
    else if (r->suggest) fputs(p->proposal,stdout);
    else if (!strcmp(op,"terms")) fputs(u->terms.text,stdout);
    else if (!strcmp(argv[1],"c-eval")) c_evaluate(u,argv[3],(unsigned)argc-4,argv+4);
    else if (!strcmp(argv[1],"flow-eval")) flow_evaluate(f,argv[3],(unsigned)argc-4,argv+4);
    else if (!strcmp(argv[1],"mem-eval")) mem_evaluate(m,argv[3],(unsigned)argc-4,argv+4);
    else if (!strcmp(argv[1],"trace-eval")) {
      if (k->execution && t->protocol==T_PAIR &&
          (!strcmp(argv[3],"helper") || !strcmp(argv[3],"inlined"))) {
        const Emitter *em=!strcmp(argv[3],"helper") ? &t->helper : &t->inlined;
        k->execution->service.active=1;
        k->execution->service.first=(unsigned)em->first;
        k->execution->service.last=(unsigned)em->last;
        k->execution->service.extra=(unsigned)em->extra;
        k->execution->service.continues=em->continues;
      }
      trace_evaluate(t,argv[3],(unsigned)argc-4,argv+4);
    }
    else if (!strcmp(argv[1],"c11-eval")) c11_evaluate(p,argv[3],(unsigned)argc-4,argv+4);
    else if (!strcmp(argv[1],"c-bytes")) c_bytes(u);
    else {
      certify(k,r);
      if (r->goal_file && r->counterexample) return 1;
    }
    return 0;
  }
  parse_program(k,r);
  if (!r && !strcmp(argv[1],"fmt")) {
    format_program(k,argc==4);
    return 0;
  }
  program(k);
  if (r) certify(k,r);
  else if (!strcmp(argv[1],"check")) {
    if (!k->json) puts("ok");
  }
  else scalar(k,argv[1],argc-3,argv+3);
  return 0;
}

/* One fresh kernel and arena per request. The caller consumes the
   checked result or first diagnostic before releasing the arena. */
int local_run(Kernel *k, Replay *r, AgentRequest *a) {
  r->agent=a;
  r->c_source=1;
  r->proposal=a->proof!=NULL;
  r->offline=a->record!=NULL;
  k->file=a->claim->file;
  r->goal_file=k->goal_file=a->claim->pin;
  if (r->proposal) r->spec_file=k->spec_file="<proposal>";
  k->budget=k->fuel=k->conversion_limit=CHECK_FUEL;
  arena_init(&k->arena,(size_t)ARENA_MB<<20);
  char *args[]={"langc",r->offline ? "c-replay" : "c-prove",NULL};
  return run(k,2,args,r);
}

static int parse_fuel(unsigned *out, const char *s) {
  unsigned n=0;
  if (!*s) return 0;
  while (*s) {
    unsigned d=(unsigned)(*s++ - '0');
    if (d>9 || n>(CHECK_FUEL-d)/10) return 0;
    n=10*n+d;
  }
  *out=n;
  return 1;
}

static int verify_store_host(Kernel *k) {
  jmp_buf failure;
  k->abort=&failure;
  if (setjmp(failure)) {
    if (k->arena.host_failure || !k->diag.set) {
      diag_init(&k->diag);
      diag_fail(&k->diag,"HOST_MEMORY",k->name,"%s: host allocation failed",k->file);
    }
    diag_print(&k->diag,stderr);
    return k->arena.host_failure || !strcmp(k->diag.code,"HOST_MEMORY") ||
           !strcmp(k->diag.code,"IO") || !strcmp(k->diag.code,"CHECK_INTERNAL") ? 2 : 1;
  }
  Replay r={0};
  k->source="";
  preflight(k,&r);
  return 0;
}

static int driver(int argc, char **argv, Execution *execution) {
  if (argc>=2 && !strcmp(argv[1],"--db")) {
    Kernel host={0};
    host.file="store";
    arena_init(&host.arena,(size_t)ARENA_MB<<20);
    int rc=verify_store_host(&host);
    arena_release(&host.arena);
    return rc ? rc : store_run(argc,argv,NULL);
  }
  unsigned fuel=CHECK_FUEL, conversions=CHECK_FUEL;
  int json=!execution && argc>=3 && !strcmp(argv[1],"check") && !strcmp(argv[2],"--json");
  int fmt=!execution && argc>=3 && !strcmp(argv[1],"fmt") && !strcmp(argv[2],"--check");
  Replay args={0}, *r=NULL;
  args.flow=argc>=2 && !strncmp(argv[1],"flow-",5);
  args.memory=argc>=2 && !strncmp(argv[1],"mem-",4);
  args.trace=argc>=2 && !strncmp(argv[1],"trace-",6);
  args.c11=argc>=2 && !strncmp(argv[1],"c11-",4);
  args.suggest=args.c11 && !strcmp(argv[1],"c11-suggest");
  args.steps=4;
  int bad_spec=0;
  args.certificate=args.c11 && argc>=4 && !strcmp(argv[3],"--cert");
  args.proposal=argc>=4 && !strcmp(argv[3],"--proof") &&
                (!strcmp(argv[1],"c-prove") || !strcmp(argv[1],"c-replay"));
  if (args.proposal || args.certificate || ((args.flow || args.memory || args.trace || args.c11) &&
                           argc>=4 && !strcmp(argv[3],"--spec"))) {
    if (argc<5) bad_spec=1;
    else {
      args.spec_file=argv[4];
      memmove(argv+3,argv+5,(size_t)(argc-4)*sizeof *argv);
      argc-=2;
      if (argc>=4 && (!strcmp(argv[3],"--spec") || !strcmp(argv[3],"--proof") ||
                      (args.c11 && !strcmp(argv[3],"--cert")))) bad_spec=1;
    }
  }
  args.c_source=args.c11 || args.trace || args.memory || args.flow || (argc>=2 && !strncmp(argv[1],"c-",2));
  const char *op=argc>=2 ? operation(&args,argv[1]) : "";
  if (!bad_spec && args.suggest && !args.spec_file &&
      (argc==3 || (argc==5 && !strcmp(argv[3],"--steps") && parse_fuel(&args.steps,argv[4]))))
    r=&args;
  else if (!bad_spec &&
      ((argc==3 && !strcmp(argv[1],"c-bytes")) ||
       (argc==3 && args.c_source && !strcmp(op,"import")) ||
       ((argc==3 || argc==4) && args.c_source && !strcmp(op,"terms")) ||
       (argc>=4 && args.c_source && !strcmp(op,"eval")))) {
    if (argc==4 && !strcmp(op,"terms")) args.name=argv[3];
    r=&args;
  } else if (!bad_spec && argc==4 && !strcmp(op,"goal")) {
    args.name=argv[3];
    r=&args;
  } else if (!bad_spec && (argc==7 || argc==9) && !strcmp(argv[3],"--expect") &&
             ((!strcmp(op,"prove") && !strcmp(argv[5],"-o")) ||
              (!strcmp(op,"replay") && !strcmp(argv[5],"--offline"))) &&
             (argc==7 || (!strcmp(argv[7],"--fuel") && parse_fuel(&fuel,argv[8])) ||
              (!strcmp(argv[7],"--conversion") && parse_fuel(&conversions,argv[8])))) {
    args.offline=!strcmp(op,"replay");
    args.goal_file=argv[4];
    args.record_file=argv[6];
    r=&args;
  } else if (bad_spec ||
             !((argc==(json ? 4 : 3) && !strcmp(argv[1],"check")) ||
               (!execution && argc==(fmt ? 4 : 3) && !strcmp(argv[1],"fmt")) ||
               (argc==3 && !strcmp(argv[1],"bounds")) ||
               (argc>=4 && !strcmp(argv[1],"eval")) ||
               (argc==5 && !strcmp(argv[1],"build") && !strcmp(argv[3],"-o")) ||
               entry_syntax(argc,argv))) {
    if (!execution) fputs("usage: langc check [--json] FILE | bounds FILE | eval FILE NAME [WORDS...] | build FILE -o MODULE\n"
          "       langc fmt [--check] FILE\n"
          "       langc mcp\n"
          "       langc machine FILE NAME [WORDS...] | entry FILE NAME SCHEMA -o ENTRY\n"
          "       langc pack FILE NAME SCHEMA -o INPUT [WORDS...] | unpack FILE NAME SCHEMA OUTPUT\n"
          "       langc launch FILE NAME SCHEMA --expect ENTRY --module MODULE --input INPUT\n"
          "                    [--memory N] [--stack N] [--fuel N] [--native N]\n"
          "       langc c-import FILE | c-terms FILE [CLAIM] | c-eval FILE NAME [WORDS...]\n"
          "       langc c-bytes FILE | c-goal FILE NAME\n"
          "       langc flow-import FILE | flow-terms FILE [CLAIM] | flow-goal FILE NAME\n"
          "       mem-, trace- and c11- use the flow- forms, including eval, prove and replay.\n"
          "       flow-, mem-, trace- and c11- accept --spec SIDECAR immediately after FILE.\n"
          "       langc c11-suggest FILE [--steps N]\n"
          "       For scan_two use --cert FILE after the source or omit it for a manual proof.\n"
          "       langc flow-eval FILE NAME [WORDS...]\n"
          "       langc flow-prove FILE --expect GOAL -o RECORD [--fuel N | --conversion N]\n"
          "       langc flow-replay FILE --expect GOAL --offline RECORD [--fuel N | --conversion N]\n"
          "       langc c-prove FILE [--proof FILE] --expect GOAL -o RECORD [--fuel N | --conversion N]\n"
          "       langc c-replay FILE [--proof FILE] --expect GOAL --offline RECORD [--fuel N | --conversion N]\n"
          "       langc goal FILE NAME\n"
          "       langc prove FILE --expect GOAL -o RECORD [--fuel N | --conversion N]\n"
          "       langc replay FILE --expect GOAL --offline RECORD [--fuel N | --conversion N]\n"
          "       langc --db FILE init | root | add | update | rename | c-add | c-update | flow-add | flow-update | mem-add | mem-update | trace-add | trace-update | c11-add | c11-update | query | export\n"
          "       langc --db FILE trace-add | trace-update | c11-add | c11-update\n",stderr);
    return 2;
  }
  Kernel k = {0};
  k.execution=execution;
  if (execution && !execution->launch) k.observe=observe_step;
  if (execution && argc>=4 && (!strcmp(op,"eval") || !strcmp(op,"machine")))
    execution->selected=argv[3];
  if (execution && !strcmp(argv[1],"trace-eval") && argc>=4 && argc<=9) {
    execution->event_count=(unsigned)(argc-4);
    for (int i=4; i<argc; ++i) execution->event_args[i-4]=argv[i];
  }
  k.json=json;
  k.file = argv[json || fmt ? 3 : 2];
  k.goal_file=args.goal_file;
  k.spec_file=args.spec_file;
  k.conversion_limit=conversions;
  k.fuel = k.budget = fuel;
  arena_init(&k.arena,(size_t)ARENA_MB << 20);
  int result = run(&k,argc,argv,r);
  if (json) check_report(&k,result);
  if (execution && !execution->launch)
    result=execution_public(execution,&k,r,result) ? 0 : 1;
  if (k.diag.set) diag_print(&k.diag,stderr);
  if (fflush(stdout) || ferror(stdout)) result = 2;
  arena_release(&k.arena);
  return result;
}

int main(int argc, char **argv) {
  if (argc==2 && !strcmp(argv[1],"mcp")) return mcp_stdio();
  if (argc>=2 && execution_operation(argv[1]))
    return execution_command(argc,argv,driver);
  return driver(argc,argv,NULL);
}
