#ifndef WARRANT_LAUNCH_H
#define WARRANT_LAUNCH_H

#include "kernel/entry.h"

/* CLI parsing does not grant execution authority. */
int entry_syntax(int argc, char **argv);
void entry_command(Plan *p, const Module *m, const char *command, int argc, char **argv);

#endif
