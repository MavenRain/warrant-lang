/* Resource refusals are distinct from unsupported grammar and from a
   checked counterexample. Exercise limits in the importer itself. */
static void limited(const char *source, size_t length, const char *why) {
  save(sample,source,length);
  RUN(1,"c-import",sample);
  CHECK(!strcmp(out,"OPEN CHECK_LIMIT\n"));
  DIAG(why);
  DIAG("steps=0 conversions=0");
}

static void ceilings(void) {
  const char *header="#include <stdint.h>\n";
  const char *one="uint64_t f(void) { return 7; }\n";
  char text[32769];
  size_t n=(size_t)snprintf(text,sizeof text,"%s%s",header,one);
  save(sample,text,n-1);
  RUN(1,"c-import",sample);
  HAS("UNSUPPORTED C_PHASE");
  DIAG("missing final LF");
  save(sample,text,n+1);
  RUN(1,"c-import",sample);
  HAS("INVALID LEX_CHAR");
  DIAG("embedded NUL");
  save(sample,one,strlen(one));
  RUN(1,"c-import",sample);
  HAS("UNSUPPORTED C_INCLUDE");
  save(sample,header,strlen(header));
  RUN(1,"c-import",sample);
  HAS("UNSUPPORTED C_RETURN");
  DIAG("no function definition");

  memset(text+n,'\n',sizeof text-n);
  save(sample,text,sizeof text-1);
  RUN(0,"c-eval",sample,"f");
  CHECK(!strcmp(out,"7\n"));
  limited(text,sizeof text,"C unit exceeds 32768 bytes");
  n=strlen(header);
  memset(text+n,'z',64);
  text[n+64]='\n';
  limited(text,n+65,"token length or count");
  memset(text+n,';',4097);
  text[n+4097]='\n';
  limited(text,n+4098,"token length or count");

  const char *eight="unsigned f(unsigned a,unsigned b,unsigned c,unsigned d,"
                    "unsigned e,unsigned f,unsigned g,unsigned h";
  n=(size_t)snprintf(text,sizeof text,"%s%s) { return a + h; }\n",header,eight);
  save(sample,text,n);
  RUN(0,"c-eval",sample,"f","2","1","1","1","1","1","1","5");
  CHECK(!strcmp(out,"7\n"));
  n=(size_t)snprintf(text,sizeof text,"%s%s,unsigned i) { return i; }\n",header,eight);
  limited(text,n,"too many C parameters");

  n=(size_t)snprintf(text,sizeof text,"%sunsigned f(void) { return ",header);
  /* Forty-seven groups fit the parser. The leaf and the result
     conversion push the height of the typed tree to forty-nine. */
  for (unsigned depth=47;depth<=49;depth+=2) {
    memset(text+n,'(',depth);
    text[n+depth]='0';
    memset(text+n+depth+1,')',depth);
    memcpy(text+n+2*depth+1,"; }\n",4);
    limited(text,n+2*depth+5,depth==47 ? "derivation depth" : "expression nesting");
  }

  strcpy(text,header);
  for (unsigned i=0;i<33;i++) {
    char fn[96];
    snprintf(fn,sizeof fn,"unsigned f%u(void) { return 0; }\n",i);
    strcat(text,fn);
  }
  limited(text,strlen(text),"too many C functions");
  strcpy(text,header);
  for (unsigned i=0;i<32;i++) {
    char fn[96];
    snprintf(fn,sizeof fn,"uint8_t f%u(uint8_t x) { return x",i);
    strcat(text,fn);
    for (int j=0;j<26;j++) strcat(text," + x");
    strcat(text,"; }\n");
  }
  limited(text,strlen(text),"too many C nodes");
}
