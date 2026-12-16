#ifndef WARRANT_TRACE_H
#define WARRANT_TRACE_H

#include "m1/m1.h"

typedef enum { T_PAIR, T_READ, T_EMPTY } Protocol;
typedef enum { T_X, T_Y, T_SUM } Argument;
typedef struct {
  Argument first, last, extra;
  int continues;
} Emitter;

typedef struct {
  CUnit c;
  Replay *request;
  CText code, contract;
  const char *family, *annotations;
  Protocol protocol;
  Emitter helper, inlined;
} EffectUnit;

EffectUnit *trace_open(Kernel *k, Replay *r, const char *family);
void trace_library(EffectUnit *t);
CToken *trace_at(EffectUnit *t);
int trace_is(EffectUnit *t, const char *word);
void trace_fail(EffectUnit *t, const CToken *at, const char *code, const char *why);
CToken *trace_take(EffectUnit *t, const char *words);
void trace_begin(EffectUnit *t, const char *result, const char *name);
void trace_arg(EffectUnit *t, const char *type, const char *name);
void trace_end(EffectUnit *t, const char *token);
void trace_bind(EffectUnit *t, const char *spec);
void trace_close(EffectUnit *t);
void trace_service(EffectUnit *t);
const char *trace_assumption(Protocol protocol);
void trace_observer(EffectUnit *t);
EffectUnit *trace_import(Kernel *k, Replay *r);
void trace_evaluate(EffectUnit *t, const char *name, unsigned n, char **values);

#endif
