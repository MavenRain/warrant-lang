/* One spelling for each parsed term. No reduction or proof search. */
#include <string.h>
#include "front/front.h"
#include "agent/agent.h"

typedef struct {
  Kernel *k;
  char *text;
  size_t n;
  const char *cursor;
  int line, col;
} Printer;

static void append(Printer *p, const char *s, size_t n) {
  if (n>SOURCE_MAX_BYTES-p->n)
    refuse(p->k,"FMT_SIZE","canonical text would exceed 1 MiB");
  memcpy(p->text+p->n,s,n);
  p->n+=n;
}

static void emit(Printer *p, const char *s) {
  append(p,s,strlen(s));
}

/* Move comments inside a declaration above it, in source order.
   Keep comments following the last definition at the end. */
static void comments(Printer *p, const Decl *until) {
  while (*p->cursor && (!until || p->line<until->end_line ||
         (p->line==until->end_line && p->col<until->end_col))) {
    if (!strncmp(p->cursor,"--",2)) {
      const char *start=p->cursor;
      while (*p->cursor && *p->cursor!='\n') ++p->cursor;
      const char *end=p->cursor;
      while (end>start && (end[-1]==' ' || end[-1]=='\t' || end[-1]=='\r')) --end;
      append(p,start,(size_t)(end-start));
      emit(p,"\n");
      if (!*p->cursor) break;
    }
    if (*p->cursor++=='\n') { ++p->line; p->col=1; }
    else ++p->col;
  }
}

enum { BINDER, DISJ, CONJ, APPLY_PATH, APPLY, ATOM };

static int precedence(const Term *t) {
  if (t->kind==TERM_APP) {
    if (t->left->kind==TERM_APP && t->left->left->kind==TERM_VAR) {
      const char *s=t->left->left->name;
      if (!strcmp(s,"$at")) return APPLY_PATH;
      if (!strcmp(s,"$meet")) return CONJ;
      if (!strcmp(s,"$join")) return DISJ;
    }
    return APPLY;
  }
  return t->kind==TERM_PI || t->kind==TERM_SIGMA || t->kind==TERM_LAM ? BINDER : ATOM;
}

static void term(Printer *p, const Term *t, int min, unsigned depth);

static void binder(Printer *p, const Term *t, unsigned depth) {
  if (!t->name) {
    term(p,t->left,DISJ,depth);
  } else if (!t->left) {
    emit(p,t->name);
  } else {
    emit(p,"(");
    emit(p,t->name);
    emit(p," : ");
    term(p,t->left,BINDER,depth);
    emit(p,")");
  }
}

static void term(Printer *p, const Term *t, int min, unsigned depth) {
  p->k->site=t;
  if (++depth>MAX_DEPTH) refuse(p->k,"FMT_DEPTH","term too deep to print");
  int rank=precedence(t);
  if (rank<min) emit(p,"(");
  switch (t->kind) {
    case TERM_VAR:
      emit(p,t->name);
      break;
    case TERM_NAT: case TERM_UNIV: {
      char n[32];
      if (t->kind==TERM_UNIV) emit(p,"Type ");
      snprintf(n,sizeof n,"%llu",(unsigned long long)t->nat);
      emit(p,n);
      break;
    }
    case TERM_LAM:
      emit(p,"fun");
      while (t->kind==TERM_LAM) {
        emit(p," ");
        binder(p,t,depth);
        t=t->right;
        if (++depth>MAX_DEPTH) refuse(p->k,"FMT_DEPTH","too many binders to print");
      }
      emit(p," => ");
      term(p,t,BINDER,depth-1);
      break;
    case TERM_PI: case TERM_SIGMA:
      binder(p,t,depth);
      emit(p,t->kind==TERM_PI ? " -> " : " * ");
      term(p,t->right,BINDER,depth);
      break;
    case TERM_APP:
      term(p,rank==APPLY ? t->left : t->left->right,rank,depth);
      emit(p,rank==APPLY ? " " : rank==APPLY_PATH ? " @ " : rank==CONJ ? " /\\ " : " \\/ ");
      term(p,t->right,rank+1,depth);
      break;
  }
  if (rank<min) emit(p,")");
}

const char *format_type(Kernel *k, const Term *type) {
  const Term *saved=k->site;
  Printer p={k,allocate(k,SOURCE_MAX_BYTES+1),0,NULL,1,1};
  term(&p,type,BINDER,0);
  k->site=saved;
  return p.text;
}

int same_syntax(const Term *a, const Term *b) {
  if (!a || !b) return a==b;
  if (a->kind!=b->kind || a->nat!=b->nat || !!a->name!=!!b->name ||
      (a->name && strcmp(a->name,b->name))) return 0;
  return same_syntax(a->left,b->left) && same_syntax(a->right,b->right);
}

/* Bound recursion first by rendering the original. Traverse a pair of
   corresponding nodes only while their constructors agree. */
static void round_trip(Kernel *k, const Printer *p) {
  TokenList tokens;
  DeclList copy={0};
  if (!lex_source(&k->arena,k->file,p->text,p->n,&tokens,&k->diag) ||
      !parse_source(&k->arena,k->file,ORIGIN_PROGRAM,&tokens,&copy,&k->diag))
    longjmp(*k->abort,1);
  if (copy.count!=k->decls.count-k->prelude_count)
    refuse(k,"CHECK_INTERNAL","formatter changed declaration count");
  for (size_t i=0;i<copy.count;i++) {
    const Decl *a=k->decls.items+k->prelude_count+i,*b=copy.items+i;
    if (b->kind!=DECL_DEF || b->is_rec || strcmp(a->name,b->name) ||
        !same_syntax(a->type,b->type) || !same_syntax(a->body,b->body))
      refuse(k,"CHECK_INTERNAL","formatter changed a declaration");
  }
}

void format_program(Kernel *k, int check) {
  Printer p={k,allocate(k,SOURCE_MAX_BYTES+1),0,k->source,1,1};
  for (size_t i=k->prelude_count;i<k->decls.count;i++) {
    const Decl *d=k->decls.items+i;
    k->name=d->name;
    k->site=d->body ? d->body : d->type;
    if (d->kind==DECL_AXIOM) refuse(k,"REFUSE_AXIOM","a declaration needs a proof");
    if (d->kind==DECL_FAMILY) refuse(k,"REFUSE_DATA","unchecked families are not admitted");
    if (d->is_rec) refuse(k,"REFUSE_REC","use a checked eliminator");
    comments(&p,d);
    emit(&p,"def ");
    emit(&p,d->name);
    if (d->type) {
      emit(&p," : ");
      term(&p,d->type,BINDER,0);
    }
    emit(&p," := ");
    term(&p,d->body,BINDER,0);
    emit(&p,"\n");
  }
  k->name=NULL;
  k->site=NULL;
  comments(&p,NULL);
  round_trip(k,&p);
  if (!check) fwrite(p.text,1,p.n,stdout);
  else if (p.n!=k->source_len || memcmp(p.text,k->source,p.n))
    refuse(k,"FMT_DIFF","run fmt to print the canonical text");
}
