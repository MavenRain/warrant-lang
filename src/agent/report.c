/* One line per answer. Byte columns use the lexer's one-based convention. */
#include <string.h>
#include "agent/agent.h"

/* The caller supplies a NUL-terminated string. Check continuations in
   order so that a truncated final character cannot pass the terminator. */
unsigned utf8_width(const unsigned char *s) {
  unsigned a=s[0];
  if (a<0x80) return 1;
  if (a<0xc2 || a>0xf4 || (s[1]&0xc0)!=0x80) return 0;
  if (a<0xe0) return 2;
  if ((a==0xe0 && s[1]<0xa0) || (a==0xed && s[1]>=0xa0) ||
      (s[2]&0xc0)!=0x80) return 0;
  if (a<0xf0) return 3;
  if ((a==0xf0 && s[1]<0x90) || (a==0xf4 && s[1]>=0x90) ||
      (s[3]&0xc0)!=0x80) return 0;
  return 4;
}

void json_string(const char *text) {
  const unsigned char *s=(const unsigned char *)text;
  putchar('"');
  while (*s) {
    unsigned n=utf8_width(s);
    if (!n || *s<32) {
      printf("\\u%04x",(unsigned)*s++);
    } else {
      if (*s=='"' || *s=='\\') putchar('\\');
      fwrite(s,1,n,stdout);
      s+=n;
    }
  }
  putchar('"');
}

const char *diagnostic_hint(const char *code) {
  if (!strcmp(code,"TYPE_REFL") || !strcmp(code,"PATH_BOUNDARY"))
    return "Check both endpoints. Use refl only if they convert.";
  if (!strcmp(code,"MISSING_PROOF"))
    return "Supply a proof term that checks against the stated type.";
  if (!strcmp(code,"NAME_UNKNOWN"))
    return "Check the spelling and define the name before using it.";
  if (!strcmp(code,"REFUSE_NAME"))
    return "Use a fresh name distinct from earlier definitions and kernel operations.";
  if (!strcmp(code,"REFUSE_REC"))
    return "Replace recursion with a checked eliminator.";
  if (!strcmp(code,"REFUSE_DATA") || !strcmp(code,"REFUSE_AXIOM"))
    return "Use a definition with an explicit checked body.";
  if (!strcmp(code,"EMPTY"))
    return "Provide at least one definition.";
  if (!strcmp(code,"LEX_NAT_RANGE"))
    return "Use a decimal Nat in 0..18446744073709551615.";
  if (!strcmp(code,"LEX_CHAR"))
    return "Check this byte and separate names from numeric literals.";
  if (!strcmp(code,"PARSE_EXPECT"))
    return "Supply the expected token. Check the preceding binder and delimiters.";
  if (!strcmp(code,"IO"))
    return "Check the local file name and permissions.";
  if (!strcmp(code,"IO_SIZE"))
    return "Reduce this input to the documented byte limit.";
  if (!strcmp(code,"STALE"))
    return "Compare the independent pins and replay the exact original inputs.";
  if (!strcmp(code,"PROPOSAL"))
    return "Submit one typed def carryLaw declaration with its proof.";
  if (!strcmp(code,"HOST_MEMORY") || !strcmp(code,"CHECK_INTERNAL"))
    return "Stop and check the local build and host resources.";
  if (strstr(code,"LIMIT") || strstr(code,"DEPTH") || strstr(code,"BUDGET") ||
      !strcmp(code,"OOM") || !strcmp(code,"CHECK_MEMORY"))
    return "Split the declaration or simplify the term within the checker limits.";
  return "Compare the offending term and its arguments with the expected type.";
}

static void span(const Kernel *k) {
  int line=k->diag.line, col=k->diag.col, end=k->diag.end_col;
  if (!line && k->site) {
    line=k->site->line;
    col=end=k->site->col;
    for (size_t i=0;i<k->tokens.count;i++) {
      const Token *t=&k->tokens.items[i];
      if (t->line==line && t->col==col) {
        end+=(int)t->len;
        break;
      }
    }
  }
  if (!line) { line=1; col=end=1; }
  printf("{\"line\":%d,\"col\":%d,\"end_line\":%d,\"end_col\":%d}",line,col,line,end);
}

void diagnostics(const Kernel *k) {
  const Diag *d=&k->diag;
  putchar('[');
  if (d->set) {
    fputs("{\"code\":",stdout);
    json_string(d->code);
    fputs(",\"file\":",stdout);
    json_string(k->file);
    fputs(",\"def\":",stdout);
    json_string(d->def);
    fputs(",\"span\":",stdout);
    span(k);
    fputs(",\"message\":",stdout);
    json_string(d->msg);
    fputs(",\"hint\":",stdout);
    json_string(diagnostic_hint(d->code));
    putchar('}');
  }
  putchar(']');
}

/* Expose the outer conclusion, including an applied type synonym.
   Use a fresh reduction budget and only the remaining arena capacity.
   Never run a reduction through the checker after it has returned. */
static int count_paths(Kernel *view, size_t first, size_t *laws) {
  jmp_buf limit;
  view->abort=&limit;
  if (setjmp(limit)) return 0;
  for (size_t i=first;i<view->done;i++) {
    view->ctx=(Context){0};
    N *t=view->defs[i].value.ty;
    for (;;) {
      t=whnf(view,t);
      if (t->tag!=PI) break;
      /* A dependent codomain can reduce on a face. Keep the original
         bound variable in scope so face comparisons see the same node. */
      if (t->a[1]->tag==PVAR || t->a[1]->tag==DVAR) {
        push(view,NULL,t->a[0]);
        view->ctx.locals->var=t->a[1];
      }
      t=t->a[2];
    }
    if (t->tag==PATH) ++*laws;
  }
  return 1;
}

void check_report(const Kernel *k, int status) {
  size_t parsed=k->decls.count-k->prelude_count;
  size_t typed=k->done>k->prelude_count ? k->done-k->prelude_count : 0;
  size_t laws=0;
  Kernel view={0};
  view.file=k->file;
  view.done=k->done;
  view.defs=k->defs;
  view.serial=k->serial;
  view.budget=view.fuel=view.conversion_limit=CHECK_FUEL;
  arena_init(&view.arena,k->arena.limit_bytes-k->arena.used_bytes);
  int complete=count_paths(&view,k->prelude_count,&laws);
  arena_release(&view.arena);
  printf("{\"schema\":\"warrant-check-v1\",\"ok\":%s,\"status\":\"%s\",\"file\":",
         status ? "false" : "true",status ? failure_status(k) : "CHECKED");
  json_string(k->file);
  if (!complete)
    fputs(",\"counts_complete\":false,\"count_note\":\"Law count is a lower bound. "
          "Type inspection reached a limit.\"",stdout);
  printf(",\"counts\":{\"parsed\":%zu,\"typed\":%zu,\"laws_discharged\":%zu},"
         "\"diagnostics\":",parsed,typed,laws);
  diagnostics(k);
  puts("}");
}
