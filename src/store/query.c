#include <string.h>
#include "store/internal.h"

static void missing(Store *s) {
  refuse(&s->k,"NOT_FOUND","no such record at this root");
}

static void record(Store *s, const char *key) {
  int known=0, max_born=0;
  for (int i=1;i<=s->count;i++)
    if (!strcmp(s->rows[i].hash,key)) {
      known=1;
      max_born=s->rows[i].seq;
      break;
    }
  if (!known) {
    sqlite3_stmt *q=prepare(s,"SELECT h.slot,h.edition,h.seal FROM history h "
                "JOIN editions e ON h.slot=e.slot AND h.edition=e.seq "
                "WHERE h.seq<=? AND e.hash=? ORDER BY h.seq LIMIT 1");
    number(s,q,1,s->seq);
    parameter(s,q,2,key);
    if (row(s,q)) {
      Binding tmp={.slot=integer(s,q,0),.seq=integer(s,q,1),.seal=column(s,q,2)};
      finish(s,q);
      load_edition(s,&tmp);
      if (strcmp(tmp.hash,key)) invalid(s,"edition hash differs");
      known=1;
      max_born=tmp.seq;
    } else finish(s,q);
  }
  if (!known) missing(s);
  sqlite3_stmt *q=prepare(s,"SELECT syntax,type,body,born FROM objects WHERE hash=?");
  parameter(s,q,1,key);
  if (!row(s,q)) invalid(s,"record missing at checked root");
  const char *syntax=column(s,q,0), *type=column(s,q,1), *body=column(s,q,2);
  int born=integer(s,q,3);
  if (born>max_born) invalid(s,"object birth sequence out of range");
  if (strcmp(key,object_hash(s,syntax,type,body))) invalid(s,"record digest differs");
  expect_done(s,q);
  printf("hash %s\ntype %s\nsyntax %s\nbody %s\n",key,type,syntax,body);
}

static void fault(Store *s, const char *key) {
  sqlite3_stmt *q=prepare(s,"SELECT detail FROM faults WHERE root=? AND key=?");
  parameter(s,q,1,s->target);
  parameter(s,q,2,key);
  if (!row(s,q)) missing(s);
  const char *detail=column(s,q,0);
  if (strcmp(key,hash_bytes(s,detail))) invalid(s,"diagnostic digest differs");
  expect_done(s,q);
  fputs(detail,stdout);
}

static void name_row(Binding *b) {
  printf("%s %s\n",b->name,b->hash);
}

static void evidence(Store *s, Binding *b) {
  static const char *const role[]={"definition","test","spec","entry","c-member","c-root"};
  if (b->slot<=s->prelude)
    printf("%s %s role=prelude source=%s span=%d:%d-%d:%d release=%s\n",
           b->name,b->hash,b->source,b->line,b->col,b->end_line,b->end_col,s->release);
  else
    printf("%s %s role=%s proof=%d source=%s span=%d:%d-%d:%d seal=%s\n",
           b->name,b->hash,role[b->role],b->proof,b->source,b->line,b->col,
           b->end_line,b->end_col,b->seal);
  for (int i=1;i<=s->count;i++) {
    unsigned flags=b->edges[i];
    Binding *dep=&s->rows[i];
    if (flags&TYPE_EDGE) printf("type %s %s\n",dep->name,dep->hash);
    if (flags&VALUE_EDGE) printf("value %s %s\n",dep->name,dep->hash);
    if (flags&CORE_EDGE) printf("core %s %s\n",dep->name,dep->hash);
    if (flags&READ_EDGE) printf("unfold %s %s\n",dep->name,dep->hash);
  }
  if (b->role>=C_MEMBER) printf("C record %s\n",b->source);
  else if (b->slot>s->prelude) print_expanded(s,b->evidence);
}

static void reverse(Store *s, int slot, int transitive) {
  int *queue=allocate(&s->k,(MAX_DECLS+1)*sizeof(int));
  unsigned char *seen=allocate(&s->k,MAX_DECLS+1);
  int n=1;
  seen[slot]=1;
  queue[0]=slot;
  for (int i=0;i<n;i++) {
    for (int j=1;j<=s->count;j++) {
      unsigned edge=s->rows[j].edges[queue[i]];
      if (!seen[j] && (transitive ? edge : edge&(TYPE_EDGE|VALUE_EDGE))) {
        seen[j]=1;
        queue[n++]=j;
      }
    }
    if (!transitive) break;
  }
  for (int j=1;j<=s->count;j++)
    if (j!=slot && seen[j]) name_row(&s->rows[j]);
}

void serve_query(Store *s, const char *form, const char *arg) {
  if (!strcmp(form,"dump")) {
    printf("root %s release %s\n",s->target,s->release);
    for (int i=s->prelude+1;i<=s->count;i++) {
      Binding *b=&s->rows[i];
      name_row(b);
      printf("type %s\n",b->public_type);
      evidence(s,b);
    }
  } else if (!strcmp(form,"hash")) record(s,arg);
  else if (!strcmp(form,"c-record")) {
    int slot=lookup_slot(s,arg);
    if (!slot) missing(s);
    fputs(claim_record(s,&s->rows[slot]),stdout);
  }
  else if (!strcmp(form,"signature")) signature_query(s,arg);
  else if (!strcmp(form,"obligation")) fault(s,arg);
  else {
    int is_name=!strcmp(form,"name"), is_type=!strcmp(form,"type");
    int is_evidence=!strcmp(form,"evidence"), is_refs=!strcmp(form,"refs");
    int is_callers=!strcmp(form,"callers"), is_dependents=!strcmp(form,"dependents");
    if (!is_name && !is_type && !is_evidence && !is_refs && !is_callers && !is_dependents)
      refuse(&s->k,"USAGE","unknown query");
    int slot=lookup_slot(s,arg);
    if (!slot) missing(s);
    Binding *b=&s->rows[slot];
    if (is_name) puts(b->hash);
    else if (is_type) puts(b->public_type);
    else if (is_evidence) evidence(s,b);
    else if (is_refs) {
      for (int i=1;i<=s->count;i++)
        if (b->edges[i]&(TYPE_EDGE|VALUE_EDGE)) name_row(&s->rows[i]);
    } else if (is_callers) reverse(s,slot,0);
    else reverse(s,slot,1);
  }
}
