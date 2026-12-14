/* Drive the same private write path, stopping after the new root and
   indexes have been installed and before the commit. Only the test
   process links this callback. The parent kills it and opens afresh. */
#define main checker_main
#include "../src/kernel/main.c"
#undef main
#include "store/store.h"

static void staged(sqlite3 *db) {
  sqlite3_stmt *q;
  const char *check="SELECT (SELECT count(*) FROM editions WHERE seq=2),"
                    "(SELECT count(*) FROM roots WHERE seq=2)";
  if (sqlite3_get_autocommit(db) ||
      sqlite3_prepare_v2(db,check,-1,&q,NULL)!=SQLITE_OK ||
      sqlite3_step(q)!=SQLITE_ROW || sqlite3_column_int(q,0)!=6 ||
      sqlite3_column_int(q,1)!=1 ||
      sqlite3_finalize(q)!=SQLITE_OK || sqlite3_db_cacheflush(db)!=SQLITE_OK ||
      write(1,"!",1)!=1) _exit(3);
  for (;;) pause();
}

int main(int argc, char **argv) {
  return store_run(argc,argv,staged);
}
