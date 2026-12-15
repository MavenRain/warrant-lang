#ifndef WARRANT_STORE_INTERNAL_H
#define WARRANT_STORE_INTERNAL_H

#include "store/store.h"
#include "kernel/kernel.h"
#include "kernel/digest.h"
#include "kernel/replay.h"

enum { VALUE_EDGE=1, TYPE_EDGE=2, CORE_EDGE=4, READ_EDGE=8 };
enum { NORMAL, TEST, SPEC, ENTRY, C_MEMBER, C_ROOT };
enum { FIELD_CAP=4*1024*1024, HISTORY_CAP=1000000 };

typedef struct Store Store;
typedef struct OriginRef OriginRef;
struct OriginRef {
  N *term;
  int owner, position;
  OriginRef *next;
};
typedef struct {
  Store *s;
  char *str;
  size_t len, capacity;
} Text;

typedef struct {
  const char *name, *hash, *seal, *display;
  /* Source digest and positions are evidence, never object identity. */
  const char *source;
  int line, col, end_line, end_col, role, proof, annotated;
  int seq, slot, index;
  /* Local references keep distinct bindings of a shared object apart.
     Expansion into immutable objects uses the target digest at each use. */
  const char *syntax, *type, *body, *evidence;
  const char *public_type, *old_type;
  unsigned char *edges, *old_edges;
  Decl *input;
  int dirty, required, scheduled;
  N **exports;
  int export_count;
} Binding;

struct Store {
  Kernel k;
  Replay *claim;
  sqlite3 *db, *backup;
  const char *temp;
  const char *path, *target, *request, *submission;
  char release[65], root[65];
  int seq, write, checked, count, prelude;
  Binding *rows;
  int *order;
  OriginRef *origins[1024];
  unsigned typed, reused, rehashed, replayed, tests, specs, proofs, entries, bindings;
  void (*prepared)(sqlite3 *);
};

void invalid(Store *s, const char *reason);
void put_text(Text *b, const char *fmt, ...);
const char *hash_bytes(Store *s, const char *str);
const char *copy_text(Store *s, const char *str);
int valid_key(const char *key);
int lookup_slot(Store *s, const char *name);
void select_binding(Store *s, Binding *b);
void read_submission(Store *s, const char *file, int add, int argc, char **argv);
void load_prelude(Store *s);
void check_changes(Store *s);
void prepare_claim(Store *s, int add);
void closed_claim(Store *s);
void seal_claim(Store *s);
void validate_claim_edition(Store *s, Binding *b);
void check_claims(Store *s);
const char *claim_record(Store *s, Binding *b);
void restore_environment(Store *s);
void signature_query(Store *s, const char *type);
void validate_name(Store *s, const char *name);
const char *syntax_tree(Store *s, Decl *d, unsigned char *edges);
const char *encoded(Store *s, N *term);
N *decoded(Store *s, const char *str);
void expose_type(Store *s, Binding *b);
const char *expand(Store *s, const char *str, unsigned char *edges);
void print_expanded(Store *s, const char *str);
const char *save_trace(Store *s, Trace *trace, Binding *b);
void reuse_trace(Store *s, Binding *b);
const char *object_hash(Store *s, const char *syntax, const char *type, const char *body);
void write_object(Store *s, Binding *b);
void write_edition(Store *s, Binding *b);
void load_edition(Store *s, Binding *b);
void publish(Store *s);
void finish_init(Store *s);
void load_root(Store *s, const char *root);
void rename_binding(Store *s, const char *old, const char *name);
void serve_query(Store *s, const char *form, const char *arg);
void export_store(Store *s, const char *file);

void sql_error(Store *s, int rc);
void execute(Store *s, const char *sql);
sqlite3_stmt *prepare(Store *s, const char *sql);
void parameter(Store *s, sqlite3_stmt *q, int col, const char *value);
void number(Store *s, sqlite3_stmt *q, int col, int value);
int row(Store *s, sqlite3_stmt *q);
void finish(Store *s, sqlite3_stmt *q);
const char *column(Store *s, sqlite3_stmt *q, int col);
int integer(Store *s, sqlite3_stmt *q, int col);
void expect_done(Store *s, sqlite3_stmt *q);
void open_store(Store *s, int create);
void close_store(Store *s);
void save_failure(Store *s);

#endif
