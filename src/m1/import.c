/* C source stays data. Only typechecked Warrant terms can prove a claim. */
#include <errno.h>
#include <stdarg.h>
#include <string.h>
#include "kernel/digest.h"
#include "m1/m1.h"

void c_buffer(CText *s, Kernel *k, size_t cap) {
  *s=(CText){allocate(k,cap+1),0,cap,k};
}

void c_print(CText *s, const char *fmt, ...) {
  va_list ap;
  va_start(ap,fmt);
  int n=vsnprintf(s->text+s->len,s->cap+1-s->len,fmt,ap);
  va_end(ap);
  if (n<0) refuse(s->k,"IO","encoding C evidence");
  if ((size_t)n>s->cap-s->len) refuse(s->k,"CHECK_LIMIT","C evidence exceeds cap");
  s->len+=(size_t)n;
}

void c_hash(Kernel *k, const char *s, size_t n, char out[65]) {
  if (!digest(s,n,out)) refuse(k,"IO","cannot hash C input");
}

void c_fail(Kernel *k, unsigned line, unsigned col, const char *code, const char *why) {
  diag_fail(&k->diag,code,k->name,"%s:%u:%u: %s",k->file,line,col,why);
  longjmp(*k->abort,1);
}

char *c_read(Kernel *k, const char *path, size_t cap) {
  char *p=allocate(k,cap+1);
  FILE *f=fopen(path,"rb");
  if (!f) refuse(k,errno==ENOENT ? "STALE" : "IO",path);
  size_t n=fread(p,1,cap+1,f);
  int failed=ferror(f);
  if (fclose(f) || failed) refuse(k,"IO",path);
  if (n>cap || memchr(p,0,n)) refuse(k,"STALE",path);
  p[n]=0;
  return p;
}

static void describe(CUnit *u) {
  static const char *const names[]={
    "argument","literal","group","cast","promote","usual","truth","return",
    "add","subtract","lt","gt","le","ge","eq","ne","conditional"
  };
  CText *s=&u->evidence;
  unsigned next=0;
  for (unsigned i=0;i<u->nfunctions;i++) {
    CFunction *f=&u->functions[i];
    char h[65];
    c_hash(u->k,u->raw+f->first,f->end-f->first,h);
    c_print(s,"definition %s %s %s %u:%u %s\n",f->name->word,
      f->local ? "static" : "external",c_type(f->result),f->first,f->end,h);
    for (unsigned j=0;j<f->nargs;j++)
      c_print(s,"parameter %u %s %s %u:%u\n",j,f->params[j]->word,
        c_type(f->types[j]),f->params[j]->line,f->params[j]->col);
    while (next<f->body->id) {
      CExpr *x=&u->nodes[next++];
      c_print(s,"node %u %s %s width=%u range=%llu..%llu site=%u:%u bytes=%u:%u",
        x->id,names[x->op],c_type(x->type),c_width(x->type),
        (unsigned long long)x->lo,(unsigned long long)x->hi,
        x->site->line,x->site->col,x->begin,x->end);
      if (!x->a) c_print(s," value=%llu",(unsigned long long)x->value);
      if (x->a) c_print(s," from=%s #%u",c_type(x->a->type),x->a->id);
      if (x->b) c_print(s," #%u",x->b->id);
      if (x->c) c_print(s," #%u",x->c->id);
      c_print(s,"\n");
    }
  }
}

CUnit *c_import(Kernel *k, Replay *r) {
  for (const unsigned char *p=(const unsigned char *)k->file;*p;p++)
    if (*p<' ' || *p>126) refuse(k,"C_FILE","need a printable ASCII source path");
  CUnit *u=allocate(k,sizeof *u);
  u->k=k;
  u->raw=k->source;
  u->length=k->source_len;
  if (u->length>C_BYTES) refuse(k,"CHECK_LIMIT","C unit exceeds 32768 bytes");
  c_hash(k,u->raw,u->length,u->hash);
  c_buffer(&u->evidence,k,C_TEXT);
  c_print(&u->evidence,"m1-translation 1\nprofile darwin-arm64-c11 %s\n",r->profile);
  c_print(&u->evidence,"source %lu:%s %s %lu\n%s\n",
          (unsigned long)strlen(k->file),k->file,u->hash,(unsigned long)u->length,u->raw);
  c_parse(u);
  c_profile(u);
  c_bind(u);
  describe(u);
  k->name=NULL;
  c_hash(k,u->evidence.text,u->evidence.len,r->binding);
  c_terms(u);
  if (r->name) c_claim(u,r);
  return u;
}
