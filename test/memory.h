/* C99 driver shared by both memory suites. Models are fixed fixtures.
   Each model row names a subject, operands and expected observer. */
#define MEMORY_TESTS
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
    run_flow(0,"mem-eval",cases[idx].source,cases[idx].spec,tail);
    CHECK(strlen(out)==strlen(answer)+1 && out[strlen(answer)]=='\n');
    CHECK(!memcmp(out,answer,strlen(answer)));
    comparisons++;
  }
  CHECK(comparisons==rows);
}

static void replay_tests(const Subject *s, const char *const *keys, unsigned count) {
  char file[192],goal[192];
  snprintf(file,sizeof file,BUILD "%s.record",s->stem);
  snprintf(goal,sizeof goal,PIN "%s.goal",s->stem);
  size_t len=load(file,bytes,sizeof bytes);
  CHECK(strstr(bytes,"assumptions closed-MM ") && strstr(bytes,"memory-translation 1\n"));
  for (unsigned i=0;i<count;i++) {
    char *p=strstr(bytes,keys[i]);
    CHECK(p);
    p+=strlen(keys[i]);
    CHECK(*p);
    char was=*p;
    *p=was=='a' ? 'b' : 'a';
    save(temporary,bytes,len);
    *p=was;
    FLOW(1,"mem-replay",s->source,s->spec,"--expect",goal,"--offline",temporary);
    HAS("INVALID STALE");
  }
  save(temporary,bytes,len-1);
  FLOW(1,"mem-replay",s->source,s->spec,"--expect",goal,"--offline",temporary);
  HAS("INVALID STALE");
  FLOW(1,"mem-replay",s->source,s->spec,"--expect",goal,"--offline",file,"--conversion","1");
  HAS("OPEN CONVERSION_LIMIT");
  FLOW(1,"mem-replay",s->source,s->spec,"--expect",goal,"--offline",file,"--fuel","5");
  HAS("OPEN CHECK_BUDGET");
  save(temporary,"keep",4);
  FLOW(1,"mem-prove",s->source,s->spec,"--expect",goal,"-o",temporary,"--fuel","5");
  HAS("OPEN CHECK_BUDGET");
  CHECK(load(temporary,other,sizeof other)==4 && !strcmp(other,"keep"));
}
