#include <string.h>
#include "mem/mem.h"

static int locals(CUnit *u) {
  return u->nfunctions==3 && !strcmp(u->functions[0].name->word,"local_store") &&
    !strcmp(u->functions[1].name->word,"local_zero") &&
    !strcmp(u->functions[2].name->word,"local_shadow");
}

void mem_claim(Memory *m) {
  const char *law=m->request->name;
  CUnit *u=&m->c;
  if (m->kind==M_LOCAL && locals(u)) {
    if (!strcmp(law,"accessLaw") || !strcmp(law,"maskLaw")) return;
    if (!strcmp(law,"localLaw")) { c_module(u,"proofs/m4/locals.lang"); return; }
  }
  if (m->kind==M_KEEP) {
    if (!strcmp(law,"layoutLaw")) { c_module(u,"proofs/m4/layout-law.lang"); return; }
    if (!strcmp(law,"fieldLaw")) { c_module(u,"proofs/m4/fields.lang"); return; }
  }
  if (m->kind==M_REPLACE) {
    if (!strcmp(law,"quadUpdate") || !strcmp(law,"slotRoundTrip")) return;
    if (!strcmp(law,"updateLaw")) { c_module(u,"proofs/m4/update-law.lang"); return; }
  }
  if (m->kind==M_PREFIX) {
    c_module(u,"proofs/m4/scan-result.lang");
    c_module(u,"proofs/m4/safe.lang");
    c_module(u,"proofs/m4/run-law.lang");
    if (!strcmp(law,"blockExecution")) return;
    c_module(u,"proofs/m4/observe.lang");
    c_module(u,"proofs/m4/scan-law.lang");
    if (!strcmp(law,"blockPrefix")) return;
    if (!strcmp(law,"blockEdges")) {
      c_module(u,"proofs/m4/unroll.lang");
      c_module(u,"proofs/m4/evaluate-four.lang");
      c_module(u,"proofs/m4/compare.lang");
      c_module(u,"proofs/m4/ends.lang");
      return;
    }
  }
  if (m->kind==M_END || m->kind==M_SUM || m->kind==M_COPY || m->kind==M_CLIENT) {
    heap_claim(m);
    return;
  }
  refuse(u->k,"C_CLAIM","unknown statement or memory signature");
}
