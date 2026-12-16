/* Four executions per row. Only the launcher supplies the R1 boundary.
   The existing Node client independently exercises a general Wasm VM. */
typedef struct {
  const char *name,*schema,*result,*args[12];
} Example;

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
  static const Example entries[]={
    {NAME,FORMAT,"0",{"1","15"}},
    {NAME,FORMAT,"1",{"1","1"}},
    {NAME,"ww:b","1",{M,M}},
    {NAME,"bb:b","0",{"1","0"}},
    {"distance","ww:w",M,{"0",M}},
    {"distance","ww:w",M,{M,"0"}},
    {"distance","ww:w","0",{M,M}},
    {"lesson","ww:w","17",{"8","9"}},
    {"lesson","ww:w","0",{"99","3"}},
    {"nibble","t:t","0",{"0"}},
    {"nibble","w:t","15",{M}},
    {"lastOfTwelve","wwwwwwwwwwww:w",M,{"1","2","3","4","5","6","7","8","9","10","11",M}},
    {"firstNegative","w:w","9223372036854775808",{"0"}},
    {"lastPositive","b:w","9223372036854775807",{"1"}},
    {"negativeBoundary","b:w","18446744073709551551",{"0"}},
    {"positiveBoundary","b:w","64",{"1"}},
    {"negativeShort","b:w","18446744073709551552",{"0"}},
    {"positiveShort","b:w","63",{"1"}},
    {"topSum","ww:w",M,{M,M}},
    {"topProduct","t:w",M,{"15"}}
  };
  static const Example bounded[]={
    {"cap","w:w","0",{"0"}},{"cap","w:w","99",{"99"}},{"cap","w:w","100",{"101"}},
    {"addPrice","ww:w","200",{M,M}},{"choose","ww:w","300",{M,"1"}},
    {"choose","ww:w","19",{"7","12"}},{"choose","ww:w","8",{"4","4"}},
    {"high","w:w",M,{M}}
  };
  static const Example arms[]={
    {"nested","ww:w","12",{"7","5"}},{"nested","ww:w","88",{"7","0"}},
    {"nested","ww:w","10",{"0","0"}},{"byEqual","ww:w","0",{"0",M}},
    {"byEqual","ww:w","18446744073709551614",{M,"1"}},
    {"maximum","b:w",M,{"1"}},{"maxProduct","b:w",M,{"1"}},
    {"identity","w:w",M,{M}},{"zero","w:w","0",{M}}
  };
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
