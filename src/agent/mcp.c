/* Local stdio only. No files selected by callers, background jobs or sockets. */
#include <stdlib.h>
#include <string.h>
#include "agent/rpc.h"

typedef enum { NEW_CLIENT, INITIALIZING, READY } Phase;

static int identifier(const Json *id) {
  if (!id) return 1;
  if (id->kind==STRING) return id->len<=256;
  if (id->kind!=NUMBER) return 0;
  size_t i=id->text[0]=='-';
  uint64_t n=0;
  for (;i<id->len;i++) {
    unsigned d=(unsigned)(id->text[i]-'0');
    if (d>9 || n>(UINT64_C(9007199254740991)-d)/10) return 0;
    n=10*n+d;
  }
  return 1;
}

void reply_begin(const Json *id) {
  fputs("{\"jsonrpc\":\"2.0\",\"id\":",stdout);
  if (!id) fputs("null",stdout);
  else if (id->kind==NUMBER) fwrite(id->text,1,id->len,stdout);
  else json_string(id->text);
}

static void error(const Json *id, int code, const char *message) {
  reply_begin(id);
  printf(",\"error\":{\"code\":%d,\"message\":",code);
  json_string(message);
  puts("}}");
}

static int init(const Json *id, const Json *params) {
  const char *version=string_value(property(params,"protocolVersion"));
  const Json *caps=property(params,"capabilities"), *client=property(params,"clientInfo");
  if (!version || !*version || !caps || caps->kind!=OBJECT ||
      !string_value(property(client,"name")) || !string_value(property(client,"version")))
    return 0;
  reply_begin(id);
  puts(",\"result\":{\"protocolVersion\":\"2025-11-25\","
       "\"serverInfo\":{\"name\":\"warrant-lang\",\"version\":\"S12\"},"
       "\"capabilities\":{\"tools\":{\"listChanged\":false}},"
       "\"instructions\":\"Use lookup to compare local pins. Supply proof and record text, "
       "never paths. Replay with the same pins and proposal.\"}}");
  return 1;
}

static void dispatch(Phase *phase, const Json *msg) {
  static const char *const envelope[]={"jsonrpc","id","method","params",NULL};
  static const char *const empty[]={"_meta",NULL};
  if (!msg) {
    error(NULL,-32700,"Parse error or JSON limit");
    return;
  }
  const Json *id=property(msg,"id"), *params=property(msg,"params");
  const char *version=string_value(property(msg,"jsonrpc"));
  const char *method=string_value(property(msg,"method"));
  if (!version || strcmp(version,"2.0") || !method || !identifier(id) ||
      !only_keys(msg,envelope)) {
    error(NULL,-32600,"Invalid request");
    return;
  }
  const Json *meta=property(params,"_meta");
  int valid=!params || (params->kind==OBJECT && (!meta || meta->kind==OBJECT));
  if (!id) {
    if (*phase==INITIALIZING && !strcmp(method,"notifications/initialized") &&
        valid && (!params || only_keys(params,empty))) *phase=READY;
    return;
  }
  if (!valid) {
    error(id,-32602,"Expected named parameters");
  } else if (!strcmp(method,"ping")) {
    if (params && !only_keys(params,empty)) {
      error(id,-32602,"No ping arguments expected");
      return;
    }
    reply_begin(id);
    puts(",\"result\":{}}");
  } else if (!strcmp(method,"initialize")) {
    if (*phase!=NEW_CLIENT) error(id,-32600,"Already initialized");
    else if (init(id,params)) *phase=INITIALIZING;
    else error(id,-32602,"Expected protocolVersion, capabilities and clientInfo");
  } else if (*phase!=READY) {
    error(id,-32002,"Initialize this session first");
  } else if (!strcmp(method,"tools/list")) {
    if (!params || only_keys(params,empty)) list_tools(id);
    else error(id,-32602,"No cursor expected");
  } else if (!strcmp(method,"tools/call")) {
    if (!call_tool(id,params)) error(id,-32602,"Unknown tool or invalid arguments");
  } else {
    error(id,-32601,"Method not found");
  }
}

static int serve(Reader *reader, char *frame) {
  Phase phase=NEW_CLIENT;
  size_t n=0;
  for (;;) {
    int c=getchar();
    if (c==EOF) {
      if (ferror(stdin)) return 2;
      if (!n) return 0;
      error(NULL,-32700,"Expected a line feed");
      return 1;
    }
    if (c=='\n') {
      frame[n]=0;
      dispatch(&phase,memchr(frame,0,n) ? NULL : parse_request(reader,frame));
      if (fflush(stdout) || ferror(stdout)) return 2;
      n=0;
    } else {
      if (n==FRAME_BYTES) {
        error(NULL,-32700,"Frame exceeds 1 MiB");
        return 1;
      }
      frame[n++]=(char)c;
    }
  }
}

int mcp_stdio(void) {
  char *frame=malloc(FRAME_BYTES+1);
  Reader *reader=malloc(sizeof *reader);
  int result=frame && reader ? serve(reader,frame) : 2;
  free(reader);
  free(frame);
  return fflush(stdout) || ferror(stdout) ? 2 : result;
}
