/* Reproduce the local comparison from fixed trusted expressions only.
   No part of the study supplies proof evidence or an execution target. */
#define STAGE "study"
#include "../test/commands.h"
#include <fcntl.h>

enum { TASKS=4, PAIRS=12, LANGUAGES=3, ROW_BYTES=512 };
static char functions[TASKS+1][ROW_BYTES],vectors[PAIRS+1][ROW_BYTES];
static char *code[TASKS+1][LANGUAGES+1],*cell[PAIRS+1][TASKS+2];

static void row(FILE *f, char *buf, char **fields, int n) {
  CHECK(fgets(buf,ROW_BYTES,f));
  for (int i=0;i<n;i++) {
    fields[i]=buf;
    char *end=strchr(buf,i+1<n ? '\t' : '\n');
    CHECK(end && end!=buf);
    *end=0;
    buf=end+1;
  }
  CHECK(!*buf);
}

static void inputs(void) {
  FILE *f=fopen("study/functions.tsv","rb");
  CHECK(f);
  for (int i=0;i<=TASKS;i++) row(f,functions[i],code[i],LANGUAGES+1);
  CHECK(fgetc(f)==EOF && !ferror(f) && !fclose(f));
  f=fopen("study/vectors.tsv","rb");
  CHECK(f);
  for (int j=0;j<=PAIRS;j++) {
    row(f,vectors[j],cell[j],TASKS+2);
    if (j) for (int i=0;i<TASKS+2;i++) {
      const char *s=cell[j][i];
      CHECK(strlen(s)<=20 && strspn(s,"0123456789")==strlen(s));
      CHECK(strlen(s)<20 || strcmp(s,"18446744073709551615")<=0);
    }
  }
  CHECK(fgetc(f)==EOF && !ferror(f) && !fclose(f));
  for (int i=1;i<=TASKS;i++) CHECK(!strcmp(code[i][0],cell[0][i+1]));
}

static void feed(const char *input, const char *const *args) {
  int old=dup(0),fd=open(input,O_RDONLY);
  CHECK(old>=0 && fd>=0 && dup2(fd,0)==0 && !close(fd));
  command(0,args);
  CHECK(dup2(old,0)==0 && !close(old));
}

static void execute(void) {
  /* Preserve the failed first adapter. It supplied no entry type.
     Only the wrapper changes on the second attempt. */
  int n=snprintf(bytes,sizeof bytes,"def %s := %s\n",code[1][0],code[1][1]);
  CHECK(n>0 && (size_t)n<sizeof bytes);
  save(BUILD "inferred.lang",bytes,(size_t)n);
  CLI(0,"check",BUILD "inferred.lang");
  CLI(1,"eval",BUILD "inferred.lang",code[1][0],cell[1][0],cell[1][1]);
  DIAG("REFUSE_LOWER");
  FILE *w=fopen(BUILD "functions.lang","wb");
  FILE *p=fopen(temporary,"wb");
  FILE *r=fopen(BUILD "functions.rs","wb");
  FILE *expected=fopen(BUILD "expected","wb");
  CHECK(w && p && r && expected);
  CHECK(fputs("fn main() {\n",r)>=0);
  for (int i=1;i<=TASKS;i++) {
    CHECK(fprintf(w,"def %s : Nat -> Nat -> Nat := %s\n",code[i][0],code[i][1])>0);
    for (int j=1;j<=PAIRS;j++) {
      const char *a=cell[j][0],*b=cell[j][1];
      CHECK(fprintf(p,"(%s)(%s, %s)\n",code[i][2],a,b)>0);
      CHECK(fprintf(r,"    println!(\"{}\", (%s)(%s, %s));\n",code[i][3],a,b)>0);
      CHECK(fprintf(expected,"%s\n",cell[j][i+1])>0);
    }
  }
  CHECK(fputs("}\n",r)>=0);
  CHECK(!fclose(w) && !fclose(p) && !fclose(r) && !fclose(expected));
  load(BUILD "expected",bytes,sizeof bytes);
  CLI(0,"fmt","--check",BUILD "functions.lang");
  CLI(0,"check",BUILD "functions.lang");
  w=fopen(BUILD "warrant.out","wb");
  CHECK(w);
  for (int i=1;i<=TASKS;i++) for (int j=1;j<=PAIRS;j++) {
    CLI(0,"eval",BUILD "functions.lang",code[i][0],cell[j][0],cell[j][1]);
    CHECK(fputs(out,w)>=0);
  }
  CHECK(!fclose(w));
  load(BUILD "warrant.out",out,sizeof out);
  CHECK(!strcmp(out,bytes));

  /* Send only the measured expressions applied to literal arguments
     to the isolated interpreter. Its display hook prints the answers. */
  feed(temporary,(const char *const[]){"/usr/bin/env","python3","-I","-S","-q","-i",NULL});
  save(BUILD "python.out",out,strlen(out));
  CHECK(!strcmp(out,bytes));
  command(0,(const char *const[]){"/usr/bin/env","rustc","--edition=2021",
          "-C","overflow-checks=on","-D","warnings",BUILD "functions.rs",
          "-o",BUILD "functions",NULL});
  command(0,(const char *const[]){BUILD "functions",NULL});
  save(BUILD "rust.out",out,strlen(out));
  CHECK(!strcmp(out,bytes));
}

static void measure(FILE *f, int task, int lang) {
  const char *s=code[task][lang];
  const char *tool=getenv("TTOK");
  if (!tool) tool="ttok";
  feed("/dev/null",(const char *const[]){"/usr/bin/env",tool,"-m","gpt-4","--encode",s,NULL});
  size_t n=strlen(out);
  CHECK(n>1 && out[n-1]=='\n');
  save(temporary,out,n);
  int tokens=0;
  for (char *p=out;*p;) {
    char *end;
    CHECK(*p>='0' && *p<='9');
    unsigned long id=strtoul(p,&end,10);
    CHECK(id<100256 && (*end==' ' || (*end=='\n' && !end[1])));
    ++tokens;
    p=end+1;
  }
  CHECK(fprintf(f,"%s\t%s\t%zu\t%d\t0\t%d\t%s",code[task][0],code[0][lang],
                strlen(s),tokens,PAIRS,out)>0);
  feed(temporary,(const char *const[]){"/usr/bin/env",tool,"-m","gpt-4","--decode",NULL});
  CHECK(strlen(out)==strlen(s)+1 && !memcmp(out,s,strlen(s)) && out[strlen(s)]=='\n');
}

int main(void) {
  begin();
  const char *cache=getenv("TIKTOKEN_CACHE_DIR");
  CHECK(cache && *cache);
  char vocab[4096];
  int n=snprintf(vocab,sizeof vocab,"%s/9b5ad71b2ce5302211f9c61530b329a4922fc6a4",cache);
  CHECK(n>0 && (size_t)n<sizeof vocab);
  feed(vocab,(const char *const[]){"/usr/bin/env","shasum","-a","256",NULL});
  CHECK(!strcmp(out,"223921b76ee99bde995b7ff738513eef100fb51d18c93597a113bcffe865b2a7  -\n"));
  inputs();
  execute();
  FILE *f=fopen(BUILD "results.tsv","wb");
  CHECK(f && fputs("task\tlanguage\tbytes\ttokens\tretries\tcorrect\tcl100k_base_ids\n",f)>=0);
  for (int i=1;i<=TASKS;i++)
    for (int j=1;j<=LANGUAGES;j++) measure(f,i,j);
  CHECK(!fclose(f));
  CHECK(!fclose(logfile));
  clean_dir();
  puts("Checked 4 tasks x 12 inputs x 3 languages and 12 cl100k_base round trips");
  return 0;
}
