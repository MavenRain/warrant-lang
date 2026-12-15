#ifndef WARRANT_M1_H
#define WARRANT_M1_H

#include "kernel/replay.h"

/* Internal judgments for one closed, bounded translation unit. */
enum { C_BYTES=32768, C_TOKENS=4096, C_NODES=2048, C_DEPTH=48,
       C_ARGS=8, C_FUNCS=32, C_TEXT=1024*1024, C_NAME_BYTES=63 };
typedef struct {
  char *text;
  size_t len, cap;
  Kernel *k;
} CText;

typedef struct {
  const char *word;
  unsigned start, end, line, col, expanded;
} CToken;

/* int is confined to nonnegative promoted values. Its range must be
   established before evaluating a signed intermediate. */
typedef enum { U8, U16, INT32, U32, ULONG64, U64 } CType;
typedef enum {
  C_ARG, C_LITERAL, C_GROUP, C_CAST, C_PROMOTE, C_USUAL, C_TRUTH, C_RETURN,
  C_PLUS, C_MINUS, C_LT, C_GT, C_LE, C_GE, C_EQ, C_NE, C_CHOOSE
} COp;

typedef struct CExpr CExpr;
struct CExpr {
  unsigned id, height;
  COp op;
  CType type;
  CToken *site;
  unsigned begin, end;
  CExpr *a, *b, *c;
  uint64_t value, lo, hi;
  const char *form, *bit;
};

typedef struct {
  CToken *name, *params[C_ARGS];
  CType result, types[C_ARGS];
  unsigned nargs, first, end, local;
  CExpr *body;
} CFunction;

typedef struct {
  Kernel *k;
  const char *raw, *stream, *expanded, *macros;
  size_t length;
  char hash[65], library[65];
  CText evidence, terms, scratch;
  CToken tokens[C_TOKENS+1];
  CExpr nodes[C_NODES];
  CFunction functions[C_FUNCS];
  unsigned ntokens, nnodes, nfunctions, pos;
} CUnit;

void c_buffer(CText *s, Kernel *k, size_t cap);
void c_print(CText *s, const char *fmt, ...);
void c_hash(Kernel *k, const char *s, size_t n, char out[65]);
void c_fail(Kernel *k, unsigned line, unsigned col, const char *code, const char *why);
char *c_read(Kernel *k, const char *path, size_t cap);
void c_profile(CUnit *u);
void c_lex(CUnit *u);
const char *c_expansion(const char *word);
void c_parse(CUnit *u);
void c_bind(CUnit *u);
const char *c_type(CType t);
uint64_t c_max(CType t);
unsigned c_width(CType t);
CUnit *c_import(Kernel *k, Replay *r);
void c_terms(CUnit *u);
void c_module(CUnit *u, const char *path);
void c_claim(CUnit *u, Replay *r);
void c_bytes(CUnit *u);
void c_evaluate(CUnit *u, const char *name, unsigned n, char **words);
uint64_t c_result(CUnit *u, CFunction *f, const uint64_t *args);
#endif
