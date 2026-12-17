#ifndef WARRANT_LIGERO_PROOF_H
#define WARRANT_LIGERO_PROOF_H

#include "run/proof.h"

/* Same preconditions as the STARK. Initialize the field first.
   For publication validate the assignment, then verify the bytes.
   The receiver supplies the public Run and need not have a witness. */
int ligero_encode(const Run *, Hash statement, Proof *);
int ligero_verify(const Run *, Hash statement, const unsigned char *, size_t);

#endif
