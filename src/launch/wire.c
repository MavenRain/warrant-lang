/* The caller fixes a schema. Never infer types or a destination
   address from untrusted bytes. All lengths here are at most 164. */
#include <string.h>
#include "launch/internal.h"

static unsigned width(char tag) {
  return tag=='w' ? 8 : tag=='s' ? 9 : 1;
}

static uint64_t maximum(char tag) {
  return tag=='w' ? UINT64_MAX : tag=='t' ? 15 : 1;
}

void schema_check(Request *r) {
  unsigned a=r->entry->arity;
  const char *s=r->schema;
  int ok=strlen(s)==a+2 && s[a]==':';
  for (unsigned i=0;ok && i<a;i++) ok=s[i]=='w' || s[i]=='t' || s[i]=='b';
  if (!ok || !strchr("wbts",s[a+1]) || r->entry->result_max>maximum(s[a+1]))
    refuse(r->k,"ENTRY_SCHEMA","need one tag per parameter and a statically bounded result");
}

static const char *tags(const Request *r, int output) {
  return r->schema+(output ? r->entry->arity+1 : 0);
}

size_t tuple_size(const Request *r, int output) {
  const char *s=tags(r,output);
  unsigned count=output ? 1 : r->entry->arity;
  size_t n=WIRE_HEAD;
  for (unsigned i=0;i<count;i++) n+=2+width(s[i]);
  return n;
}

static void little(unsigned char *p, unsigned n, uint64_t x) {
  for (unsigned i=0;i<n;i++) p[i]=(unsigned char)(x>>(8*i));
}

static uint64_t word(const unsigned char *p, unsigned n) {
  uint64_t x=0;
  for (unsigned i=0;i<n;i++) x|=(uint64_t)p[i]<<(8*i);
  return x;
}

size_t put_tuple(const Request *r, int output, const uint64_t *values, unsigned char *dest) {
  const char *s=tags(r,output);
  unsigned count=output ? 1 : r->entry->arity;
  size_t n=tuple_size(r,output);
  memcpy(dest,output ? "W9OU" : "W9IN",4);
  little(dest+4,2,1);
  little(dest+6,2,count);
  little(dest+8,4,n);
  memcpy(dest+12,r->identity,32);
  size_t at=WIRE_HEAD;
  for (unsigned i=0;i<count;i++) {
    if (values[i]>maximum(s[i])) refuse(r->k,"ENTRY_VALUE","value outside the declared schema");
    dest[at++]=(unsigned char)s[i];
    unsigned w=width(s[i]);
    dest[at++]=(unsigned char)w;
    if (s[i]=='s') {
      dest[at++]=(unsigned char)values[i];
      w--;
    }
    little(dest+at,w,values[i]);
    at+=w;
  }
  return at;
}

void read_tuple(const Request *r, int output, const unsigned char *bytes, size_t n, uint64_t *out) {
  const char *s=tags(r,output);
  const char *why=output ? "ENTRY_OUTPUT" : "ENTRY_INPUT";
  unsigned count=output ? 1 : r->entry->arity;
  if (n!=tuple_size(r,output) || memcmp(bytes,output ? "W9OU" : "W9IN",4) ||
      word(bytes+4,2)!=1 || word(bytes+6,2)!=count || word(bytes+8,4)!=n ||
      memcmp(bytes+12,r->identity,32))
    refuse(r->k,why,"wrong format, identity, arity or size");
  size_t at=WIRE_HEAD;
  for (unsigned i=0;i<count;i++) {
    unsigned w=width(s[i]);
    if (n-at<2+w || bytes[at]!=(unsigned char)s[i] || bytes[at+1]!=w)
      refuse(r->k,why,"wrong field tag or length");
    at+=2;
    uint64_t v=s[i]=='s' ? word(bytes+at+1,8) : word(bytes+at,w);
    if (v>maximum(s[i]) || (s[i]=='s' && bytes[at]!=v) || (output && v>r->entry->result_max))
      refuse(r->k,why,"noncanonical value or result outside bound");
    out[i]=v;
    at+=w;
  }
  if (at!=n) refuse(r->k,why,"trailing data");
}

void observation(const Request *r, uint64_t result) {
  const char *kind=tags(r,1)[0]=='s' ? (result ? "SUCCESS" : "FAILURE") : "RETURN";
  printf("%s %llu\n",kind,(unsigned long long)result);
}
