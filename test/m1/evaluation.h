/* Every example first goes through symbolic checking of the typed
   source. Samples test the separate concrete interpretation. */
#define SURFACE FIX "surface.c"
#define MAXIMUM "18446744073709551615"
#define OBS(text,...) do { RUN(0,"c-eval",__VA_ARGS__); CHECK(!strcmp(out,text "\n")); } while (0)
#define EDGE(x,y,w) do { OBS(w,CARRY,"after",x,y); OBS(w,CARRY,"before",x,y); } while (0)

static void examples(void) {
  EDGE("0","0","0");
  EDGE(MAXIMUM,"0","0");
  EDGE("18446744073709551614","1","0");
  EDGE(MAXIMUM,"1","1");
  EDGE("1",MAXIMUM,"1");
  EDGE(MAXIMUM,MAXIMUM,"1");
  OBS("1",FIX "bad-source.c","after","0","0");
  OBS("0",FIX "bad-source.c","before","0","0");
  OBS("1",FIX "helpers.c","nl_carry","9223372036854775808","9223372036854775808");
  OBS("1",FIX "helpers.c","nl_le",MAXIMUM,MAXIMUM);
  OBS("0",FIX "helpers.c","nl_eq","0",MAXIMUM);
  OBS("1",FIX "helpers.c","nl_eq",MAXIMUM,MAXIMUM);
  OBS("1",FIX "byte.c","after","255","1");
  OBS("0",FIX "promoted.c","after","255","1");
  OBS("1",FIX "promoted.c","before","255","1");
  RUN(0,"c-import",SURFACE);
  HAS("unsigned-long width=64");
  HAS("usual uint32_t");
  HAS("truth int");
  HAS("UINT32_MAX 4294967295U");
  HAS("UINT16_MAX 65535");
  OBS("4294967297",SURFACE,"sizes","1","1","4294967295","0");
  OBS("0",SURFACE,"nested","1","255","1");
  OBS("255",SURFACE,"nested","1","255","255");
  OBS(MAXIMUM,SURFACE,"nested","0","0",MAXIMUM);
  OBS("65535",SURFACE,"truncate16","0");
  OBS("253",SURFACE,"signed_path","2");
  OBS("65533",SURFACE,"extremes");
  OBS("3",SURFACE,"comparisons32","0","65535");
  OBS("3",SURFACE,"comparisons32","99","99");
  OBS("27",FIX "local.c","islocal","27");
  OBS("42",FIX "local.c","to_val","42");
  RUN(1,"c-eval",FIX "byte.c","after","256","1");
  HAS("UNSUPPORTED C_INPUT");
  RUN(1,"c-eval",CARRY,"after","18446744073709551616","1");
  HAS("UNSUPPORTED C_INPUT");
  RUN(1,"c-eval",CARRY,"after","-1","1");
  HAS("UNSUPPORTED C_INPUT");
  RUN(1,"c-eval",CARRY,"after","1");
  HAS("UNSUPPORTED C_INPUT");
  RUN(1,"c-eval",CARRY,"other","1","2");
  HAS("UNSUPPORTED C_NAME");
}

static void exhaustive(void) {
  RUN(0,"c-bytes",FIX "byte.c");
  CHECK(strlen(out)==256*513);
  for (unsigned a=0;a<256;a++) {
    for (unsigned b=0;b<256;b++) {
      unsigned sum=a+b, low=sum%256;
      unsigned carry=(sum-low)/256;
      const char *pair=out+513*a+2*b;
      CHECK(pair[0]=='0'+(int)carry && pair[1]==pair[0]);
    }
    CHECK(out[513*a+512]=='\n');
  }
  save(M1 "byte.table",out,strlen(out));
  static char table[256*513+1];
  memcpy(table,out,sizeof table);
  cli(0,(const char *[]){"build/model-tcc",NULL});
  CHECK(!memcmp(out,table,sizeof table));
  cli(0,(const char *[]){"build/model-clang",NULL});
  CHECK(!memcmp(out,table,sizeof table));
  RUN(1,"c-bytes",FIX "promoted.c");
  HAS("UNSUPPORTED C_NARROWING");
  DIAG("3:15: semantic change");
  DIAG("int sum reaches 510");
  DIAG("(255,1) gives (0,1)");
  RUN(1,"c-bytes",CARRY);
  HAS("UNSUPPORTED C_SIGNATURE");
}
#undef MAXIMUM
#undef OBS
#undef EDGE
#undef SURFACE
