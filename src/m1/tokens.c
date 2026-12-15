/* Lex the source and the actual preprocessor output separately. The
   closed macro table gives a one-to-one token map, never text pasting. */
#include <string.h>
#include "m1/m1.h"

static const char include[]="#include <stdint.h>\n";
static const struct { const char *name, *expansion; } constants[]={
  {"UINT8_MAX","255"}, {"UINT16_MAX","65535"},
  {"UINT32_MAX","4294967295U"}, {"UINT64_MAX","18446744073709551615ULL"}
};

const char *c_expansion(const char *word) {
  for (size_t i=0;i<sizeof constants/sizeof constants[0];i++)
    if (!strcmp(word,constants[i].name)) return constants[i].expansion;
  return NULL;
}

static int alpha(char c) {
  return (c>='a' && c<='z') || (c>='A' && c<='Z') || c=='_';
}

static int digit(char c) { return c>='0' && c<='9'; }

static size_t token(const char *p) {
  const char *start=p;
  if (alpha(*p)) {
    while (alpha(*p) || digit(*p)) ++p;
    return (size_t)(p-start);
  }
  if (digit(*p) || (*p=='.' && digit(p[1]))) {
    while (digit(*p) || alpha(*p) || *p=='.') {
      char c=*p++;
      if (strchr("eEpP",c) && (*p=='+' || *p=='-')) ++p;
    }
    return (size_t)(p-start);
  }
  static const char *const symbols[]={
    "%:%:", "<<=",">>=","...", "->","++","--","<<",">>","<=",">=","==","!=",
    "&&","||","*=","/=","%=","+=","-=","&=","^=","|=","##","<:",":>","<%","%>","%:"
  };
  for (size_t i=0;i<sizeof symbols/sizeof symbols[0];i++)
    if (!strncmp(p,symbols[i],strlen(symbols[i]))) return strlen(symbols[i]);
  return 1;
}

static int space(char c) { return c==' ' || c=='\t' || c=='\n'; }

void c_lex(CUnit *u) {
  Kernel *k=u->k;
  const char *s=u->raw;
  if (strncmp(s,include,sizeof include-1))
    c_fail(k,1,1,"C_INCLUDE","require exactly #include <stdint.h> followed by LF");
  unsigned line=2, col=1;
  /* C phases 1 and 2 precede comment removal. Prohibit any operation
     that could reinterpret the source before the two lexers meet. */
  for (size_t i=sizeof include-1;i<u->length;i++) {
    unsigned char c=(unsigned char)s[i];
    if (c=='\\' || (c=='?' && s[i+1]=='?' && s[i+2] && strchr("=/'()!<>-",s[i+2])))
      c_fail(k,line,col,"C_PHASE","no backslashes, splicing or trigraphs");
    if (!space((char)c) && (c<32 || c>126))
      c_fail(k,line,col,"C_ENCODING","require ASCII, tab and LF");
    if (c=='\n') { ++line; col=1; } else ++col;
  }
  line=2;
  col=1;
  const char *p=s+sizeof include-1;
  while (*p) {
    if (space(*p)) {
      if (*p=='\n') { ++line; col=1; } else ++col;
      ++p;
      continue;
    }
    if (*p=='/' && p[1]=='/') {
      while (*p && *p!='\n') { ++p; ++col; }
      continue;
    }
    if (*p=='/' && p[1]=='*') {
      const char *end=strstr(p+2,"*/");
      if (!end) c_fail(k,line,col,"C_COMMENT","unterminated comment");
      while (p<end+2) {
        if (*p=='\n') { ++line; col=1; } else ++col;
        ++p;
      }
      continue;
    }
    if (*p=='#' || !strncmp(p,"%:",2))
      c_fail(k,line,col,"C_DIRECTIVE","only the initial pinned include is permitted");
    size_t n=token(p);
    if (n>C_NAME_BYTES || u->ntokens==C_TOKENS)
      c_fail(k,line,col,"CHECK_LIMIT","token length or count limit");
    char *word=allocate(k,n+1);
    memcpy(word,p,n);
    word[n]=0;
    unsigned start=(unsigned)(p-s);
    u->tokens[u->ntokens++]=(CToken){word,start,start+(unsigned)n,line,col,0};
    col+=(unsigned)n;
    p+=n;
  }
  if (s[u->length-1]!='\n') c_fail(k,line,col,"C_PHASE","missing final LF");
  unsigned end=(unsigned)u->length;
  u->tokens[u->ntokens]=(CToken){"",end,end,line,col,0};
}

/* A blank gap can become a # line marker. Input cannot supply one.
   The raw coordinates stay authoritative for source diagnostics. */
static const char *next(CUnit *u, const char *p) {
  for (;;) {
    while (space(*p)) ++p;
    if (*p!='#') return p;
    const char *s=p+1;
    if (*s==' ') ++s;
    if (!digit(*s)) refuse(u->k,"STALE","unexpected preprocessor directive");
    while (digit(*s)) ++s;
    const char *end=strchr(s,'\n');
    const char *file=" \"evidence/profile/carry.c\"";
    if (!end || (s!=end && ((size_t)(end-s)!=strlen(file) || strncmp(s,file,strlen(file)))))
      refuse(u->k,"STALE","unexpected preprocessor file marker");
    p=end+1;
  }
}

/* Reject a header typedef or an unexpanded function-like macro used as
   a user binding too. Neither may silently acquire a second meaning. */
static int occurs(const char *s, const char *end, const char *word) {
  size_t n=strlen(word);
  for (const char *p=s; p<end;) {
    if (*p=='#') {
      const char *nl=strchr(p,'\n');
      if (!nl) return 0;
      p=nl+1;
      continue;
    }
    if (!alpha(*p)) { ++p; continue; }
    size_t k=token(p);
    if (n==k && !memcmp(p,word,n)) return 1;
    p+=k;
  }
  return 0;
}

void c_bind(CUnit *u) {
  const char *p=u->expanded;
  c_print(&u->evidence,"map include stdint.h 0:%u\ntokens %u\n",
          (unsigned)sizeof include-1,u->ntokens);
  for (unsigned i=0;i<u->ntokens;i++) {
    CToken *t=&u->tokens[i];
    const char *m=c_expansion(t->word), *expected=m ? m : t->word;
    p=next(u,p);
    if (!*p || token(p)!=strlen(expected) || memcmp(p,expected,strlen(expected)))
      c_fail(u->k,t->line,t->col,"C_EXPANSION","unexpected expansion or token boundary");
    t->expanded=(unsigned)(p-u->stream);
    c_print(&u->evidence,"token %u %u:%u raw=%u:%u pp=%u:%u %s %s\n",
            i,t->line,t->col,t->start,t->end,t->expanded,
            t->expanded+(unsigned)strlen(expected),t->word,expected);
    p+=strlen(expected);
  }
  if (*next(u,p)) refuse(u->k,"STALE","trailing preprocessed tokens");
  for (unsigned i=0;i<u->nfunctions;i++) {
    CFunction *f=&u->functions[i];
    for (unsigned j=0;j<=f->nargs;j++) {
      CToken *t=j ? f->params[j-1] : f->name;
      char key[96];
      snprintf(key,sizeof key,"#define %s",t->word);
      const char *start=u->macros;
      while ((start=strstr(start,key))) {
        int line=start==u->macros || start[-1]=='\n';
        start+=strlen(key);
        if (line && !alpha(*start) && !digit(*start))
          c_fail(u->k,t->line,t->col,"C_MACRO","header macro used as a binding");
      }
      if (occurs(u->stream,u->expanded,t->word))
        c_fail(u->k,t->line,t->col,"C_NAME","identifier occurs in pinned header stream");
    }
  }
}
