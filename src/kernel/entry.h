#ifndef WARRANT_ENTRY_H
#define WARRANT_ENTRY_H

#include "kernel/kernel.h"

/* No instructions for imports, memory, indirect calls, loops or traps. */
enum {
  FINISH=0x0b, CALL=0x10, SELECT=0x1b, GET=0x20, SET=0x21, CONST64=0x42,
  EQ64=0x51, LE64=0x58, ADD64=0x7c, SUB64=0x7d, MUL64=0x7e,
  WRAP32=0xa7, EXTEND64=0xad
};
enum {
  STEPS_MAX=1024, FRAMES_MAX=32, SLOTS_MAX=128, MODULE_MAX=1048576
};

typedef struct Instruction Instruction;
struct Instruction {
  unsigned code;
  uint64_t operand;
  Instruction *next;
};
typedef struct {
  const char *name;
  size_t definition;
  N *params[MAX_ARGS];
  unsigned arity;
  Instruction *first, *last;
  uint64_t result_max;
  uint64_t steps, frames, slots, stack_bytes, allocated;
  uint64_t input, decode, total, live, total_bytes, addresses, resident;
} Entry;
typedef struct {
  Kernel *k;
  Entry *entries;
  size_t count;
  size_t *positions;
} Plan;
typedef struct {
  const unsigned char *bytes;
  size_t size;
  char sha256[65];
} Module;

void scalar(Kernel *k, const char *command, int argc, char **argv);
uint64_t decimal_word(Kernel *k, const char *s);
void check_entries(Kernel *k, const unsigned char *selected);
Module encode(Plan *p);
void publish_file(Kernel *k, const char *path, const void *data, size_t length);

#endif
