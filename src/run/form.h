#ifndef WARRANT_RUN_FORM_H
#define WARRANT_RUN_FORM_H

#include "run/hash.h"
#include "stark/field.h"

/* The public instance fixes the schedule and the equations. The only
   witness is the triple in each row. No proof can supply a wire index.
   Call fp_init before constructing, validating or hashing a Run. */
enum { RUN_MIN=1024, RUN_MAX=32768, EQUATIONS=4*RUN_MAX, TERMS=12*RUN_MAX };
typedef enum {
  R_INIT=1, R_INPUT, R_BIT, R_CONST, R_GET, R_SET, R_ADD, R_SUB, R_PRODUCT,
  R_SELECT, R_RESULT, R_COMPARE, R_EQUAL, R_INVERSE, R_COERCE, R_CALL,
  R_ARGUMENT, R_RETURN, R_CHECK, R_RESPONSE, R_EVENT, R_HALT, R_PAD
} Action;
typedef struct { unsigned index; } Wire;
typedef struct {
  Action action;
  uint64_t address;
  Fp value[3];
} Row;
typedef struct { Fp constant; unsigned first; } Equation;
typedef struct { Wire wire; Fp coefficient; } RunTerm;
typedef struct {
  unsigned n, live, equations, terms;
  int failed;
  Row rows[RUN_MAX];
  Equation linear[EQUATIONS+1];
  RunTerm items[TERMS];
} Run;

Run *run_new(void);
void run_free(Run *r);
Wire gate(Run *r, Action op, uint64_t address, Fp a, Fp b, Fp c);
static inline Wire lane(Wire base, unsigned offset) {
  Wire result={base.index+offset};
  return result;
}
void equation(Run *r, Fp constant);
void term(Run *r, Wire wire, Fp coefficient);
void fixed(Run *r, Wire wire, Fp value);
void link_wire(Run *r, Wire a, Wire b);
int run_finish(Run *r, Wire output, Fp claim, unsigned bound);
int run_valid(const Run *r);
int run_digest(const Run *r, Hash *out);

#endif
