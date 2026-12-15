/* Elaboration of the checked productions. Only the selected
   source form provides its entry, tests, body and branch order. */
#include <string.h>
#include "mem/heap.h"

void heap_program(Memory *m) {
  CUnit *u=&m->c;
  if (m->kind!=M_SUM) {
    c_module(u,"proofs/m4/limit.lang");
    c_module(u,"proofs/m4/inhabited.lang");
  }
  c_module(u,"proofs/m5/pointers.lang");
  c_module(u,"proofs/m5/provenance-law.lang");
  c_module(u,"proofs/m5/lengths.lang");
  c_module(u,"proofs/m5/admit.lang");
  if (m->kind==M_END) {
    c_print(&m->code,
      "def endBranch : Pointer -> U64 -> Bit -> Prod Pointer Bit :=\n"
      "  fun p n zero => pick (Prod Pointer Bit) zero (pair p b0)\n"
      "    (pair (pointing (regionOf p) n) b1)\n"
      "def sourceEnd : Pointer -> U64 -> Prod Pointer Bit :=\n"
      "  fun p n => endBranch p n (equal64 n zero64)\n");
    return;
  }
  c_module(u,"proofs/m5/permissions.lang");
  c_module(u,"proofs/m5/frame.lang");
  c_module(u,"proofs/m5/share-law.lang");
  c_module(u,"proofs/m5/load-law.lang");
  c_module(u,"proofs/m5/store-law.lang");
  c_module(u,"proofs/m5/call-law.lang");
  c_module(u,"proofs/m5/region-sample.lang");
  c_module(u,"proofs/m5/region-input.lang");
  if (m->kind==M_SUM) {
    mem_scan(m);
    c_module(u,"proofs/m4/scan-result.lang");
    c_print(&m->code,
      "def wordStart : QR := pair zero64 zero64\n"
      "def wordTest : U64 -> QR -> Bit := fun n v => less64 (first v) n\n"
      "def sequenceAt : Heap -> Key -> Words := fun h k i => cellWord (h (first k) i)\n"
      "def wordStep : Heap -> Key -> End QR :=\n"
      "  fun h k => scanStep (sequenceAt h k)\n"
      "def wordWrites : Bit := b0\n");
    return;
  }
  mem_execution(m);
  c_print(&m->code,
    "def CopyState : Type 0 := Prod U64 Cells\n"
    "def copyStart : Cells -> CopyState := fun d => pair zero64 d\n"
    "def copyTest : U64 -> CopyState -> Bit := fun n t => less64 (first t) n\n"
    "def copyStep : Cells -> End CopyState :=\n"
    "  fun src t => pair (increment (first t))\n"
    "    (storeCells (second t) (first t) (cellWord (src (first t))))\n"
    "def copyBranch : Heap -> Pointer -> Pointer -> Bit -> Prod Flags Heap :=\n"
    "  fun h d s zero => pair (pick Flags zero (pair b0 b0) (pair b1 b1)) h\n"
    "def copyEntry : Heap -> Pointer -> Pointer -> U64 -> Prod Flags Heap :=\n"
    "  fun h d s n => copyBranch h d s (equal64 n zero64)\n");
  if (m->kind!=M_CLIENT) return;
  c_module(u,"proofs/m5/high-bits.lang");
  c_module(u,"proofs/m5/guard-law.lang");
  c_module(u,"proofs/m5/scale.lang");
  c_module(u,"proofs/m5/bytes-law.lang");
  c_module(u,"proofs/m5/reserve.lang");
  c_module(u,"proofs/m5/fresh-law.lang");
  c_module(u,"proofs/m5/reserve-law.lang");
  c_module(u,"proofs/m5/release-law.lang");
  c_module(u,"proofs/m5/alloc-sample.lang");
  c_module(u,"proofs/m5/alloc-input.lang");
  c_module(u,"proofs/m5/plans.lang");
  c_print(&m->code,
    "def clientRoute : Bit -> Bit -> Bit -> U64 -> ClientPlan :=\n"
    "  fun zero large absent bytes => pick ClientPlan zero zeroPlan\n"
    "    (pick ClientPlan large overflowPlan\n"
    "      (pick ClientPlan absent (failurePlan bytes) (successPlan bytes)))\n"
    "def clientPlan : U64 -> Pointer -> ClientPlan :=\n"
    "  fun n p => clientRoute (equal64 n zero64) (sizeOverflow n) (bitNot (first p)) (byteCount n)\n");
}

static void copy_laws(CUnit *u) {
  c_module(u,"proofs/m5/insert.lang");
  c_module(u,"proofs/m5/copy-invariant.lang");
  c_module(u,"proofs/m5/copy-access.lang");
  c_module(u,"proofs/m5/copy-run.lang");
  c_module(u,"proofs/m5/copy-zero.lang");
  c_module(u,"proofs/m5/copy-result.lang");
  c_module(u,"proofs/m5/copy-law.lang");
}

void heap_claim(Memory *m) {
  CUnit *u=&m->c;
  const char *law=m->request->name;
  if (m->kind==M_END) {
    if (!strcmp(law,"provenanceLaw")) return;
    if (!strcmp(law,"endLaw") || !strcmp(law,"endZero")) {
      c_module(u,"proofs/m5/end.lang");
      c_module(u,"proofs/m5/end-law.lang");
      c_module(u,"proofs/m5/end-zero.lang");
      return;
    }
  }
  if (m->kind==M_SUM) {
    if (!strcmp(law,"shareLaw") || !strcmp(law,"loadLaw")) return;
    if (!strcmp(law,"wordsExecution") || !strcmp(law,"wordsLaw") || !strcmp(law,"wordsZero")) {
      c_module(u,"proofs/m5/reads.lang");
      c_module(u,"proofs/m5/sum-run.lang");
      c_module(u,"proofs/m5/result.lang");
      c_module(u,"proofs/m5/sum-law.lang");
      c_module(u,"proofs/m5/sum-zero.lang");
      return;
    }
  }
  if (m->kind==M_COPY) {
    if (!strcmp(law,"storeLaw") || !strcmp(law,"regionCall")) return;
    if (!strcmp(law,"copyExecution") || !strcmp(law,"copyLaw") || !strcmp(law,"copyZero")) {
      copy_laws(u);
      return;
    }
  }
  if (m->kind==M_CLIENT) {
    if (!strcmp(law,"byteGuard") || !strcmp(law,"exactBytes") || !strcmp(law,"freshLaw") ||
        !strcmp(law,"reserveLaw") || !strcmp(law,"releaseLaw")) return;
    if (!strcmp(law,"clientZero") || !strcmp(law,"clientOverflow") ||
        !strcmp(law,"clientFailure")) {
      c_module(u,"proofs/m5/early.lang");
      c_module(u,"proofs/m5/client-zero.lang");
      c_module(u,"proofs/m5/client-overflow.lang");
      c_module(u,"proofs/m5/client-failure.lang");
      return;
    }
    if (!strcmp(law,"clientSuccess")) {
      copy_laws(u);
      c_module(u,"proofs/m5/obtain.lang");
      c_module(u,"proofs/m5/client-input.lang");
      c_module(u,"proofs/m5/transfer.lang");
      c_module(u,"proofs/m5/cleanup.lang");
      c_module(u,"proofs/m5/client-success.lang");
      return;
    }
  }
  refuse(u->k,"C_CLAIM","unknown statement or region signature");
}
