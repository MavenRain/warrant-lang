#ifndef WARRANT_STARK_FIELD_H
#define WARRANT_STARK_FIELD_H

#include <stdint.h>

/* Canonical Montgomery residues mod 2^251 + 17*2^192 + 1.
   Only fp_encode and fp_decode cross the wire. */
typedef struct { uint32_t limb[8]; } Fp;
extern const Fp fp_zero, fp_one;
enum { FP_MAX_DOMAIN = 1<<19 };

/* Call fp_init once before any field, relation or STARK operation. */
int fp_init(void);
int fp_ready(void);
Fp fp_add(Fp, Fp);
Fp fp_sub(Fp, Fp);
Fp fp_mul(Fp, Fp);
Fp fp_u64(uint64_t);
Fp fp_pow(Fp, unsigned);
Fp fp_inv(Fp); /* caller establishes nonzero */
int fp_equal(Fp, Fp);
void fp_encode(unsigned char out[32], Fp);
int fp_decode(Fp *, const unsigned char in[32]);

/* n a power of two in [1, FP_MAX_DOMAIN], natural order. */
Fp fp_root(unsigned n);
void fp_fft(Fp *data, unsigned n, int inverse);
void fp_coset(Fp *coefficients, unsigned n, Fp shift);

#endif
