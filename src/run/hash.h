#ifndef WARRANT_RUN_HASH_H
#define WARRANT_RUN_HASH_H

#include <stddef.h>
#include <stdint.h>

/* Fixed-size outputs, including the salts and Merkle digests. */
typedef struct { unsigned char bytes[64]; } Hash;
Hash run_hash(const void *data, uint32_t length);
int hash_same(Hash a, Hash b);
void le32(unsigned char *p, uint32_t x);
void le64(unsigned char *p, uint64_t x);
uint32_t read32(const unsigned char *p);

#endif
