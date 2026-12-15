#ifndef WARRANT_HEAP_H
#define WARRANT_HEAP_H

#include "mem/mem.h"

/* One symbolic region per grant. A local pointer's id names its
   automatic slot. Only a checked premise can separate the referents. */
typedef enum { H_SHARED, H_OWNED } Permission;
typedef struct {
  Object *pointer;
  Permission permission;
  unsigned live, initialized, alignment;
} Span;

Object *heap_parameter(Memory *m, unsigned i, MemType t);
Span heap_span(Memory *m, Object *p, Permission permission, unsigned initialized);
void heap_require(Memory *m, const char *line, const char *code);
void heap_readable(Memory *m, Span *s, CToken *site);
void heap_client(Memory *m);
void heap_program(Memory *m);
#endif
