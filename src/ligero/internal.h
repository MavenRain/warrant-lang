#ifndef WARRANT_LIGERO_INTERNAL_H
#define WARRANT_LIGERO_INTERNAL_H

#include "ligero/proof.h"
#include <stdlib.h>
#include <string.h>

/* Strict degree bounds. There is one virtual party per column.
   Blocks are consecutive groups of K trace rows in execution order. */
enum {
  LG_K=1024, LG_PRIVATE=768, LG_QUERIES=768, LG_LEVELS=13, LG_N=1<<LG_LEVELS,
  LG_BLOCKS=RUN_MAX/LG_K, LG_WIDTH=3*LG_BLOCKS+3,
  LG_D=LG_K+LG_PRIVATE, LG_L=LG_D+LG_K-1, LG_P=2*LG_D-1,
  LG_HEADER=160, LG_REPLY=32*(LG_D+LG_L+LG_P),
  LG_FIRST=LG_HEADER+64+LG_REPLY,
  LG_OPEN_MAX=32*LG_WIDTH+64*(1+LG_LEVELS),
  LG_LIMIT=LG_FIRST+LG_QUERIES*LG_OPEN_MAX
};

typedef struct {
  unsigned blocks, width;
  unsigned char header[LG_HEADER];
  Hash context;
} LgInstance;

typedef struct {
  Hash raw[1+4*LG_BLOCKS];
  Fp beta, degree[3*LG_BLOCKS], product[LG_BLOCKS];
} LgCoins;

typedef struct { Fp constant, *weights; } LgLinear;
typedef struct { Fp degree[LG_N], linear[LG_N], product[LG_N]; } LgReplies;
typedef struct { Fp degree, linear, product; } LgPoint;

int lg_instance(LgInstance *, const Run *, Hash);
void lg_coins(LgCoins *, const LgInstance *, Hash);
int lg_queries(unsigned char *, const LgInstance *, Hash, const LgCoins *,
               const unsigned char *);
Hash lg_leaf(const LgInstance *, unsigned, const Fp *, Hash);
Hash lg_node(const LgInstance *, unsigned, Hash, Hash);

int lg_linear(LgLinear *, const Run *, Fp);
LgPoint lg_point(const LgInstance *, const LgCoins *, const LgLinear *,
                 unsigned, const Fp *);

#endif
