#ifndef WARRANT_KERNEL_H
#define WARRANT_KERNEL_H

#include <setjmp.h>
#include "front/parser.h"
#include "kernel/dim.h"
#include "run/steps.h"

enum {
  VAR, PVAR, DVAR, REF, UNIV, PI, SIG, LAM, APP, PATH, ABS, AT,
  INTERVAL, SHAPE, END, MEET, JOIN, TEND, REV, TMEET, TJOIN, AXIS,
  NAT, NUM, BIT, DIGIT, ELIM, PROD, PAIR, PACK, FST, SND, WIT, PAY,
  FIN, FIN_LIT, ADD, MUL, SUB, LE, EQ,
  BOTTOM, TOP, P0, P1, D0, D1, AND, OR, NO_ARMS, ARM, HCOMP, TRANSP,
  GLUE, VIA, INTRO, UNGLUE, EDGE, OBSERVE,
  TAG_COUNT
};

typedef struct Node N;
struct Node {
  int tag, count;
  unsigned id, external;
  uint64_t val, fp;
  N *a[];
};
typedef struct Local Local;
struct Local {
  const char *name;
  N *var, *dom;
  Local *prev;
};

typedef struct {
  Local *locals;
  Cell face;
  int paths, directed;
} Context;
typedef struct { N *x, *ty; } Judgement;
/* The store replays computational premises of a checked derivation.
   Ordinary checks and independent proof replay leave trace null. */
enum { CONVERT, HEAD_FORM, GLUE_FORM, WORD_BOUND, INDEX_BOUND };
typedef struct ReadRef ReadRef;
struct ReadRef { size_t index; ReadRef *next; };
typedef struct Premise Premise;
struct Premise {
  int kind;
  const char *code;
  const Term *site;
  Context ctx;
  N *type, *a, *b;
  uint64_t index;
  ReadRef *reads;
  Premise *next;
};
typedef struct {
  Premise *first, *last, *active;
  Premise pending;
} Trace;
typedef struct Dependency Dependency;
struct Dependency { size_t index; Dependency *prev; int in_type; };
typedef struct {
  const char *name;
  Judgement value;
  Dependency *deps;
} Definition;

typedef struct Kernel Kernel;
struct Execution;
struct Kernel {
  Arena arena;
  Diag diag;
  jmp_buf *abort;
  const char *file, *name;
  const char **entry_sources;
  const Term *site;
  Context ctx;
  char different[100];
  unsigned fuel, depth, serial;
  unsigned budget;
  unsigned conversions, conversion_limit;
  const char *goal_file, *spec_file;
  DeclList decls;
  TokenList tokens;
  int json;
  int local;
  const Decl *proposal;
  Definition *defs;
  size_t done;
  size_t prelude_count;
  int reading_type;
  const char *source;
  size_t source_len;
  Trace *trace;
  struct Execution *execution;
  void (*observe)(Kernel *, StepKind, uint64_t);
};

/* The upper sort classifies external judgements over dimensions.
   No term in the language denotes it. */
enum { EXTERNAL = 3, MAX_DEPTH = 384, MAX_ARGS = 12,
       MAX_DECLS = 4096, ARENA_MB = 256, CHECK_FUEL = 4000000 };
void refuse(Kernel *k, const char *code, const char *why);
void enter_kernel(Kernel *k);
void leave_kernel(Kernel *k);
void *allocate(Kernel *k, size_t bytes);
N *node(Kernel *k, int tag, int count, ...);
N *reserve_node(Kernel *k, int tag, int count);
N *literal(Kernel *k, int tag, uint64_t val);
N *universe(Kernel *k, int level);
N *bind(Kernel *k, int tag, N *dom, N *x, N *body);
int variable_sort(int domain);
N *arrow(Kernel *k, N *dom, N *cod);
N *app_typed(Kernel *k, N *f, N *a, N *dom);
N *open_body(Kernel *k, N *binder, N *a);
N *open_many(Kernel *k, N *fn, N *const *args, int n);
int mentions(Kernel *k, N *term, N *v);
int same_structure(Kernel *k, N *x, N *y);
N *push(Kernel *k, const char *name, N *dom);
Local *lookup(Kernel *k, const char *name);
const char *tag_name(int tag);
N *whnf(Kernel *k, N *x);
N *presentation(Kernel *k, N *x);
int same(Kernel *k, N *ty, N *a, N *b);
void demand(Kernel *k, N *ty, N *a, N *b, const char *code);
Cover *path_nf(Kernel *k, N *x);
Twist *twist_nf(Kernel *k, N *x);
int allowed_map(const Twist *p, int edge);
int path_end(Kernel *k, N *x);
N *at_path(Kernel *k, N *p, N *i, N *type);
N *constant_line(Kernel *k, N *x);
Cover *face_nf(Kernel *k, N *f);
N *cell_guard(Kernel *k, Cell cell);
Cover *extent(Kernel *k, N *sys);
N *forced_arm(Kernel *k, N *sys);
int compatible(Kernel *k, N *a, N *b);
N *kan_step(Kernel *k, N *x);
N *equiv_type(Kernel *k, N *a, N *b);
int glue_equal(Kernel *k, N *type, N *x, N *y);
N *motive(Kernel *k, const Term *t, N *dom);
N *check(Kernel *k, const Term *t, N *ty);
Judgement infer(Kernel *k, const Term *t);
N *type_term(Kernel *k, const Term *t, int *level);
void program(Kernel *k);
void check_declaration(Kernel *k, size_t index);
int protected_name(const char *name);
uint64_t upper_bound(Kernel *k, N *x);
void check_index(Kernel *k, N *size, uint64_t i);

#endif
