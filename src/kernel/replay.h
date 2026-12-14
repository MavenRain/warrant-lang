#ifndef WARRANT_REPLAY_H
#define WARRANT_REPLAY_H

#include "kernel/kernel.h"

typedef struct {
  const char *name, *goal_file, *record_file;
  int offline;
  char expected[65], source[65], inputs[65], checker[65];
  char rules[65], profile[65], prelude[65];
  char *original;
  size_t length;
} Replay;

void preflight(Kernel *k, Replay *r);
void compiled_identity(Kernel *k, char out[65]);
void certify(Kernel *k, Replay *r);
int verdict(const Kernel *k);

#endif
