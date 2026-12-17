/* Rebuild all evidence locally from the checked definitions. The caller
   supplies the expected goal independently of the replay record. */
#define _POSIX_C_SOURCE 200809L
#include <errno.h>
#include <fcntl.h>
#include <sys/stat.h>
#include <unistd.h>
#include <stdarg.h>
#include <string.h>
#include "front/front.h"
#include "kernel/digest.h"
#include "kernel/entry.h"
#include "kernel/replay.h"
#include "agent/agent.h"

/* Generated with the same byte-preserving encoder as the prelude. */
#define domain_source build_inputs
#define domain_source_len build_inputs_len
#include "../../build/inputs.c"
#undef domain_source_len
#undef domain_source

extern int _NSGetExecutablePath(char *, uint32_t *);

enum { RECORD_MAX=4*1024*1024, FIELD_MAX=4096 };
typedef struct { Kernel *k; char *p; size_t n, cap; } Buffer;

static Buffer buffer(Kernel *k, size_t capacity) {
  return (Buffer){k,allocate(k,capacity+1),0,capacity};
}

static void format(Buffer *b, const char *fmt, ...) {
  va_list ap;
  va_start(ap,fmt);
  int n=vsnprintf(b->p+b->n,b->cap+1-b->n,fmt,ap);
  va_end(ap);
  if (n<0) refuse(b->k,"IO","cannot encode replay record");
  if ((size_t)n>b->cap-b->n) refuse(b->k,"CHECK_LIMIT","record too large");
  b->n+=(size_t)n;
}

static void hash(Kernel *k, const void *data, size_t n, char h[65]) {
  if (!digest(data,n,h)) refuse(k,"IO","host SHA-256 failed");
}

void compiled_identity(Kernel *k, char out[65]) {
  hash(k,build_inputs,build_inputs_len,out);
}

static void finish(Buffer *b, char h[65]) {
  hash(b->k,b->p,b->n,h);
  b->n=0;
}

static void stale(Kernel *k, const char *what) {
  refuse(k,"STALE",what);
}

static void read_input(Buffer *b, const char *path, int annotations) {
  Kernel *k=b->k;
  FILE *f;
  if (k->execution || k->local) {
    int fd=open(path,O_RDONLY|O_NONBLOCK);
    struct stat info;
    if (fd<0 || fstat(fd,&info) || !S_ISREG(info.st_mode) ||
        !(f=fdopen(fd,"rb"))) {
      if (fd>=0) close(fd);
      refuse(k,"IO","need a regular replay input");
      return;
    }
  } else f=fopen(path,"rb");
  if (!f) {
    if (errno==ENOENT && !annotations) stale(k,path);
    refuse(k,"IO",annotations ? "cannot open sidecar" : "cannot open replay input");
  }
  b->n=fread(b->p,1,b->cap+1,f);
  int failed=ferror(f);
  if (fclose(f) || failed)
    refuse(k,"IO",annotations ? "cannot read sidecar" : "cannot read replay input");
  if (b->n>b->cap) {
    if (annotations) refuse(k,"CHECK_LIMIT","sidecar exceeds 32768 bytes");
    stale(k,path);
  }
  b->p[b->n]=0;
}

static void read_pin(Buffer *b, const char *path) {
  read_input(b,path,0);
}

static int equal(const Buffer *b, const char *s, size_t n) {
  return b->n==n && !memcmp(b->p,s,n);
}

/* Check the release lock independently of the supplied record. Hash the
   executable selected by dyld, even if argv[0] or PATH says otherwise. */
static void release(Kernel *k, Replay *r, Buffer *tmp) {
  char path[FIELD_MAX], h[65];
  uint32_t n=sizeof path;
  if (_NSGetExecutablePath(path,&n)) refuse(k,"IO","cannot locate local checker");
  Buffer lock=buffer(k,FIELD_MAX);
  read_pin(tmp,path);
  if (k->execution) r->executable=run_hash(tmp->p,(uint32_t)tmp->n);
  finish(tmp,r->checker);
  format(&lock,"%s  build/langc\n",r->checker);
  read_pin(tmp,"build/langc");
  finish(tmp,h);
  if (strcmp(h,r->checker)) stale(k,"running checker differs from build/langc");
  read_pin(tmp,"build/prelude.c");
  finish(tmp,h);
  format(&lock,"%s  build/prelude.c\n",h);
  read_pin(tmp,"build/inputs.sha256");
  if (!equal(tmp,(const char *)build_inputs,build_inputs_len)) stale(k,"build/inputs.sha256");
  finish(tmp,r->inputs);
  format(&lock,"%s  build/inputs.sha256\n",r->inputs);
  read_pin(tmp,"build/inputs.c");
  finish(tmp,h);
  format(&lock,"%s  build/inputs.c\n",h);
  read_pin(tmp,"kernel/LOCK.sha256");
  if (!equal(tmp,lock.p,lock.n)) stale(k,"kernel/LOCK.sha256");
}

/* Only the embedded manifest determines relative paths. Check every file
   against its compiled digest. Bind the generated prelude bytes as well. */
static void inventory(Kernel *k, Replay *r) {
  Buffer tmp=buffer(k,RECORD_MAX);
  Buffer profile=buffer(k,FIELD_MAX);
  Buffer fragment=buffer(k,FIELD_MAX);
  unsigned parts=0;
  release(k,r,&tmp);
  const char *s=(const char *)build_inputs, *end=s+build_inputs_len;
  while (s<end) {
    const char *e=memchr(s,'\n',(size_t)(end-s));
    if (!e || e-s<67 || e-s>=FIELD_MAX || s[64]!=' ' || s[65]!=' ')
      refuse(k,"CHECK_INTERNAL","bad compiled inventory");
    char path[FIELD_MAX], h[65];
    size_t n=(size_t)(e-(s+66));
    memcpy(path,s+66,n);
    path[n]=0;
    read_pin(&tmp,path);
    if (!strcmp(path,"kernel/prelude.lang") && !equal(&tmp,(const char *)domain_source,domain_source_len))
      stale(k,"kernel/prelude.lang");
    finish(&tmp,h);
    if (memcmp(s,h,64)) stale(k,path);
    if (!strcmp(path,"docs/TRUST.md")) memcpy(r->rules,h,65);
    if (!strncmp(path,"src/m1/",7) || !strcmp(path,"docs/M1.md") ||
        (r->flow && (!strncmp(path,"src/flow/",9) || !strcmp(path,"docs/FLOW.md"))) ||
        ((r->trace || r->c11) && (!strncmp(path,"src/trace/",10) || !strcmp(path,"docs/TRACE.md"))) ||
        (r->c11 && ((!strncmp(path,"src/c11/",8) && strcmp(path,"src/c11/suggest.c")) ||
                    !strcmp(path,"docs/C11.md"))) ||
        (r->memory && (!strncmp(path,"src/mem/",8) || !strncmp(path,"memory/",7) ||
                       !strcmp(path,"docs/MEMORY.md"))))
      format(&fragment,"%s  %s\n",h,path);
    if (!strncmp(path,"profiles/",9)) {
      format(&profile,"%s  %s\n",h,path);
      ++parts;
    }
    if (!strcmp(path,"kernel/prelude.lang")) memcpy(r->prelude,h,65);
    s=e+1;
  }
  if (!*r->rules || parts!=7 || !*r->prelude)
    refuse(k,"CHECK_INTERNAL","incomplete inventory");
  finish(&profile,r->profile);
  if (r->c_source && !fragment.n) refuse(k,"CHECK_INTERNAL","missing C inventory");
  finish(&fragment,r->m1_rules);
}

static void header(Buffer *b, const Replay *r) {
  format(b,"warrant-%s 1\nsource %s\nstatement %s %s\n",
         r->c11 ? "c7" : r->trace ? "tr" : r->memory ? "mm" :
         r->flow ? "cf" : r->c_source ? "m1" : "m0",
         r->source,r->name,r->expected);
  format(b,"checker %s\ninputs %s\nrules %s\nprelude %s\n",r->checker,r->inputs,r->rules,r->prelude);
  format(b,"profile darwin-arm64-c11 %s\n",r->profile);
  if (r->proposal) format(b,"proposal %s\n",r->spec_hash);
  if (r->flow || r->memory || r->trace || r->c11)
    format(b,"annotations %s\n",r->spec_file ? r->spec_hash : "none");
  format(b,"limits search=0 check=%u conversions=%u depth=%u arena_mb=%u source_bytes=%lu "
           "record_bytes=%u declarations=%u spine=%u paths=%u directed=%u cover=%u\n",
         CHECK_FUEL,CHECK_FUEL,MAX_DEPTH,ARENA_MB,(unsigned long)SOURCE_MAX_BYTES,RECORD_MAX,
         MAX_DECLS,MAX_ARGS,P_MAX,D_MAX,COVER_MAX);
}

void preflight(Kernel *k, Replay *r) {
  inventory(k,r);
  hash(k,k->source,k->source_len,r->source);
  if (r->spec_file && !r->proposal) {
    const char *source_file=k->file;
    k->file=r->spec_file;
    Buffer input=buffer(k,32768);
    read_input(&input,r->spec_file,1);
    if (!input.n || memchr(input.p,0,input.n)) {
      if (r->certificate) refuse(k,"BAD_CERT","empty or binary certificate");
      refuse(k,"BAD_SPEC","empty or binary sidecar");
    }
    hash(k,input.p,input.n,r->spec_hash);
    if (r->certificate) r->proof_input=input.p;
    else r->spec=input.p;
    k->file=source_file;
  }
  if (!r->goal_file) return;
  Buffer g=buffer(k,FIELD_MAX);
  read_pin(&g,r->goal_file);
  char *space=memchr(g.p,' ',g.n);
  if (!space || space==g.p || memchr(g.p,0,g.n) || g.n-(size_t)(space-g.p)!=66 ||
      g.p[g.n-1]!='\n' || strspn(space+1,"0123456789abcdef")!=64)
    stale(k,"malformed expected goal");
  *space=0;
  r->name=g.p;
  memcpy(r->expected,space+1,64);
  r->expected[64]=0;
  if (r->proposal || r->agent) check_pins(k,r);
  if (r->proposal) {
    const char *file=k->file;
    k->file=r->spec_file;
    Buffer input=buffer(k,PROOF_LIMIT);
    if (r->agent) format(&input,"%s",r->agent->proof);
    else read_input(&input,r->spec_file,1);
    if (!input.n) refuse(k,"MISSING_PROOF","empty proposal");
    if (memchr(input.p,0,input.n)) refuse(k,"PROPOSAL","binary proposal");
    hash(k,input.p,input.n,r->spec_hash);
    r->proof_input=input.p;
    k->file=file;
  }
  if (r->offline) {
    Buffer record=buffer(k,RECORD_MAX), prefix=buffer(k,FIELD_MAX*2);
    if (r->agent) format(&record,"%s",r->agent->record);
    else read_pin(&record,r->record_file);
    header(&prefix,r);
    if (record.n<prefix.n || memcmp(record.p,prefix.p,prefix.n))
      stale(k,"source, goal, build or limits changed");
    r->original=record.p;
    r->length=record.n;
  }
}

static void submission(Kernel *k, Buffer *b, const Replay *r) {
  char contract[65], translation[65], program[65];
  hash(k,r->contract,strlen(r->contract),contract);
  hash(k,r->translation,strlen(r->translation),translation);
  hash(k,k->source,k->source_len,program);
  format(b,"submission %s %s %s %s %s\n",r->binding,r->semantics,contract,translation,program);
}

/* The file identity and typed graph are available after translation.
   Reject a stale submission before any Warrant checking. The entire
   record is still compared after checking the proof. */
void check_submission(Kernel *k, const Replay *r) {
  Buffer b=buffer(k,FIELD_MAX*2);
  header(&b,r);
  submission(k,&b,r);
  if (r->length<b.n || memcmp(r->original,b.p,b.n))
    stale(k,"C file, translation or contract changed");
}

/* Prefix coding covers binding syntax without machine addresses, source
   paths, timings or node sharing. Include null children and binder names.
   Changing a binder spelling deliberately requires a new statement pin. */
static void tree(Buffer *b, const Term *t) {
  if (!t) { format(b,"."); return; }
  enter_kernel(b->k);
  const char *name=t->name ? t->name : "";
  format(b,"(%d,%llu,%lu:%s",t->kind,(unsigned long long)t->nat,
         (unsigned long)strlen(name),name);
  tree(b,t->left);
  tree(b,t->right);
  format(b,")");
  leave_kernel(b->k);
}

typedef struct {
  char type[65], body[65];
  int needed, statement;
} Stamp;

static Stamp *closure(Kernel *k, size_t root, int bare, Buffer *tmp) {
  Stamp *v=allocate(k,(root+1)*sizeof *v);
  v[root].needed=1;
  for (size_t n=root+1; n>0; --n) {
    size_t i=n-1;
    if (!v[i].needed) continue;
    Decl *d=&k->decls.items[i];
    if (d->kind!=DECL_DEF || !d->body || d->is_rec || !k->defs[i].value.x)
      stale(k,"unaudited dependency");
    tree(tmp,d->type);
    finish(tmp,v[i].type);
    tree(tmp,d->body);
    finish(tmp,v[i].body);
    for (Dependency *a=k->defs[i].deps;a;a=a->prev) {
      if (a->index>=i) stale(k,"dependency is not earlier");
      v[a->index].needed=1;
      if (i==root ? (a->in_type || bare) : v[i].statement)
        v[a->index].statement=1;
    }
  }
  return v;
}

static void dependency(Buffer *b, size_t i, const Stamp *v) {
  format(b,"dependency %s %s %s %s\n",v[i].statement ? "statement" : "proof",
         b->k->defs[i].name,v[i].type,v[i].body);
}

/* A declaration of a closed Bit equality in Type 0 supplies no
   inhabitant. Only unequal canonical observations give a counterexample.
   No other failure is treated as a witness. */
static void observation(Kernel *k, N *t) {
  N *a=whnf(k,t->a[1]), *b=whnf(k,t->a[2]);
  if (a->tag==DIGIT && b->tag==DIGIT && a->val!=b->val)
    refuse(k,"BIT_WITNESS",a->val ? "closed Bit observations b1 and b0"
                                  : "closed Bit observations b0 and b1");
  refuse(k,"MISSING_PROOF","a statement is not an inhabitant");
}

void certify(Kernel *k, Replay *r) {
  k->name=r->name;
  k->site=NULL;
  size_t root=k->prelude_count;
  while (root<k->done && strcmp(k->defs[root].name,r->name)) ++root;
  if (root==k->done) stale(k,"expected theorem is missing");
  Decl *d=&k->decls.items[root];
  k->name=d->name;
  k->site=d->type;
  Judgement j=k->defs[root].value;
  int bare=j.ty->tag==UNIV && j.ty->val==0 && j.x->tag==PATH &&
           j.x->a[0]->tag==LAM && j.x->a[0]->a[2]->tag==BIT;
  N *result=j.ty;
  while (result->tag==PI) result=result->a[2];
  if (!d->type || (!bare && result->tag!=PATH && result->tag!=SIG))
    refuse(k,"REFUSE_CLAIM","need an explicit Path or Sigma statement");

  Buffer tmp=buffer(k,RECORD_MAX);
  Stamp *v=closure(k,root,bare,&tmp);
  char goal[65], assumptions[65], deps[65], theorem[65];
  if (r->c_source)
    format(&tmp,"source-claim-1 %s %s\n%s",r->binding,r->semantics,r->contract);
  format(&tmp,"statement-1 %s %s\n",d->name,bare ? v[root].body : v[root].type);
  for (size_t i=0;i<root;i++) if (v[i].statement) dependency(&tmp,i,v);
  finish(&tmp,goal);
  if (!r->goal_file) {
    printf("%s %s\n",d->name,goal);
    return;
  }
  if (strcmp(goal,r->expected)) stale(k,"statement differs from the supplied goal");
  if (bare) {
    if (r->offline) stale(k,"bare claim has no replay record");
    observation(k,j.x);
  }
  const char *domain=r->c11 ? "closed-C7" : r->trace ? "closed-TR" : r->memory ? "closed-MM" :
                     r->flow ? "closed-CF" : r->c_source ? "closed-M1" : "none";
  if (r->c_source) format(&tmp,"%s-1\n%s",domain,r->contract);
  else format(&tmp,"assumptions-1 none\n");
  finish(&tmp,assumptions);
  format(&tmp,"dependencies-1\n");
  char program[65]={0};
  if (r->c_source) {
    hash(k,k->source,k->source_len,program);
    format(&tmp,"checked-program %s\ntranslation %s\n",program,r->binding);
  }
  for (size_t i=0;i<root;i++) if (v[i].needed) dependency(&tmp,i,v);
  finish(&tmp,deps);
  format(&tmp,"theorem-1 %s %s %s %s\n",goal,assumptions,r->rules,r->profile);
  finish(&tmp,theorem);

  header(&tmp,r);
  if (r->c_source) submission(k,&tmp,r);
  format(&tmp,"assumptions %s %s\ntheorem %s\nproof %s\ndependencies %s\n",
         domain,assumptions,theorem,v[root].body,deps);
  for (size_t i=0;i<root;i++) if (v[i].needed) dependency(&tmp,i,v);
  if (r->c_source) {
    format(&tmp,"binding %s\nsemantic-rules %s\n%s",r->binding,r->m1_rules,r->contract);
    format(&tmp,"translation-bytes %lu\n%s",(unsigned long)strlen(r->translation),r->translation);
    format(&tmp,"checked-program %s %lu\n%s",program,(unsigned long)k->source_len,k->source);
  }
  format(&tmp,"trusted-inputs\n%send\n",(const char *)build_inputs);
  if (r->to_store) {
    if (r->counterexample) refuse(k,"C_CLAIM","cannot publish a refuted claim");
    r->saved=tmp.p;
    return;
  }
  if (r->offline) {
    if (!equal(&tmp,r->original,r->length)) stale(k,"evidence differs from reconstruction");
  } else if (r->agent) {
    if (tmp.n>AGENT_RECORD_LIMIT) refuse(k,"CHECK_LIMIT","local record exceeds 512 KiB");
    r->saved=tmp.p;
  } else if (!k->execution) {
    publish_file(k,r->record_file,tmp.p,tmp.n);
  } else {
    r->original=tmp.p;
    r->length=tmp.n;
  }
  const char *answer=r->counterexample
    ? "REFUTED carryEquivalent witness=%s inputs=0,0 outputs=1,0 "
      "theorem=%s goal=%s assumptions=%s dependencies=%s\n"
    : "PROVED %s theorem=%s goal=%s assumptions=%s dependencies=%s\n";
  if (r->agent) {
    if (r->agent->lookup) r->agent->type=format_type(k,d->type);
    size_t cap=sizeof r->agent->identity;
    int n=snprintf(r->agent->identity,cap,answer,d->name,theorem,goal,assumptions,deps);
    if (n<0 || (size_t)n>=cap) refuse(k,"CHECK_LIMIT","local receipt too long");
    return;
  }
  fprintf(stderr,"measured name=%s span=%d:%d-%d:%d source_bytes=%lu proof_bytes=%lu "
          "record_bytes=%lu steps=%u conversions=%u arena_bytes=%lu search=0\n",
          d->name,d->line,d->col,d->end_line,d->end_col,(unsigned long)k->source_len,
          (unsigned long)d->body_bytes,(unsigned long)tmp.n,k->budget-k->fuel,
          k->conversions,(unsigned long)k->arena.used_bytes);
  printf(answer,d->name,theorem,goal,assumptions,deps);
}

const char *failure_status(const Kernel *k) {
  const char *code=k->diag.set ? k->diag.code : "CHECK_INTERNAL";
  const char *result="INVALID";
  if (!strcmp(code,"IO") || !strcmp(code,"CHECK_INTERNAL") || !strcmp(code,"HOST_MEMORY"))
    result="ERROR";
  else if (!strcmp(code,"BIT_WITNESS"))
    result="REFUTED";
  else if (!strncmp(code,"TRACE_",6) || !strncmp(code,"MEM_",4) || !strncmp(code,"FLOW_",5) ||
           !strcmp(code,"MISSING_PROOF") || !strcmp(code,"CHECK_BUDGET") ||
           !strcmp(code,"CONVERSION_LIMIT") ||
           !strcmp(code,"CHECK_DEPTH") || !strcmp(code,"CHECK_MEMORY") ||
           !strcmp(code,"OOM") || !strcmp(code,"PARSE_DEPTH") ||
           !strcmp(code,"CHECK_LIMIT") || !strcmp(code,"FACE_LIMIT") ||
           !strcmp(code,"DIM_LIMIT"))
    result="OPEN";
  else if (!strncmp(code,"C_",2) || !strcmp(code,"REFUSE_CLAIM") || !strcmp(code,"REFUSE_DATA") ||
           !strcmp(code,"REFUSE_PARTIAL") || !strcmp(code,"REFUSE_BOUND") ||
           !strcmp(code,"REFUSE_PROOF") || !strcmp(code,"REFUSE_REC") ||
           !strcmp(code,"CHECK_ARITY") || !strcmp(code,"IO_SIZE"))
    result="UNSUPPORTED";
  return result;
}

int verdict(const Kernel *k) {
  const char *code=k->diag.set ? k->diag.code : "CHECK_INTERNAL";
  const char *result=failure_status(k);
  printf("%s %s\n",result,code);
  fprintf(stderr,"measured steps=%u conversions=%u arena_bytes=%lu search=0\n",
          k->budget-k->fuel,k->conversions,(unsigned long)k->arena.used_bytes);
  return !strcmp(result,"ERROR") ? 2 : 1;
}
