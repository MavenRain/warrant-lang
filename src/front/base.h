/* Arena allocation and the diagnostic sink. SHARED by the tcc kits. */
#ifndef LANG_FRONT_BASE_H
#define LANG_FRONT_BASE_H

#include <stddef.h>
#include <stdint.h>
#include <stdio.h>

typedef struct ArenaChunk ArenaChunk;

/* Every compiler object lives in one arena. The arena frees all at once. */
typedef struct {
  ArenaChunk *head;
  size_t used_bytes;
  size_t limit_bytes;
#ifdef WARRANT_KERNEL
  int host_failure;
#endif
} Arena;

void arena_init(Arena *arena, size_t limit_bytes);
/* Returns zeroed memory, or NULL on a limit or allocation failure. */
void *arena_alloc(Arena *arena, size_t size);
char *arena_strndup(Arena *arena, const char *text, size_t len);
void arena_release(Arena *arena);

/* The first failure wins. Later failures do not overwrite it. */
typedef struct {
  int set;
  const char *code;
  char def[64];
  char msg[512];
#ifdef WARRANT_KERNEL
  int line, col, end_col;
#endif
} Diag;

/* All tokens are single line. At EOF the half-open span is empty. */
#ifdef WARRANT_KERNEL
static inline void diag_span(Diag *d, int line, int col, size_t len) {
  if (!d->set) {
    d->line=line;
    d->col=col;
    d->end_col=col+(int)len;
  }
}
#else
#define diag_span(d,line,col,len) ((void)0)
#endif

void diag_init(Diag *diag);
/* Records the failure and returns 0, so a caller can write
   `return diag_fail(...)`. DEF is NULL when no definition applies. */
int diag_fail(Diag *diag, const char *code, const char *def, const char *fmt, ...);
/* Prints `langc: CODE: DEF: message`. */
void diag_print(const Diag *diag, FILE *out);

#endif
