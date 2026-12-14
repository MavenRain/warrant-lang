#ifndef WARRANT_STORE_H
#define WARRANT_STORE_H

#include "sqlite3.h"

/* The CLI passes NULL. The interruption test stops a private writer here. */
int store_run(int argc, char **argv, void (*prepared)(sqlite3 *));

#endif
