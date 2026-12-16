#ifndef WARRANT_RUN_SCALAR_H
#define WARRANT_RUN_SCALAR_H

#include "launch/internal.h"
#include "run/form.h"

/* Only after reverse validation. values is advice. visible and known
   come from the independent caller, never from a proof or input file. */
int scalar_trace(Run *, const Image *, size_t selected, const char *schema,
                 unsigned visible, const uint64_t *known, const uint64_t *values,
                 uint64_t answer, unsigned bound);

#endif
