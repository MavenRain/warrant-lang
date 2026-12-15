#ifndef WARRANT_MEM_H
#define WARRANT_MEM_H

#include "m1/m1.h"

/* A closed sublanguage of C11. No addresses escape automatic storage.
   Masks are indexed by typed subobjects, never by padding bytes. */
enum { MEM_OBJECTS=128, MEM_SLOTS=4, MEM_ARGS=16 };
typedef enum { M_SCALAR, M_ARRAY, M_BLOCK, M_POINTER } MemType;
typedef enum { M_LOCAL, M_KEEP, M_REPLACE, M_PREFIX, M_END, M_SUM, M_COPY, M_CLIENT } MemUnit;
typedef struct {
  const char *name;
  MemType type;
  unsigned id, depth, live, size, align, base, count, tag, mask, version;
  const char *value[MEM_SLOTS];
  CToken *at;
} Object;
typedef struct {
  unsigned size, align, tag, words, stride;
} Layout;

typedef struct {
  CUnit c;
  Replay *request;
  MemUnit kind;
  Layout layout;
  CText contract, specification, code;
  Object objects[MEM_OBJECTS];
  unsigned count, depth, checks;
  const char *results[C_FUNCS];
  unsigned indices[4];
} Memory;

Memory *mem_import(Kernel *k, Replay *r);
void mem_evaluate(Memory *m, const char *name, unsigned n, char **args);
void mem_fail(Memory *m, CToken *at, const char *code, const char *why);
CToken *mem_at(Memory *m);
int mem_is(Memory *m, const char *word);
int mem_service(const char *name);
CToken *mem_take(Memory *m, const char *words);
void mem_begin(Memory *m, const char *result, const char *name);
void mem_arg(Memory *m, const char *type, const char *name);
void mem_enter(Memory *m);
void mem_exit(Memory *m);
Object *mem_open(Memory *m, CToken *at, MemType type, unsigned n, unsigned mask);
void mem_layout(Memory *m);
void mem_require(Memory *m, const char *what);
void mem_block(Memory *m);
void mem_locals(Memory *m);
typedef enum { M_READ, M_WRITE, M_INIT, M_FIELD, M_CHOICE } MemAccess;
const char *mem_slot(unsigned i);
void mem_initial(Memory *m, Object *o);
void mem_final(Memory *m, Object *o);
void mem_access(Memory *m, Object *o, CToken *at, unsigned i, MemAccess mode);
void mem_all(Memory *m, Object *o, CToken *at);
void mem_execution(Memory *m);
void mem_scan(Memory *m);
void mem_heap(Memory *m);
void heap_claim(Memory *m);
void mem_claim(Memory *m);
#endif
