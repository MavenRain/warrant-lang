/* Release cases are data. Start only this checkout's checker, with
   output names owned by this driver. No shell or search invocation. */
#define STAGE "corpus"
#include "commands.h"
#include <fcntl.h>
#include <signal.h>
#include <time.h>

static const char *const groups[]={"proof","mutation","unsupported","limit"};
static const char *const results[]={"PROVED","REFUTED","INVALID","UNSUPPORTED","OPEN"};
static unsigned counts[SIZE(groups)][SIZE(results)];
static char ids[256][64];
static unsigned rows;
static char other[CAP];

static unsigned index_of(const char *s, const char *const *names, unsigned count) {
  for (unsigned i=0;i<count;i++) if (!strcmp(s,names[i])) return i;
  CHECK(0);
  return 0;
}

/* Force a real wall timeout on a controlled short read. Wait for the
   checker to open the FIFO before starting the timer. Keep the writer
   open until this driver has reaped its own child. */
static void deadline(const char *source, const char *goal, const char *record) {
  CHECK(load(source,bytes,sizeof bytes)>1);
  CHECK(!mkfifo(temporary,0600));
  fprintf(logfile,"%u build/langc prove <partial %s> --expect %s -o %s\n",
          ++commands,source,goal,record);
  CHECK(!fflush(logfile));
  pid_t pid=fork();
  CHECK(pid>=0);
  if (!pid) {
    if (!freopen(output,"wb",stdout) || !freopen(diagnostic,"wb",stderr)) _exit(126);
    execl("build/langc","build/langc","prove",temporary,"--expect",goal,"-o",record,(char *)NULL);
    _exit(127);
  }
  int fd=-1,status=0;
  const struct timespec tick={0,10000000},budget={0,50000000};
  for (unsigned j=0;j<500;j++) {
    fd=open(temporary,O_WRONLY|O_NONBLOCK);
    if (fd>=0 || errno!=ENXIO) break;
    CHECK(waitpid(pid,&status,WNOHANG)==0);
    if (nanosleep(&tick,NULL)) break;
  }
  int blocked=fd>=0 && write(fd,bytes,1)==1 && !nanosleep(&budget,NULL);
  CHECK(waitpid(pid,&status,WNOHANG)==0 && !kill(pid,SIGKILL));
  CHECK(waitpid(pid,&status,0)==pid && WIFSIGNALED(status) && WTERMSIG(status)==SIGKILL);
  CHECK(blocked && !close(fd) && !unlink(temporary));
  CHECK(!load(output,out,sizeof out) && !load(diagnostic,err,sizeof err));
  CHECK(access(record,F_OK)<0 && errno==ENOENT);
  fprintf(logfile,"driver OPEN TIMEOUT budget_ms=50 signal=%d bytes=0\n",WTERMSIG(status));
}

/* Derive the operation family from the checked list below. A positive
   row is always reproduced and then replayed with the same input pin. */
static void run_row(const char *expected, char *line, const char *reason) {
  static const char *const prove[]={"prove","c-prove","flow-prove","mem-prove",
                                    "trace-prove","c11-prove"};
  static const char *const replay[]={"replay","c-replay","flow-replay","mem-replay",
                                     "trace-replay","c11-replay"};
  static const char *const inspect[]={"c-goal","flow-import","mem-import","trace-import",
                                      "trace-goal","c11-import","c11-goal","c11-suggest"};
  char *cursor=NULL;
  const char *argv[16]={"build/langc"};
  unsigned n=1;
  for (char *p=strtok_r(line," ",&cursor);p;p=strtok_r(NULL," ",&cursor)) {
    CHECK(n+3<SIZE(argv) && strcmp(p,"-o") && strcmp(p,"--offline"));
    argv[n++]=p;
  }
  CHECK(n>=3);
  char record[192];
  snprintf(record,sizeof record,"%s/%s.record",dir,ids[rows]);
  int truncated=!strcmp(argv[1],"truncate");
  if (!strcmp(argv[1],"timeout")) {
    CHECK(!reason && n==5 && !strcmp(argv[3],"--expect") && !strcmp(expected,"OPEN TIMEOUT"));
    deadline(argv[2],argv[4],record);
    return;
  }
  if (truncated) {
    CHECK(reason && n==5 && !strcmp(argv[3],"--expect") && !strcmp(expected,"INVALID STALE"));
    argv[1]="prove";
  }
  unsigned f=0;
  while (f<SIZE(prove) && strcmp(argv[1],prove[f])) f++;
  if (f<SIZE(prove)) {
    CHECK(n>=5);
    unsigned pos=n;
    if (!strcmp(argv[n-2],"--fuel") || !strcmp(argv[n-2],"--conversion")) {
      pos-=2;
      argv[n]=argv[pos];
      argv[n+1]=argv[pos+1];
    }
    CHECK(!strcmp(argv[pos-2],"--expect"));
    argv[pos]="-o";
    argv[pos+1]=record;
  } else (void)index_of(argv[1],inspect,SIZE(inspect));

  int positive=!strcmp(expected,"PROVED");
  int witness=!strncmp(expected,"REFUTED ",8);
  CHECK((positive || witness) ? !reason : (reason && *reason));
  command(positive || truncated ? 0 : 1,argv);
  if (truncated || positive || witness) {
    CHECK(f<SIZE(prove) && !strcmp(argv[n],"-o"));
    CHECK(!strncmp(out,witness ? "REFUTED " : "PROVED ",witness ? 8 : 7));
    HAS(" theorem="); HAS(" goal="); HAS(" assumptions="); HAS(" dependencies=");
    DIAG("search=0");
    strcpy(other,out);
    const char *pin=argv[n-1];
    size_t len=load(pin,bytes,sizeof bytes);
    char *space=strchr(bytes,' ');
    CHECK(space && len==(size_t)(space-bytes)+66);
    *space=0;
    if (witness) {
      char tag[96];
      snprintf(tag,sizeof tag," witness=%s ",bytes);
      CHECK(!strncmp(out,expected,strlen(expected)) && out[strlen(expected)]==' ');
      HAS(tag);
    } else CHECK(!strncmp(out+7,bytes,strlen(bytes)) && out[7+strlen(bytes)]==' ');
    space[65]=0;
    char goal[80];
    snprintf(goal,sizeof goal," goal=%.64s ",space+1);
    HAS(goal);
    if (truncated) {
      size_t size=load(record,bytes,sizeof bytes);
      CHECK(size>1);
      save(record,bytes,size-1);
    }
    argv[1]=replay[f];
    argv[n]="--offline";
    command(positive ? 0 : 1,argv);
    if (!truncated) {
      DIAG("search=0");
      CHECK(!strcmp(out,other));
      return;
    }
  } else CHECK(access(record,F_OK)<0 && errno==ENOENT);
  CHECK(!strncmp(out,expected,strlen(expected)) && !strcmp(out+strlen(expected),"\n"));
  DIAG("langc:");
  DIAG(reason);
}

int main(void) {
  static const unsigned expected[][5]={
    {94,0,0,0,0},{0,1,21,0,20},{0,0,0,21,0},{0,0,0,0,8}
  };
  begin();
  FILE *f=fopen("corpus/v1.cases","rb");
  FILE *ledger=fopen(BUILD "outcomes.txt","wb");
  CHECK(f && ledger);
  char line[1024];
  while (fgets(line,sizeof line,f)) {
    char *end=strchr(line,'\n');
    CHECK(end && rows<SIZE(ids));
    *end=0;
    char *cursor=NULL;
    char *group=strtok_r(line,"|",&cursor),*id=strtok_r(NULL,"|",&cursor);
    char *want=strtok_r(NULL,"|",&cursor),*args=strtok_r(NULL,"|",&cursor);
    char *reason=strtok_r(NULL,"|",&cursor);
    CHECK(group && id && want && args && !strtok_r(NULL,"|",&cursor));
    unsigned g=index_of(group,groups,SIZE(groups));
    CHECK(strlen(id)<sizeof ids[0] && strspn(id,
      "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789_-")==strlen(id));
    for (unsigned j=0;j<rows;j++) CHECK(strcmp(ids[j],id));
    strcpy(ids[rows],id);
    char status[32];
    CHECK(sscanf(want,"%31s",status)==1);
    unsigned r=index_of(status,results,SIZE(results));
    CHECK(expected[g][r]);
    fprintf(logfile,"case %u %s %s %s\n",rows+1,group,id,want);
    run_row(want,args,reason);
    fprintf(ledger,"%s|%s|%s\n",group,id,want);
    counts[g][r]++;
    rows++;
  }
  CHECK(!ferror(f) && !fclose(f) && !ferror(ledger) && !fclose(ledger));
  for (unsigned i=0;i<SIZE(groups);i++) {
    printf("corpus v1 %s",groups[i]);
    for (unsigned j=0;j<SIZE(results);j++) {
      CHECK(counts[i][j]==expected[i][j]);
      if (counts[i][j]) printf(" %s=%u",results[j],counts[i][j]);
    }
    putchar('\n');
  }
  CHECK(!fclose(logfile));
  clean_dir();
  printf("corpus v1 ok: %u cases, %u commands\n",rows,commands);
  return 0;
}
