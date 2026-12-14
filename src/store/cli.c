#include <string.h>
#include "store/internal.h"

static int usage(void) {
  fputs("usage: langc --db FILE init | root\n"
        "       langc --db FILE add ROOT SOURCE [--entries | --test NAME | --spec NAME ...]\n"
        "       langc --db FILE update ROOT SOURCE | rename ROOT OLD NEW\n"
        "       langc --db FILE query ROOT dump\n"
        "       langc --db FILE query ROOT (name|type|refs|callers|dependents|evidence) NAME\n"
        "       langc --db FILE query ROOT hash ID | signature TYPE | obligation ID\n"
        "       langc --db FILE export ROOT DEST\n",stderr);
  return 2;
}

static int valid_query(const char *form, int argc) {
  if (!strcmp(form,"dump")) return argc==6;
  if (argc!=7) return 0;
  static const char *const forms[]={
    "name","type","refs","callers","dependents","evidence","hash","signature","obligation"
  };
  for (size_t i=0;i<sizeof forms/sizeof *forms;i++)
    if (!strcmp(form,forms[i])) return 1;
  return 0;
}

static int command(Store *s, int argc, char **argv) {
  Kernel *k=&s->k;
  jmp_buf failure;
  k->abort=&failure;
  if (setjmp(failure)) {
    if (k->arena.host_failure || !k->diag.set) {
      diag_init(&k->diag);
      diag_fail(&k->diag,"HOST_MEMORY",k->name,"host allocation failed");
    }
    diag_print(&k->diag,stderr);
    const char *code=k->diag.code;
    return !strcmp(code,"IO") || !strcmp(code,"USAGE") ||
           !strcmp(code,"CHECK_INTERNAL") || !strcmp(code,"HOST_MEMORY") ? 2 : 1;
  }
  if (argc<4 || !*argv[2] || !strcmp(argv[2],":memory:")) return usage();
  s->path=argv[2];
  s->request=argv[3];
  const char *op=s->request;
  int init=!strcmp(op,"init"), root=!strcmp(op,"root");
  int query=!strcmp(op,"query"), save=!strcmp(op,"export");
  int add=!strcmp(op,"add"), update=!strcmp(op,"update"), rename=!strcmp(op,"rename");
  if (!(((init || root) && argc==4) || (query && argc>=6 && valid_query(argv[5],argc)) ||
        ((update || save) && argc==6) || (rename && argc==7) || (add && argc>=6)))
    return usage();
  if (argc>4) {
    s->target=argv[4];
    if (!valid_key(s->target)) refuse(k,"BAD_ROOT","expected a SHA-256 root");
  }
  s->write=init || add || update || rename;
  compiled_identity(k,s->release);
  open_store(s,init);
  load_prelude(s);
  if (!init) {
    if (rename) rename_binding(s,argv[5],argv[6]);
    else {
      load_root(s,root ? s->root : s->target);
      if (root) {
        puts(s->root);
        return 0;
      }
      if (query) {
        serve_query(s,argv[5],argc==7 ? argv[6] : NULL);
        return 0;
      }
      if (save) {
        export_store(s,argv[5]);
        puts(s->root);
        return 0;
      }
      read_submission(s,argv[5],add,argc-6,argv+6);
      check_changes(s);
    }
  }
  publish(s);
  if (init) finish_init(s);
  printf("root %s bindings=%u typed=%u reused=%u rehashed=%u replayed=%u "
         "tests=%u specs=%u proofs=%u entries=%u steps=%u conversions=%u arena=%lu\n",
         s->root,s->bindings,s->typed,s->reused,s->rehashed,s->replayed,s->tests,s->specs,
         s->proofs,s->entries,k->budget-k->fuel,k->conversions,(unsigned long)k->arena.used_bytes);
  return 0;
}

int store_run(int argc, char **argv, void (*prepared)(sqlite3 *)) {
  Store s={0};
  s.k.file="store";
  s.k.fuel=s.k.budget=s.k.conversion_limit=CHECK_FUEL;
  s.prepared=prepared;
  arena_init(&s.k.arena,(size_t)ARENA_MB<<20);
  int status=command(&s,argc,argv);
  close_store(&s);
  if (fflush(stdout) || ferror(stdout)) status=2;
  arena_release(&s.k.arena);
  return status;
}
