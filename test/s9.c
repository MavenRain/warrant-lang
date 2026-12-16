/* Checked entry tests. Each refusal must leave stdout empty. See also
   the in-process checks of the boundary before the interpreter. */
#define STAGE "s9"
#include "commands.h"
#include "s9-proof.h"
#include "kernel/digest.h"

#define FILE9 SRC "entry.lang"
#define MOD BUILD "entry.wasm"
#define MAN BUILD "status.entry"
#define IN BUILD "status.bin"
#define RESULT BUILD "reply.bin"
#define NAME "sameStatus"
#define FORMAT "bt:s"
#define ID FILE9,NAME,FORMAT
#define RUN(m,w,p) "launch",ID,"--expect",m,"--module",w,"--input",p
#define GOOD RUN(MAN,MOD,IN)
#define REJECT(reason,...) do { CLI(1,__VA_ARGS__); refused(reason); } while (0)
#define M "18446744073709551615"

static void refused(const char *why) {
  CHECK(!*out && !strstr(err,"executed="));
  DIAG(why);
}

static void validate_wasm(const char *path) {
  command(0,(const char *const[]){"/usr/bin/env","wasm-validate",path,NULL});
}

static void before(void) {
  REJECT("ENTRY_SCHEMA","entry",FILE9,NAME,"w:s","-o",temporary);
  REJECT("ENTRY_SCHEMA","entry",FILE9,NAME,"wws","-o",temporary);
  REJECT("ENTRY_SCHEMA","entry",FILE9,NAME,"sw:w","-o",temporary);
  REJECT("ENTRY_SCHEMA","entry",FILE9,NAME,"ww:ss","-o",temporary);
  REJECT("ENTRY_SCHEMA","entry",FILE9,"lesson","ww:b","-o",temporary);
  REJECT("ENTRY_SCHEMA","entry",FILE9,"distance","ww:t","-o",temporary);
  DIAG("distance: " FILE9 ":4:");
  REJECT("ENTRY_EXPORT","entry",FILE9,"unknown","b:w","-o",temporary);
  REJECT("ENTRY_ARITY","pack",ID,"-o",temporary,"1");
  REJECT("ENTRY_ARITY","pack",ID,"-o",temporary,"1","1","1");
  REJECT("ENTRY_VALUE","pack",ID,"-o",temporary,"2","1");
  REJECT("ENTRY_VALUE","pack",ID,"-o",temporary,"1","16");
  REJECT("INPUT","pack",ID,"-o",temporary,"1","01");
  REJECT("INPUT","pack",FILE9,"nibble","w:t","-o",temporary,"18446744073709551616");
  REJECT("INPUT","machine",FILE9,NAME,"-1","2");
  REJECT("ENTRY_ARITY","machine",FILE9,NAME,"1");
  REJECT("ENTRY_ARITY","machine",FILE9,NAME,"1","2","3");
  REJECT("ENTRY_EXPORT","machine",FILE9,"unknown","1");
  CHECK(access(temporary,F_OK)<0 && errno==ENOENT);

  /* Refusal must also preserve a distinct pre-existing destination file. */
  const char *sentinel="keep\n";
  save(temporary,sentinel,strlen(sentinel));
  REJECT("ENTRY_SCHEMA","entry",FILE9,NAME,"w:s","-o",temporary);
  REJECT("ENTRY_EXPORT","entry",FILE9,"unknown","b:w","-o",temporary);
  REJECT("ENTRY_VALUE","pack",ID,"-o",temporary,"2","1");
  CHECK(load(temporary,bytes,sizeof bytes)==strlen(sentinel) && !strcmp(bytes,sentinel));
  CHECK(!unlink(temporary));

  /* Exit-2 CLI syntax checks across all five S9 commands. */
  CLI(2,"machine",FILE9);
  DIAG("usage:");
  CLI(2,"entry",FILE9,NAME,FORMAT);
  DIAG("usage:");
  CLI(2,"pack",FILE9,NAME,FORMAT,"--out",temporary);
  DIAG("usage:");
  CLI(2,"unpack",FILE9,NAME,FORMAT);
  DIAG("usage:");
  CLI(2,"launch",FILE9,NAME,FORMAT,"--expect",MAN,"--module",MOD);
  DIAG("usage:");

  /* Artifact I/O refusals must name the failing artifact path, not FILE:1:1. */
  char absent[192];
  snprintf(absent,sizeof absent,"%s/missing-artifact",dir);
  REJECT("ENTRY_OUTPUT","unpack",ID,absent);
  DIAG(absent);
  REJECT("ENTRY_MODULE","launch",ID,"--expect",absent,"--module",absent,"--input",absent);
  DIAG(absent);

  /* Long valid export name exceeding 2,048-byte manifest cap refuses exit 1, not CHECK_INTERNAL. */
  char long_name[1201],long_src[1300];
  memset(long_name,'a',1200);
  long_name[1200]=0;
  int ln=snprintf(long_src,sizeof long_src,"def %s : Nat -> Nat := fun x => x\n",long_name);
  CHECK(ln>0 && (size_t)ln<sizeof long_src);
  save(temporary,long_src,(size_t)ln);
  char long_mod[192];
  snprintf(long_mod,sizeof long_mod,"%s/long.wasm",dir);
  CLI(0,"build",temporary,"-o",long_mod);
  validate_wasm(long_mod);
  CHECK(!unlink(long_mod));
  REJECT("ENTRY_MANIFEST","entry",temporary,long_name,"w:w","-o",long_mod);
  CHECK(access(long_mod,F_OK)<0 && errno==ENOENT);
  CHECK(!unlink(temporary));

  /* publish_file must reject both dangling and live symlink destinations (lstat). */
  char link_path[192],target_path[192];
  snprintf(link_path,sizeof link_path,"%s/out-link",dir);
  snprintf(target_path,sizeof target_path,"%s/target-file",dir);
  CHECK(!symlink(target_path,link_path));
  CLI(2,"entry",ID,"-o",link_path);
  DIAG("IO");
  struct stat st;
  CHECK(!lstat(link_path,&st) && S_ISLNK(st.st_mode));
  save(target_path,sentinel,strlen(sentinel));
  CLI(2,"entry",ID,"-o",link_path);
  DIAG("IO");
  CHECK(!lstat(link_path,&st) && S_ISLNK(st.st_mode));
  CHECK(load(target_path,bytes,sizeof bytes)==strlen(sentinel) && !strcmp(bytes,sentinel));
  CHECK(!unlink(link_path) && !unlink(target_path));

  /* Non-regular source files (FIFO) must be refused without blocking on S9 commands. */
  char fifo_path[192];
  snprintf(fifo_path,sizeof fifo_path,"%s/src.fifo",dir);
  CHECK(!mkfifo(fifo_path,0600));
  CLI(2,"entry",fifo_path,NAME,FORMAT,"-o",temporary);
  DIAG("IO");
  CHECK(!unlink(fifo_path));
}

/* No noncanonical prefix, trailing data or unrecognized header. */
static FILE *mutations;
static void bad_file(unsigned kind, const char *message) {
  static char content[1048578];
  char hash[65];
  size_t n=load(temporary,content,sizeof content);
  CHECK(digest(content,n,hash));
  fprintf(mutations,"%s %lu %s\n",hash,(unsigned long)n,message);
  switch (kind) {
    case 0: REJECT(message,RUN(temporary,MOD,IN)); break;
    case 1: REJECT(message,RUN(MAN,temporary,IN)); break;
    case 2: REJECT(message,RUN(MAN,MOD,temporary)); break;
    case 3: REJECT(message,"unpack",ID,temporary); break;
    default: CHECK(0);
  }
}

static void mutation(unsigned kind, size_t n, size_t i, unsigned x, const char *why) {
  CHECK(i<n);
  bytes[i]^=(char)x;
  save(temporary,bytes,n);
  bad_file(kind,why);
  bytes[i]^=(char)x;
}

static void damaged(unsigned kind, const char *file, const char *why) {
  size_t n=load(file,bytes,sizeof bytes);
  CHECK(n>44);
  save(temporary,bytes,0);
  bad_file(kind,why);
  save(temporary,bytes,n-1);
  bad_file(kind,why);
  save(temporary,bytes,n+1);
  bad_file(kind,why);
  if (kind>=2) {
    for (size_t i=0;i<46;i++) mutation(kind,n,i,1,why);
    mutation(kind,n,46,2,why);
    if (kind==2) {
      mutation(kind,n,47,1,why);
      mutation(kind,n,48,1,why);
      mutation(kind,n,49,16,why);
    }
  } else if (!kind) {
    unsigned fields=0;
    for (size_t i=0;i<n;i++) {
      if (bytes[i]!='=') continue;
      mutation(kind,n,i+1,1,why);
      fields++;
    }
    CHECK(fields==62);
    mutation(kind,n,n-1,1,why);
    CHECK(n<2048);
    memset(bytes+n,0,2049-n);
    save(temporary,bytes,2048);
    bad_file(kind,why);
    save(temporary,bytes,2049);
    bad_file(kind,why);
  } else {
    mutation(kind,n,0,1,why);
    mutation(kind,n,4,1,why);
    mutation(kind,n,8,3,why); /* import in place of type */
    mutation(kind,n,8,9,why); /* start in place of type */
    mutation(kind,n,13,1,why); /* i64 to i32 */
    mutation(kind,n,n-2,1,why); /* changed immediate in another export */
    mutation(kind,n,n-1,1,why);
  }
}

static uint64_t field(const char *key) {
  const char *p=strstr(bytes,key);
  unsigned long long n=0;
  CHECK(p && sscanf(p+strlen(key),"%llu",&n)==1 && n);
  return n;
}

static void capacities(void) {
  const char *keys[]={"memory=","stack=","fuel=","native_ops="};
  const char *flags[]={"--memory","--stack","--fuel","--native"};
  char limits[4][32];
  load(MAN,bytes,sizeof bytes);
  CHECK(field("request=")==50 && field("response=")==55 && field("decoded=")==16);
  CHECK(field("functions_at=")==472 && field("code_at=")==472+72*13);
  CHECK(field("stack_at=")==472+72*13+16*97 && field("data=")==16384);
  CHECK(field("validation=")==4*2048+16*533+32*13+16*97);
  CHECK(field("adapter=")==68+33+8*(50+55)+16384+260);
  CHECK(field("fuel=")==18688+17585+9 && field("stack=")==65536+96);
  CHECK(field("native_ops=")==2048*(1+9+2*(3+13*9+47+9+9)));
  CHECK(field("thread_max=")==(64u<<20) && field("native=")==65536);
  CHECK(field("memory=")==((256+8+64)<<20)+4096*32+field("data="));
  for (size_t i=0;i<SIZE(flags);i++) {
    uint64_t n=field(keys[i]);
    char small[32];
    snprintf(small,sizeof small,"%llu",(unsigned long long)(n-1));
    snprintf(limits[i],sizeof limits[i],"%llu",(unsigned long long)n);
    REJECT("ENTRY_CAPACITY",GOOD,flags[i],small);
  }
  CLI(0,GOOD,flags[0],limits[0],flags[1],limits[1],flags[2],limits[2],flags[3],limits[3]);
  HAS("FAILURE 0\n");
  DIAG("executed=");
  REJECT("INPUT",GOOD,"--fuel","01");
  REJECT("ENTRY_OPTION",GOOD,"--extend","100");
  REJECT("ENTRY_OPTION",GOOD,"--stack","1","--stack",M);
}

static unsigned nibble_hex(char c) {
  return (unsigned)(c>='0' && c<='9' ? c-'0' : c-'a'+10);
}

static void wire_result(const char *path, const char *answer) {
  size_t al=strlen(answer);
  CHECK(!strncmp(out,answer,al) && !strncmp(out+al,"wire=",5));
  const char *p=out+al+5;
  size_t n=strlen(p);
  CHECK(n>1 && n%2==1 && p[n-1]=='\n' && n<512 &&
        strspn(p,"0123456789abcdef")==n-1);
  for (size_t i=0;i<n/2;i++)
    bytes[i]=(char)((nibble_hex(p[2*i])<<4)|nibble_hex(p[2*i+1]));
  save(path,bytes,n/2);
}

#include "s9-compare.h"
#include "s9-limits.h"
#include "s9-mutations.h"

int main(void) {
  begin();
  proof_tests();
  before();
  CLI(0,"build",FILE9,"-o",MOD);
  validate_wasm(MOD);
  CLI(0,"entry",ID,"-o",MAN);
  CLI(0,"pack",ID,"-o",IN,"1","15");
  CLI(0,GOOD);
  DIAG("executed=");
  wire_result(RESULT,"FAILURE 0\n");
  CLI(0,"unpack",ID,RESULT);
  CHECK(!strcmp(out,"FAILURE 0\n"));
  mutations=fopen(BUILD "mutations.txt","wb");
  CHECK(mutations);
  damaged(0,MAN,"ENTRY_MANIFEST");
  damaged(1,MOD,"ENTRY_MODULE");
  damaged(2,IN,"ENTRY_INPUT");
  damaged(3,RESULT,"ENTRY_OUTPUT");
  module_changes();
  wire_changes();
  CHECK(!fclose(mutations));
  REJECT("ENTRY_OUTPUT","unpack",ID,IN);
  REJECT("ENTRY_INPUT",RUN(MAN,MOD,RESULT));
  REJECT("ENTRY_MANIFEST","launch",FILE9,NAME,"ww:s",
         "--expect",MAN,"--module",MOD,"--input",IN);
  capacities();
  sources();
  limits();
  comparisons();
  CHECK(!fclose(logfile));
  clean_dir();
  printf("S9 launch gate passed with %u commands\n",commands);
  return 0;
}
