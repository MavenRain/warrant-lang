#ifndef WARRANT_RPC_H
#define WARRANT_RPC_H

#include "agent/agent.h"

enum { FRAME_BYTES=1048576, JSON_DEPTH=24, JSON_VALUES=512 };

typedef enum {
  OBJECT, ARRAY, STRING, NUMBER, BOOL_TRUE, BOOL_FALSE, JSON_NULL
} JsonKind;
typedef struct Json Json;
struct Json {
  JsonKind kind;
  const char *key, *text;
  size_t len;
  Json *first, *next;
};

typedef struct {
  Json values[JSON_VALUES];
  size_t n;
  char *p;
} Reader;

/* Text fields point into the decoded request and expire at the next LF.
   Numbers are byte slices. Only integer request IDs reach the writer. */
Json *parse_request(Reader *r, char *frame);
const Json *property(const Json *o, const char *key);
const char *string_value(const Json *v);
int only_keys(const Json *o, const char *const *allowed);
void reply_begin(const Json *id);
void list_tools(const Json *id);
int call_tool(const Json *id, const Json *params);

#endif
