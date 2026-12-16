#ifndef WARRANT_C11_H
#define WARRANT_C11_H

#include "trace/trace.h"

enum { ICE_NODES=128, ICE_DEPTH=24, ICE_ASSERTS=8 };

typedef enum {
  ICE_LITERAL, ICE_ALIGNMENT, ICE_CONVERT, ICE_PLUS, ICE_NEGATIVE, ICE_SUM, ICE_DIFFERENCE,
  ICE_PRODUCT, ICE_DIVIDE, ICE_REMAINDER, ICE_EQUAL, ICE_DIFFERENT, ICE_GENERIC, ICE_EMIT
} IceOp;

typedef struct Ice Ice;
struct Ice {
  IceOp op;
  CType type, operand, association[2];
  CToken *site;
  Ice *a, *b, *arm[3];
  unsigned id, height, count, chosen;
  Argument argument;
  int evaluated;
  int64_t value, quotient, residue;
};

typedef struct {
  EffectUnit *unit;
  Ice *nodes[ICE_NODES], *asserts[ICE_ASSERTS], *answer, *first, *last;
  unsigned count, assertions;
  int wrapper;
  int scan, reversed, wrapped;
  const char *proposal;
} C11;

const char *ice_type(CType type);
CType ice_promote(CType type);
CType ice_common(CType left, CType right);
void ice_parse(C11 *p);
void ice_compute(C11 *p);
void ice_terms(C11 *p);
void scan_import(C11 *p);
const char *scan_suggest(C11 *p);
void scan_certificate(C11 *p, const char *text);
void scan_evaluate(C11 *p, const char *name, unsigned n, char **args);
C11 *c11_import(Kernel *k, Replay *r);
void c11_evaluate(C11 *p, const char *name, unsigned n, char **args);

#endif
