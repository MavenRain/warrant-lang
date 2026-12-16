#ifndef WARRANT_RUN_PRIVATE_H
#define WARRANT_RUN_PRIVATE_H

#include "run/command.h"

void note(Execution *, const char *format, ...);
void hex_data(Execution *, const void *, size_t);
void stamp(Execution *, const char *name, Hash);
int seal_statement(Execution *);
void stamp_definition(Execution *, const char *name);

#endif
