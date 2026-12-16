/* A C submission is a closed group. Every member is checked in this
   transaction, including the supplied goal and every order proof.
   Ordinary definitions may use it, never the reverse. */
#include <string.h>
#include "store/internal.h"
#include "flow/flow.h"
#include "mem/mem.h"
#include "trace/trace.h"
#include "c11/c11.h"

#define LABEL "m1-member-1 "

static int valid_member_name(Store *s, const char *name, size_t n) {
  if (!n || n>63 || !strcmp(name,"_") || protected_name(name)) return 0;
  static const char *const kw[]={"def","rec","fun","family","axiom","Type","Sigma"};
  for (size_t i=0;i<sizeof kw/sizeof *kw;i++) if (!strcmp(name,kw[i])) return 0;
  char c=name[0];
  if (!((c>='a' && c<='z') || (c>='A' && c<='Z') || c=='_')) return 0;
  for (size_t i=1;i<n;i++) {
    c=name[i];
    if (!((c>='a' && c<='z') || (c>='A' && c<='Z') ||
          (c>='0' && c<='9') || c=='_' || c=='\'')) return 0;
  }
  for (int j=1;j<=s->prelude;j++) if (!strcmp(s->rows[j].name,name)) return 0;
  return 1;
}

static const char *member(Store *s, Binding *b) {
  const char *start=b->evidence, *end=strchr(start,'\n');
  if (!end || strncmp(start,LABEL,sizeof LABEL-1) ||
      (size_t)(end-start)<=sizeof LABEL-1 || (size_t)(end-start)>sizeof LABEL-1+63)
    invalid(s,"missing C member label");
  if (b->role!=C_ROOT && end[1]) invalid(s,"unexpected C member payload");
  start+=sizeof LABEL-1;
  size_t n=(size_t)(end-start);
  char *name=allocate(&s->k,n+1);
  memcpy(name,start,n);
  name[n]=0;
  if (!valid_member_name(s,name,n)) invalid(s,"invalid C member label");
  return name;
}

static int hex64(const char *p) {
  for (int i=0;i<64;i++) {
    char c=p[i];
    if (!((c>='0' && c<='9') || (c>='a' && c<='f'))) return 0;
  }
  return 1;
}

static int expect_hash_line(const char **p, const char *prefix) {
  size_t n=strlen(prefix);
  if (strncmp(*p,prefix,n) || !hex64(*p+n) || (*p)[n+64]!='\n') return 0;
  *p+=n+65;
  return 1;
}

const char *claim_record(Store *s, Binding *b) {
  if (b->role!=C_ROOT) refuse(&s->k,"ROLE","expected the checked C claim");
  const char *label=member(s,b);
  const char *rec=strchr(b->evidence,'\n')+1, *p=rec;
  size_t lname=strlen(label), rlen=strlen(rec);
  int cf=!strncmp(p,"warrant-cf 1\n",13);
  int mm=!strncmp(p,"warrant-mm 1\n",13);
  int tr=!strncmp(p,"warrant-tr 1\n",13);
  int c7=!strncmp(p,"warrant-c7 1\n",13);
  if (!c7 && !tr && !mm && !cf && strncmp(p,"warrant-m1 1\n",13))
    invalid(s,"incomplete C record");
  p+=13;
  if (!expect_hash_line(&p,"source ")) invalid(s,"incomplete C record");
  if (strncmp(p,"statement ",10) || strncmp(p+10,label,lname) || p[10+lname]!=' ' ||
      !hex64(p+11+lname) || p[11+lname+64]!='\n')
    invalid(s,"incomplete C record");
  p+=11+lname+65;
  if (!expect_hash_line(&p,"checker ")) invalid(s,"incomplete C record");
  if (strncmp(p,"inputs ",7) || strncmp(p+7,s->release,64) || p[7+64]!='\n')
    invalid(s,"incomplete C record");
  p+=7+65;
  if (!expect_hash_line(&p,"rules ") || !expect_hash_line(&p,"prelude ") ||
      !expect_hash_line(&p,"profile darwin-arm64-c11 "))
    invalid(s,"incomplete C record");
  if (cf || mm || tr || c7) {
    if (!strncmp(p,"annotations none\n",17)) p+=17;
    else if (!expect_hash_line(&p,"annotations ")) invalid(s,"incomplete C record");
  }
  if (strncmp(p,"limits ",7)) invalid(s,"incomplete C record");
  const char *nl=strchr(p,'\n');
  if (!nl) invalid(s,"incomplete C record");
  p=nl+1;
  if (strncmp(p,"submission ",11)) invalid(s,"incomplete C record");
  p+=11;
  for (int i=0;i<5;i++) {
    if (!hex64(p) || p[64]!=(i<4 ? ' ' : '\n')) invalid(s,"incomplete C record");
    p+=65;
  }
  if (!expect_hash_line(&p,c7 ? "assumptions closed-C7 " :
                       tr ? "assumptions closed-TR " : mm ? "assumptions closed-MM " :
                       cf ? "assumptions closed-CF " : "assumptions closed-M1 ") ||
      !expect_hash_line(&p,"theorem ") || !expect_hash_line(&p,"proof ") ||
      !expect_hash_line(&p,"dependencies "))
    invalid(s,"incomplete C record");
  if (rlen<5 || strcmp(rec+rlen-5,"\nend\n") || strcmp(b->source,hash_bytes(s,rec)))
    invalid(s,"incomplete C record");
  return rec;
}

void validate_claim_edition(Store *s, Binding *b) {
  if (b->role==C_ROOT) claim_record(s,b);
  else member(s,b);
}

/* The checked source has fixed internal names. Restore them only during
   resolution, retaining the public bindings even across a rename. */
void prepare_claim(Store *s, int add) {
  Kernel *k=&s->k;
  preflight(k,s->claim);
  if (s->claim->c11) c11_import(k,s->claim);
  else if (s->claim->trace) trace_import(k,s->claim);
  else if (s->claim->memory) mem_import(k,s->claim);
  else if (s->claim->flow) flow_import(k,s->claim);
  else c_import(k,s->claim);
  if (s->claim->counterexample) refuse(k,"C_CLAIM","a refutation cannot be published");
  if (add) {
    for (int i=s->prelude+1;i<=s->count;i++)
      if (s->rows[i].role==C_ROOT)
        refuse(k,"C_BOUND","this database already has a C submission");
    return;
  }
  int root=0;
  for (int i=s->prelude+1;i<=s->count;i++) {
    Binding *b=&s->rows[i];
    if (b->role<C_MEMBER) continue;
    b->display=b->name;
    b->name=member(s,b);
    if (b->role==C_ROOT) {
      if (root || strcmp(b->name,s->claim->name)) {
        select_binding(s,b);
        refuse(k,"C_CLAIM","replacement must retain the named obligation");
      }
      root=i;
    }
  }
  if (!root) refuse(k,"NOT_FOUND","no existing C claim");
  for (int i=s->prelude+1;i<=s->count;i++)
    if (lookup_slot(s,s->rows[i].name)!=i) {
      select_binding(s,&s->rows[i]);
      refuse(k,"DUPLICATE","internal C name collides after rename");
    }
}

void closed_claim(Store *s) {
  for (int i=s->prelude+1;i<=s->count;i++) {
    Binding *b=&s->rows[i];
    if (b->role<C_MEMBER) continue;
    select_binding(s,b);
    if (!b->input) refuse(&s->k,"REPAIR_REQUIRED","missing member of the C submission");
    for (int j=s->prelude+1;j<=s->count;j++)
      if (b->edges[j] && !s->rows[j].input)
        refuse(&s->k,"C_CLAIM","C proof depends on an external binding");
  }
  /* Check public-name uniqueness before restoring display names so any
     failure still resolves to the colliding slot in fault diagnostics. */
  for (int i=s->prelude+1;i<=s->count;i++) {
    const char *pub=s->rows[i].display ? s->rows[i].display : s->rows[i].name;
    for (int j=1;j<i;j++) {
      const char *other=s->rows[j].display ? s->rows[j].display : s->rows[j].name;
      if (!strcmp(pub,other)) {
        select_binding(s,&s->rows[i]);
        refuse(&s->k,"DUPLICATE","new C member collides with a public name");
      }
    }
  }
  /* Its edges now refer to slots. The independent repair file must
     resolve the public names, even when a member has been renamed. */
  for (int i=s->prelude+1;i<=s->count;i++) {
    Binding *b=&s->rows[i];
    if (b->role>=C_MEMBER && b->display) b->name=b->display;
  }
}

void seal_claim(Store *s) {
  Replay *r=s->claim;
  if (!r->saved) invalid(s,"no checked C record");
  const char *source=hash_bytes(s,r->saved);
  for (int i=s->prelude+1;i<=s->count;i++) {
    Binding *b=&s->rows[i];
    if (b->role<C_MEMBER) continue;
    Text out={.s=s};
    put_text(&out,LABEL "%s\n%s",b->input->name,b->role==C_ROOT ? r->saved : "");
    b->evidence=out.str;
    b->source=source;
    write_edition(s,b);
  }
}

void check_claims(Store *s) {
  int root=0, seen=0;
  const char **labels=allocate(&s->k,(size_t)(s->count+1)*sizeof *labels);
  for (int i=s->prelude+1;i<=s->count;i++) {
    Binding *b=&s->rows[i];
    if (b->role==C_ROOT) {
      if (root) invalid(s,"ambiguous C root");
      root=i;
    }
  }
  for (int i=s->prelude+1;i<=s->count;i++) {
    Binding *b=&s->rows[i];
    if (b->role<C_MEMBER) continue;
    if (!root || strcmp(s->rows[root].source,b->source)) invalid(s,"detached C member");
    const char *label=member(s,b);
    for (int k=0;k<seen;k++)
      if (!strcmp(labels[k],label)) invalid(s,"duplicate C member label");
    labels[seen++]=label;
    for (int j=s->prelude+1;j<=s->count;j++)
      if (b->edges[j] && s->rows[j].role<C_MEMBER) invalid(s,"open C group");
  }
}
