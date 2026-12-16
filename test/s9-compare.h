/* Four executions per row. Only the launcher supplies the R1 boundary.
   The existing Node client independently exercises a general Wasm VM. */
#include "scalar-examples.h"

static void compare(FILE *report, const char *file, const char *module, const Example *x) {
  char number[40],answer[48],row[384];
  const char *tag=strchr(x->schema,':');
  CHECK(tag && tag>x->schema && tag-x->schema<=12);
  unsigned n=(unsigned)(tag-x->schema);
  const char *kind=tag[1]=='s' ? (!strcmp(x->result,"1") ? "SUCCESS" : "FAILURE") : "RETURN";
  snprintf(number,sizeof number,"%s\n",x->result);
  snprintf(answer,sizeof answer,"%s %s\n",kind,x->result);
  const char *call[17]={"build/langc","eval",file,x->name};
  const char *node[18]={"/usr/bin/env","node","test/run-wasm.mjs",module,x->name};
  const char *pack[20]={"build/langc","pack",file,x->name,x->schema,"-o",BUILD "arg"};
  CHECK(n>0 && n<=12);
  for (unsigned i=0;i<n;i++) {
    CHECK(x->args[i]);
    call[4+i]=node[5+i]=pack[7+i]=x->args[i];
  }
  command(0,call);
  CHECK(!strcmp(out,number));
  call[1]="machine";
  command(0,call);
  CHECK(!strcmp(out,number));
  unsigned long long steps=0,frames=0,peak=0,allocated=0;
  CHECK(sscanf(err,"machine steps=%llu frames=%llu peak=%llu allocated=%llu",
               &steps,&frames,&peak,&allocated)==4);
  command(0,node);
  CHECK(!strcmp(out,number));
  CLI(0,"entry",file,x->name,x->schema,"-o",BUILD "manifest");
  command(0,pack);
  CLI(0,"launch",file,x->name,x->schema,"--expect",BUILD "manifest",
      "--module",module,"--input",BUILD "arg");
  snprintf(row,sizeof row,"executed=%llu stack=%llu ",steps,peak);
  DIAG(row);
  wire_result(BUILD "result",answer);
  CLI(0,"unpack",file,x->name,x->schema,BUILD "result");
  CHECK(!strcmp(out,answer));
  if (n==12) {
    CHECK(load(BUILD "arg",bytes,sizeof bytes)==164);
    bytes[164]=0;
    save(temporary,bytes,165);
    REJECT("ENTRY_INPUT","launch",file,x->name,x->schema,"--expect",BUILD "manifest",
           "--module",module,"--input",temporary);
  }
  if (report) {
    fprintf(report,"%s %s",x->name,x->schema);
    for (unsigned i=0;i<n;i++) fprintf(report," %s",x->args[i]);
    fprintf(report," => %s %s steps=%llu frames=%llu peak=%llu total=%llu\n",
            kind,x->result,steps,frames,peak,allocated);
  }
}

static void comparisons(void) {
  FILE *f=fopen(BUILD "comparisons.txt","wb");
  CHECK(f);
  for (size_t i=0;i<SIZE(entries);i++) compare(f,FILE9,MOD,entries+i);
  CLI(0,"build","proofs/safe.lang","-o",BUILD "safe.wasm");
  validate_wasm(BUILD "safe.wasm");
  for (size_t i=0;i<SIZE(bounded);i++) compare(f,"proofs/safe.lang",BUILD "safe.wasm",bounded+i);
  CLI(0,"build","test/safety/branches.lang","-o",BUILD "arms.wasm");
  validate_wasm(BUILD "arms.wasm");
  for (size_t i=0;i<SIZE(arms);i++)
    compare(f,"test/safety/branches.lang",BUILD "arms.wasm",arms+i);
  CHECK(!fclose(f));
}
