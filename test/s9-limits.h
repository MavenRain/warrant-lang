/* Generate the two neighbors of each boundary. The loader must refuse
   an unsafe source even when every other argument names a good entry. */
static void rejected_source(const char *file, const char *diagnostic) {
  REJECT(diagnostic,"launch",file,NAME,FORMAT,"--expect",MAN,"--module",MOD,"--input",IN);
}

static void sources(void) {
  static const struct { const char *file,*code; } cases[]={
    {"overflow","REFUSE_TRAP"},{"multiply","REFUSE_TRAP"},{"late","REFUSE_TRAP"},
    {"left","REFUSE_TRAP"},{"right","REFUSE_TRAP"},{"proof","REFUSE_TRAP"},
    {"totality","REFUSE_REC"},{"partial","REFUSE_PARTIAL"},{"untrusted","REFUSE_AXIOM"},
    {"absent","MISSING_PROOF"},{"no-bound","REFUSE_BOUND"},{"limit","REFUSE_BOUND"},
    {"bound-overflow","BOUND_OVERFLOW"},{"unused-unsupported","REFUSE_LOWER"}
  };
  for (size_t i=0;i<SIZE(cases);i++) {
    char path[128];
    snprintf(path,sizeof path,"test/safety/%s.lang",cases[i].file);
    rejected_source(path,cases[i].code);
  }
  size_t n=load(FILE9,bytes,sizeof bytes);
  bytes[n++]='\n';
  save(temporary,bytes,n);
  rejected_source(temporary,"ENTRY_MANIFEST");
  CLI(2,"entry",temporary,NAME,FORMAT,"-o",temporary);
  DIAG("IO");
  CHECK(load(temporary,out,sizeof out)==n && !memcmp(bytes,out,n));
  const char *excess="def excessive : Nat -> Nat -> Nat -> Nat -> Nat -> Nat -> Nat -> "
    "Nat -> Nat -> Nat -> Nat -> Nat -> Nat -> Nat := fun a b c d e f g h i j k l m => m\n";
  save(temporary,excess,strlen(excess));
  rejected_source(temporary,"REFUSE_LOWER");
}

static void limits(void) {
  const struct { void (*write)(FILE *,int); const char *name,*marker; } tests[]={
    {depth,"chain31","frames=32 "},{operands,"wide","operand_slots=128 "},
    {steps,"edge","total_steps=1024 "}
  };
  for (size_t i=0;i<SIZE(tests);i++) {
    for (int extra=0;extra<2;extra++) {
      FILE *f=fopen(temporary,"wb");
      CHECK(f);
      tests[i].write(f,extra);
      CHECK(!fclose(f));
      if (extra) {
        rejected_source(temporary,"REFUSE_BOUND");
        continue;
      }
      const Example x={tests[i].name,"w:w",M,{M}};
      CLI(0,"bounds",temporary);
      HAS(tests[i].marker);
      CLI(0,"build",temporary,"-o",BUILD "boundary");
      validate_wasm(BUILD "boundary");
      compare(NULL,temporary,BUILD "boundary",&x);
    }
  }
}
