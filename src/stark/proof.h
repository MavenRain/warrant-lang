#ifndef WARRANT_STARK_PROOF_H
#define WARRANT_STARK_PROOF_H

#include "run/form.h"

enum { PROOF_LIMIT=32*1024*1024 };
typedef struct { unsigned char *data; size_t used; } Proof;

size_t stark_header_size(unsigned rows);
/* Polynomial construction only. Call fp_init before constructing or
   verifying proofs, check run_valid before a real proof, and always
   verify the resulting bytes before publication. */
int stark_encode(const Run *, Hash statement, Proof *);
int stark_verify(const Run *, Hash statement, const unsigned char *, size_t);

#endif
