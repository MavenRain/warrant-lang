#include "hash.h"
#include <string.h>

/* Same pinned Darwin CommonCrypto one-shot ABI as kernel/digest.h. */
extern unsigned char *CC_SHA512(const void *, uint32_t, unsigned char *);

Hash run_hash(const void *data, uint32_t length) {
  Hash result;
  CC_SHA512(data,length,result.bytes);
  return result;
}

int hash_same(Hash a, Hash b) {
  return !memcmp(a.bytes,b.bytes,sizeof a.bytes);
}

void le32(unsigned char *p, uint32_t x) {
  for (int i=0; i<4; ++i) p[i]=(unsigned char)(x>>(8*i));
}

void le64(unsigned char *p, uint64_t x) {
  for (int i=0; i<8; ++i) p[i]=(unsigned char)(x>>(8*i));
}

uint32_t read32(const unsigned char *p) {
  return p[0]|((uint32_t)p[1]<<8)|((uint32_t)p[2]<<16)|((uint32_t)p[3]<<24);
}
