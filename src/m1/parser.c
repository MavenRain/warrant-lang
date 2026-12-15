/* Closed grammar, in source order. Children precede parents in the
   elaboration. Each implicit conversion has a site and a source type. */
#include <string.h>
#include "m1/m1.h"

static const char *const types[]={
  "uint8_t","uint16_t","int","uint32_t","unsigned-long","uint64_t"
};
const char *c_type(CType t) { return types[t]; }
unsigned c_width(CType t) {
  static const unsigned width[]={8,16,32,32,64,64};
  return width[t];
}
uint64_t c_max(CType t) {
  if (t==INT32) return INT32_MAX;
  return UINT64_MAX>>(64-c_width(t));
}

static void fail(CUnit *u, CToken *at, const char *code, const char *why) {
  c_fail(u->k,at->line,at->col,code,why);
}
static CToken *here(CUnit *u) { return &u->tokens[u->pos]; }
static int is(CUnit *u, const char *s) { return !strcmp(here(u)->word,s); }
static int take(CUnit *u, const char *s) {
  if (!is(u,s)) return 0;
  ++u->pos;
  return 1;
}
static void need(CUnit *u, const char *s) {
  if (!take(u,s)) {
    char why[96];
    snprintf(why,sizeof why,"expected '%s' in M1 definition",s);
    fail(u,here(u),"C_EXPECT",why);
  }
}
static int member(const char *word, const char *set) {
  char key[C_NAME_BYTES+3];
  snprintf(key,sizeof key," %s ",word);
  return strstr(set,key)!=NULL;
}
/* In the closed include set, libc declarations can be reserved at
   external linkage even without their declaring headers. Reject the
   C11 families conservatively. This does not reserve a local argument
   like malloc or a static islocal. */
static int external(const char *s) {
  static const char *const prefixes[]={
    "is","to","str","mem","wcs","atomic_","cnd_","mtx_","thrd_","tss_"
  };
  for (size_t i=0;i<sizeof prefixes/sizeof prefixes[0];i++) {
    size_t n=strlen(prefixes[i]);
    if (!strncmp(s,prefixes[i],n) && s[n]>='a' && s[n]<='z') return 1;
  }
  static const char math[]=
    " acos asin atan atan2 cos sin tan acosh asinh atanh cosh sinh tanh "
    "exp exp2 expm1 frexp ilogb ldexp log log10 log1p log2 logb modf scalbn scalbln "
    "cbrt fabs hypot pow sqrt erf erfc lgamma tgamma ceil floor nearbyint rint lrint llrint "
    "round lround llround trunc fmod remainder remquo copysign nan nextafter nexttoward "
    "fdim fmax fmin fma cacos casin catan ccos csin ctan cacosh casinh catanh ccosh csinh "
    "ctanh cexp clog cabs cpow csqrt carg cimag conj cproj creal cerf cerfc cexp2 cexpm1 "
    "clog10 clog1p clog2 clgamma ctgamma ";
  if (member(s,math)) return 1;
  char stem[C_NAME_BYTES+1];
  size_t n=strlen(s);
  if (n>1 && (s[n-1]=='l' || s[n-1]=='f')) {
    memcpy(stem,s,n-1);
    stem[n-1]=0;
    if (member(stem,math)) return 1;
  }
  return member(s,
    " errno assert static_assert math_errhandling setjmp longjmp va_copy va_end va_start "
    "signal raise feclearexcept fegetexceptflag feraiseexcept fesetexceptflag fetestexcept "
    "fegetround fesetround fegetenv feholdexcept fesetenv feupdateenv imaxabs imaxdiv "
    "setlocale localeconv remove rename tmpfile tmpnam fclose fflush fopen freopen "
    "setbuf setvbuf fprintf fscanf printf scanf snprintf sprintf sscanf vfprintf vfscanf "
    "vprintf vscanf vsnprintf vsprintf vsscanf fgetc fgets fputc fputs getc getchar "
    "putc putchar puts ungetc fread fwrite fgetpos fseek fsetpos ftell rewind clearerr "
    "feof ferror perror atof atoi atol atoll rand srand aligned_alloc calloc free malloc "
    "realloc abort atexit at_quick_exit exit getenv quick_exit system bsearch qsort abs "
    "labs llabs div ldiv lldiv mblen mbtowc wctomb mbstowcs wcstombs call_once clock "
    "difftime mktime time timespec_get asctime ctime gmtime localtime mbrtoc16 c16rtomb "
    "mbrtoc32 c32rtomb fwprintf fwscanf swprintf swscanf vfwprintf vfwscanf vswprintf "
    "vswscanf vwprintf vwscanf wprintf wscanf fgetwc fgetws fputwc fputws fwide getwc "
    "getwchar putwc putwchar ungetwc wcstod wcstof wcstold wcstol wcstoll wcstoul "
    "wcstoull wcstoimax wcstoumax wmemchr wmemcmp wmemcpy wmemmove wmemset btowc wctob "
    "mbsinit mbrlen mbrtowc wcrtomb mbsrtowcs wcsrtombs wctrans wctype ");
}
static int typename_start(const char *s) {
  return member(s," uint8_t uint16_t uint32_t uint64_t unsigned char short int long "
                  "float double signed void size_t _Bool int8_t int16_t int32_t int64_t ");
}
static CType unsigned_type(CUnit *u, const char *code) {
  if (take(u,"uint8_t")) return U8;
  if (take(u,"uint16_t")) return U16;
  if (take(u,"uint32_t")) return U32;
  if (take(u,"uint64_t")) return U64;
  if (take(u,"unsigned")) {
    if (take(u,"char")) return U8;
    CType t=U32;
    if (take(u,"short")) t=U16;
    else if (take(u,"long")) t=take(u,"long") ? U64 : ULONG64;
    take(u,"int");
    return t;
  }
  fail(u,here(u),code,"require an admitted unsigned integer type");
  return U8;
}

static void reserved(CUnit *u, CToken *t) {
  if (t->word[0]=='_') fail(u,t,"C_RESERVED","reserved or built-in identifier");
  if (!strncmp(t->word,"UINT",4) || !strncmp(t->word,"INT",3) ||
      !strncmp(t->word,"SIZE_",5) || !strncmp(t->word,"PTRDIFF_",8))
    fail(u,t,"C_MACRO","identifier outside the pinned macro table");
}
static CToken *name(CUnit *u) {
  CToken *t=here(u);
  const char *s=t->word;
  reserved(u,t);
  if (!((*s>='a' && *s<='z') || (*s>='A' && *s<='Z')) ||
      typename_start(s) ||
      member(s," auto break case const continue default do else enum extern for goto if "
        "inline register restrict return sizeof static struct switch typedef union volatile "
        "while asm typeof "))
    fail(u,t,"C_NAME","expected a fresh ordinary identifier");
  ++u->pos;
  return t;
}

static unsigned max(unsigned a, unsigned b) { return a>b ? a : b; }
static unsigned height(CExpr *x) { return x ? x->height : 0; }

static CExpr *expression_node(CUnit *u, COp op, CType type, CToken *site,
                   CExpr *a, CExpr *b, CExpr *c) {
  if (u->nnodes==C_NODES) fail(u,site,"CHECK_LIMIT","too many C nodes");
  CExpr *x=&u->nodes[u->nnodes++];
  x->id=u->nnodes;
  x->op=op;
  x->type=type;
  x->site=site;
  x->a=a;
  x->b=b;
  x->c=c;
  x->begin=a && site->start>a->begin ? a->begin : site->start;
  x->end=c ? c->end : b ? b->end : a ? a->end : site->end;
  x->hi=c_max(type);
  x->height=1+max(height(a),max(height(b),height(c)));
  if (x->height>C_DEPTH) fail(u,site,"CHECK_LIMIT","C derivation depth");
  return x;
}

static CExpr *convert(CUnit *u, COp op, CType type, CToken *site, CExpr *a) {
  if (type==a->type && (op==C_PROMOTE || op==C_USUAL)) return a;
  CExpr *x=expression_node(u,op,type,site,a,NULL,NULL);
  if (op!=C_CAST && op!=C_RETURN && op!=C_GROUP) x->begin=a->begin;
  if (op==C_TRUTH) x->hi=1;
  else if (a->hi<=x->hi) { x->lo=a->lo; x->hi=a->hi; }
  else if (type==INT32) fail(u,site,"C_RANGE","unsupported conversion to int");
  return x;
}

static CExpr *integer_constant(CUnit *u, CToken *t, const char *s) {
  uint64_t n=0;
  if (*s=='0' && s[1]>='0' && s[1]<='9')
    fail(u,t,"C_LITERAL","no octal or leading zero");
  if (*s<'0' || *s>'9') fail(u,t,"C_LITERAL","expected decimal digits");
  while (*s>='0' && *s<='9') {
    unsigned d=(unsigned)(*s++-'0');
    if (n>(UINT64_MAX-d)/10) fail(u,t,"C_LITERAL","integer exceeds unsigned long long");
    n=n*10+d;
  }
  CType type=INT32;
  if (member(s," u U ")) type=n>UINT32_MAX ? ULONG64 : U32;
  else if (member(s," ul uL Ul UL lu lU Lu LU ")) type=ULONG64;
  else if (member(s," ull uLL Ull ULL llu llU LLu LLU ")) type=U64;
  else if (*s || n>INT32_MAX)
    fail(u,t,"C_LITERAL","use decimal int or a supported unsigned suffix");
  CExpr *x=expression_node(u,C_LITERAL,type,t,NULL,NULL,NULL);
  x->lo=x->hi=x->value=n;
  return x;
}

/* C11 6.3.1.1 and 6.3.1.8. Every narrower type fits in int.
   The only signed rank here is int, below or equal to any remaining
   unsigned rank. Equal width alone does not determine rank. */
static CType balance(CUnit *u, CToken *site, CExpr **a, CExpr **b) {
  CType left=(*a)->type, right=(*b)->type;
  CType p=left<INT32 ? INT32 : left, q=right<INT32 ? INT32 : right;
  CType result=p>q ? p : q;
  *a=convert(u,C_PROMOTE,p,site,*a);
  *b=convert(u,C_PROMOTE,q,site,*b);
  *a=convert(u,C_USUAL,result,site,*a);
  *b=convert(u,C_USUAL,result,site,*b);
  return result;
}

static CExpr *binary(CUnit *u, CToken *t, COp op, CExpr *a, CExpr *b) {
  CType type=balance(u,t,&a,&b);
  int cmp=op>=C_LT;
  CExpr *x=expression_node(u,op,cmp ? INT32 : type,t,a,b,NULL);
  if (cmp) x->hi=1;
  else if (op==C_PLUS && a->hi<=c_max(type)-b->hi) {
    x->hi=a->hi+b->hi;
    x->lo=a->lo+b->lo;
  } else if (op==C_MINUS && b->hi<=a->lo) {
    x->lo=a->lo-b->hi;
    x->hi=a->hi-b->lo;
  } else if (type==INT32) {
    fail(u,t,"C_RANGE","promoted arithmetic must stay in [0,INT_MAX]");
  }
  return x;
}

static CExpr *expression(CUnit *u, CFunction *f, unsigned min, unsigned depth);
static CExpr *primary(CUnit *u, CFunction *f, unsigned depth) {
  CToken *t=here(u);
  if (take(u,"(")) {
    if (typename_start(here(u)->word)) {
      CType type=unsigned_type(u,"C_CAST");
      need(u,")");
      CExpr *a=expression(u,f,5,depth+1);
      return convert(u,C_CAST,type,t,a);
    }
    CExpr *a=expression(u,f,1,depth+1);
    need(u,")");
    CExpr *x=convert(u,C_GROUP,a->type,t,a);
    x->end=u->tokens[u->pos-1].end;
    return x;
  }
  const char *s=t->word;
  if (!*s) fail(u,t,"C_EXPECT","missing expression");
  ++u->pos;
  const char *m=c_expansion(s);
  if (m || (*s>='0' && *s<='9') || *s=='.') return integer_constant(u,t,m ? m : s);
  reserved(u,t);
  if (((*s>='a' && *s<='z') || (*s>='A' && *s<='Z')) && is(u,"("))
    fail(u,t,"C_CALL","function calls start at M2");
  for (unsigned i=0;i<f->nargs;i++) if (!strcmp(s,f->params[i]->word)) {
    CExpr *x=expression_node(u,C_ARG,f->types[i],t,NULL,NULL,NULL);
    x->value=i;
    return x;
  }
  if (strchr("+-*/%!&|~^[]",*s)) fail(u,t,"C_OPERATOR","no M1 unary operation");
  fail(u,t,"C_NAME","expected a parameter or pinned constant");
  return NULL;
}

/* Larger numbers bind tighter. Binary operators associate to the left,
   conditional expressions to the right. No comma or assignment grammar. */
static CExpr *expression(CUnit *u, CFunction *f, unsigned min, unsigned depth) {
  if (depth>C_DEPTH) fail(u,here(u),"CHECK_LIMIT","C expression nesting");
  CExpr *x=primary(u,f,depth);
  static const struct { const char *word; COp op; unsigned prec; } infix[]={
    {"+",C_PLUS,4},{"-",C_MINUS,4},{"<",C_LT,3},{">",C_GT,3},
    {"<=",C_LE,3},{">=",C_GE,3},{"==",C_EQ,2},{"!=",C_NE,2}
  };
  for (;;) {
    CToken *t=here(u);
    unsigned i=0;
    while (i<sizeof infix/sizeof infix[0] && !is(u,infix[i].word)) ++i;
    if (i==sizeof infix/sizeof infix[0]) break;
    if (infix[i].prec<min) return x;
    ++u->pos;
    CExpr *y=expression(u,f,infix[i].prec+1,depth+1);
    x=binary(u,t,infix[i].op,x,y);
  }
  CToken *t=here(u);
  if (min==1 && take(u,"?")) {
    CExpr *test=convert(u,C_TRUTH,INT32,t,x);
    CExpr *yes=expression(u,f,1,depth+1);
    need(u,":");
    CExpr *no=expression(u,f,1,depth+1);
    CType type=balance(u,t,&yes,&no);
    x=expression_node(u,C_CHOOSE,type,t,test,yes,no);
    x->lo=yes->lo<no->lo ? yes->lo : no->lo;
    x->hi=yes->hi>no->hi ? yes->hi : no->hi;
  } else if (*t->word && strchr("*%/|&=!<>,^~[.+-",*t->word))
    fail(u,t,"C_OPERATOR","operator has no M1 rule");
  return x;
}

static void function(CUnit *u) {
  if (u->nfunctions==C_FUNCS) fail(u,here(u),"CHECK_LIMIT","too many C functions");
  CFunction *f=&u->functions[u->nfunctions];
  f->first=here(u)->start;
  f->local=take(u,"static");
  f->result=unsigned_type(u,"C_TYPE");
  f->name=name(u);
  u->k->name=f->name->word;
  const char *s=f->name->word;
  size_t len=strlen(s);
  if (!strcmp(s,"main") || (!f->local && external(s)) ||
      ((!strncmp(s,"int",3) || !strncmp(s,"uint",4)) && !strcmp(s+len-2,"_t")))
    fail(u,f->name,"C_RESERVED","entry or library identifier");
  for (unsigned i=0;i<u->nfunctions;i++)
    if (!strcmp(s,u->functions[i].name->word) ||
        (!f->local && !u->functions[i].local && !strncmp(s,u->functions[i].name->word,31)))
      fail(u,f->name,"C_DUPLICATE","duplicate function");
  need(u,"(");
  if (!take(u,"void")) do {
    if (f->nargs==C_ARGS) fail(u,here(u),"CHECK_LIMIT","too many C parameters");
    f->types[f->nargs]=unsigned_type(u,"C_TYPE");
    CToken *param=name(u);
    for (unsigned i=0;i<f->nargs;i++)
      if (!strcmp(param->word,f->params[i]->word))
        fail(u,param,"C_DUPLICATE","duplicate parameter");
    f->params[f->nargs++]=param;
  } while (take(u,","));
  need(u,")");
  need(u,"{");
  CToken *site=here(u);
  if (!take(u,"return")) fail(u,site,"C_RETURN","require exactly one return expression");
  CExpr *value=expression(u,f,1,0);
  f->body=convert(u,C_RETURN,f->result,site,value);
  need(u,";");
  need(u,"}");
  f->end=u->tokens[u->pos-1].end;
  ++u->nfunctions;
  u->k->name=NULL;
}

void c_parse(CUnit *u) {
  c_lex(u);
  if (!u->ntokens) fail(u,here(u),"C_RETURN","no function definition");
  while (u->pos<u->ntokens) function(u);
}
