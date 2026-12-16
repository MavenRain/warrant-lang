#ifndef WARRANT_RUN_PUBLIC_H
#define WARRANT_RUN_PUBLIC_H

#include "run/form.h"
#include "run/steps.h"

enum { JOURNAL_BLOCK=8192 };
typedef struct Journal Journal;
Journal *journal_new(Run *);
void journal_free(Journal *);
void journal_step(Journal *, StepKind, unsigned debits, unsigned conversions,
                  unsigned depth, unsigned serial, unsigned done, uint64_t detail);
int journal_end(Journal *, unsigned debits, unsigned conversions, unsigned depth);
Hash journal_digest(const Journal *);
int journal_bind(Journal *, const char *, size_t);
typedef struct {
  int active;
  unsigned first, last, extra;
  int continues;
} ServicePlan;
int service_rows(Run *, const char *, unsigned, const char *const *, const ServicePlan *);
int journal_response(Journal *, const char *, size_t, unsigned status, unsigned bound);

#endif
