#ifndef WARRANT_FLOW_H
#define WARRANT_FLOW_H

#include "m1/m1.h"

/* Keep the expression-only profile and its statements distinct. Extra
   information is indexed by the same stable node IDs as the typed tree. */
enum { F_SLOTS=64, F_STMTS=256, F_GUARDS=32, F_PATH_WORK=8192 };
typedef enum { ORDINARY, LOAD, LOGICAL_AND, LOGICAL_OR, NEGATE,
               QUOTIENT, REMAINDER, SHIFT_LEFT, SHIFT_RIGHT, FLOW_CALL } Extra;
typedef struct {
  Extra kind;
  unsigned slot;
  unsigned callee;
  CExpr *args[C_ARGS];
  const char *conversion;
} Detail;

typedef enum { BLOCK, DECLARE, ASSIGN, BRANCH, EXIT, FLOW_WHILE } Kind;
typedef struct Stmt Stmt;
struct Stmt {
  Kind kind;
  unsigned id, slot, scope;
  CToken *at, *end;
  CExpr *expr;
  Stmt *yes, *no, *next;
};

typedef struct {
  CToken *at;
  CType type;
  unsigned scope;
} Slot;
typedef struct {
  unsigned line, start, end;
} Site;
typedef struct {
  Site pre, post;
  unsigned nonzero, x, d;
  const char *op;
} Contract;
typedef struct {
  Stmt *head;
  unsigned visible[F_SLOTS], count;
  Site source, location, bounds, prefix, writes, post, variant;
  unsigned index, limit, acc;
  unsigned edges, stutters;
  unsigned char may_write[F_SLOTS];
} Loop;
typedef struct {
  CFunction *signature;
  Stmt *body;
  Slot slots[F_SLOTS];
  unsigned count, first_node, end_node;
  Contract spec;
  Loop loop;
  char hash[65];
} Routine;

typedef struct {
  CUnit c;
  Detail extra[C_NODES+1];
  Stmt stmts[F_STMTS];
  Routine routine[C_FUNCS];
  unsigned nstmts, scope, work;
  const char *spec, *spec_file;
  CText contract;
} Flow;

typedef struct {
  Flow *f;
  Routine *r;
  CUnit *u;
  unsigned active[F_SLOTS], used, scope, in_loop;
} Parser;

/* A result contains a mathematical expression and a proof that all
   schedules give that expression. A comparison also keeps its bit. */
typedef struct Logic Logic;
typedef struct {
  const char *value, *proof, *bit;
  Logic *logic;
  const char *nonzero;
  unsigned char closed;
} Value;
struct Logic {
  Extra op;
  Value left, right;
};
typedef struct {
  const char *test, *path;
  int arm;
} Fact;
typedef struct {
  Value locals[F_SLOTS];
  CToken *last[F_SLOTS];
  Fact guards[F_GUARDS];
  unsigned count;
} State;
typedef enum { STRAIGHT, LOOP_ENTRY, LOOP_BODY } Segment;
typedef struct {
  Flow *f;
  Routine *r;
  State *state;
  Segment segment;
} PathState;

Flow *flow_import(Kernel *k, Replay *r);
void flow_parse(Flow *f);
void flow_describe(Flow *f);
void flow_contracts(Flow *f, Replay *r);
void loop_clause(Flow *f, Routine *r, Site site, unsigned n, char **word);
void loop_check(Flow *f, Routine *r);
void loop_compile(Flow *f, Routine *r);
Value loop_endpoint(PathState *p);
Value flow_segment(PathState *p, Stmt *s);
void spec_fail(Flow *f, Site site, const char *code, const char *reason);
const char *zero_test(Flow *f, CType type, const char *x);
Value flow_call(PathState *p, CExpr *x, Detail *d);
void flow_compile(Flow *f, unsigned index);
void flow_evaluate(Flow *f, const char *name, unsigned n, char **args);
void flow_fail(Flow *f, CToken *where, const char *code, const char *reason);
char *flow_text(Flow *f, const char *format, ...);
const char *flow_type(CType type);
Value flow_value(PathState *p, CExpr *x);
Value flow_select(PathState *p, const char *type, Value test, Value yes, Value no, unsigned depth);
const char *flow_fact(PathState *p, const char *test, int arm);
const char *flow_nonzero(PathState *p, CExpr *x, Value v);
void flow_assume(PathState *p, CToken *at, Value test, int arm);
void flow_spend(Flow *f, CToken *at);
#endif
