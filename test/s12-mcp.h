/* Parse every reply independently with the pinned SQLite JSON reader. */
#include "sqlite3.h"

#define INIT "{\"jsonrpc\":\"2.0\",\"id\":1,\"method\":\"initialize\"," \
  "\"params\":{\"protocolVersion\":\"2025-11-25\",\"capabilities\":{}," \
  "\"clientInfo\":{\"name\":\"gate\",\"version\":\"1\"}}}\n"
#define READY "{\"jsonrpc\":\"2.0\",\"method\":\"notifications/initialized\"}\n"
#define LIST "{\"jsonrpc\":\"2.0\",\"id\":\"list\",\"method\":\"tools/list\"}\n"
#define PING "{\"jsonrpc\":\"2.0\",\"id\":42,\"method\":\"ping\"}\n"
#define CALL(ID,TOOL,ARGS) "{\"jsonrpc\":\"2.0\",\"id\":" ID ",\"method\":\"tools/call\"," \
  "\"params\":{\"name\":\"" TOOL "\",\"arguments\":{" ARGS "}}}\n"
#define CLAIM "\"claim\":\"carryLaw\""
#define PINS CLAIM ",\"source\":\"" SOURCE "\",\"profile\":\"" PROFILE "\",\"goal\":\"" PINNED "\""
#define ZERO "\"claim\":\"zeroWitness\"," \
  "\"source\":\"c275a0ab7d06f166edffe1ff1507794e114daf9af4d9bb7a56c45573d290f843\"," \
  "\"profile\":\"" PROFILE "\"," \
  "\"goal\":\"26ca98ab80aeb81dbf680f185faa87947f9f1bfc0ce21321429a9f9b57450f9e\""
#define RESULT "$.result.structuredContent."

static sqlite3 *reader;
static sqlite3_stmt *extract;
static char *cursor,*reply;
static FILE *requests;

static void field(const char *path,const char *expected) {
  CHECK(sqlite3_reset(extract)==SQLITE_OK);
  CHECK(sqlite3_bind_text(extract,1,reply,-1,SQLITE_TRANSIENT)==SQLITE_OK);
  CHECK(sqlite3_bind_text(extract,2,path,-1,SQLITE_TRANSIENT)==SQLITE_OK);
  CHECK(sqlite3_step(extract)==SQLITE_ROW);
  const unsigned char *s=sqlite3_column_text(extract,0);
  if (!s || strcmp((const char *)s,expected)) {
    fprintf(stderr,"field %s expected %.160s got %.160s\n",path,expected,
            s ? (const char *)s : "missing");
    CHECK(0);
  }
}

static void next_reply(const char *id) {
  char *nl=strchr(cursor,'\n');
  CHECK(nl);
  *nl=0;
  reply=cursor;
  cursor=nl+1;
  field("$.jsonrpc","2.0");
  if (id) field("$.id",id);
}

static void start_client(void) {
  requests=fopen(temporary,"wb");
  CHECK(requests);
  CHECK(fputs(INIT READY,requests)>=0);
}

static void exchange(int status) {
  CHECK(!fclose(requests));
  int old=dup(0);
  int in=open(temporary,O_RDONLY);
  CHECK(old>=0 && in>=0 && dup2(in,0)==0 && !close(in));
  CLI(status,"mcp");
  CHECK(dup2(old,0)==0 && !close(old));
  cursor=out;
}

static void initialized(void) {
  next_reply("1");
  field("$.result.protocolVersion","2025-11-25");
  field("$.result.capabilities.tools.listChanged","0");
}

/* Replay records include verbatim headers with tabs. */
static void quoted(const char *s) {
  CHECK(fputc('"',requests)!=EOF);
  for (;*s;s++) {
    if (*s=='\n') CHECK(fputs("\\n",requests)>=0);
    else if ((unsigned char)*s<32) {
      CHECK(fprintf(requests,"\\u%04x",(unsigned)(unsigned char)*s)>0);
    } else {
      if (*s=='"' || *s=='\\') CHECK(fputc('\\',requests)!=EOF);
      CHECK(fputc(*s,requests)!=EOF);
    }
  }
  CHECK(fputc('"',requests)!=EOF);
}

static void send_proof(int id,const char *tool,const char *pins,
                       const char *proof,const char *record) {
  CHECK(fprintf(requests,"{\"jsonrpc\":\"2.0\",\"id\":%d,\"method\":\"tools/call\","
                "\"params\":{\"name\":\"%s\",\"arguments\":{%s",id,tool,pins)>0);
  if (proof) {
    load(proof,bytes,sizeof bytes);
    CHECK(fputs(",\"proof\":",requests)>=0);
    quoted(bytes);
  }
  if (record) {
    load(record,bytes,sizeof bytes);
    CHECK(fputs(",\"record\":",requests)>=0);
    quoted(bytes);
  }
  if (id==3) CHECK(fputs(",\"include_record\":true",requests)>=0);
  CHECK(fputs("}}}\n",requests)>=0);
}

static void verdict_reply(const char *id,const char *verdict,const char *code) {
  next_reply(id);
  field("$.result.isError",!strcmp(verdict,"PROVED") ? "0" : "1");
  field("$.result.content[0].type","text");
  field(RESULT "verdict",verdict);
  field(RESULT "search","0");
  if (code) field(RESULT "diagnostics[0].code",code);
}

static void good_session(void) {
  start_client();
  CHECK(fputs(LIST CALL("2","lookup",CLAIM),requests)>=0);
  send_proof(3,"check_proof",PINS,PROPOSAL,NULL);
  send_proof(4,"replay",PINS,PROPOSAL,OFFLINE);
  send_proof(5,"explain",PINS,SRC "bad-carry.lang",NULL);
  send_proof(6,"check_proof",PINS,SRC "hole.lang",NULL);
  send_proof(7,"replay",PINS,NULL,BUILD "standard.record");
  send_proof(8,"replay",ZERO,NULL,BUILD "witness.record");
  send_proof(9,"check_proof",PINS,SRC "other-goal.lang",NULL);
  send_proof(10,"replay",PINS,PROPOSAL,BUILD "standard.record");
  send_proof(11,"explain",PINS,PROPOSAL,OFFLINE);
  CHECK(fputs(PING,requests)>=0);
  exchange(0);
  CHECK(!*err);
  size_t request_bytes=load(temporary,bytes,sizeof bytes);
  save(BUILD "tools.in",bytes,request_bytes);
  save(BUILD "tools.out",out,strlen(out));
  initialized();
  next_reply("list");
  static const char *const tools[]={"lookup","check_proof","replay","explain"};
  for (size_t i=0;i<SIZE(tools);i++) {
    char path[112];
    snprintf(path,sizeof path,"$.result.tools[%zu].name",i);
    field(path,tools[i]);
    snprintf(path,sizeof path,"$.result.tools[%zu].inputSchema.additionalProperties",i);
    field(path,"0");
  }
  next_reply("2");
  field(RESULT "source",SOURCE);
  field(RESULT "profile",PROFILE);
  field(RESULT "goal",PINNED);
  field(RESULT "pin",GOAL);
  load(PROPOSAL,bytes,sizeof bytes);
  char *body=strstr(bytes," := ");
  CHECK(body && !strncmp(bytes,"def carryLaw : ",strlen("def carryLaw : ")));
  *body=0;
  field(RESULT "type",bytes+strlen("def carryLaw : "));
  verdict_reply("3","PROVED",NULL);
  field(RESULT "identity",receipt);
  field(RESULT "record",original);
  verdict_reply("4","PROVED",NULL);
  field(RESULT "identity",receipt);
  verdict_reply("5","INVALID","TYPE_REFL");
  field(RESULT "diagnostics[0].span.line","5");
  char *hint=strstr(reply,"endpoint"),*structured=strstr(reply,"\"structuredContent\"");
  CHECK(structured && hint && hint<structured);
  CHECK(strstr(structured,"endpoint"));
  verdict_reply("6","OPEN","MISSING_PROOF");
  verdict_reply("7","PROVED",NULL);
  field(RESULT "goal",PINNED);
  load(BUILD "standard.identity",bytes,sizeof bytes);
  field(RESULT "identity",bytes);
  verdict_reply("8","REFUTED",NULL);
  load(BUILD "witness.identity",bytes,sizeof bytes);
  field(RESULT "identity",bytes);
  verdict_reply("9","INVALID","STALE");
  verdict_reply("10","INVALID","STALE");
  verdict_reply("11","PROVED",NULL);
  field(RESULT "identity",receipt);
  next_reply("42");
  CHECK(!*cursor);
}

static void error_reply(const char *id,const char *code) {
  next_reply(id);
  field("$.error.code",code);
  CHECK(!strstr(reply,"\"result\""));
}

static void repeated(size_t count) {
  for (size_t i=0;i<count;i++) CHECK(fputc('x',requests)!=EOF);
}

static void refusals(void) {
  requests=fopen(temporary,"wb");
  CHECK(requests);
  CHECK(fputs(LIST INIT LIST READY
    "{\"jsonrpc\":\"2.0\",\"method\":\"notifications/cancelled\"}\n"
    "[]\n"
    "{\n"
    "{\"jsonrpc\":\"2.0\",\"id\":1,\"id\":2,\"method\":\"ping\"}\n"
    "{\"jsonrpc\":\"2.0\",\"id\":\"\\uD800\",\"method\":\"ping\"}\n"
    "{\"jsonrpc\":\"2.0\",\"id\":\"\xc0\x80\",\"method\":\"ping\"}\n"
    "{\"jsonrpc\":\"1.0\",\"id\":20,\"method\":\"ping\"}\n"
    "{\"jsonrpc\":\"2.0\",\"id\":null,\"method\":\"ping\"}\n"
    "{\"jsonrpc\":\"2.0\",\"id\":21,\"method\":\"write\"}\n"
    "{\"jsonrpc\":\"2.0\",\"id\":\"ping\",\"method\":\"ping\",\"params\":{\"x\":1}}\n"
    CALL("22","eval",CLAIM)
    CALL("23","lookup",CLAIM ",\"path\":\"../no\"")
    CALL("24","lookup","\"claim\":null")
    CALL("25","replay",PINS)
    CALL("26","check_proof",PINS ",\"include_record\":true")
    CALL("27","check_proof",PINS ",\"proof\":42")
    CALL("28","check_proof",PINS ",\"proof\":\"_\",\"include_record\":\"true\"")
    CALL("29","check_proof",PINS ",\"proof\":\"_\",\"pro\\u006ff\":\"_\"")
    CALL("30","check_proof",PINS ",\"proof\":\"_\\u0000_\"")
    CALL("31","explain",PINS)
    CALL("32","lookup","\"claim\":\"../carryLaw\"")
    CALL("33","check_proof",CLAIM ",\"source\":\"" PROFILE "\",\"goal\":\"" PINNED
                         "\",\"profile\":\"" PROFILE "\",\"proof\":\"_\"")
    CALL("34","check_proof",CLAIM ",\"source\":\"" SOURCE "\",\"goal\":\"" PINNED
                         "\",\"profile\":\"" SOURCE "\",\"proof\":\"_\"")
    CALL("35","replay",CLAIM ",\"source\":\"" SOURCE "\",\"goal\":\"" SOURCE
                         "\",\"profile\":\"" PROFILE "\",\"record\":\"bad\"")
    CALL("36","check_proof",PINS ",\"proof\":\"\"")
    CALL("37","replay",PINS ",\"record\":\"bogus\"")
    CALL("38","check_proof",PINS ",\"proof\":\"def carryLaw : Bit := b0\\ndef other := b1\"")
    "{\"jsonrpc\":\"2.0\",\"id\":39,\"method\":\"tools/call\",\"params\":{"
    "\"name\":\"check_proof\",\"arguments\":{" PINS ",\"proof\":\"",requests)>=0);
  repeated(32769);
  CHECK(fputs("\"}}}\n"
    "{\"jsonrpc\":\"2.0\",\"id\":40,\"method\":\"tools/call\",\"params\":{"
    "\"name\":\"replay\",\"arguments\":{" PINS ",\"record\":\"",requests)>=0);
  repeated(524289);
  CHECK(fputs("\"}}}\n"
    "{\"jsonrpc\":\"2.0\",\"id\":\"a\\\"\\n\\uD83D\\uDE00\",\"method\":\"ping\"}\n"
    PING,requests)>=0);
  exchange(0);
  CHECK(!*err);
  error_reply("list","-32002");
  initialized();
  error_reply("list","-32002");
  error_reply(NULL,"-32600");
  for (int i=0;i<4;i++) error_reply(NULL,"-32700");
  error_reply(NULL,"-32600");
  error_reply(NULL,"-32600");
  error_reply("21","-32601");
  error_reply("ping","-32602");
  for (int i=22;i<=32;i++) {
    char s[12];
    snprintf(s,sizeof s,"%d",i);
    if (i==29 || i==30) error_reply(NULL,"-32700");
    else error_reply(s,"-32602");
  }
  verdict_reply("33","INVALID","STALE");
  verdict_reply("34","INVALID","STALE");
  verdict_reply("35","INVALID","STALE");
  verdict_reply("36","OPEN","MISSING_PROOF");
  verdict_reply("37","INVALID","STALE");
  verdict_reply("38","INVALID","PROPOSAL");
  error_reply("39","-32602");
  error_reply("40","-32602");
  next_reply("a\"\n\xf0\x9f\x98\x80");
  next_reply("42");
  CHECK(!*cursor);
  start_client();
  repeated(1048577);
  CHECK(fputs("\n" PING,requests)>=0);
  exchange(1);
  initialized();
  error_reply(NULL,"-32700");
  CHECK(!*cursor);
  CLI(2,"mcp","--network");
}

static void framing(void) {
  start_client();
  CHECK(fputs("{\"jsonrpc\":\"2.0\",\"method\":\"ping\",\"id\":9007199254740991}\n"
              "{\"jsonrpc\":\"2.0\",\"method\":\"ping\",\"id\":9007199254740992}\n"
              "{\"jsonrpc\":\"2.0\",\"method\":\"ping\",\"id\":0.5}\n"
              "{\"jsonrpc\":\"2.0\",\"method\":\"ping\",\"id\":01}\n"
              "{\"jsonrpc\":\"2.0\",\"method\":\"ping\",\"id\":\"",requests)>=0);
  repeated(257);
  CHECK(fputs("\"}\n",requests)>=0);
  for (int i=0;i<25;i++) CHECK(fputc('[',requests)!=EOF);
  for (int i=0;i<25;i++) CHECK(fputc(']',requests)!=EOF);
  CHECK(fputs("\n[0",requests)>=0);
  for (int i=1;i<512;i++) CHECK(fputs(",0",requests)>=0);
  CHECK(fputs("]\n",requests)>=0);
  CHECK(fputc(0,requests)!=EOF && fputs(PING,requests)>=0);
  for (size_t i=strlen(PING)-1;i<1048576;i++) CHECK(fputc(' ',requests)!=EOF);
  CHECK(fputs(PING,requests)>=0);
  exchange(0);
  CHECK(!*err);
  initialized();
  next_reply("9007199254740991");
  error_reply(NULL,"-32600");
  error_reply(NULL,"-32600");
  error_reply(NULL,"-32700");
  error_reply(NULL,"-32600");
  for (int i=0;i<3;i++) error_reply(NULL,"-32700");
  next_reply("42");
  CHECK(!*cursor);
  start_client();
  CHECK(fputs("{}",requests)>=0);
  exchange(1);
  initialized();
  error_reply(NULL,"-32700");
  CHECK(!*cursor);
}

static void open_reader(void) {
  CHECK(sqlite3_open(":memory:",&reader)==SQLITE_OK);
  CHECK(sqlite3_prepare_v2(reader,"SELECT json_extract(?1,?2) WHERE json_valid(?1)",
                           -1,&extract,NULL)==SQLITE_OK);
}

static void validate_json(const char *status, int parsed, int typed, int laws) {
  char value[24];
  reply=out;
  field("$.status",status);
  snprintf(value,sizeof value,"%d",parsed);
  field("$.counts.parsed",value);
  snprintf(value,sizeof value,"%d",typed);
  field("$.counts.typed",value);
  snprintf(value,sizeof value,"%d",laws);
  field("$.counts.laws_discharged",value);
}

static void protocol(void) {
  good_session();
  refusals();
  framing();
  CHECK(sqlite3_finalize(extract)==SQLITE_OK);
  CHECK(sqlite3_close(reader)==SQLITE_OK);
}
