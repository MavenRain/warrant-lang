/* One connection per command. The pinned SQLite uses THREADSAFE=0.
   Readers hold a read transaction and writers take the reserved slot
   before comparing the caller's base with the committed tip. */
#define _DARWIN_C_SOURCE
#define _POSIX_C_SOURCE 200809L
#include <errno.h>
#include <fcntl.h>
#include <limits.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>
#include "store/internal.h"

static const char schema[]=
  "PRAGMA application_id=1465013043;PRAGMA user_version=1;"
  "CREATE TABLE roots(seq INTEGER PRIMARY KEY,hash TEXT UNIQUE NOT NULL,release TEXT NOT NULL) STRICT;"
  "CREATE TABLE objects(hash TEXT PRIMARY KEY,syntax TEXT NOT NULL,type TEXT NOT NULL,"
  " body TEXT NOT NULL,born INTEGER NOT NULL) STRICT;"
  "CREATE TABLE editions(slot INTEGER,seq INTEGER,hash TEXT NOT NULL REFERENCES objects,"
  " source TEXT NOT NULL,line INTEGER,col INTEGER,end_line INTEGER,end_col INTEGER,"
  " role INTEGER,proof INTEGER,annotated INTEGER,syntax TEXT,type TEXT,body TEXT,evidence TEXT,"
  " PRIMARY KEY(slot,seq)) STRICT;"
  "CREATE TABLE edges(slot INTEGER,seq INTEGER,target INTEGER,kind INTEGER,"
  " PRIMARY KEY(slot,seq,target),FOREIGN KEY(slot,seq) REFERENCES editions) STRICT;"
  "CREATE INDEX reverse_refs ON edges(target,slot,seq);"
  "CREATE TABLE history(seq INTEGER,slot INTEGER,name TEXT NOT NULL,edition INTEGER,"
  " seal TEXT NOT NULL,PRIMARY KEY(seq,slot),FOREIGN KEY(slot,edition) REFERENCES editions) STRICT;"
  "CREATE INDEX slot_history ON history(slot,seq);"
  "CREATE INDEX name_history ON history(name,seq);"
  "CREATE TABLE live(slot INTEGER PRIMARY KEY,name TEXT UNIQUE NOT NULL,edition INTEGER,"
  " seal TEXT NOT NULL,FOREIGN KEY(slot,edition) REFERENCES editions) STRICT;"
  "CREATE INDEX by_type ON objects(type);"
  /* Refusals can be queried without placing candidates in the checked history. */
  "CREATE TABLE faults(key TEXT PRIMARY KEY,root TEXT NOT NULL REFERENCES roots(hash),"
  " detail TEXT NOT NULL) STRICT;";

void sql_error(Store *s, int rc) {
  if (rc==SQLITE_OK) return;
  if (rc==SQLITE_BUSY || rc==SQLITE_LOCKED)
    refuse(&s->k,"BUSY","another process owns the write transaction");
  if (rc==SQLITE_CORRUPT || rc==SQLITE_NOTADB || rc==SQLITE_SCHEMA ||
      rc==SQLITE_CONSTRAINT || rc==SQLITE_ERROR)
    invalid(s,sqlite3_errmsg(s->db));
  refuse(&s->k,"IO",sqlite3_errstr(rc));
}

void execute(Store *s, const char *sql) {
  sql_error(s,sqlite3_exec(s->db,sql,NULL,NULL,NULL));
}

sqlite3_stmt *prepare(Store *s, const char *sql) {
  sqlite3_stmt *q=NULL;
  sql_error(s,sqlite3_prepare_v2(s->db,sql,-1,&q,NULL));
  return q;
}

void parameter(Store *s, sqlite3_stmt *q, int col, const char *value) {
  sql_error(s,sqlite3_bind_text(q,col,value,-1,SQLITE_TRANSIENT));
}

void number(Store *s, sqlite3_stmt *q, int col, int value) {
  sql_error(s,sqlite3_bind_int(q,col,value));
}

int row(Store *s, sqlite3_stmt *q) {
  int rc=sqlite3_step(q);
  if (rc==SQLITE_ROW) return 1;
  if (rc!=SQLITE_DONE) sql_error(s,rc);
  return 0;
}

void finish(Store *s, sqlite3_stmt *q) {
  sql_error(s,sqlite3_finalize(q));
}

void expect_done(Store *s, sqlite3_stmt *q) {
  if (row(s,q)) invalid(s,"unexpected row");
  finish(s,q);
}

const char *column(Store *s, sqlite3_stmt *q, int col) {
  if (sqlite3_column_type(q,col)!=SQLITE_TEXT) invalid(s,"expected text");
  const char *p=(const char *)sqlite3_column_text(q,col);
  if (!p) refuse(&s->k,"IO","cannot read database text");
  int n=sqlite3_column_bytes(q,col);
  if (n>=FIELD_CAP || memchr(p,0,(size_t)n)) invalid(s,"invalid text field");
  return copy_text(s,p);
}

int integer(Store *s, sqlite3_stmt *q, int col) {
  sqlite3_int64 n=sqlite3_column_int64(q,col);
  if (sqlite3_column_type(q,col)!=SQLITE_INTEGER || n<0 || n>INT_MAX)
    invalid(s,"invalid nonnegative database integer");
  return (int)n;
}

static void pragma_is(Store *s, const char *sql, const char *value) {
  sqlite3_stmt *q=prepare(s,sql);
  if (!row(s,q) || strcmp(column(s,q,0),value)) invalid(s,"unexpected SQLite mode");
  expect_done(s,q);
}

static void schema_version(Store *s) {
  sqlite3_stmt *q=prepare(s,"SELECT application_id,user_version FROM pragma_application_id,pragma_user_version");
  if (!row(s,q) || integer(s,q,0)!=1465013043 || integer(s,q,1)!=1)
    invalid(s,"not a warrant store version 1");
  expect_done(s,q);
}

static void absent(Store *s, const char *path) {
  struct stat status;
  if (!lstat(path,&status))
    refuse(&s->k,"EXISTS","need an unused database path and sidecars");
  if (errno!=ENOENT)
    refuse(&s->k,"IO","cannot inspect database path");
}

static void unused_destination(Store *s, const char *file) {
  absent(s,file);
  const char *suffix[]={"-wal","-shm","-journal"};
  for (int i=0;i<3;i++) {
    Text name={.s=s};
    put_text(&name,"%s%s",file,suffix[i]);
    absent(s,name.str);
  }
}

void open_store(Store *s, int create) {
  if (sqlite3_libversion_number()!=3054001 || sqlite3_threadsafe()!=0 ||
      strcmp(sqlite3_sourceid(),SQLITE_SOURCE_ID))
    invalid(s,"unexpected SQLite library");
  if (create) {
    unused_destination(s,s->path);
    Text tmp={.s=s};
    put_text(&tmp,"%s.XXXXXX",s->path);
    int fd=mkstemp(tmp.str);
    if (fd<0) refuse(&s->k,"IO","cannot create a new database");
    s->temp=tmp.str;
    if (close(fd)) refuse(&s->k,"IO","cannot close empty database");
  }
  int flags=s->write ? SQLITE_OPEN_READWRITE : SQLITE_OPEN_READONLY;
  const char *target=create ? s->temp : s->path;
  sql_error(s,sqlite3_open_v2(target,&s->db,flags|SQLITE_OPEN_NOFOLLOW,NULL));
  sqlite3_limit(s->db,SQLITE_LIMIT_LENGTH,32*1024*1024);
  sql_error(s,sqlite3_db_config(s->db,SQLITE_DBCONFIG_DEFENSIVE,1,NULL));
  execute(s,"PRAGMA trusted_schema=OFF;PRAGMA foreign_keys=ON");
  if (!create) schema_version(s);
  if (s->write) {
    pragma_is(s,"PRAGMA journal_mode=WAL","wal");
    execute(s,"PRAGMA synchronous=FULL;PRAGMA wal_autocheckpoint=0;BEGIN IMMEDIATE");
  } else execute(s,"BEGIN");
  if (create) {
    execute(s,schema);
    s->seq=-1;
    return;
  }
  sqlite3_stmt *q=prepare(s,"SELECT seq,hash,release FROM roots ORDER BY seq DESC LIMIT 1");
  if (!row(s,q)) invalid(s,"missing checked root");
  s->seq=integer(s,q,0);
  const char *key=column(s,q,1);
  if (!valid_key(key) || strcmp(column(s,q,2),s->release))
    invalid(s,"different checker inputs, rules, prelude or profile");
  memcpy(s->root,key,65);
  expect_done(s,q);
  if (s->target && strcmp(s->target,s->root) &&
      (s->write || !strcmp(s->request,"export")))
    refuse(&s->k,"STALE_ROOT","base is no longer current");
  if (s->write && s->seq>=HISTORY_CAP) refuse(&s->k,"CHECK_LIMIT","history limit");
  s->checked=1;
}

static void close_handle(sqlite3 **handle) {
  if (!*handle) return;
  sqlite3_stmt *q;
  while ((q=sqlite3_next_stmt(*handle,NULL))) sqlite3_finalize(q);
  if (!sqlite3_get_autocommit(*handle)) sqlite3_exec(*handle,"ROLLBACK",NULL,NULL,NULL);
  sqlite3_close_v2(*handle);
  *handle=NULL;
}

static void unlink_temp(const char *temp) {
  if (!temp) return;
  unlink(temp);
  size_t n=strlen(temp);
  char sidecar[PATH_MAX+16];
  if (n+9<sizeof sidecar) {
    static const char *const ext[]={"-wal","-shm","-journal"};
    for (int i=0;i<3;i++) {
      memcpy(sidecar,temp,n);
      strcpy(sidecar+n,ext[i]);
      unlink(sidecar);
    }
  }
}

void finish_init(Store *s) {
  execute(s,"PRAGMA wal_checkpoint(TRUNCATE)");
  sql_error(s,sqlite3_close(s->db));
  s->db=NULL;
  if (link(s->temp,s->path)) refuse(&s->k,errno==EEXIST ? "EXISTS" : "IO","cannot publish database");
  if (unlink(s->temp)) refuse(&s->k,"IO","cannot finish database");
  s->temp=NULL;
}

/* Do not depend on SQLite's statement-level rollback. A kernel
   diagnostic can leave by longjmp at any point during an edit. */
void close_store(Store *s) {
  close_handle(&s->backup);
  if (s->db) {
    sqlite3_stmt *q;
    while ((q=sqlite3_next_stmt(s->db,NULL))) sqlite3_finalize(q);
    if (!sqlite3_get_autocommit(s->db)) sqlite3_exec(s->db,"ROLLBACK",NULL,NULL,NULL);
    if (s->k.diag.set && s->write && s->checked && sqlite3_get_autocommit(s->db))
      save_failure(s);
    sqlite3_close_v2(s->db);
    s->db=NULL;
  }
  unlink_temp(s->temp);
  s->temp=NULL;
}

/* No allocation from the checker arena and no longjmp during cleanup.
   Only a diagnostic is committed here. No candidate page is retained. */
void save_failure(Store *s) {
  Kernel *k=&s->k;
  const char *code=k->diag.code;
  if (!strcmp(code,"BUSY") || !strcmp(code,"STORE_INVALID") || !strcmp(code,"IO") ||
      !strcmp(code,"USAGE") || !strcmp(code,"HOST_MEMORY") || !strcmp(code,"CHECK_INTERNAL"))
    return;
  char detail[2048], key[65];
  int line=k->site ? k->site->line : 1, col=k->site ? k->site->col : 1;
  const char *file=k->file ? k->file : "store";
  /* Front-end failures can occur before the first Term exists. */
  if (!k->site && s->submission && !strncmp(k->diag.msg,file,strlen(file))) {
    int x,y;
    if (sscanf(k->diag.msg+strlen(file),":%d:%d:",&x,&y)==2 && x>0 && y>0) {
      line=x;
      col=y;
    }
  }
  int start=line, left=col, end=line, right=col;
  for (int i=s->prelude+1;k->name && i<=s->count;i++) {
    Binding *b=&s->rows[i];
    if (b->name && b->source && !strcmp(b->name,k->name) && !strcmp(b->source,file)) {
      start=b->line;
      left=b->col;
      if (b->end_line>0 && b->end_col>0) {
        end=b->end_line;
        right=b->end_col;
      }
      break;
    }
  }
  int n=snprintf(detail,sizeof detail,
      "root=%s operation=%s source=%s span=%d:%d-%d:%d site=%d:%d submission=%s\n%s: %s: %s\n",
      s->root,s->request,file,start,left,end,right,line,col,s->submission ? s->submission : "-",
      code,k->diag.def,k->diag.msg);
  if (n<=0 || (size_t)n>=sizeof detail || !digest(detail,(size_t)n,key)) return;
  sqlite3_stmt *q=NULL;
  const char *insert="INSERT INTO faults VALUES(?,?,?) ON CONFLICT(key) DO NOTHING";
  int ok=sqlite3_prepare_v2(s->db,insert,-1,&q,NULL)==SQLITE_OK &&
    sqlite3_bind_text(q,1,key,-1,SQLITE_STATIC)==SQLITE_OK &&
    sqlite3_bind_text(q,2,s->root,-1,SQLITE_STATIC)==SQLITE_OK &&
    sqlite3_bind_text(q,3,detail,n,SQLITE_STATIC)==SQLITE_OK &&
    sqlite3_step(q)==SQLITE_DONE;
  if (sqlite3_finalize(q)!=SQLITE_OK || !ok) return;
  q=NULL;
  ok=sqlite3_prepare_v2(s->db,"SELECT detail FROM faults WHERE key=? AND root=?",-1,&q,NULL)==SQLITE_OK &&
     sqlite3_bind_text(q,1,key,-1,SQLITE_STATIC)==SQLITE_OK &&
     sqlite3_bind_text(q,2,s->root,-1,SQLITE_STATIC)==SQLITE_OK &&
     sqlite3_step(q)==SQLITE_ROW && sqlite3_column_bytes(q,0)==n &&
     sqlite3_column_text(q,0) && !memcmp(sqlite3_column_text(q,0),detail,(size_t)n);
  if (sqlite3_finalize(q)==SQLITE_OK && ok) fprintf(stderr,"detail=%s\n",key);
}

/* Back up the read view, close the standalone file and publish without
   replacing a database, sidecar, link or other pre-existing output. */
void export_store(Store *s, const char *file) {
  unused_destination(s,file);
  Text tmp={.s=s};
  put_text(&tmp,"%s.XXXXXX",file);
  int fd=mkstemp(tmp.str);
  if (fd<0) refuse(&s->k,"IO","cannot create export");
  s->temp=tmp.str;
  if (close(fd)) refuse(&s->k,"IO","cannot close export");
  sql_error(s,sqlite3_open_v2(s->temp,&s->backup,SQLITE_OPEN_READWRITE,NULL));
  sqlite3_backup *b=sqlite3_backup_init(s->backup,"main",s->db,"main");
  if (!b) refuse(&s->k,"IO","cannot start backup");
  int rc=sqlite3_backup_step(b,-1);
  int status=sqlite3_backup_finish(b);
  if (rc!=SQLITE_DONE || status!=SQLITE_OK) refuse(&s->k,"IO","incomplete backup");
  sqlite3 *live=s->db;
  s->db=s->backup;
  s->backup=live;
  pragma_is(s,"PRAGMA journal_mode=DELETE","delete");
  pragma_is(s,"PRAGMA integrity_check","ok");
  pragma_is(s,"SELECT hash FROM roots ORDER BY seq DESC LIMIT 1",s->root);
  sqlite3_stmt *q=prepare(s,"PRAGMA foreign_key_check");
  expect_done(s,q);
  s->backup=s->db;
  s->db=live;
  sql_error(s,sqlite3_close(s->backup));
  s->backup=NULL;
  if (link(s->temp,file)) refuse(&s->k,errno==EEXIST?"EXISTS":"IO","cannot publish export");
  if (unlink(s->temp)) refuse(&s->k,"IO","cannot finish export");
  s->temp=NULL;
}
