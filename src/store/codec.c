/* The private relocation stream uses stable binding numbers. Public
   objects contain only content hashes. Both use de Bruijn distance 0
   for the innermost binder. No pointer value or host layout is stored. */
#include <limits.h>
#include <stdarg.h>
#include <string.h>
#include "store/internal.h"

void invalid(Store *s, const char *reason) {
  refuse(&s->k,"STORE_INVALID",reason);
}

const char *copy_text(Store *s, const char *str) {
  size_t n=strlen(str)+1;
  return memcpy(allocate(&s->k,n),str,n);
}

void put_text(Text *b, const char *fmt, ...) {
  va_list args;
  va_start(args,fmt);
  size_t left=b->capacity-b->len;
  int size=vsnprintf(left ? b->str+b->len : NULL,left,fmt,args);
  va_end(args);
  if (size<0) refuse(&b->s->k,"IO","cannot encode store field");
  size_t need=b->len+(size_t)size+1;
  if (need>FIELD_CAP) refuse(&b->s->k,"CHECK_LIMIT","store field exceeds 4 MiB");
  if (need>b->capacity) {
    size_t cap=b->capacity ? b->capacity*2 : 64;
    while (cap<need) cap*=2;
    char *p=allocate(&b->s->k,cap);
    if (b->len) memcpy(p,b->str,b->len);
    b->str=p;
    b->capacity=cap;
    va_start(args,fmt);
    int written=vsnprintf(p+b->len,cap-b->len,fmt,args);
    va_end(args);
    if (written!=size) refuse(&b->s->k,"IO","inconsistent store encoding");
  }
  b->len=need-1;
}

const char *hash_bytes(Store *s, const char *str) {
  char *key=allocate(&s->k,65);
  if (!digest(str,strlen(str),key)) refuse(&s->k,"IO","cannot hash store data");
  return key;
}

int valid_key(const char *key) {
  return key && strlen(key)==64 && strspn(key,"0123456789abcdef")==64;
}

const char *object_hash(Store *s, const char *syntax, const char *type, const char *body) {
  static const char header[]="warrant-object-1 syntax-1 core-1 db0-1 sha256-1\n";
  size_t ls=strlen(syntax), lt=strlen(type), lb=strlen(body);
  char hs[32], ht[32], hb[32];
  int ns=snprintf(hs,sizeof hs,"%lu:",(unsigned long)ls);
  int nt=snprintf(ht,sizeof ht,"%lu:",(unsigned long)lt);
  int nb=snprintf(hb,sizeof hb,"%lu:",(unsigned long)lb);
  if (ns<=0 || nt<=0 || nb<=0 || (size_t)ns>=sizeof hs || (size_t)nt>=sizeof ht ||
      (size_t)nb>=sizeof hb) refuse(&s->k,"IO","cannot encode store field");
  size_t total=(sizeof header-1)+(size_t)ns+ls+(size_t)nt+lt+(size_t)nb+lb;
  char *buf=allocate(&s->k,total+1), *p=buf;
  memcpy(p,header,sizeof header-1); p+=sizeof header-1;
  memcpy(p,hs,(size_t)ns); p+=ns;
  memcpy(p,syntax,ls); p+=ls;
  memcpy(p,ht,(size_t)nt); p+=nt;
  memcpy(p,type,lt); p+=lt;
  memcpy(p,hb,(size_t)nb); p+=nb;
  memcpy(p,body,lb); p+=lb;
  *p='\0';
  char *key=allocate(&s->k,65);
  if (!digest(buf,total,key)) refuse(&s->k,"IO","cannot hash store data");
  return key;
}

typedef struct Scope Scope;
struct Scope { const char *name; Scope *up; };

static void syntax_node(Text *out, const Term *t, Scope *scope, unsigned char *edges, int kind) {
  Store *s=out->s;
  if (!t) { put_text(out,"_"); return; }
  enter_kernel(&s->k);
  switch (t->kind) {
  case TERM_VAR: {
    Scope *p=scope;
    unsigned distance=0;
    while (p && (!p->name || strcmp(t->name,p->name))) {
      p=p->up;
      distance++;
    }
    int slot;
    if (p) put_text(out,"$%u;",distance);
    else if ((slot=lookup_slot(s,t->name))!=0) {
      put_text(out,"@%d;",slot);
      edges[slot]|=kind;
    } else put_text(out,"'%s;",t->name);
    break;
  }
  case TERM_UNIV: case TERM_NAT:
    put_text(out,"%c%llu;",t->kind==TERM_UNIV?'U':'N',(unsigned long long)t->nat);
    break;
  case TERM_APP: case TERM_LAM: case TERM_PI: case TERM_SIGMA: {
    Scope inner={t->name,scope};
    put_text(out,"(%d ",(int)t->kind);
    syntax_node(out,t->left,scope,edges,kind);
    put_text(out," ");
    /* The last argument of dtable is a table code, never a reference. */
    const Term *f=t->left;
    if (t->kind==TERM_APP && f->kind==TERM_APP && f->left->kind==TERM_APP &&
        f->left->left->kind==TERM_VAR && !strcmp(f->left->left->name,"dtable") &&
        t->right->kind==TERM_VAR) put_text(out,"'%s;",t->right->name);
    else syntax_node(out,t->right,t->kind==TERM_APP ? scope : &inner,edges,kind);
    put_text(out,")");
    break;
  }
  }
  leave_kernel(&s->k);
}

const char *syntax_tree(Store *s, Decl *d, unsigned char *edges) {
  Text out={.s=s};
  syntax_node(&out,d->type,NULL,edges,TYPE_EDGE);
  put_text(&out," ");
  syntax_node(&out,d->body,NULL,edges,VALUE_EDGE);
  return out.str;
}

typedef struct {
  Store *s;
  const char *p;
  Binding *expose;
  int moved;
} Reader;

static void take(Reader *r, char c) {
  if (*r->p!=c) invalid(r->s,"malformed store field");
  r->p++;
}

static uint64_t decimal(Reader *r, char end) {
  uint64_t result=0;
  if (*r->p<'0' || *r->p>'9') invalid(r->s,"missing store number");
  while (*r->p>='0' && *r->p<='9') {
    unsigned digit=(unsigned)(*r->p++-'0');
    if (result>(UINT64_MAX-digit)/10) invalid(r->s,"oversized store number");
    result=10*result+digit;
  }
  take(r,end);
  return result;
}

static int small(Reader *r, char end, int max) {
  uint64_t n=decimal(r,end);
  if (n>(uint64_t)max) invalid(r->s,"store index out of range");
  return (int)n;
}

static int ref_slot(Reader *r) {
  take(r,'@');
  int slot=small(r,';',r->s->count);
  if (!slot) invalid(r->s,"missing reference target");
  return slot;
}

/* A reference inherited from a callee's interface records which
   occurrence supplied it. Omit that provenance from object bytes.
   A callee can switch between two identical aliases without changing
   its signature. They may cease to be identical on a future edit. */
static int inherited(Reader *r, int *position) {
  take(r,'~');
  int owner=small(r,':',r->s->count);
  if (!owner) invalid(r->s,"missing type provider");
  *position=small(r,';',FIELD_CAP);
  return owner;
}

const char *expand(Store *s, const char *str, unsigned char *edges) {
  if (!strpbrk(str,"@~")) return str;
  Text out={.s=s};
  Reader r={.s=s,.p=str};
  const char *next;
  while ((next=strpbrk(r.p,"@~"))) {
    put_text(&out,"%.*s",(int)(next-r.p),r.p);
    r.p=next;
    if (*r.p=='~') {
      int position;
      int owner=inherited(&r,&position);
      if (edges) edges[owner]|=CORE_EDGE;
    }
    int slot=ref_slot(&r);
    const char *key=s->rows[slot].hash;
    if (!valid_key(key)) invalid(s,"unresolved object reference");
    if (edges) edges[slot]|=CORE_EDGE;
    put_text(&out,"#%s",key);
  }
  put_text(&out,"%s",r.p);
  return out.str;
}

void print_expanded(Store *s, const char *str) {
  Reader r={.s=s,.p=str};
  const char *next;
  while ((next=strpbrk(r.p,"@~"))) {
    if (next>r.p) fwrite(r.p,1,(size_t)(next-r.p),stdout);
    r.p=next;
    if (*r.p=='~') {
      int position;
      (void)inherited(&r,&position);
    }
    int slot=ref_slot(&r);
    const char *key=s->rows[slot].hash;
    if (!valid_key(key)) invalid(s,"unresolved object reference");
    printf("#%s",key);
  }
  fputs(r.p,stdout);
}

static int binder(int tag) {
  return tag==PI || tag==LAM || tag==ABS || tag==SIG;
}

static const char *symbol(int tag) {
  return tag==AT ? "applyPath" : tag_name(tag);
}

static void encode_node(Text *out, N *x, Local *scope, unsigned char *edges) {
  Store *s=out->s;
  if (!x) { put_text(out,"_"); return; }
  enter_kernel(&s->k);
  if (x->tag<=DVAR) {
    unsigned n=0;
    while (scope && scope->var!=x) { scope=scope->prev; n++; }
    if (!scope) refuse(&s->k,"CHECK_INTERNAL","free variable in checked object");
    put_text(out,"$%u;",n);
  } else if (x->tag==REF) {
    if (x->val>=s->k.done) invalid(s,"reference outside checked prefix");
    if (x->external) put_text(out,"!");
    int has_origin=0;
    for (OriginRef *p=s->origins[x->id%1024];p;p=p->next)
      if (x==p->term) {
        put_text(out,"~%d:%d;",p->owner,p->position);
        if (edges) edges[p->owner]|=CORE_EDGE;
        has_origin=1;
        break;
      }
    int target=s->order[x->val];
    if (edges && !has_origin) edges[target]|=CORE_EDGE;
    put_text(out,"@%d;",target);
  } else if (x->tag==BIT || x->tag==NAT) put_text(out,"%s",symbol(x->tag));
  else {
    put_text(out,"(%s:%u:%llu:%d;",symbol(x->tag),x->external,
             (unsigned long long)x->val,x->count);
    if (binder(x->tag)) {
      Local here={NULL,x->a[1],x->a[0],scope};
      put_text(out,"%d; ",x->a[1]->tag);
      encode_node(out,x->a[0],scope,edges);
      put_text(out," ");
      encode_node(out,x->a[2],&here,edges);
    } else {
      for (int i=0;i<x->count;i++) {
        put_text(out," ");
        encode_node(out,x->a[i],scope,edges);
      }
    }
    put_text(out,")");
  }
  leave_kernel(&s->k);
}

const char *encoded(Store *s, N *term) {
  Text out={.s=s};
  encode_node(&out,term,NULL,NULL);
  return out.str;
}

static int arity_ok(int tag, int count) {
  switch (tag) {
  case UNIV: case INTERVAL: case SHAPE: case END: case TEND: case NUM:
  case DIGIT: case FIN_LIT: case BOTTOM: case TOP: case NO_ARMS: return count==0;
  case REV: case AXIS: case FIN: case P0: case P1: case D0: case D1: return count==1;
  case FST: case SND: case WIT: case PAY: return count==1 || count==2;
  case MEET: case JOIN: case TMEET: case TJOIN: case PROD: case PAIR: case PACK:
  case ADD: case MUL: case SUB: case LE: case EQ: case AND: case OR: case GLUE:
  case VIA: case UNGLUE: return count==2;
  case APP: return count==2 || count==3;
  case PI: case SIG: case LAM: case PATH: case ABS: case AT: case HCOMP:
  case TRANSP: case INTRO: case EDGE: case OBSERVE: return count==3;
  case ELIM: case ARM: return count==4;
  default: return 0;
  }
}

static int val_ok(int tag, uint64_t val) {
  switch (tag) {
  case NUM: case FIN_LIT: return 1;
  case UNIV: return val<=EXTERNAL;
  case SHAPE: return val==1;
  case END: case TEND: case DIGIT: case HCOMP: case TRANSP: return val<=1;
  case AXIS: return val<=3;
  default: return val==0;
  }
}

static int system_ok(const N *x, int need_via) {
  for (;x->tag==ARM;x=x->a[2])
    if (need_via && x->a[1]->tag!=VIA) return 0;
  return x->tag==NO_ARMS;
}

static int children_ok(const N *x) {
  switch (x->tag) {
  case AT: return x->a[2]->tag==PATH;
  case OBSERVE: return x->a[1]->tag==EDGE;
  case ARM: return x->a[2]->tag==ARM || x->a[2]->tag==NO_ARMS;
  case HCOMP: return x->a[1]->tag==ARM || x->a[1]->tag==NO_ARMS;
  case GLUE: return system_ok(x->a[1],1);
  case INTRO: return x->a[0]->tag==GLUE && (x->a[1]->tag==ARM || x->a[1]->tag==NO_ARMS);
  case UNGLUE: return x->a[0]->tag==GLUE;
  default: return 1;
  }
}

static int checked_index(Reader *r) {
  int slot=ref_slot(r);
  Binding *b=&r->s->rows[slot];
  if (!b->scheduled || (size_t)b->index>=r->s->k.done)
    invalid(r->s,"stored reference is not earlier");
  return b->index;
}

static N *decode_node(Reader *r, Local *scope, int optional) {
  Store *s=r->s;
  Kernel *k=&s->k;
  enter_kernel(k);
  N *x=NULL;
  if (optional && *r->p=='_') r->p++;
  else if (*r->p=='$') {
    r->p++;
    int n=small(r,';',MAX_DEPTH);
    while (scope && n--) scope=scope->prev;
    if (!scope) invalid(s,"free stored variable");
    x=scope->var;
  } else if (*r->p=='@' || *r->p=='!' || *r->p=='~') {
    int ext=*r->p=='!';
    if (ext) r->p++;
    int position=0;
    int owner=*r->p=='~' ? inherited(r,&position) : 0;
    if (owner && !r->expose) {
      int old_slot=ref_slot(r);
      Binding *provider=&s->rows[owner];
      if (!provider->scheduled || position>=provider->export_count)
        refuse(k,"REUSE_EVIDENCE","resubmit after a changed type provider");
      x=provider->exports[position];
      if (x->external!=(unsigned)ext) invalid(s,"different external classifier");
      if (s->order[x->val]!=old_slot) r->moved=1;
    } else {
      int index=checked_index(r);
      x=literal(k,REF,(uint64_t)index);
      x->external=(unsigned)ext;
    }
    if (r->expose) {
      Binding *b=r->expose;
      OriginRef **list=&s->origins[x->id%1024];
      OriginRef *ref=allocate(k,sizeof *ref);
      *ref=(OriginRef){x,b->slot,b->export_count,*list};
      *list=ref;
      b->exports[b->export_count++]=x;
    }
  } else if (!strncmp(r->p,"Nat",3) || !strncmp(r->p,"Bit",3)) {
    x=node(k,*r->p=='N' ? NAT : BIT,0);
    r->p+=3;
  } else {
    take(r,'(');
    const char *end=strchr(r->p,':');
    if (!end) invalid(s,"missing core tag");
    int tag;
    for (tag=UNIV;tag<TAG_COUNT;tag++)
      if (strlen(symbol(tag))==(size_t)(end-r->p) && !memcmp(symbol(tag),r->p,(size_t)(end-r->p))) break;
    r->p=end+1;
    int external=small(r,':',1);
    uint64_t val=decimal(r,':');
    int n=small(r,';',4);
    if (!arity_ok(tag,n) || !val_ok(tag,val)) invalid(s,"bad stored arity");
    x=reserve_node(k,tag,n);
    x->external=(unsigned)external;
    x->val=val;
    if (binder(tag)) {
      int sort=small(r,';',DVAR);
      take(r,' ');
      x->a[0]=decode_node(r,scope,0);
      x->a[1]=node(k,sort,0);
      Local here={NULL,x->a[1],x->a[0],scope};
      take(r,' ');
      x->a[2]=decode_node(r,&here,0);
    } else {
      for (int i=0;i<n;i++) {
        take(r,' ');
        x->a[i]=decode_node(r,scope,0);
      }
      if (!children_ok(x)) invalid(s,"bad stored operand");
    }
    take(r,')');
  }
  leave_kernel(k);
  return x;
}

N *decoded(Store *s, const char *str) {
  Reader r={.s=s,.p=str};
  N *x=decode_node(&r,NULL,0);
  if (*r.p) invalid(s,"extra bytes after store term");
  return x;
}

void expose_type(Store *s, Binding *b) {
  int count=0;
  for (const char *p=b->type;*p;p++) if (*p=='@') count++;
  if (!count) return;
  b->exports=allocate(&s->k,(size_t)count*sizeof(N *));
  Reader r={.s=s,.p=b->type,.expose=b};
  s->k.defs[b->index].value.ty=decode_node(&r,NULL,0);
  if (*r.p || b->export_count!=count) invalid(s,"incomplete type provenance");
}

/* Local sorts and the ambient face are sufficient to reconstruct the
   judgement. All type operands (including the comparison type) are
   already instantiated in this scope. The evaluator uses the locals
   only to locate the axes of path and directed variables. */
static void premise_text(Text *out, Premise *p, Binding *b) {
  Store *s=out->s;
  put_text(out,"%d;%s;%d;%d;%llu;%llu;%llu;",p->kind,p->code,
           p->site ? p->site->line : b->line,p->site ? p->site->col : b->col,
           (unsigned long long)p->ctx.face.zero,(unsigned long long)p->ctx.face.one,
           (unsigned long long)p->index);
  for (Local *l=p->ctx.locals;l;l=l->prev) put_text(out,"%d",l->var->tag);
  put_text(out,";");
  for (ReadRef *read=p->reads;read;read=read->next) {
    int target=s->order[read->index];
    put_text(out,"@%d;",target);
    b->edges[target]|=READ_EDGE;
  }
  put_text(out," ");
  encode_node(out,p->type,p->ctx.locals,b->edges);
  put_text(out," ");
  encode_node(out,p->a,p->ctx.locals,b->edges);
  put_text(out," ");
  encode_node(out,p->b,p->ctx.locals,b->edges);
  put_text(out,"\n");
}

const char *save_trace(Store *s, Trace *trace, Binding *b) {
  Text out={.s=s};
  int count=0;
  if (trace->active) invalid(s,"incomplete conversion evidence");
  for (Premise *p=trace->first;p;p=p->next) count++;
  put_text(&out,"checks-1 %d\n",count);
  for (Premise *p=trace->first;p;p=p->next) premise_text(&out,p,b);
  return out.str;
}

static Premise *next_premise(Reader *r, int *changed) {
  Store *s=r->s;
  Kernel *k=&s->k;
  Premise *p=allocate(k,sizeof *p);
  p->kind=small(r,';',INDEX_BOUND);
  const char *end=strchr(r->p,';');
  if (!end || end==r->p || end-r->p>63) invalid(s,"missing check code");
  char *code=allocate(k,(size_t)(end-r->p)+1);
  memcpy(code,r->p,(size_t)(end-r->p));
  p->code=code;
  r->p=end+1;
  Term *site=allocate(k,sizeof *site);
  site->line=small(r,';',INT_MAX);
  site->col=small(r,';',INT_MAX);
  p->site=site;
  p->ctx.face.zero=decimal(r,';');
  p->ctx.face.one=decimal(r,';');
  p->index=decimal(r,';');
  Local **tail=&p->ctx.locals;
  int depth=0;
  while (*r->p!=';') {
    int tag=*r->p++-'0';
    if (tag<VAR || tag>DVAR || ++depth>MAX_DEPTH) invalid(s,"bad saved context");
    if (tag==PVAR && ++p->ctx.paths>P_MAX) invalid(s,"bad path context");
    if (tag==DVAR && ++p->ctx.directed>D_MAX) invalid(s,"bad direction context");
    *tail=allocate(k,sizeof(Local));
    (*tail)->var=node(k,tag,0);
    tail=&(*tail)->prev;
  }
  take(r,';');
  uint64_t pmask=p->ctx.paths ? (UINT64_C(1)<<p->ctx.paths)-1 : 0;
  uint64_t dmask=p->ctx.directed ? (((UINT64_C(1)<<(2*p->ctx.directed))-1)<<P_MAX) : 0;
  if ((p->ctx.face.zero&p->ctx.face.one) || ((p->ctx.face.zero|p->ctx.face.one)&~(pmask|dmask)))
    invalid(s,"invalid saved face");
  ReadRef **next=&p->reads;
  while (*r->p=='@') {
    int index=checked_index(r);
    if (s->rows[s->order[index]].dirty) *changed=1;
    *next=allocate(k,sizeof(ReadRef));
    (*next)->index=(size_t)index;
    next=&(*next)->next;
  }
  take(r,' ');
  r->moved=0;
  p->type=decode_node(r,p->ctx.locals,1);
  take(r,' ');
  p->a=decode_node(r,p->ctx.locals,0);
  take(r,' ');
  p->b=decode_node(r,p->ctx.locals,p->kind>=WORD_BOUND);
  if (r->moved) *changed=1;
  take(r,'\n');
  return p;
}

void reuse_trace(Store *s, Binding *b) {
  Kernel *k=&s->k;
  Reader r={.s=s,.p=b->evidence};
  if (strncmp(r.p,"checks-1 ",9)) invalid(s,"missing check evidence");
  r.p+=9;
  int n=small(&r,'\n',CHECK_FUEL);
  Trace t={0};
  for (int i=0;i<n;i++) {
    int changed=0;
    Premise *p=next_premise(&r,&changed);
    if (!changed && !(b->proof && p->kind==CONVERT)) {
      if (t.last) t.last->next=p;
      else t.first=p;
      t.last=p;
      continue;
    }
    k->ctx=p->ctx;
    k->site=p->site;
    k->trace=&t;
    switch (p->kind) {
    case CONVERT: demand(k,p->type,p->a,p->b,p->code); break;
    case WORD_BOUND: (void)upper_bound(k,p->a); break;
    case INDEX_BOUND: check_index(k,p->a,p->index); break;
    case HEAD_FORM: case GLUE_FORM: {
      N *x=p->kind==HEAD_FORM ? whnf(k,p->a) : presentation(k,p->a);
      if (!same_structure(k,x,p->b))
        refuse(k,"REUSE_SHAPE","reduction changed the elaboration, resubmit this definition");
      break;
    }
    }
    k->trace=NULL;
    k->ctx=(Context){0};
    s->replayed++;
  }
  if (*r.p) invalid(s,"unexpected check evidence");
  b->evidence=save_trace(s,&t,b);
}
