/* Objects are immutable. A binding has a new edition when it is
   rechecked or rebased. Rename appends just one namespace change. */
#include <string.h>
#include "store/internal.h"

void write_object(Store *s, Binding *b) {
  const char *syntax=expand(s,b->syntax,NULL);
  b->public_type=expand(s,b->type,b->edges);
  const char *body=expand(s,b->body,b->edges);
  b->hash=object_hash(s,syntax,b->public_type,body);
  sqlite3_stmt *q=prepare(s,"SELECT syntax,type,body,born FROM objects WHERE hash=?");
  parameter(s,q,1,b->hash);
  if (row(s,q)) {
    if (strcmp(column(s,q,0),syntax) || strcmp(column(s,q,1),b->public_type) ||
        strcmp(column(s,q,2),body))
      refuse(&s->k,"HASH_COLLISION","stored object differs at matching hash");
    if (integer(s,q,3)>s->seq+1) invalid(s,"object birth sequence out of range");
    expect_done(s,q);
  } else {
    finish(s,q);
    q=prepare(s,"INSERT INTO objects VALUES(?,?,?,?,?)");
    parameter(s,q,1,b->hash);
    parameter(s,q,2,syntax);
    parameter(s,q,3,b->public_type);
    parameter(s,q,4,body);
    number(s,q,5,s->seq+1);
    expect_done(s,q);
  }
}

static const char *edition_seal(Store *s, Binding *b) {
  Text out={.s=s};
  put_text(&out,"edition-1 %d %d %s %s %d %d %d %d %d %d %d\n",
           b->slot,b->seq,b->hash,b->source,b->line,b->col,b->end_line,b->end_col,
           b->role,b->proof,b->annotated);
  put_text(&out,"%s %s %s %s\n",hash_bytes(s,b->syntax),hash_bytes(s,b->type),
           hash_bytes(s,b->body),hash_bytes(s,b->evidence));
  for (int i=1;i<=s->count;i++)
    if (b->edges[i]) put_text(&out,"%d:%d;",i,b->edges[i]);
  return hash_bytes(s,out.str);
}

static void set_binding(Store *s, Binding *b) {
  sqlite3_stmt *q=prepare(s,"INSERT INTO live VALUES(?,?,?,?) ON CONFLICT(slot) DO UPDATE SET "
    "name=excluded.name,edition=excluded.edition,seal=excluded.seal");
  number(s,q,1,b->slot);
  parameter(s,q,2,b->name);
  number(s,q,3,b->seq);
  parameter(s,q,4,b->seal);
  expect_done(s,q);
  q=prepare(s,"INSERT INTO history VALUES(?,?,?,?,?)");
  number(s,q,1,s->seq+1);
  number(s,q,2,b->slot);
  parameter(s,q,3,b->name);
  number(s,q,4,b->seq);
  parameter(s,q,5,b->seal);
  expect_done(s,q);
  s->bindings++;
}

void write_edition(Store *s, Binding *b) {
  b->seq=s->seq+1;
  b->seal=edition_seal(s,b);
  sqlite3_stmt *q=prepare(s,"INSERT INTO editions VALUES(?,?,?,?,?,?,?,?,?,?,?,?,?,?,?)");
  number(s,q,1,b->slot);
  number(s,q,2,b->seq);
  parameter(s,q,3,b->hash);
  parameter(s,q,4,b->source);
  number(s,q,5,b->line);
  number(s,q,6,b->col);
  number(s,q,7,b->end_line);
  number(s,q,8,b->end_col);
  number(s,q,9,b->role);
  number(s,q,10,b->proof);
  number(s,q,11,b->annotated);
  parameter(s,q,12,b->syntax);
  parameter(s,q,13,b->type);
  parameter(s,q,14,b->body);
  parameter(s,q,15,b->evidence);
  expect_done(s,q);
  q=prepare(s,"INSERT INTO edges VALUES(?,?,?,?)");
  for (int i=1;i<=s->count;i++) {
    if (!b->edges[i]) continue;
    number(s,q,1,b->slot);
    number(s,q,2,b->seq);
    number(s,q,3,i);
    number(s,q,4,b->edges[i]);
    if (row(s,q)) invalid(s,"edge insertion");
    sql_error(s,sqlite3_reset(q));
  }
  finish(s,q);
  set_binding(s,b);
}

static void check_absent_live(Store *s, const char *name, const char *why) {
  sqlite3_stmt *q=prepare(s,"SELECT h.name FROM history AS h WHERE h.slot="
              "(SELECT slot FROM history WHERE name=? ORDER BY seq DESC LIMIT 1)"
              " ORDER BY h.seq DESC LIMIT 1");
  parameter(s,q,1,name);
  if (row(s,q) && !strcmp(column(s,q,0),name)) invalid(s,why);
  finish(s,q);
}

void rename_binding(Store *s, const char *old, const char *name) {
  Kernel *k=&s->k;
  k->name=name;
  validate_name(s,name);
  sqlite3_stmt *q=prepare(s,"SELECT slot FROM live WHERE name=?");
  parameter(s,q,1,name);
  if (row(s,q)) refuse(k,"DUPLICATE","destination name already exists");
  finish(s,q);
  /* A vacant name may have belonged to a slot that has since moved.
     Verify both lookups without opening caller records or walking history. */
  check_absent_live(s,name,"missing live destination");
  q=prepare(s,"SELECT slot,edition,seal FROM live WHERE name=?");
  parameter(s,q,1,old);
  k->name=old;
  if (!row(s,q)) {
    finish(s,q);
    check_absent_live(s,old,"missing live source");
    refuse(k,"NOT_FOUND","no such binding");
  }
  Binding b={.name=name};
  b.slot=integer(s,q,0);
  b.seq=integer(s,q,1);
  b.seal=column(s,q,2);
  if (!valid_key(b.seal) || b.slot<=s->prelude || b.slot>MAX_DECLS || !b.seq || b.seq>s->seq)
    invalid(s,"invalid name index");
  expect_done(s,q);
  q=prepare(s,"SELECT name,edition,seal FROM history WHERE slot=? ORDER BY seq DESC LIMIT 1");
  number(s,q,1,b.slot);
  if (!row(s,q) || strcmp(column(s,q,0),old) || integer(s,q,1)!=b.seq ||
      strcmp(column(s,q,2),b.seal)) invalid(s,"name index disagrees with history");
  expect_done(s,q);
  set_binding(s,&b);
}

/* A root commits to the prior root and the sorted changes, including
   the source and evidence seals. Verify history before trusting a
   materialized index. Constant-size deltas keep rename off the graph. */
static const char *root_hash(Store *s, int seq, const char *parent, int load) {
  Text out={.s=s};
  put_text(&out,"warrant-root-1 %s %d %s\n",s->release,seq,parent);
  sqlite3_stmt *q=prepare(s,"SELECT slot,name,edition,seal FROM history WHERE seq=? ORDER BY slot");
  number(s,q,1,seq);
  unsigned n=0;
  while (row(s,q)) {
    int slot=integer(s,q,0), version=integer(s,q,2);
    const char *name=column(s,q,1), *seal=column(s,q,3);
    if (slot<=s->prelude || slot>MAX_DECLS || !version || version>seq ||
        !valid_key(seal) || !*name || strlen(name)>63) invalid(s,"invalid binding history");
    put_text(&out,"%d %lu:%s %d %s\n",slot,(unsigned long)strlen(name),name,version,seal);
    if (load) {
      Binding *b=&s->rows[slot];
      b->slot=slot;
      b->name=name;
      b->seq=version;
      b->seal=seal;
      if (slot>s->count) s->count=slot;
    }
    n++;
  }
  finish(s,q);
  if ((seq==0 && n) || (seq!=0 && !n) || (!load && n!=s->bindings))
    invalid(s,"incomplete root changes");
  return hash_bytes(s,out.str);
}

void publish(Store *s) {
  const char *next=root_hash(s,s->seq+1,s->seq<0 ? "-" : s->root,0);
  sqlite3_stmt *q=prepare(s,"INSERT INTO roots SELECT ?,?,? WHERE "
    "coalesce((SELECT hash FROM roots ORDER BY seq DESC LIMIT 1),'')=?");
  number(s,q,1,s->seq+1);
  parameter(s,q,2,next);
  parameter(s,q,3,s->release);
  parameter(s,q,4,s->root);
  expect_done(s,q);
  if (sqlite3_changes(s->db)!=1) refuse(&s->k,"STALE_ROOT","base changed");
  if (s->prepared) s->prepared(s->db);
  execute(s,"COMMIT");
  memcpy(s->root,next,65);
  s->seq++;
}

void load_edition(Store *s, Binding *b) {
  if (!b->slot) invalid(s,"gap in binding history");
  sqlite3_stmt *q=prepare(s,"SELECT hash,source,line,col,end_line,end_col,role,proof,annotated,"
                           "syntax,type,body,evidence FROM editions WHERE slot=? AND seq=?");
  number(s,q,1,b->slot);
  number(s,q,2,b->seq);
  if (!row(s,q)) invalid(s,"missing edition");
  b->hash=column(s,q,0);
  b->source=column(s,q,1);
  b->line=integer(s,q,2);
  b->col=integer(s,q,3);
  b->end_line=integer(s,q,4);
  b->end_col=integer(s,q,5);
  b->role=integer(s,q,6);
  b->proof=integer(s,q,7);
  b->annotated=integer(s,q,8);
  b->syntax=column(s,q,9);
  b->type=column(s,q,10);
  b->body=column(s,q,11);
  b->evidence=column(s,q,12);
  expect_done(s,q);
  if (!valid_key(b->hash) || !valid_key(b->source) || !b->line || !b->col ||
      b->role>C_ROOT || b->proof>1 || b->annotated>1 ||
      (b->role<C_MEMBER && strncmp(b->evidence,"checks-1 ",9)))
    invalid(s,"incomplete edition");
  if (b->role>=C_MEMBER) validate_claim_edition(s,b);
  b->edges=allocate(&s->k,MAX_DECLS+1);
  q=prepare(s,"SELECT target,kind FROM edges WHERE slot=? AND seq=?");
  number(s,q,1,b->slot);
  number(s,q,2,b->seq);
  while (row(s,q)) {
    int target=integer(s,q,0), kind=integer(s,q,1);
    if (target<1 || target>s->count || target==b->slot || !kind || kind>15)
      invalid(s,"invalid dependency index");
    b->edges[target]=(unsigned char)kind;
  }
  finish(s,q);
  if (strcmp(b->seal,edition_seal(s,b))) invalid(s,"incomplete derivation or dependency index");
  b->old_edges=b->edges;
}

static void validate_object(Store *s, Binding *b) {
  sqlite3_stmt *q=prepare(s,"SELECT syntax,type,body FROM objects WHERE hash=? AND born<=?");
  parameter(s,q,1,b->hash);
  number(s,q,2,b->seq);
  if (!row(s,q)) invalid(s,"record missing at checked root");
  const char *syntax=column(s,q,0), *type=column(s,q,1), *body=column(s,q,2);
  unsigned char syn_seen[MAX_DECLS+1]={0}, core_seen[MAX_DECLS+1]={0};
  if (strcmp(syntax,expand(s,b->syntax,syn_seen)) ||
      strcmp(type,expand(s,b->type,core_seen)) ||
      strcmp(body,expand(s,b->body,core_seen)) ||
      strcmp(b->hash,object_hash(s,syntax,type,body)))
    invalid(s,"object, relocation or digest differs");
  for (int j=1;j<=s->count;j++) {
    if ((syn_seen[j] && !(b->edges[j]&(TYPE_EDGE|VALUE_EDGE))) ||
        (core_seen[j] && !(b->edges[j]&CORE_EDGE)))
      invalid(s,"missing dependency edge");
  }
  b->public_type=type;
  b->old_type=type;
  expect_done(s,q);
}

static void validate_live(Store *s) {
  sqlite3_stmt *q=prepare(s,"SELECT slot,name,edition,seal FROM live ORDER BY slot");
  int slot=s->prelude;
  while (row(s,q)) {
    if (++slot>s->count || slot!=integer(s,q,0)) invalid(s,"invalid live index");
    Binding *b=&s->rows[slot];
    if (!b->slot || !b->name || !b->seal || strcmp(b->name,column(s,q,1)) || b->seq!=integer(s,q,2) ||
        strcmp(b->seal,column(s,q,3))) invalid(s,"name index disagrees with history");
  }
  finish(s,q);
  if (slot!=s->count) invalid(s,"incomplete name index");
}

void load_root(Store *s, const char *root) {
  int current=s->seq;
  sqlite3_stmt *q=prepare(s,"SELECT seq FROM roots WHERE hash=?");
  parameter(s,q,1,root);
  if (!row(s,q)) refuse(&s->k,"NOT_FOUND","unknown checked root");
  s->seq=integer(s,q,0);
  if (s->seq>HISTORY_CAP) invalid(s,"history limit");
  expect_done(s,q);
  q=prepare(s,"SELECT seq,hash,release FROM roots WHERE seq<=? ORDER BY seq");
  number(s,q,1,s->seq);
  const char *parent="-";
  for (int i=0;i<=s->seq;i++) {
    if (!row(s,q) || integer(s,q,0)!=i || strcmp(column(s,q,2),s->release))
      invalid(s,"missing or stale history");
    const char *key=column(s,q,1);
    if (strcmp(key,root_hash(s,i,parent,1))) invalid(s,"history digest differs");
    parent=key;
  }
  expect_done(s,q);
  if (strcmp(root,parent)) invalid(s,"wrong checked root");
  if (current==s->seq) validate_live(s);
  for (int i=s->prelude+1;i<=s->count;i++) {
    load_edition(s,&s->rows[i]);
  }
  for (int i=1;i<=s->count;i++) validate_object(s,&s->rows[i]);
  check_claims(s);
}
