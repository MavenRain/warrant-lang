#ifndef WARRANT_LAUNCH_INTERNAL_H
#define WARRANT_LAUNCH_INTERNAL_H

#include "launch/launch.h"
#include "launch/platform.h"

enum {
  ENTRY_CAP=2048, WIRE_HEAD=44, INPUT_CAP=WIRE_HEAD+10*MAX_ARGS,
  OUTPUT_CAP=WIRE_HEAD+11, CONTROL=4, SCRATCH=2, FIXED=CONTROL+SCRATCH
};

/* No pointers into the source, the plan or the module. The engine
   executes this validated decoding of the supplied Wasm bytes. */
typedef struct {
  uint64_t imm;
  unsigned code;
} Decoded;

typedef struct {
  size_t begin, end;
  uint64_t arity, slots, steps, frames, peak, cumulative, maximum;
} Function;

typedef struct {
  Function *functions;
  Decoded *code;
  size_t count, used;
} Image;

/* All live engine data, including the adapter, occupies one reservation.
   Header and payload buffers are distinct. The output header and its
   reference are initialized and validated before entering the guest. */
typedef struct {
  const Function *functions;
  const Decoded *code;
  uint64_t *stack;
  size_t selected, capacity;
  uint64_t budget, executed, peak, cumulative, frames, result;
  uint64_t words[MAX_ARGS];
  unsigned char input[INPUT_CAP], template[OUTPUT_CAP], output[OUTPUT_CAP];
  size_t output_size;
} Instance;

typedef struct {
  size_t data, functions, code, stack;
  uint64_t validation, adapter, fuel, memory, stack_limit, native_ops;
} Charge;

typedef struct {
  Kernel *k;
  const Entry *entry;
  size_t index;
  const char *schema;
  Image image;
  Charge charge;
  char manifest[ENTRY_CAP+1];
  size_t size;
  unsigned char identity[32];
} Request;

Image validate_module(Plan *p, const Module *expected, const unsigned char *bytes, size_t n);
void machine(Plan *p, size_t index, const uint64_t *arguments);
int interpret(Instance *vm);
void cost_image(Request *r, size_t module_size);
uint64_t run_reserved(Request *r, const unsigned char *wire, size_t n, const uint64_t *arguments);
void schema_check(Request *r);
size_t tuple_size(const Request *r, int output);
size_t put_tuple(const Request *r, int output, const uint64_t *values, unsigned char *dest);
void read_tuple(const Request *r, int output, const unsigned char *bytes, size_t n, uint64_t *out);
void observation(const Request *r, uint64_t result);

#endif
