/* Inject a failed host allocation at the arena boundary, without
   consuming machine memory. Neither trial can reach the input file. */
#define main m0_driver_main
#include "../src/kernel/main.c"
#undef main

static unsigned attempts;
static void *fail_allocation(size_t count, size_t size) {
  (void)count;
  (void)size;
  ++attempts;
  return NULL;
}

#define calloc fail_allocation
#include "../src/front/base.c"
#undef calloc

static int trial(size_t limit, unsigned calls, const char *verdict_line,
                 const char *code, int status) {
  int pipefd[2];
  if (pipe(pipefd)) { perror("pipe"); return 1; }
  int saved=dup(1);
  if (saved<0 || fflush(stdout) || dup2(pipefd[1],1)<0) {
    perror("dup2");
    if (saved>=0) close(saved);
    close(pipefd[0]);
    close(pipefd[1]);
    return 1;
  }
  close(pipefd[1]);
  Kernel k={0};
  Replay replay={0};
  k.file="test/replay/chain.lang";
  arena_init(&k.arena,limit);
  attempts=0;
  int rc=run(&k,0,NULL,&replay);
  fflush(stdout);
  dup2(saved,1);
  close(saved);
  char buf[256];
  ssize_t n=read(pipefd[0],buf,sizeof buf-1);
  close(pipefd[0]);
  if (n<0) n=0;
  buf[n]=0;
  fputs(buf,stdout);
  arena_release(&k.arena);
  if (attempts!=calls || !k.diag.set || strcmp(k.diag.code,code) || rc!=status ||
      strcmp(buf,verdict_line)) {
    fprintf(stderr,"expected %s (%s) exit %d, saw %s (%s) exit %d after %u allocations\n",
            verdict_line,code,status,buf,k.diag.set ? k.diag.code : "no diagnostic",rc,attempts);
    return 1;
  }
  return 0;
}

int main(void) {
  if (trial(0,0,"OPEN CHECK_MEMORY\n","CHECK_MEMORY",1)) return 1;
  return trial((size_t)ARENA_MB<<20,1,"ERROR HOST_MEMORY\n","HOST_MEMORY",2);
}
