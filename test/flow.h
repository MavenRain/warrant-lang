#include "commands.h"

#if defined(C11_TESTS)
#define FAMILY "c11-"
#define RECEIPT "warrant-c7 1\n"
#elif defined(TRACE_TESTS)
#define FAMILY "trace-"
#define RECEIPT "warrant-tr 1\n"
#elif defined(MEMORY_TESTS)
#define FAMILY "mem-"
#define RECEIPT "warrant-mm 1\n"
#else
#define FAMILY "flow-"
#define RECEIPT "warrant-cf 1\n"
#endif

static char other[CAP];
static unsigned comparisons,proofs;

typedef struct {
  const char *source, *spec, *claim, *stem, *anchor;
} Subject;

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
  if (spec) {
    const char *option="--spec";
#ifdef C11_TESTS
    const char *ext=strrchr(spec,'.');
    if (ext && !strcmp(ext,".cert")) option="--cert";
#endif
    args[n++]=option;
    args[n++]=spec;
  }
  while (*tail) {
    CHECK(n+1<SIZE(args));
    args[n++]=*tail++;
  }
  args[n]=NULL;
  command(status,args);
}
#define FLOW(rc,op,c,sp,...) run_flow(rc,op,c,sp,(const char *const[]){__VA_ARGS__,NULL})

static void check_route(const Subject *s, const char *statement) {
  char goal[192],record[192],terms[192],receipt[1024],evidence[192];
  snprintf(goal,sizeof goal,PIN "%s.goal",statement);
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
  if (!strcmp(s->stem,statement)) ++proofs;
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
  for (unsigned i=0;i<count;i++) check_route(&cases[i],cases[i].stem);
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
