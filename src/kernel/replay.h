#ifndef WARRANT_REPLAY_H
#define WARRANT_REPLAY_H

#include "kernel/kernel.h"
#include "run/hash.h"

typedef struct {
  const char *name, *goal_file, *record_file;
  int offline;
  int c_source, flow, memory, trace, c11, counterexample, to_store;
  const char *spec_file, *spec;
  int certificate, suggest;
  int proposal;
  const char *template_source;
  struct AgentRequest *agent;
  unsigned steps;
  const char *proof_input;
  char spec_hash[65];
  char binding[65], semantics[65], m1_rules[65];
  const char *contract, *translation;
  const char *saved;
  char expected[65], source[65], inputs[65], checker[65];
  Hash executable;
  char rules[65], profile[65], prelude[65];
  char *original;
  size_t length;
} Replay;

void preflight(Kernel *k, Replay *r);
void check_submission(Kernel *k, const Replay *r);
void compiled_identity(Kernel *k, char out[65]);
void certify(Kernel *k, Replay *r);
const char *failure_status(const Kernel *k);
int verdict(const Kernel *k);

#endif
