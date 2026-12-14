#ifndef WARRANT_DIGEST_H
#define WARRANT_DIGEST_H

#include <stddef.h>
#include <stdint.h>

/* Darwin libSystem. Use the one-shot ABI (CC_LONG is uint32_t) from
   CommonCrypto/CommonDigest.h. No command interpreter or PATH lookup. */
extern unsigned char *CC_SHA256(const void *, uint32_t, unsigned char *);

static inline int digest(const void *data, size_t n, char hex[65]) {
  static const char alphabet[]="0123456789abcdef";
  unsigned char out[32];
  if (n>UINT32_MAX || !CC_SHA256(data,(uint32_t)n,out)) return 0;
  for (size_t i=0; i<sizeof out; ++i) {
    hex[i*2]=alphabet[out[i]>>4];
    hex[i*2+1]=alphabet[out[i]&15];
  }
  hex[64]='\0';
  return 1;
}

#endif
