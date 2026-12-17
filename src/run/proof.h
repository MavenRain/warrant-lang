#ifndef WARRANT_RUN_PROOF_H
#define WARRANT_RUN_PROOF_H

#include "run/form.h"

enum { PROOF_LIMIT=32*1024*1024 };
typedef struct { unsigned char *data; size_t used; } Proof;
typedef struct {
  const unsigned char *data;
  size_t left;
} Reader;

int random_bytes(void *, size_t);
int random_fields(Fp *, unsigned count);
int proof_put(Proof *, const void *, size_t);
int proof_read(Reader *, void *, size_t);
int read_field(Reader *, Fp *);

#endif
