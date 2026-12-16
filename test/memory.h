/* C99 driver shared by the memory and observation suites. Models are fixed fixtures.
   Each model row names a subject, operands and expected observer. */
#if defined(C11_TESTS)
#define ASSUMPTION "assumptions closed-C7 "
#define TRANSLATION "c11-translation 1\n"
#elif defined(TRACE_TESTS)
#define ASSUMPTION "assumptions closed-TR "
#define TRANSLATION "trace-translation 1\n"
#else
#define MEMORY_TESTS
#define ASSUMPTION "assumptions closed-MM "
#define TRANSLATION "memory-translation 1\n"
#endif
#include "flow.h"

static void models(const Subject *cases, unsigned count, unsigned rows) {
  command(0,(const char *const[]){BUILD "model-tcc",NULL});
  strcpy(bytes,out);
  command(0,(const char *const[]){BUILD "model-clang",NULL});
  CHECK(!strcmp(bytes,out));
  save(BUILD "grid.txt",out,strlen(out));
  char *next=NULL;
  for (char *row=strtok_r(bytes,"\n",&next);row;row=strtok_r(NULL,"\n",&next)) {
    char *answer=strstr(row," | ");
    CHECK(answer);
    *answer=0;
    answer+=3;
    char *args=NULL;
    const char *which=strtok_r(row," ",&args);
    CHECK(which && strspn(which,"0123456789")==strlen(which));
    unsigned idx=(unsigned)strtoul(which,NULL,10);
    CHECK(idx<count);
    const char *tail[20]={NULL};
    size_t n=0;
    while ((tail[n]=strtok_r(NULL," ",&args))) CHECK(++n<SIZE(tail));
    CHECK(n>0);
    run_flow(0,FAMILY "eval",cases[idx].source,cases[idx].spec,tail);
    CHECK(strlen(out)==strlen(answer)+1 && out[strlen(answer)]=='\n');
    CHECK(!memcmp(out,answer,strlen(answer)));
    comparisons++;
  }
  CHECK(comparisons==rows);
}

static void replay_route(const Subject *s, const char *statement,
                         const char *const *keys, unsigned count) {
  char file[192],goal[192];
  snprintf(file,sizeof file,BUILD "%s.record",s->stem);
  snprintf(goal,sizeof goal,PIN "%s.goal",statement);
  size_t len=load(file,bytes,sizeof bytes);
  CHECK(strstr(bytes,ASSUMPTION) && strstr(bytes,TRANSLATION));
  for (unsigned i=0;i<count;i++) {
    char *p=strstr(bytes,keys[i]);
    CHECK(p);
    p+=strlen(keys[i]);
    CHECK(*p);
    char was=*p;
    *p=was=='a' ? 'b' : 'a';
    save(temporary,bytes,len);
    *p=was;
    FLOW(1,FAMILY "replay",s->source,s->spec,"--expect",goal,"--offline",temporary);
    HAS("INVALID STALE");
  }
  save(temporary,bytes,len-1);
  FLOW(1,FAMILY "replay",s->source,s->spec,"--expect",goal,"--offline",temporary);
  HAS("INVALID STALE");
  FLOW(1,FAMILY "replay",s->source,s->spec,"--expect",goal,"--offline",file,"--conversion","1");
  HAS("OPEN CONVERSION_LIMIT");
  FLOW(1,FAMILY "replay",s->source,s->spec,"--expect",goal,"--offline",file,"--fuel","5");
  HAS("OPEN CHECK_BUDGET");
  save(temporary,"keep",4);
  FLOW(1,FAMILY "prove",s->source,s->spec,"--expect",goal,"-o",temporary,"--fuel","5");
  HAS("OPEN CHECK_BUDGET");
  CHECK(load(temporary,other,sizeof other)==4 && !strcmp(other,"keep"));
}

static void replay_tests(const Subject *s, const char *const *keys, unsigned count) {
  replay_route(s,s->stem,keys,count);
}
