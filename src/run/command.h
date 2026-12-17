#ifndef WARRANT_RUN_COMMAND_H
#define WARRANT_RUN_COMMAND_H

#include "kernel/replay.h"
#include "run/public.h"
#include "run/scalar.h"

typedef enum { STATEMENT, PROVE_RUN, VERIFY_RUN } Purpose;
enum { RUN_TEXT=65536, RUN_OUTPUT=16384 };
typedef struct Execution {
  Purpose purpose;
  unsigned bound;
  const char *command, *input, *destination, *statement, *proof;
  int launch;
  const char *result;
  char **arguments;
  unsigned arity;
  unsigned event_count;
  const char *event_args[5];
  ServicePlan service;
  Image image;
  size_t index;
  uint64_t projection[MAX_ARGS];
  Run *run;
  Journal *journal;
  FILE *capture;
  int failed, ready, entered;
  char text[RUN_TEXT+1];
  unsigned char expected[RUN_TEXT+1];
  size_t length, expected_length;
  Hash shape, source;
  const char *selected;
  char response[RUN_OUTPUT+1];
  size_t received;
} Execution;

typedef int (*Driver)(int, char **, Execution *);
int execution_operation(const char *op);
int execution_command(int argc, char **argv, Driver driver);
void observe_step(Kernel *, StepKind, uint64_t detail);
void execution_source(Execution *, const Kernel *);
void execution_projection(Plan *, const Module *, char **arguments);
int execution_public(Execution *, const Kernel *, const Replay *, int result);
void execution_launch(Request *, const Module *, const uint64_t *offered,
                      const unsigned char *wire, size_t n, const uint64_t *values);

#endif
