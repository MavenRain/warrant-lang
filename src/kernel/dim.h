#ifndef WARRANT_DIM_H
#define WARRANT_DIM_H

#include <stdint.h>

/* Disjoint names. Two independent generators for each directed binder.
   Leave the top two bits free so all mask shifts are defined. */
enum { P_MAX = 32, D_MAX = 15, AXES = P_MAX + 2*D_MAX, COVER_MAX = 64 };
#define D_BIT(i) (UINT64_C(1) << (P_MAX + (i)))

typedef struct { uint64_t zero, one; } Cell;
typedef struct { int n; Cell a[COVER_MAX]; } Cover;
typedef struct { Cover pos, neg; } Twist;

int cell_meet(Cell *out, Cell a, Cell b);
int cover_insert(Cover *c, Cell term);
int cover_or(Cover *out, const Cover *a, const Cover *b);
int cover_and(Cover *out, const Cover *a, const Cover *b);
int cover_forced(const Cover *c, Cell on);
int cover_implies(const Cover *a, const Cover *b, Cell on);
int cover_equal(const Cover *a, const Cover *b, Cell on);
int path_face(Cover *out, const Cover *p, int end);

#endif
