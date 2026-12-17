#ifndef WARRANT_AGENT_H
#define WARRANT_AGENT_H

#include "kernel/replay.h"

/* The reporting layer only reads completed judgements. Its bounded type
   inspection never adds to the proof trace or decides a replay verdict. */
unsigned utf8_width(const unsigned char *s);
void json_string(const char *s);
const char *diagnostic_hint(const char *code);
void diagnostics(const Kernel *k);
void check_report(const Kernel *k, int status);
void format_program(Kernel *k, int check);
const char *format_type(Kernel *k, const Term *type);
int same_syntax(const Term *a, const Term *b);

/* Files and goals are selected locally. Only the proposal and record
   can be supplied as text over stdio. */
enum { PROOF_LIMIT=32768, AGENT_RECORD_LIMIT=524288 };

typedef struct {
  const char *name, *file, *pin;
  const char *source, *profile, *goal;
} LocalClaim;

typedef struct AgentRequest {
  const LocalClaim *claim;
  const char *source, *profile, *goal;
  const char *proof, *record;
  int lookup;
  const char *type;
  char identity[512];
} AgentRequest;

const LocalClaim *local_claim(const char *name);
void check_pins(Kernel *k, const Replay *r);
void replace_proof(Kernel *k, Replay *r);
void parse_proposal(Kernel *k, const Replay *r);
int local_run(Kernel *k, Replay *r, AgentRequest *a);
int mcp_stdio(void);

#endif
