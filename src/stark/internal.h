#ifndef WARRANT_STARK_INTERNAL_H
#define WARRANT_STARK_INTERNAL_H

#include "stark/proof.h"
#include <stdlib.h>
#include <string.h>

enum {
  RATE_INVERSE=8, STRIDE=2*RATE_INVERSE, QUERIES=512, MIX=9, WIDTH=4,
  MAX_FOLDS=16, MAX_TREES=MAX_FOLDS+2, MAX_OPEN=2*QUERIES,
  PREFIX_BYTES=80, FINAL_BYTES=32+64+64
};

typedef struct { Hash instance, state; unsigned phase; } Transcript;
typedef struct {
  unsigned role, size, width;
  Fp *column[WIDTH];
  Hash *salts, *nodes;
} Tree;
typedef struct {
  unsigned count, index[MAX_OPEN];
  Fp opened[MAX_OPEN][WIDTH];
} View;
typedef struct {
  const unsigned char *data;
  size_t left;
} Reader;

unsigned fold_count(unsigned rows);
void begin_protocol(Transcript *, unsigned char *prefix, unsigned rows, Hash statement);
void absorb(Transcript *, Hash root);
Fp coin(const Transcript *, unsigned block);
void draw_queries(const Transcript *, unsigned *queries, unsigned size);
int random_bytes(void *, size_t);
int random_fields(Fp *, unsigned count);
int proof_put(Proof *, const void *, size_t);
int proof_read(Reader *, void *, size_t);
int read_field(Reader *, Fp *);
Hash last_root(unsigned role, Hash salt, Fp value);
int commit(Tree *, unsigned role, unsigned size, unsigned width);
void free_tree(Tree *);
void positions(View *, unsigned role, unsigned size, const unsigned *queries);
int expose(Proof *, const Tree *, const View *);
int authenticate(Reader *, Hash root, unsigned role, unsigned size, View *);
const Fp *stark_lookup(const View *, unsigned index);

typedef struct {
  unsigned n, size;
  Fp *linear[4]; /* L_A,L_B,L_C,L_0 */
  Fp inverse[STRIDE], lift[2*STRIDE];
  Fp mix[MIX];
} Batch;
void release_batch(Batch *);
int coefficients(Batch *, const Run *, Fp beta);
void extend_coefficients(Batch *);
Fp contribution(const Batch *, unsigned i, const Fp *row);
Fp combine(const Batch *, unsigned i, const Fp *row, Fp sum, Fp next);
Fp fold_pair(Fp left, Fp right, Fp alpha_over_x, Fp half);

#endif
