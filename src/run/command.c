#define _POSIX_C_SOURCE 200809L
#include "run/private.h"
#include "front/front.h"
#include "stark/proof.h"
#include "ligero/proof.h"
#include <errno.h>
#include <fcntl.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

/* Public pins and proofs are bounded regular files. Do not interpret
   anything in either file as a path or an allocation request. */
static int read_file(const char *path, unsigned char *p, size_t cap, size_t *length) {
  struct stat original;
  if (lstat(path,&original) || !S_ISREG(original.st_mode)) return 0;
  int fd=open(path,O_RDONLY|O_NONBLOCK);
  if (fd<0) return 0;
  struct stat s;
  size_t at=0;
  int ok=!fstat(fd,&s) && S_ISREG(s.st_mode) && s.st_size>0 && (uint64_t)s.st_size<=cap &&
         s.st_dev==original.st_dev && s.st_ino==original.st_ino;
  while (ok && at<=cap) {
    ssize_t n=read(fd,p+at,cap+1-at);
    if (n<0) {
      if (errno==EINTR) continue;
      ok=0;
      break;
    }
    if (!n) break;
    at+=(size_t)n;
  }
  if (close(fd) || !ok || at>cap || at!=(size_t)s.st_size) return 0;
  *length=at;
  return 1;
}

/* Link only complete, closed temporary files. Never replace an existing
   destination, including an alias for a public or private input. */
static int publish(const char *path, const void *data, size_t n) {
  if (!path || !*path) return 0;
  size_t length=strlen(path);
  if (path[length-1]=='/') return 0;
  char *name=malloc(length+8);
  if (!name) return 0;
  memcpy(name,path,length);
  memcpy(name+length,".XXXXXX",8);
  int fd=mkstemp(name);
  int ok=0;
  if (fd>=0) {
    size_t at=0;
    while (at<n) {
      ssize_t used=write(fd,(const unsigned char *)data+at,n-at);
      if (used<0 && errno==EINTR) continue;
      if (used<=0) break;
      at+=(size_t)used;
    }
    ok=!close(fd) && at==n && !link(name,path);
    (void)unlink(name);
  }
  free(name);
  return ok;
}

static int release(Execution *e, Kernel *k) {
  jmp_buf error;
  k->abort=&error;
  if (setjmp(error)) {
    diag_print(&k->diag,stderr);
    return 0;
  }
  Replay r={0};
  k->file="execution";
  k->source="";
  k->execution=e;
  preflight(k,&r);
  note(e,"warrant-run 1\nrelation W10-FORM\nsemantics warrant-s10-1\ncommand %s\n",
       e->command);
  note(e,"checker %s\ninputs %s\nrules %s\nprelude %s\nprofile darwin-arm64-c11 %s\n",
       r.checker,r.inputs,r.rules,r.prelude,r.profile);
  stamp(e,"checker_machine",r.executable);
  note(e,"limits search=0 fuel=%u conversions=%u depth=%u arena_mb=%u "
       "declarations=%u arity=%u source=%lu\n",
       CHECK_FUEL,CHECK_FUEL,MAX_DEPTH,ARENA_MB,MAX_DECLS,MAX_ARGS,(unsigned long)SOURCE_MAX_BYTES);
  return 1;
}

static int row_limit(const char *s, unsigned *value) {
  if (!*s || *s=='0') return 0;
  unsigned n=0;
  for (; *s; ++s) {
    unsigned d=(unsigned)(*s-'0');
    if (d>9 || n>(RUN_MAX-d)/10) return 0;
    n=10*n+d;
  }
  *value=n;
  return n>=RUN_MIN && !(n&(n-1));
}

/* Dispatch by command alone. The statement and trace builder receive
   no protocol selector. Proof bytes cannot select another verifier. */
typedef struct {
  const char *prove, *verify, *receipt;
  int (*encode)(const Run *, Hash, Proof *);
  int (*check)(const Run *, Hash, const unsigned char *, size_t);
} Protocol;

static const Protocol *protocol(const char *op) {
  static const Protocol systems[]={
    {"stark-prove","stark-verify","",stark_encode,stark_verify},
    {"ligero-prove","ligero-verify"," protocol=W11LIG01",ligero_encode,ligero_verify}
  };
  for (size_t i=0; i<sizeof systems/sizeof *systems; ++i)
    if (!strcmp(op,systems[i].prove) || !strcmp(op,systems[i].verify)) return systems+i;
  return NULL;
}

int execution_operation(const char *op) {
  return !strcmp(op,"run-goal") || protocol(op)!=NULL;
}

static int options(Execution *e, int argc, char **argv, const Protocol *sys) {
  int at=2;
  if (!strcmp(argv[1],"run-goal")) {
    if (argc<6 || strcmp(argv[at],"-o")) return 0;
    e->purpose=STATEMENT;
    e->destination=argv[at+1];
    at+=2;
  } else {
    if (!sys || argc<8 || strcmp(argv[at],"--statement")) return 0;
    e->statement=argv[at+1];
    if (!strcmp(argv[1],sys->prove) && !strcmp(argv[at+2],"-o")) {
      e->purpose=PROVE_RUN;
      e->destination=argv[at+3];
    } else if (!strcmp(argv[1],sys->verify) && !strcmp(argv[at+2],"--offline")) {
      e->purpose=VERIFY_RUN;
      e->proof=argv[at+3];
    } else return 0;
    at+=4;
  }
  if (at+1<argc && !strcmp(argv[at],"--rows")) {
    if (!row_limit(argv[at+1],&e->bound)) return 0;
    at+=2;
  }
  if (at+1<argc && !strcmp(argv[at],"--input")) {
    e->input=argv[at+1];
    at+=2;
  }
  if (at+1>=argc) return 0;
  e->command=argv[at];
  e->launch=!strcmp(e->command,"launch");
  if (!!e->input!=(e->launch && e->purpose==PROVE_RUN)) return 0;
  return at;
}

static const char *checker_op(const char *command) {
  static const char *const prefixes[]={"c-","flow-","mem-","trace-","c11-"};
  for (unsigned j=0; j<sizeof prefixes/sizeof prefixes[0]; ++j) {
    size_t n=strlen(prefixes[j]);
    if (!strncmp(command,prefixes[j],n)) return command+n;
  }
  return command;
}

static int parse_budget(const char *s) {
  unsigned n=0;
  if (!*s) return 0;
  while (*s) {
    unsigned d=(unsigned)(*s++ - '0');
    if (d>9 || n>(CHECK_FUEL-d)/10) return 0;
    n=10*n+d;
  }
  return 1;
}

static int reserved_flag(const char *s) {
  return !strcmp(s,"--spec") || !strcmp(s,"--cert") || !strcmp(s,"--proof") || !strcmp(s,"--expect") ||
         !strcmp(s,"--offline") || !strcmp(s,"-o");
}

/* Build a fresh argument vector and check exact subcommand syntax.
   Only the listed machine operations are reachable; no proof can
   invoke a store operation. */
static int build_invocation(Execution *e, int n, char **args, char **v) {
  int count=1;
  if (e->launch) {
    if (n<10 || strcmp(args[4],"--expect") || strcmp(args[6],"--module") ||
        strcmp(args[8],"--result")) return 0;
    const char *end=strchr(args[3],':');
    if (!end || end-args[3]>MAX_ARGS) return 0;
    e->arity=(unsigned)(end-args[3]);
    int skip=10+(int)e->arity;
    if (n<skip || n-skip>8 || (n-skip)%2) return 0;
    e->result=args[9]; e->arguments=args+10;
    for (int i=0; i<8; ++i) v[count++]=args[i];
    v[count++]="--input";
    v[count++]=e->input ? (char *)e->input : "";
    for (int i=skip; i<n; ++i) v[count++]=args[i];
    return count;
  }
  const char *op=checker_op(e->command);
  int check=!strcmp(e->command,"check");
  int mach=!strcmp(e->command,"machine");
  int goal=!strcmp(op,"goal");
  int eval=!strcmp(op,"eval");
  int prove=!strcmp(op,"prove");
  int replay=!strcmp(op,"replay");
  if (!check && !mach && !goal && !eval && !prove && !replay) return 0;
  int sidecar=!strncmp(e->command,"flow-",5) || !strncmp(e->command,"mem-",4) ||
              !strncmp(e->command,"trace-",6) || !strncmp(e->command,"c11-",4);
  int first=2;
  if (n>=3 && !strcmp(args[2],"--proof")) {
    if ((strcmp(e->command,"c-prove") && strcmp(e->command,"c-replay")) || n<4)
      return 0;
    first=4;
  } else if (n>=3 && (!strcmp(args[2],"--spec") || !strcmp(args[2],"--cert"))) {
    if (!sidecar || (!strcmp(args[2],"--cert") && strncmp(e->command,"c11-",4)) || n<4)
      return 0;
    first=4;
    if (n>4 && (!strcmp(args[4],"--spec") || !strcmp(args[4],"--cert"))) return 0;
  }
  if (check) {
    if (first!=2 || n!=2) return 0;
  } else if (goal) {
    if (n!=first+1 || reserved_flag(args[first])) return 0;
  } else if (eval || mach) {
    if (n<first+1) return 0;
    for (int i=first; i<n; ++i)
      if (reserved_flag(args[i])) return 0;
  } else if (prove) {
    if ((n!=first+2 && n!=first+4) || strcmp(args[first],"--expect")) return 0;
    if (n==first+4 &&
        ((strcmp(args[first+2],"--fuel") && strcmp(args[first+2],"--conversion")) ||
         !parse_budget(args[first+3])))
      return 0;
  } else {
    if ((n!=first+4 && n!=first+6) || strcmp(args[first],"--expect") ||
        strcmp(args[first+2],"--offline")) return 0;
    if (n==first+6 &&
        ((strcmp(args[first+4],"--fuel") && strcmp(args[first+4],"--conversion")) ||
         !parse_budget(args[first+5])))
      return 0;
  }
  for (int i=0; i<n; ++i) {
    v[count++]=args[i];
    if (prove && i==first+1) {
      v[count++]="-o";
      v[count++]="";
    }
  }
  return count;
}

static void record_arguments(Execution *e, int n, char **args) {
  for (int i=2; i<n; ++i) {
    /* Input files are bound at consumption. Do not bind filenames of
       interchangeable copies of an expected goal or replay record. */
    note(e,"argument ");
    hex_data(e,args[i],strlen(args[i]));
    note(e,"\n");
    if (!strcmp(args[i],"--spec") || !strcmp(args[i],"--cert") || !strcmp(args[i],"--proof") ||
        !strcmp(args[i],"--expect") || !strcmp(args[i],"--offline"))
      ++i;
  }
}

static int drive(Execution *e, Driver driver, int n, char **v) {
  if (e->launch) return driver(n,v,e)==0 && e->ready;
  e->journal=journal_new(e->run);
  if (!e->journal || !(e->capture=tmpfile()) || fflush(stdout)) return 0;
  int saved=dup(STDOUT_FILENO);
  if (saved<0) return 0;
  int ok=dup2(fileno(e->capture),STDOUT_FILENO)>=0 && driver(n,v,e)==0 && e->ready;
  if (dup2(saved,STDOUT_FILENO)<0) ok=0;
  close(saved);
  return ok;
}

static int error(const char *code, const char *why) {
  fprintf(stderr,"langc: %s: %s\n",code,why);
  return 1;
}

static int process(Execution *e, Driver driver, int argc, char **argv) {
  const Protocol *sys=protocol(argv[1]);
  int at=options(e,argc,argv,sys);
  if (!at) return 2;
  char **v=calloc(2*(size_t)argc+4,sizeof *v);
  if (!v) return 1;
  v[0]=argv[0];
  int count=build_invocation(e,argc-at,argv+at,v);
  if (!count) { free(v); return 2; }
  Kernel host={0};
  arena_init(&host.arena,(size_t)ARENA_MB<<20);
  int ok=release(e,&host);
  arena_release(&host.arena);
  if (!ok) { free(v); return 1; }
  if (!e->launch) record_arguments(e,argc-at,argv+at);
  if (e->statement && !read_file(e->statement,e->expected,RUN_TEXT,&e->expected_length)) {
    free(v);
    return error("RUN_STATEMENT","need a bounded public statement");
  }
  if (e->destination) {
    struct stat info;
    size_t dlen=strlen(e->destination);
    if (!dlen || e->destination[dlen-1]=='/' ||
        !lstat(e->destination,&info) || errno!=ENOENT) {
      free(v);
      return error("RUN_OUTPUT","need an unused destination");
    }
  }
  e->run=run_new();
  ok=e->run && !e->failed && drive(e,driver,count,v);
  free(v);
  if (!ok) return error("RUN_INPUT","cannot reconstruct the requested execution");
  if (e->purpose==STATEMENT) {
    if (!publish(e->destination,e->text,e->length))
      return error("RUN_OUTPUT","cannot publish the statement");
    return 0;
  }
  Hash id=run_hash(e->text,(uint32_t)e->length);
  Proof proof={0};
  if (e->purpose==PROVE_RUN) {
    if (!run_valid(e->run) || !sys->encode(e->run,id,&proof))
      return error("RUN_PROVER","cannot build proof");
    ok=sys->check(e->run,id,proof.data,proof.used);
    if (ok) ok=publish(e->destination,proof.data,proof.used);
  } else {
    proof.data=malloc(PROOF_LIMIT+1);
    ok=proof.data && read_file(e->proof,proof.data,PROOF_LIMIT,&proof.used) &&
       sys->check(e->run,id,proof.data,proof.used);
  }
  free(proof.data);
  if (!ok) return error("RUN_PROOF","cannot validate or publish proof");
  printf("%s execution command=%s rows=%u bytes=%zu%s statement=",
         e->purpose==PROVE_RUN ? "PRODUCED" : "VERIFIED",e->command,e->run->n,
         proof.used,sys->receipt);
  for (unsigned j=0; j<64; ++j) printf("%02x",(unsigned)id.bytes[j]);
  puts(" search=0");
  return fflush(stdout) || ferror(stdout) ? 1 : 0;
}

int execution_command(int argc, char **argv, Driver driver) {
  if (!fp_init()) return error("RUN_FIELD","field self-check failed");
  Execution *e=calloc(1,sizeof *e);
  if (!e) return error("RUN_MEMORY","allocation failed");
  int rc=process(e,driver,argc,argv);
  if (e->capture) fclose(e->capture);
  free(e->image.functions);
  free(e->image.code);
  journal_free(e->journal);
  run_free(e->run);
  free(e);
  if (rc==2) fputs(
    "usage: langc run-goal -o STATEMENT [--rows N] RUN\n"
    "       langc stark-prove --statement STATEMENT -o PROOF [--rows N] [--input W9IN] RUN\n"
    "       langc stark-verify --statement STATEMENT --offline PROOF [--rows N] RUN\n"
    "       langc ligero-prove --statement STATEMENT -o PROOF [--rows N] [--input W9IN] RUN\n"
    "       langc ligero-verify --statement STATEMENT --offline PROOF [--rows N] RUN\n"
    "       RUN = launch FILE NAME SCHEMA --expect ENTRY --module WASM --result WORD\n"
    "             [WORD | private]... [CAPACITIES] | PUBLIC-COMMAND\n",stderr);
  return rc;
}
