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

typedef struct {
  const char *name,*schema,*result,*args[12];
} Example;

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
