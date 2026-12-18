/* Check the publication data files against one set of terms. Each
   negative case changes one value in memory and must be refused. */
#define STAGE "s13"
#include "commands.h"
#include "sqlite3.h"

#define MODEL BUILD "checked.lang"
#define DOC 65536
#define SPONSOR "https://github.com/sponsors/MavenRain"
#define NETWORK "eip155:8453"
#define ASSET "0x833589fCD6eDb6E08f4c7C32D4f71b54bdA02913"
#define EMAIL "7246681+MavenRain@users.noreply.github.com"
#define UNIT "one check of one proposed proof against one pinned claim"
#define X "$.\"x-pricing\"."

enum { LLMS, OPENAPI, PRICING, FUNDING_YML, FUNDING_JSON, DONATE, FILES };
enum { TERMS=1, BAD_JSON=2, PAYTO=4, SERVER=8 };

static const char *const names[FILES]={"llms.txt","openapi.json","docs/PRICING.md",
  ".github/FUNDING.yml","funding.json",".well-known/ai-donate.json"};

/* Whole lines that llms.txt and docs/PRICING.md must both contain. */
static const char *const lines[]={
  "- Operation: check_proof",
  "- Unit: " UNIT,
  "- Amount: 20000",
  "- Decimals: 6",
  "- Currency: USDC",
  "- Network: " NETWORK,
  "- Asset: " ASSET,
  "- Billable verdicts: PROVED, REFUTED, OPEN, UNSUPPORTED, INVALID",
  "- Free: pre-entry refusal, ERROR",
  "- Status: not deployed",
  "- Server: none",
  "- Sponsor: " SPONSOR};

/* JSON path, json_type and value in openapi.json. */
static const char *const pricing[][3]={
  {"$.openapi","text","3.1.0"},
  {X "operation","text","check_proof"},
  {X "unit","text",UNIT},
  {X "amount","text","20000"},
  {X "decimals","integer","6"},
  {X "currency","text","USDC"},
  {X "network","text",NETWORK},
  {X "asset","text",ASSET},
  {X "billable","array","[\"PROVED\",\"REFUTED\",\"OPEN\",\"UNSUPPORTED\",\"INVALID\"]"},
  {X "free","array","[\"pre-entry refusal\",\"ERROR\"]"},
  {X "status","text","not deployed"},
  {X "server","text","none"},
  {X "sponsor","text",SPONSOR}};

static const char *const funding[][3]={
  {"$.version","text","v1.1.0"},
  {"$.entity.name","text","MavenRain"},
  {"$.entity.email","text",EMAIL},
  {"$.funding.channels[0].address","text",SPONSOR}};

static const char *const laws[]={"billingByVerdict","paidOnce"};

static char docs[FILES][DOC],work[FILES][DOC],scratch[DOC],one[DOC],two[DOC];
static sqlite3 *db;
static int loud;
static unsigned cases;

/* One row of up to two text columns. SQL NULL reads as "". */
static void row(const char *sql, const char *doc, const char *arg, int both) {
  sqlite3_stmt *s;
  CHECK(sqlite3_prepare_v2(db,sql,-1,&s,NULL)==SQLITE_OK);
  CHECK(sqlite3_bind_text(s,1,doc,-1,SQLITE_STATIC)==SQLITE_OK);
  CHECK(!arg || sqlite3_bind_text(s,2,arg,-1,SQLITE_STATIC)==SQLITE_OK);
  CHECK(sqlite3_step(s)==SQLITE_ROW);
  const unsigned char *a=sqlite3_column_text(s,0);
  snprintf(one,DOC,"%s",a ? (const char *)a : "");
  if (both) {
    const unsigned char *b=sqlite3_column_text(s,1);
    snprintf(two,DOC,"%s",b ? (const char *)b : "");
  }
  CHECK(sqlite3_finalize(s)==SQLITE_OK);
}

static long count(const char *sql, const char *doc, const char *arg) {
  row(sql,doc,arg,0);
  return strtol(one,NULL,10);
}

static int field_is(const char *doc, const char *const f[3]) {
  row("SELECT json_type(?1,?2),json_extract(?1,?2)",doc,f[0],1);
  return !strcmp(one,f[1]) && !strcmp(two,f[2]);
}

static int failed(int bad, int file, const char *what) {
  if (bad && loud) fprintf(stderr,"%s: %s\n",names[file],what);
  return bad;
}

static int has_line(const char *doc, const char *line) {
  size_t n=strlen(line);
  for (const char *p=strstr(doc,line); p; p=strstr(p+1,line))
    if ((p==doc || p[-1]=='\n') && (p[n]=='\n' || !p[n])) return 1;
  return 0;
}

/* The data files in JSON form. negatives() injects a payTo member into
   these files and appends a payTo line to the other files. */
static const int json[]={OPENAPI,FUNDING_JSON,DONATE};

static int is_json(int file) {
  for (size_t k=0;k<SIZE(json);k++)
    if (json[k]==file) return 1;
  return 0;
}

/* Case-insensitive search for "payto" (ASCII letters only). */
static const char payto_key[]="payto";

static int has_payto(const char *doc) {
  for (const char *p=doc; *p; p++) {
    size_t i=0;
    while (i<sizeof payto_key-1 && p[i] && (p[i]|32)==payto_key[i]) i++;
    if (i==sizeof payto_key-1) return 1;
  }
  return 0;
}

static unsigned check_set(char set[FILES][DOC]) {
  unsigned mask=0;
  for (int i=0;i<FILES;i++)
    if (failed(has_payto(set[i]),i,"payTo is present")) mask|=PAYTO;
  for (size_t k=0;k<SIZE(lines);k++) {
    if (failed(!has_line(set[LLMS],lines[k]),LLMS,lines[k])) mask|=TERMS;
    if (failed(!has_line(set[PRICING],lines[k]),PRICING,lines[k])) mask|=TERMS;
  }
  if (failed(!has_line(set[FUNDING_YML],"github: [MavenRain]"),FUNDING_YML,
             "github: [MavenRain]")) mask|=TERMS;
  for (size_t k=0;k<SIZE(json);k++)
    if (failed(count("SELECT json_valid(?1)",set[json[k]],NULL)!=1,json[k],
               "not valid JSON")) mask|=BAD_JSON;
  if (mask&BAD_JSON) return mask;
  for (size_t k=0;k<SIZE(pricing);k++)
    if (failed(!field_is(set[OPENAPI],pricing[k]),OPENAPI,pricing[k][0])) mask|=TERMS;
  if (failed(count("SELECT count(*) FROM json_tree(?1,'$.paths') "
                   "WHERE key='operationId' AND atom=?2",set[OPENAPI],"check_proof")!=1,
             OPENAPI,"one operationId check_proof in paths")) mask|=TERMS;
  if (failed(count("SELECT count(*) FROM json_tree(?1) WHERE key='servers' "
                   "AND NOT (type='array' AND json_array_length(value)=0)",
                   set[OPENAPI],NULL)!=0,OPENAPI,"a server is present")) mask|=SERVER;
  for (size_t k=0;k<SIZE(funding);k++)
    if (failed(!field_is(set[FUNDING_JSON],funding[k]),FUNDING_JSON,funding[k][0]))
      mask|=TERMS;
  if (failed(count("SELECT json_array_length(?1,'$.funding.channels')",
                   set[FUNDING_JSON],NULL)!=1,FUNDING_JSON,"exactly one channel"))
    mask|=TERMS;
  if (failed(count("SELECT count(*) FROM json_tree(?1) WHERE type='text' AND atom=?2",
                   set[DONATE],SPONSOR)<1,DONATE,"no sponsor URL value")) mask|=TERMS;
  return mask;
}

static void restore(void) { memcpy(work,docs,sizeof work); }

/* Replace every occurrence. A case with no occurrence would be vacuous. */
static void replace(int file, const char *from, const char *to) {
  size_t n=0,hits=0,fl=strlen(from),tl=strlen(to);
  const char *p=work[file];
  for (const char *q=strstr(p,from); q; q=strstr(p,from)) {
    size_t k=(size_t)(q-p);
    CHECK(n+k+tl<DOC);
    memcpy(scratch+n,p,k);
    memcpy(scratch+n+k,to,tl);
    n+=k+tl;
    p=q+fl;
    hits++;
  }
  size_t rest=strlen(p);
  CHECK(hits && n+rest<DOC);
  memcpy(scratch+n,p,rest+1);
  memcpy(work[file],scratch,n+rest+1);
}

/* Insert a member at the start of the first JSON object. */
static void inject(int file, const char *text) {
  char *at=strchr(work[file],'{');
  CHECK(at);
  at++;
  size_t tl=strlen(text),rest=strlen(at);
  CHECK((size_t)(at-work[file])+tl+rest<DOC);
  memmove(at+tl,at,rest+1);
  memcpy(at,text,tl);
}

static void append(int file, const char *text) {
  size_t n=strlen(work[file]),tl=strlen(text);
  CHECK(n+tl<DOC);
  memcpy(work[file]+n,text,tl+1);
}

static void refused(unsigned bit, const char *what, int file) {
  unsigned got=check_set(work);
  if (!(got&bit)) fprintf(stderr,"not refused: %s in %s (mask %u)\n",what,names[file],got);
  CHECK(got&bit);
  cases++;
  restore();
}

static void models(void) {
  char pin[96];
  CLI(0,"check",MODEL);
  CHECK(!strcmp(out,"ok\n"));
  CLI(0,"check","--json",MODEL);
  HAS("\"schema\":\"warrant-check-v1\"");
  HAS("\"ok\":true");
  HAS("\"status\":\"CHECKED\"");
  HAS("\"counts\":{\"parsed\":6,\"typed\":6,\"laws_discharged\":2}");
  HAS("\"diagnostics\":[]");
  for (size_t i=0;i<SIZE(laws);i++) {
    CLI(0,"goal",MODEL,laws[i]);
    snprintf(pin,sizeof pin,PIN "%s.goal",laws[i]);
    size_t n=load(pin,bytes,sizeof bytes);
    CHECK(n==strlen(out) && !memcmp(out,bytes,n));
  }
}

/* 1 if path exists, else 0 and a message on stderr. */
static int present(const char *path) {
  struct stat st;
  if (!stat(path,&st)) return 1;
  fprintf(stderr,"missing data file %s\n",path);
  return 0;
}

static void data(void) {
  int missing=0;
  for (int i=0;i<FILES;i++) missing+=!present(names[i]);
  missing+=!present(".nojekyll");
  CHECK(!missing);
  for (int i=0;i<FILES;i++) {
    size_t n=load(names[i],docs[i],DOC);
    CHECK(n<DOC);
    docs[i][n]=0;
  }
  loud=1;
  CHECK(check_set(docs)==0);
  loud=0;
}

static void negatives(void) {
  static const int priced[]={LLMS,OPENAPI,PRICING};
  static const char *const verdicts[]={"PROVED","REFUTED","OPEN","UNSUPPORTED","INVALID"};
  restore();
  for (size_t i=0;i<SIZE(priced);i++) {
    replace(priced[i],"20000","20001");
    refused(TERMS,"amount 20001",priced[i]);
    replace(priced[i],NETWORK,"eip155:1");
    refused(TERMS,"network eip155:1",priced[i]);
    for (size_t v=0;v<SIZE(verdicts);v++) {
      replace(priced[i],verdicts[v],"UNKNOWN");
      refused(TERMS,verdicts[v],priced[i]);
    }
  }
  for (int i=0;i<FILES;i++) {
    if (is_json(i)) inject(i,"\"payTo\":\"0x0\",");
    else append(i,"payTo: 0x0\n");
    refused(PAYTO,"payTo",i);
  }
  inject(OPENAPI,"\"servers\":[{\"url\":\"https://example.invalid\"}],");
  refused(SERVER,"server URL",OPENAPI);
}

int main(void) {
  begin();
  CHECK(sqlite3_open(":memory:",&db)==SQLITE_OK);
  models();
  data();
  negatives();
  CHECK(sqlite3_close(db)==SQLITE_OK);
  CHECK(!fclose(logfile));
  clean_dir();
  printf("S13 publication gate passed: %u refused cases, %u commands\n",cases,commands);
  return 0;
}
