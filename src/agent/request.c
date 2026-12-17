/* Bounded JSON reader for one local MCP message. Decode strings in place. */
#include <string.h>
#include "agent/rpc.h"

const Json *property(const Json *o, const char *key) {
  if (o && o->kind==OBJECT)
    for (const Json *v=o->first;v;v=v->next)
      if (!strcmp(v->key,key)) return v;
  return NULL;
}

const char *string_value(const Json *v) {
  return v && v->kind==STRING ? v->text : NULL;
}

int only_keys(const Json *o, const char *const *allowed) {
  if (!o || o->kind!=OBJECT) return 0;
  for (const Json *v=o->first;v;v=v->next) {
    size_t j=0;
    while (allowed[j] && strcmp(allowed[j],v->key)) j++;
    if (!allowed[j]) return 0;
  }
  return 1;
}

static void space(Reader *r) {
  while (*r->p==' ' || *r->p=='\t' || *r->p=='\r') ++r->p;
}

static int consume(Reader *r, char c) {
  if (*r->p!=c) return 0;
  ++r->p;
  return 1;
}

static int unit(Reader *r, unsigned *out) {
  unsigned n=0;
  for (int i=0;i<4;i++) {
    char c=*r->p;
    n*=16;
    if (c>='0' && c<='9') n+=(unsigned)(c-'0');
    else if (c>='a' && c<='f') n+=(unsigned)(c-'a'+10);
    else if (c>='A' && c<='F') n+=(unsigned)(c-'A'+10);
    else return 0;
    ++r->p;
  }
  *out=n;
  return 1;
}

static char *escaped(Reader *r, char *dest) {
  static const char input[]="\"\\/bfnrt",output[]="\"\\/\b\f\n\r\t";
  if (!*r->p) return NULL;
  const char *c=strchr(input,*r->p++);
  if (c) {
    *dest++=output[c-input];
    return dest;
  }
  unsigned n;
  if (r->p[-1]!='u' || !unit(r,&n) || !n) return NULL;
  if (n>=0xd800 && n<0xdc00) {
    unsigned low;
    if (!consume(r,'\\') || !consume(r,'u') || !unit(r,&low) ||
        low<0xdc00 || low>0xdfff) return NULL;
    n=0x10000+(n-0xd800)*1024+low-0xdc00;
  } else if (n>=0xdc00 && n<0xe000) return NULL;
  if (n<128) {
    *dest++=(char)n;
  } else {
    if (n<2048) *dest++=(char)(0xc0|(n>>6));
    else {
      if (n<65536) *dest++=(char)(0xe0|(n>>12));
      else {
        *dest++=(char)(0xf0|(n>>18));
        *dest++=(char)(0x80|((n>>12)&63));
      }
      *dest++=(char)(0x80|((n>>6)&63));
    }
    *dest++=(char)(0x80|(n&63));
  }
  return dest;
}

static const char *string(Reader *r) {
  if (!consume(r,'"')) return NULL;
  char *start=r->p,*dest=start;
  while (!consume(r,'"')) {
    if ((unsigned char)*r->p<32) return NULL;
    if (consume(r,'\\')) {
      dest=escaped(r,dest);
      if (!dest) return NULL;
    } else {
      unsigned n=utf8_width((const unsigned char *)r->p);
      if (!n) return NULL;
      for (unsigned i=0;i<n;i++) *dest++=*r->p++;
    }
  }
  *dest=0;
  return start;
}

static int digits(Reader *r) {
  char *start=r->p;
  while (*r->p>='0' && *r->p<='9') ++r->p;
  return start!=r->p;
}

static int number(Reader *r) {
  consume(r,'-');
  if (!consume(r,'0') && !digits(r)) return 0;
  if (consume(r,'.') && !digits(r)) return 0;
  if (consume(r,'e') || consume(r,'E')) {
    if (!consume(r,'-')) consume(r,'+');
    if (!digits(r)) return 0;
  }
  return 1;
}

static Json *value(Reader *r, unsigned depth) {
  if (r->n==JSON_VALUES || depth>JSON_DEPTH) return NULL;
  space(r);
  Json *v=&r->values[r->n++];
  *v=(Json){0};
  if (*r->p=='{' || *r->p=='[') {
    int object=*r->p++=='{';
    char end=object ? '}' : ']';
    v->kind=object ? OBJECT : ARRAY;
    Json **tail=&v->first;
    space(r);
    if (consume(r,end)) return v;
    for (;;) {
      const char *key=NULL;
      if (object) {
        space(r);
        key=string(r);
        if (!key || property(v,key)) return NULL;
        space(r);
        if (!consume(r,':')) return NULL;
      }
      Json *child=value(r,depth+1);
      if (!child) return NULL;
      child->key=key;
      *tail=child;
      tail=&child->next;
      space(r);
      if (consume(r,end)) return v;
      if (!consume(r,',')) return NULL;
    }
  }
  if (*r->p=='"') {
    v->kind=STRING;
    v->text=string(r);
    if (!v->text) return NULL;
    v->len=strlen(v->text);
  } else if (!strncmp(r->p,"true",4)) {
    v->kind=BOOL_TRUE;
    r->p+=4;
  } else if (!strncmp(r->p,"false",5)) {
    v->kind=BOOL_FALSE;
    r->p+=5;
  } else if (!strncmp(r->p,"null",4)) {
    v->kind=JSON_NULL;
    r->p+=4;
  } else {
    v->kind=NUMBER;
    v->text=r->p;
    if (!number(r)) return NULL;
    v->len=(size_t)(r->p-v->text);
  }
  return v;
}

Json *parse_request(Reader *r, char *frame) {
  r->n=0;
  r->p=frame;
  Json *root=value(r,1);
  if (!root) return NULL;
  space(r);
  return *r->p ? NULL : root;
}
