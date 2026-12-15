/* Construct the candidate in dependency order. Only a submitted
   declaration goes through the bidirectional checker. A saved
   derivation is reusable under hash substitution subject to its
   computational premises and the unchanged interfaces of its inputs. */
#include <string.h>
#include "front/front.h"
#include "kernel/entry.h"
#include "store/internal.h"

int lookup_slot(Store *s, const char *name) {
  for (int i=1;i<=s->count;i++)
    if (!strcmp(s->rows[i].name,name)) return i;
  return 0;
}

static DeclList parse(Kernel *k, const char *bytes, size_t n, Origin origin) {
  TokenList tokens;
  DeclList list={0};
  if (!lex_source(&k->arena,k->file,bytes,n,&tokens,&k->diag) ||
      !parse_source(&k->arena,k->file,origin,&tokens,&list,&k->diag))
    longjmp(*k->abort,1);
  return list;
}

void validate_name(Store *s, const char *name) {
  Kernel *k=&s->k;
  size_t n=strlen(name);
  if (!n || n>63 || protected_name(name) || !strcmp(name,"_"))
    refuse(k,"REFUSE_NAME","need a non-reserved identifier of at most 63 bytes");
  TokenList tokens;
  if (!lex_source(&k->arena,"name",name,n,&tokens,&k->diag)) longjmp(*k->abort,1);
  if (tokens.count!=2 || tokens.items[0].kind!=TOK_IDENT || tokens.items[0].len!=n)
    refuse(k,"REFUSE_NAME","expected a single identifier");
  for (int j=1;j<=s->prelude;j++)
    if (!strcmp(s->rows[j].name,name)) refuse(k,"REFUSE_NAME","prelude binding");
}

void load_prelude(Store *s) {
  Kernel *k=&s->k;
  k->file="kernel/prelude.lang";
  DeclList list=parse(k,(const char *)domain_source,domain_source_len,ORIGIN_DOMAIN);
  char *source=allocate(k,65);
  if (!digest(domain_source,domain_source_len,source)) refuse(k,"IO","cannot hash prelude");
  if (list.count>=MAX_DECLS) invalid(s,"prelude too large");
  s->rows=allocate(k,(MAX_DECLS+1)*sizeof(Binding));
  s->order=allocate(k,(MAX_DECLS+1)*sizeof(int));
  k->defs=allocate(k,(MAX_DECLS+1)*sizeof(Definition));
  k->decls.items=allocate(k,(MAX_DECLS+1)*sizeof(Decl));
  memcpy(k->decls.items,list.items,list.count*sizeof(Decl));
  k->decls.count=k->prelude_count=list.count;
  for (;k->done<list.count;k->done++) {
    Decl *d=&k->decls.items[k->done];
    if (lookup_slot(s,d->name)) invalid(s,"duplicate prelude name");
    check_declaration(k,k->done);
    Binding *b=&s->rows[++s->count];
    b->name=d->name;
    b->source=source;
    b->line=d->line;
    b->col=d->col;
    b->end_line=d->end_line;
    b->end_col=d->end_col;
    b->slot=s->count;
    b->index=(int)k->done;
    b->scheduled=1;
    s->order[k->done]=b->slot;
    b->edges=allocate(k,MAX_DECLS+1);
    b->syntax=syntax_tree(s,d,b->edges);
    Judgement j=k->defs[k->done].value;
    b->type=encoded(s,j.ty);
    b->body=encoded(s,j.x);
    if (s->seq<0) write_object(s,b);
    else {
      b->public_type=expand(s,b->type,b->edges);
      b->hash=object_hash(s,expand(s,b->syntax,NULL),b->public_type,expand(s,b->body,b->edges));
    }
    expose_type(s,b);
  }
  s->prelude=s->count;
  k->file="store";
  k->name=NULL;
  k->site=NULL;
}

static const Term *decl_site(Kernel *k, const Decl *d) {
  if (d->body) return d->body;
  if (d->type) return d->type;
  Term *site=allocate(k,sizeof *site);
  site->line=d->line;
  site->col=d->col;
  return site;
}

static void role_options(Store *s, int argc, char **argv) {
  Kernel *k=&s->k;
  k->name=NULL;
  k->site=NULL;
  for (int i=0;i<argc;i++) {
    if (!strcmp(argv[i],"--entries") && argc==1) {
      for (int j=s->prelude+1;j<=s->count;j++) if (s->rows[j].input) s->rows[j].role=ENTRY;
      return;
    }
    int role=!strcmp(argv[i],"--test") ? TEST : !strcmp(argv[i],"--spec") ? SPEC : 0;
    if (!role || ++i==argc) {
      k->name=NULL;
      k->site=NULL;
      k->file="store";
      refuse(k,"USAGE","expected --entries or --test NAME or --spec NAME");
    }
    int slot=lookup_slot(s,argv[i]);
    k->name=argv[i];
    Binding *b=&s->rows[slot];
    k->site=b->input ? decl_site(k,b->input) : NULL;
    if (!b->input || b->role) refuse(k,"ROLE","need one new declaration per role");
    b->role=role;
  }
}

void read_submission(Store *s, const char *file, int add, int argc, char **argv) {
  Kernel *k=&s->k;
  k->file=file;
  char *buf=allocate(k,SOURCE_MAX_BYTES+1);
  FILE *f=fopen(file,"rb");
  if (!f) refuse(k,"IO","cannot open submission");
  size_t n=fread(buf,1,SOURCE_MAX_BYTES+1,f);
  int error=ferror(f);
  if (fclose(f) || error) refuse(k,"IO","cannot read submission");
  if (n>SOURCE_MAX_BYTES) refuse(k,"IO_SIZE","submission exceeds 1 MiB");
  if (memchr(buf,0,n)) refuse(k,"LEX_CHAR","embedded NUL");
  k->source=buf;
  k->source_len=n;
  s->submission=hash_bytes(s,buf);
  if (s->claim) prepare_claim(s,add);
  const char *source=hash_bytes(s,k->source);
  k->file=s->submission=source;
  DeclList list=parse(k,k->source,k->source_len,ORIGIN_PROGRAM);
  if (!list.count) refuse(k,"EMPTY","no definitions");
  if (list.count>MAX_DECLS) refuse(k,"CHECK_LIMIT","too many definitions");
  for (size_t i=0;i<list.count;i++) {
    Decl *d=&list.items[i];
    k->name=d->name;
    k->site=decl_site(k,d);
    validate_name(s,d->name);
    int slot=lookup_slot(s,d->name);
    if (slot && (add || s->rows[slot].input)) refuse(k,"DUPLICATE","name already exists");
    if (!slot && !add && !s->claim) refuse(k,"NOT_FOUND","update needs an existing name");
    if (slot && (s->rows[slot].role>=C_MEMBER)!=!!s->claim)
      refuse(k,"C_BOUND","replace a source-bound group only with c-update");
    if (!slot) {
      if (s->count>=MAX_DECLS) refuse(k,"CHECK_LIMIT","too many definitions");
      slot=++s->count;
    }
    Binding *b=&s->rows[slot];
    b->name=d->name;
    if (s->claim) b->role=!strcmp(d->name,s->claim->name) ? C_ROOT : C_MEMBER;
    b->input=d;
    b->source=source;
    b->line=d->line;
    b->col=d->col;
    b->end_line=d->end_line;
    b->end_col=d->end_col;
    b->annotated=d->type!=NULL;
    b->slot=slot;
    b->edges=allocate(k,MAX_DECLS+1);
  }
  role_options(s,argc,argv);
  for (size_t i=0;i<list.count;i++) {
    Decl *d=&list.items[i];
    Binding *b=&s->rows[lookup_slot(s,d->name)];
    k->name=b->name;
    k->site=decl_site(k,d);
    b->syntax=syntax_tree(s,d,b->edges);
    for (int j=s->prelude+1;j<=s->count;j++)
      if (b->edges[j] && s->rows[j].input &&
          (s->rows[j].role>=C_MEMBER)==(b->role>=C_MEMBER) && s->rows[j].input>=d)
        refuse(k,"REFUSE_REC","forward reference in submission");
  }
  if (s->claim) closed_claim(s);
}

void select_binding(Store *s, Binding *b) {
  Kernel *k=&s->k;
  k->name=b->name;
  k->file=b->source;
  if (b->input) {
    k->site=decl_site(k,b->input);
  } else {
    Term *site=allocate(k,sizeof *site);
    site->line=b->line;
    site->col=b->col;
    k->site=site;
  }
}

/* A changed interface requires explicit repair of the whole old closure,
   even when a submitted intermediate happens to hide the changed type.
   Queue each binding at most once per traversal. */
static void closure(Store *s, int first, int require) {
  int todo[MAX_DECLS], head=0, tail=0;
  todo[tail++]=first;
  while (head<tail) {
    int from=todo[head++];
    for (int i=s->prelude+1;i<=s->count;i++) {
      Binding *b=&s->rows[i];
      if (!b->old_edges || !b->old_edges[from]) continue;
      int *mark=require ? &b->required : &b->dirty;
      if (!*mark) {
        *mark=1;
        if (tail>=MAX_DECLS) invalid(s,"dependency traversal overflow");
        todo[tail++]=i;
      }
    }
  }
}

static void require_repair(Store *s, Binding *b) {
  select_binding(s,b);
  refuse(&s->k,"REPAIR_REQUIRED","an input type changed, submit this dependent too");
}

static void fresh(Store *s, Binding *b) {
  Kernel *k=&s->k;
  Trace trace={0};
  /* A closed C submission never reuses a partial member by substitution.
     Its complete checked evidence is sealed after verifying the goal. */
  if (b->role<C_MEMBER) k->trace=&trace;
  check_declaration(k,k->done);
  k->trace=NULL;
  s->typed++;
  for (Dependency *p=k->defs[k->done].deps;p;p=p->prev) {
    int kind=p->in_type ? TYPE_EDGE : VALUE_EDGE;
    if (!(b->edges[s->order[p->index]]&kind)) invalid(s,"omitted syntax reference");
  }
  Judgement j=k->defs[k->done].value;
  b->type=encoded(s,j.ty);
  b->body=encoded(s,j.x);
  if (b->role<C_MEMBER) b->evidence=save_trace(s,&trace,b);
}

/* Only classify ordinary products of binders and named type aliases.
   The M0 derivation checks the statement and its proof at all inputs.
   Classification never discharges a conversion. */
static int result_tag(Kernel *k, N *t) {
  while (t->tag==PI || t->tag==REF) {
    enter_kernel(k);
    if (t->tag==PI) t=t->a[2];
    else t=k->defs[t->val].value.x;
    leave_kernel(k);
  }
  return t->tag;
}

static void obligations(Store *s, Binding *b) {
  Kernel *k=&s->k;
  Judgement j=k->defs[k->done].value;
  int result=result_tag(k,j.ty);
  b->proof=result==PATH || result==SIG;
  if (b->proof) s->proofs++;
  if (b->role!=TEST && b->role!=SPEC) return;
  select_binding(s,b);
  if (b->role==SPEC && b->annotated && result==PATH) {
    s->specs++;
    return;
  }
  if (whnf(k,j.ty)->tag!=BIT)
    refuse(k,"ROLE_TYPE",b->role==TEST ? "expected a closed Bit observation" :
           "expected a closed Bit or an explicitly stated Path specification");
  N *value=whnf(k,j.x);
  if (value->tag!=DIGIT || value->val!=1)
    refuse(k,b->role==TEST ? "TEST_FAILED" : "SPEC_FAILED","expected b1");
  if (b->role==TEST) s->tests++;
  else s->specs++;
}

static void process(Store *s, Binding *b) {
  Kernel *k=&s->k;
  select_binding(s,b);
  if (b->required && !b->input) require_repair(s,b);
  b->index=(int)k->done;
  s->order[k->done]=b->slot;
  if (b->input) fresh(s,b);
  else {
    k->defs[k->done].name=b->name;
    k->defs[k->done].value.ty=decoded(s,b->type);
    k->defs[k->done].value.x=decoded(s,b->body);
    if (b->dirty) {
      if (b->role>=C_MEMBER) refuse(k,"C_BOUND","incomplete C replacement");
      b->edges=allocate(k,MAX_DECLS+1);
      for (int i=1;i<=s->count;i++)
        b->edges[i]=b->old_edges[i]&(TYPE_EDGE|VALUE_EDGE);
      reuse_trace(s,b);
      b->type=encoded(s,k->defs[k->done].value.ty);
      b->body=encoded(s,k->defs[k->done].value.x);
      s->reused++;
      s->rehashed++;
    }
  }
  if (b->dirty) {
    obligations(s,b);
    write_object(s,b);
    if (b->old_type && strcmp(b->old_type,b->public_type)) closure(s,b->slot,1);
    if (b->role<C_MEMBER) write_edition(s,b);
  }
  expose_type(s,b);
  b->scheduled=1;
  k->done++;
}

/* Kahn order also permits an update to use an existing, later slot.
   Explicit references in one submission still respect file order. */
static void schedule(Store *s) {
  Kernel *k=&s->k;
  int *remaining=allocate(k,(MAX_DECLS+1)*sizeof *remaining);
  for (int i=s->prelude+1;i<=s->count;i++) {
    Binding *b=&s->rows[i];
    for (int j=s->prelude+1;j<=s->count;j++) if (b->edges[j]) remaining[i]++;
  }
  int *plan=allocate(k,(MAX_DECLS+1)*sizeof *plan);
  for (int step=s->prelude;step<s->count;step++) {
    int slot=s->prelude+1;
    while (slot<=s->count && remaining[slot]) slot++;
    /* Match standalone proof order even when an edit adds new slots. */
    if (s->claim) {
      for (int i=s->prelude+1;i<=s->count;i++)
        if (!remaining[i] && s->rows[i].role>=C_MEMBER &&
            (s->rows[slot].role<C_MEMBER || s->rows[i].input<s->rows[slot].input)) slot=i;
    }
    if (slot>s->count) {
      for (int j=s->prelude+1;j<=s->count;j++) {
        if (remaining[j]>0 && s->rows[j].input) {
          select_binding(s,&s->rows[j]);
          refuse(k,"REFUSE_REC","dependency cycle");
        }
      }
      invalid(s,"cycle in saved graph");
    }
    remaining[slot]=-1;
    Binding *b=&s->rows[slot];
    plan[step]=slot;
    Decl *d=&k->decls.items[step];
    if (b->input) *d=*b->input;
    else {
      select_binding(s,b);
      d->name=b->name;
      d->body=k->site;
      d->type=b->annotated ? k->site : NULL;
    }
    for (int j=s->prelude+1;j<=s->count;j++)
      if (s->rows[j].edges[slot]) remaining[j]--;
  }
  k->decls.count=(size_t)s->count;
  for (int i=s->prelude;i<s->count;i++) {
    Binding *b=&s->rows[plan[i]];
    process(s,b);
    if (s->claim && b->role>=C_MEMBER &&
        (i+1==s->count || s->rows[plan[i+1]].role<C_MEMBER)) {
      certify(k,s->claim);
      /* The closed proof used its own names through certification.
         Expose the public bindings for checking its callers. */
      for (int j=s->prelude;j<=i;j++) {
        k->decls.items[j].name=s->rows[plan[j]].name;
        k->defs[j].name=k->decls.items[j].name;
      }
    }
  }
}

void restore_environment(Store *s) {
  schedule(s);
}

void check_changes(Store *s) {
  for (int i=s->prelude+1;i<=s->count;i++) {
    Binding *b=&s->rows[i];
    if (b->input && !b->dirty) {
      b->dirty=1;
      closure(s,i,0);
    }
  }
  schedule(s);
  unsigned char *selected=allocate(&s->k,MAX_DECLS+1);
  for (int i=s->prelude+1;i<=s->count;i++) {
    Binding *b=&s->rows[i];
    if (b->required && !b->input) require_repair(s,b);
    if (b->role==ENTRY) {
      selected[b->index]=1;
      s->entries++;
    }
  }
  if (s->entries) {
    s->k.file=s->submission ? s->submission : "store";
    s->k.name=NULL;
    s->k.site=NULL;
    s->k.entry_sources=allocate(&s->k,s->k.done*sizeof(const char *));
    for (int i=s->prelude+1;i<=s->count;i++)
      s->k.entry_sources[s->rows[i].index]=s->rows[i].source;
    check_entries(&s->k,selected);
    s->k.entry_sources=NULL;
  }
  s->k.file="store";
  s->k.name=NULL;
  s->k.site=NULL;
}

void signature_query(Store *s, const char *type) {
  Kernel *k=&s->k;
  restore_environment(s);
  k->file="signature";
  k->name=NULL;
  k->site=NULL;
  Text source={.s=s};
  put_text(&source,"def queryType : %s\n := _",type);
  if (source.len>SOURCE_MAX_BYTES) refuse(k,"IO_SIZE","signature exceeds 1 MiB");
  DeclList list=parse(k,source.str,source.len,ORIGIN_PROGRAM);
  if (list.count!=1 || !list.items[0].type || !list.items[0].body ||
      list.items[0].body->kind!=TERM_VAR || strcmp(list.items[0].body->name,"_"))
    refuse(k,"TYPE_MISMATCH","expected one type expression");
  int level;
  N *t=type_term(k,list.items[0].type,&level);
  const char *signature=expand(s,encoded(s,t),NULL);
  for (int i=1;i<=s->count;i++) {
    Binding *b=&s->rows[i];
    if (!strcmp(b->public_type,signature)) printf("%s %s\n",b->name,b->hash);
  }
}
