/* Reconstruct a canonical entry from the local release and declarations.
   The caller chooses the source, export and schema out of band. All other
   artifacts, including the manifest, can be hostile. */
#define _POSIX_C_SOURCE 200809L
#include <errno.h>
#include <fcntl.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>
#include "kernel/digest.h"
#include "kernel/replay.h"
#include "launch/internal.h"
#include "run/command.h"

int entry_syntax(int argc, char **argv) {
  if (argc<4) return 0;
  if (!strcmp(argv[1],"machine")) return 1;
  if (!strcmp(argv[1],"unpack")) return argc==6;
  if (!strcmp(argv[1],"entry")) return argc==7 && !strcmp(argv[5],"-o");
  if (!strcmp(argv[1],"pack")) return argc>=7 && !strcmp(argv[5],"-o");
  return !strcmp(argv[1],"launch") && argc>=11 && argc<=19 && argc%2 &&
         !strcmp(argv[5],"--expect") && !strcmp(argv[7],"--module") &&
         !strcmp(argv[9],"--input");
}

static const unsigned char *read_bytes(Kernel *k, const char *path, size_t cap,
                                       size_t *size, const char *reason) {
  const char *saved_file=k->file;
  const Term *saved_site=k->site;
  k->file=path;
  k->site=NULL;
  unsigned char *p=allocate(k,cap+1);
  int fd=open(path,O_RDONLY|O_NONBLOCK);
  if (fd<0) refuse(k,reason,"cannot open entry artifact");
  struct stat info;
  size_t at=0;
  int ok=!fstat(fd,&info) && S_ISREG(info.st_mode) &&
         info.st_size>=0 && (uint64_t)info.st_size<=cap;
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
  if (close(fd) || !ok || at>cap || at!=(size_t)info.st_size)
    refuse(k,reason,"need a complete bounded regular file");
  k->file=saved_file;
  k->site=saved_site;
  *size=at;
  return p;
}

static void arguments(const Request *r, int n, char **argv, uint64_t *values) {
  if (n!=(int)r->entry->arity) refuse(r->k,"ENTRY_ARITY","wrong number of words");
  for (int i=0;i<n;i++) values[i]=decimal_word(r->k,argv[i]);
}

#define U(x) ((unsigned long long)(x))
static void manifest(Request *r, const Replay *release, const Module *m) {
  const Entry *e=r->entry;
  const Charge *c=&r->charge;
  int n=snprintf(r->manifest,sizeof r->manifest,
    "warrant-entry version=1 wasm=1 semantics=scalar-1 wire=1 engine=darwin-arm64-1\n"
    "checker=%s inputs=%s\nsource=%s\nmodule=%s bytes=%lu\n"
    "name=%s index=%lu functions=%lu imports=none start=none\n"
    "signature=i64^%u->i64 arity=%u schema=%s observer=r3-table-rank-v1 max=%llu\n"
    "request=%lu response=%lu decoded=%llu result=8\n"
    "limits steps=%u frames=%u slots=%u module_bytes=%u declarations=%u arity_max=%u\n"
    "wasm_steps=%llu frames=%llu slots=%llu stack_bytes=%llu allocated=%llu\n"
    "decode=%llu total=%llu peak=%llu total_bytes=%llu io_addresses=%llu resident=%llu\n"
    "ops=%lu functions_at=%lu code_at=%lu stack_at=%lu data=%lu page=%u\n"
    "arena_mb=%u check=%u conversions=%u native=%u text_max=%u data_max=%u\n"
    "image_max=%u thread_max=%u code_limit=%u native_ops=%llu\n"
    "validation=%llu adapter=%llu memory=%llu stack=%llu fuel=%llu\n",
    release->checker,release->inputs,release->source,m->sha256,(unsigned long)m->size,
    e->name,(unsigned long)r->index,(unsigned long)r->image.count,
    e->arity,e->arity,r->schema,U(e->result_max),
    (unsigned long)tuple_size(r,0),(unsigned long)tuple_size(r,1),U(e->input),
    STEPS_MAX,FRAMES_MAX,SLOTS_MAX,MODULE_MAX,MAX_DECLS,MAX_ARGS,
    U(e->steps),U(e->frames),U(e->slots),U(e->stack_bytes),U(e->allocated),
    U(e->decode),U(e->total),U(e->live),U(e->total_bytes),U(e->addresses),U(e->resident),
    (unsigned long)r->image.used,(unsigned long)c->functions,(unsigned long)c->code,
    (unsigned long)c->stack,(unsigned long)c->data,S9_PAGE,
    ARENA_MB,CHECK_FUEL,CHECK_FUEL,S9_STACK,S9_TEXT_MAX,S9_DATA_MAX,
    S9_IMAGE_MAX,S9_THREAD_MAX,S9_NATIVE_OPS,U(c->native_ops),
    U(c->validation),U(c->adapter),U(c->memory),U(c->stack_limit),U(c->fuel));
  if (n<=0) refuse(r->k,"CHECK_INTERNAL","cannot construct canonical entry");
  if ((size_t)n>ENTRY_CAP)
    refuse(r->k,"ENTRY_MANIFEST","canonical entry exceeds 2048 bytes");
  if (!CC_SHA256(r->manifest,(uint32_t)n,r->identity))
    refuse(r->k,"CHECK_INTERNAL","cannot hash canonical entry");
  r->size=(size_t)n;
}
#undef U

static void capacity(const Request *r, int n, char **args, uint64_t *offered) {
  const char *options[]={"--memory","--stack","--fuel","--native"};
  uint64_t needed[]={r->charge.memory,r->charge.stack_limit,r->charge.fuel,r->charge.native_ops};
  for (unsigned i=0;i<4;i++) offered[i]=UINT64_MAX;
  unsigned seen=0;
  for (int i=0;i<n;i+=2) {
    unsigned j=0;
    while (j<4 && strcmp(args[i],options[j])) j++;
    if (j==4 || (seen&(1u<<j))) refuse(r->k,"ENTRY_OPTION","invalid or repeated capacity");
    seen|=1u<<j;
    offered[j]=decimal_word(r->k,args[i+1]);
  }
  for (unsigned j=0;j<4;j++)
    if (offered[j]<needed[j])
      refuse(r->k,"ENTRY_CAPACITY","below the required bound");
}

void entry_command(Plan *p, const Module *m, const char *command, int argc, char **argv) {
  Kernel *k=p->k;
  Replay release={0};
  preflight(k,&release);
  size_t i=0;
  while (i<p->count && strcmp(argv[0],p->entries[i].name)) i++;
  if (i==p->count) refuse(k,"ENTRY_EXPORT","unknown export");
  Request r={0};
  r.k=k;
  r.entry=&p->entries[i];
  r.index=i;
  const char *source=k->file;
  const Term *export_site=k->decls.items[r.entry->definition].body;
  k->name=r.entry->name;
  k->site=export_site;
  uint64_t values[MAX_ARGS];
  if (!strcmp(command,"machine")) {
    arguments(&r,argc-1,argv+1,values);
    machine(p,i,values);
    return;
  }

  r.schema=argv[1];
  schema_check(&r);
  k->site=NULL;
  size_t n=m->size;
  const unsigned char *bytes=m->bytes;
  if (!strcmp(command,"launch")) {
    bytes=read_bytes(k,argv[5],MODULE_MAX,&n,"ENTRY_MODULE");
    k->file=argv[5];
  }
  r.image=validate_module(p,m,bytes,n);
  k->file=source;
  cost_image(&r,m->size);
  k->site=export_site;
  manifest(&r,&release,m);
  k->site=NULL;

  if (!strcmp(command,"entry")) publish_file(k,argv[3],r.manifest,r.size);
  else if (!strcmp(command,"pack")) {
    k->site=export_site;
    arguments(&r,argc-4,argv+4,values);
    unsigned char tuple[INPUT_CAP];
    n=put_tuple(&r,0,values,tuple);
    k->site=NULL;
    publish_file(k,argv[3],tuple,n);
  } else if (!strcmp(command,"unpack")) {
    bytes=read_bytes(k,argv[2],OUTPUT_CAP,&n,"ENTRY_OUTPUT");
    k->file=argv[2];
    read_tuple(&r,1,bytes,n,values);
    k->file=source;
    observation(&r,values[0]);
  } else {
    bytes=read_bytes(k,argv[3],ENTRY_CAP,&n,"ENTRY_MANIFEST");
    k->file=argv[3];
    if (n!=r.size || memcmp(bytes,r.manifest,n))
      refuse(k,"ENTRY_MANIFEST","expected the exact checked entry");
    k->file=source;
    int supplied=!k->execution || k->execution->purpose==PROVE_RUN;
    if (supplied) {
      bytes=read_bytes(k,argv[7],INPUT_CAP,&n,"ENTRY_INPUT");
      k->file=argv[7];
      read_tuple(&r,0,bytes,n,values);
      k->file=source;
    }
    uint64_t offered[4];
    capacity(&r,argc-8,argv+8,offered);
    if (k->execution)
      execution_launch(&r,m,offered,supplied ? bytes : NULL,n,supplied ? values : NULL);
    else (void)run_reserved(&r,bytes,n,values);
  }
}
