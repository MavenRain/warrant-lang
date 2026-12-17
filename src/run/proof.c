#include "run/proof.h"
#include <string.h>

/* CommonCrypto/CommonRandom.h on the pinned host. */
extern int CCRandomGenerateBytes(void *, size_t);

int random_bytes(void *out, size_t n) {
  return CCRandomGenerateBytes(out,n)==0;
}

int random_fields(Fp *out, unsigned count) {
  unsigned char pool[128][32];
  for (unsigned filled=0,draws=0; filled<count;) {
    if (!random_bytes(pool,sizeof pool)) return 0;
    for (unsigned i=0; i<128 && filled<count; ++i) {
      pool[i][31]&=15;
      if (fp_decode(out+filled,pool[i])) { ++filled; draws=0; }
      else if (++draws==512) return 0;
    }
  }
  return 1;
}

int proof_put(Proof *p, const void *bytes, size_t size) {
  if (size>PROOF_LIMIT-p->used) return 0;
  memcpy(p->data+p->used,bytes,size);
  p->used+=size;
  return 1;
}

int proof_read(Reader *r, void *bytes, size_t size) {
  if (size>r->left) return 0;
  memcpy(bytes,r->data,size);
  r->data+=size; r->left-=size;
  return 1;
}

int read_field(Reader *r, Fp *x) {
  unsigned char bytes[32];
  return proof_read(r,bytes,32) && fp_decode(x,bytes);
}
