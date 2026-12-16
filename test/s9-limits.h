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

static void depth(FILE *f, int extra) {
  fputs("def chain0 : Nat -> Nat := fun x => x\n",f);
  for (int j=1;j<32+extra;j++)
    fprintf(f,"def chain%d : Nat -> Nat := fun x => chain%d x\n",j,j-1);
}

static void operands(FILE *f, int extra) {
  fputs("def last : Nat -> Nat -> Nat -> Nat -> Nat -> Nat -> Nat -> Nat -> Nat -> Nat -> "
        "Nat -> Nat -> Nat := fun a b c d e f g h i j k l => l\n"
        "def wide : Nat -> Nat := fun x => ",f);
  /* Eleven pending argument lists contribute 121 slots. */
  for (int j=0;j<11;j++) fputs("last 0 0 0 0 0 0 0 0 0 0 0 (",f);
  for (int j=0;j<6+extra;j++) fputs("natAdd 0 (",f);
  fputs("x",f);
  for (int j=0;j<17+extra;j++) fputs(")",f);
  fputc('\n',f);
}

static void steps(FILE *f, int extra) {
  fputs("def twice0 : Nat -> Nat := fun x => x\n",f);
  for (int j=1;j<=7;j++)
    fprintf(f,"def twice%d : Nat -> Nat := fun x => twice%d (twice%d x)\n",j,j-1,j-1);
  /* twice0 costs 2 and twice(i+1) costs 2*twice(i)+4. twice7, twice5 and twice4 cost
     764, 188, 92. Including 68 adapter ticks gives 1024 or 1025. */
  fprintf(f,"def edge : Nat -> Nat := fun x => %s\n",
          extra ? "natAdd 0 (natAdd 0 (twice7 (twice4 (twice4 x))))" : "twice7 (twice5 x)");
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
