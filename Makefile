# Warrant and its separate S1 comparison. See README.md.
TCC ?= tcc
CC ?= cc
CFLAGS = -std=c99 -Wall -Werror -Isrc
CLANG_FLAGS = -std=c99 -Wall -Wextra -Wswitch-enum -Werror -fsyntax-only -Isrc
FRONT = src/front/base.c src/front/lexer.c src/front/parser.c src/front/front.c src/front/eval.c src/front/check.c src/front/lower.c
TARGET = src/wasm.c
SRC = src/main.c $(FRONT) $(TARGET)
FRONT_TOOL = test/fronttool.c $(filter-out src/front/front.c src/front/lower.c,$(FRONT))
HEADERS = $(wildcard src/*.h src/front/*.h)
STORE = src/store/sql.c src/store/history.c src/store/codec.c src/store/check.c \
        src/store/query.c src/store/cli.c src/store/claim.c
SQLITE = build/sqlite/sqlite3.o
SQLITE_INPUTS = vendor/sqlite/README.md vendor/sqlite/SHA256SUMS \
                vendor/sqlite/sqlite3.c.gz.b64 vendor/sqlite/sqlite3.h.gz.b64
SQLITE_FLAGS = -DSQLITE_THREADSAFE=0 -DSQLITE_OMIT_LOAD_EXTENSION -DSQLITE_DQS=0 \
               -DSQLITE_DEFAULT_MEMSTATUS=0 -DSQLITE_DISABLE_INTRINSIC
M1 = src/m1/import.c src/m1/profile.c src/m1/tokens.c src/m1/parser.c \
     src/m1/terms.c src/m1/evaluate.c src/m1/claim.c
WORD_LIB = test/kernel/adder.lang proofs/m1/words.lang proofs/m1/compare.lang \
         proofs/m1/decode.lang proofs/m1/prefix.lang proofs/m1/arithmetic.lang \
         proofs/m1/radix.lang proofs/m1/values.lang proofs/m1/flags.lang \
         proofs/m1/exact.lang proofs/m1/comparisons.lang proofs/m1/difference.lang \
         proofs/m1/ranges.lang proofs/m1/ties.lang proofs/m1/meaning.lang
M1_LIB = $(WORD_LIB) proofs/m1/evaluator.lang proofs/m1/orders.lang proofs/m1/plans.lang \
         proofs/m1/schedule.lang proofs/m1/executions.lang \
         proofs/m1/rules.lang proofs/m1/conversions.lang proofs/m1/truth.lang \
         proofs/m1/condition.lang proofs/m1/returns.lang
M1_CLAIMS = proofs/m1/edges.lang proofs/m1/witness.lang proofs/m1/carry.lang \
            proofs/m1/limits.lang proofs/m1/boundaries.lang proofs/m1/helpers.lang
FLOW = src/flow/parse.c src/flow/values.c src/flow/control.c src/flow/import.c \
       src/flow/contracts.c src/flow/evaluate.c src/flow/loop.c
FLOW_LIB = proofs/m2/sequence.lang proofs/m2/order.lang proofs/m2/unsigned.lang \
           proofs/m2/partial.lang proofs/m2/blocks.lang proofs/m2/divide.lang \
           proofs/m2/calls.lang proofs/m2/arguments.lang proofs/m2/short.lang \
           proofs/m2/guards.lang proofs/m2/compound.lang proofs/m2/nonzero.lang \
           proofs/m2/wide.lang proofs/m2/counters.lang proofs/m2/tally.lang \
           proofs/m2/reconstruct.lang proofs/m2/euclidean.lang \
           proofs/m2/comparison.lang proofs/m2/promotions.lang
LOOP_LIB = proofs/m3/carry.lang proofs/m3/split.lang proofs/m3/advance.lang \
           proofs/m3/bounds.lang proofs/m3/tick.lang proofs/m3/prefix.lang \
           proofs/m3/four.lang proofs/m3/gap.lang proofs/m3/measure.lang \
           proofs/m3/count.lang proofs/m3/natural.lang proofs/m3/predecessor.lang \
           proofs/m3/well-founded.lang proofs/m3/rank.lang proofs/m3/boundary.lang \
           proofs/m3/execution.lang proofs/m3/access.lang proofs/m3/checked.lang \
           proofs/m3/partial.lang proofs/m3/completion.lang proofs/m3/total.lang
MEM = src/mem/import.c src/mem/layout.c src/mem/access.c src/mem/local.c \
      src/mem/block.c src/mem/claim.c src/mem/evaluate.c src/mem/heap.c \
      src/mem/client.c src/mem/program.c
BLOCK_LIB = proofs/m4/objects.lang proofs/m4/slots.lang proofs/m4/views.lang \
            proofs/m4/quad-law.lang proofs/m4/masks.lang proofs/m4/access-law.lang \
            proofs/m4/mask-law.lang proofs/m4/limit.lang proofs/m4/constants.lang \
            proofs/m4/lift.lang proofs/m4/literals-law.lang proofs/m4/neutral-law.lang \
            proofs/m4/index.lang proofs/m4/index-law.lang proofs/m4/scan.lang \
            proofs/m4/layout-law.lang proofs/m4/fields.lang proofs/m4/locals.lang \
            proofs/m4/update-law.lang proofs/m4/scan-result.lang proofs/m4/safe.lang \
            proofs/m4/run-law.lang proofs/m4/observe.lang proofs/m4/scan-law.lang \
            proofs/m4/unroll.lang proofs/m4/evaluate-four.lang proofs/m4/compare.lang \
            proofs/m4/ends.lang proofs/m4/inhabited.lang proofs/m4/input.lang \
            proofs/m4/admit.lang
HEAP_LIB = proofs/m5/pointers.lang proofs/m5/provenance-law.lang proofs/m5/end.lang \
           proofs/m5/end-law.lang proofs/m5/end-zero.lang proofs/m5/permissions.lang \
           proofs/m5/frame.lang proofs/m5/share-law.lang proofs/m5/load-law.lang \
           proofs/m5/store-law.lang proofs/m5/call-law.lang proofs/m5/reads.lang \
           proofs/m5/sum-run.lang proofs/m5/result.lang proofs/m5/sum-law.lang \
           proofs/m5/sum-zero.lang proofs/m5/insert.lang proofs/m5/copy-invariant.lang \
           proofs/m5/copy-access.lang proofs/m5/copy-run.lang proofs/m5/copy-zero.lang \
           proofs/m5/copy-result.lang proofs/m5/copy-law.lang proofs/m5/high-bits.lang \
           proofs/m5/guard-law.lang proofs/m5/scale.lang proofs/m5/bytes-law.lang \
           proofs/m5/reserve.lang proofs/m5/fresh-law.lang proofs/m5/reserve-law.lang \
           proofs/m5/release-law.lang proofs/m5/plans.lang proofs/m5/early.lang \
           proofs/m5/client-zero.lang proofs/m5/client-overflow.lang \
           proofs/m5/client-failure.lang proofs/m5/obtain.lang proofs/m5/transfer.lang \
           proofs/m5/cleanup.lang proofs/m5/client-success.lang \
           proofs/m5/lengths.lang proofs/m5/admit.lang proofs/m5/region-sample.lang \
           proofs/m5/region-input.lang proofs/m5/alloc-sample.lang proofs/m5/alloc-input.lang \
           proofs/m5/client-input.lang
TRACE = src/trace/input.c src/trace/parse.c src/trace/evaluate.c
TRACE_LIB = proofs/r3/tree.lang proofs/m6/observer.lang proofs/m6/observer-law.lang \
            proofs/m6/commands.lang proofs/m6/commands-law.lang proofs/m6/compare.lang \
            proofs/m6/compare-law.lang proofs/m6/progress.lang proofs/m6/progress-law.lang \
            proofs/m6/emit.lang proofs/m6/replies.lang proofs/m6/probe.lang proofs/m6/empty.lang \
            proofs/m6/swap.lang proofs/m6/duplicate.lang proofs/m6/continue.lang
C11 = src/c11/parse.c src/c11/compute.c src/c11/terms.c src/c11/import.c \
      src/c11/scan.c src/c11/suggest.c src/c11/certificate.c
C11_LIB = proofs/m7/range.lang proofs/m7/range-law.lang proofs/m7/types.lang \
          proofs/m7/types-law.lang proofs/m7/checks.lang proofs/m7/checks-law.lang \
          proofs/m7/constant.lang proofs/m7/selected.lang proofs/m7/scan.lang \
          proofs/m7/word.lang proofs/m7/word-law.lang proofs/m7/tables.lang \
          proofs/m7/run-law.lang proofs/m7/turn.lang proofs/m7/unroll.lang \
          proofs/m7/manual.lang proofs/m7/scan-law.lang
LAUNCH = src/launch/entry.c src/launch/wire.c src/launch/validate.c \
         src/launch/machine.c src/launch/platform.c src/launch/reserve.c src/launch/engine.c
S9_BASE = proofs/r3/word.lang proofs/s9/codec.lang proofs/s9/codec-law.lang proofs/s9/counting.lang
S9_LIB = proofs/s9/arithmetic.lang proofs/s9/product.lang proofs/s9/arithmetic-law.lang \
         proofs/s9/lower.lang proofs/s9/lower-law.lang proofs/s9/emit.lang proofs/s9/emit-law.lang \
         proofs/r3/quotient.lang proofs/r3/table.lang proofs/s9/observer.lang proofs/s9/observer-law.lang \
         proofs/s9/scalar.lang proofs/s9/folds.lang proofs/s9/compiler-law.lang \
         proofs/s9/sample.lang proofs/s9/sample-law.lang
FORM = src/stark/field.c src/run/hash.c src/run/form.c src/run/proof.c
STARK = src/stark/channel.c src/stark/merkle.c src/stark/batch.c \
        src/stark/prove.c src/stark/verify.c
LIGERO = src/ligero/channel.c src/ligero/code.c src/ligero/prove.c src/ligero/verify.c
EXECUTION = $(FORM) $(STARK) $(LIGERO) src/run/scalar.c src/run/public.c src/run/checker.c \
            src/run/statement.c src/run/service.c src/run/command.c
S10_LIB = proofs/s10/run.lang proofs/s10/run-law.lang proofs/s10/fri.lang proofs/s10/fri-law.lang \
          proofs/s10/sum.lang proofs/s10/sum-law.lang
S11_LIB = proofs/s11/packed.lang proofs/s11/packed-law.lang \
          proofs/s11/products.lang proofs/s11/products-law.lang \
          proofs/s11/linear.lang proofs/s11/linear-law.lang \
          proofs/s11/privacy.lang proofs/s11/privacy-law.lang
S12_LIB = proofs/s12/binding.lang proofs/s12/binding-law.lang \
          proofs/s12/progress.lang proofs/s12/progress-law.lang \
          proofs/s12/answer.lang proofs/s12/answer-law.lang
AGENT = src/agent/report.c src/agent/format.c src/agent/proposal.c \
        src/agent/request.c src/agent/mcp.c src/agent/tools.c
KERNEL_INPUTS = src/front/base.c src/front/lexer.c src/front/parser.c \
         src/kernel/core.c src/kernel/dim.c src/kernel/check.c \
         src/kernel/eval.c src/kernel/kan.c src/kernel/scalar.c src/kernel/module.c \
         src/kernel/replay.c $(STORE) $(M1) $(FLOW) $(MEM) $(TRACE) $(C11) $(LAUNCH) $(EXECUTION) $(AGENT)
# Both grammars use the file-private rules in the two M1 sources.
# flow/parse.c includes them. Keep them in the inventory in S5 order.
KERNEL = $(filter-out src/m1/parser.c src/m1/tokens.c,$(KERNEL_INPUTS))
KH = src/front/ast.h src/front/base.h src/front/front.h src/front/lexer.h \
     src/front/parser.h src/kernel/digest.h src/kernel/dim.h src/kernel/entry.h \
     src/kernel/kernel.h src/kernel/limits.h src/kernel/replay.h \
     src/store/store.h src/store/internal.h src/m1/m1.h src/flow/flow.h \
     src/mem/mem.h src/mem/heap.h src/trace/trace.h src/c11/c11.h \
     src/launch/launch.h src/launch/internal.h src/launch/platform.h \
     src/run/hash.h src/run/form.h src/run/steps.h src/run/public.h src/run/scalar.h \
     src/run/command.h src/run/private.h src/stark/field.h src/stark/internal.h src/stark/proof.h \
     src/run/proof.h src/ligero/internal.h src/ligero/proof.h src/agent/agent.h src/agent/rpc.h
DRIVER = src/kernel/main.c $(KERNEL) build/prelude.c
MEMORY_TEST = test/m0-memory.c $(filter-out src/front/base.c src/kernel/main.c,$(DRIVER))
KFLAGS = -DWARRANT_KERNEL -Ibuild/sqlite
PROFILE = profiles/darwin-arm64-c11.json profiles/compiler.sha256 profiles/headers.sha256 \
          profiles/fixture.sha256 profiles/carry.c profiles/words.c profiles/macros.c
INPUTS = Makefile PIN LICENSE-APACHE LICENSE-MIT docs/TRUST.md docs/REPLAY.md docs/SAFETY.md docs/STORE.md \
         docs/M1.md docs/FLOW.md gen/embed.c \
         kernel/prelude.lang $(PROFILE) $(KH) src/kernel/main.c $(KERNEL_INPUTS) build/prelude.c \
         $(M1_LIB) $(M1_CLAIMS) $(FLOW_LIB) $(LOOP_LIB) $(SQLITE_INPUTS) \
         docs/MEMORY.md memory/layout.c memory/layout.txt $(BLOCK_LIB) $(HEAP_LIB) \
         docs/TRACE.md $(TRACE_LIB) docs/C11.md $(C11_LIB) docs/WASM.md $(S9_BASE) $(S9_LIB) \
         docs/EXECUTION.md docs/STARK.md docs/SECURITY.md $(S10_LIB) \
         docs/LIGERO.md $(S11_LIB) docs/AGENT.md $(S12_LIB)

.PHONY: build check check-clang check-host check-profile profile-run check-pins check-dim check-memory check-m0 kit kit-run clean
.PHONY: check-sqlite check-store r3 check-s4 check-m1 check-m2 check-m3

build: build/langc build/fronttool

check-host:
	mkdir -p build
	test "$$(uname -m)" = arm64
	test "$$(uname -r)" = 25.4.0
	test "$$(sw_vers -buildVersion)" = 25E246
	shasum -a 256 < "$$(command -v $(TCC))" > build/compiler.sha256
	head -n 1 profiles/compiler.sha256 | cmp - build/compiler.sha256
	$(TCC) -print-search-dirs > build/search.dirs
	test "$$(head -n 3 build/search.dirs | tail -n 1)" = "  $$(head -n 1 build/search.dirs | cut -c 10-)/include"
	test "$$(head -n 4 build/search.dirs | tail -n 1)" = "  /Library/Developer/CommandLineTools/SDKs/MacOSX.sdk/usr/include"
	test "$$(head -n 5 build/search.dirs | tail -n 1)" = "libraries:"
	shasum -a 256 < "$$(tail -n 1 build/search.dirs | cut -c 3-)" >> build/compiler.sha256
	cmp build/compiler.sha256 profiles/compiler.sha256

build/domain.c: domain/domain.lang gen/embed.c | check-host
	mkdir -p build
	$(TCC) -run gen/embed.c domain/domain.lang build/domain.c

build/prelude.c: kernel/prelude.lang gen/embed.c | check-host
	mkdir -p build
	$(TCC) -run gen/embed.c $< $@

build/inputs.sha256: $(INPUTS)
	shasum -a 256 $(INPUTS) > $@.new
	mv $@.new $@

build/inputs.c: build/inputs.sha256 gen/embed.c
	$(TCC) -run gen/embed.c $< $@

build/sqlite/sqlite3.c build/sqlite/sqlite3.h: build/sqlite/%: vendor/sqlite/%.gz.b64 | check-host
	mkdir -p build/sqlite
	base64 -D -i $< | gzip -dc > $@.new
	mv $@.new $@

check-sqlite: build/sqlite/sqlite3.c build/sqlite/sqlite3.h
	shasum -a 256 -c vendor/sqlite/SHA256SUMS

$(SQLITE): build/sqlite/sqlite3.c build/sqlite/sqlite3.h Makefile vendor/sqlite/SHA256SUMS | check-sqlite
	$(TCC) -std=c11 $(SQLITE_FLAGS) -c $< -o $@

build/langc: $(DRIVER) $(KH) build/inputs.c Makefile $(SQLITE) | build/layout.txt
	$(TCC) $(CFLAGS) $(KFLAGS) -o $@ $(DRIVER) $(SQLITE)

build/kit/build/langc: $(SRC) $(HEADERS) build/domain.c Makefile
	mkdir -p build/kit/build
	$(TCC) $(CFLAGS) -o $@ $(SRC) build/domain.c

build/kit/test build/kit/examples:
	mkdir -p build/kit
	ln -s ../../$(@F) $@

build/fronttool: $(FRONT_TOOL) $(HEADERS) | check-host
	mkdir -p build
	$(TCC) $(CFLAGS) -o build/fronttool $(FRONT_TOOL)

check-clang: build/domain.c build/prelude.c build/inputs.c check-sqlite
	$(CC) $(CLANG_FLAGS) test/m1.c
	$(CC) $(CLANG_FLAGS) test/m2.c test/m3.c test/m4.c test/m5.c
	$(CC) $(CLANG_FLAGS) test/m6.c test/m7.c test/corpus.c
	$(CC) $(CLANG_FLAGS) test/s4.c
	$(CC) $(CLANG_FLAGS) test/s9.c test/s9-platform.c test/s9-native.c
	$(CC) $(CLANG_FLAGS) $(KFLAGS) test/s9-validator.c
	$(CC) $(CLANG_FLAGS) test/s10.c test/s10-field.c test/s10-relation.c \
		test/s10-machine.c test/s10-public.c test/s10-protocol.c test/s10-fri.c
	$(CC) $(CLANG_FLAGS) -DTEST_LIGERO test/s10.c test/s11-protocol.c \
		test/s11-oracle.c test/s11-entropy.c test/s11-trace.c
	$(CC) $(CLANG_FLAGS) -Ibuild/sqlite test/s12.c
	$(CC) $(CLANG_FLAGS) $(KFLAGS) $(DRIVER)
	$(CC) $(CLANG_FLAGS) $(KFLAGS) test/s3.c test/s3-crash.c
	$(CC) $(CLANG_FLAGS) test/m0-limits.c test/m0-digest.c test/m0.c
	$(CC) $(CLANG_FLAGS) $(KFLAGS) test/m0-dim.c
	$(CC) $(CLANG_FLAGS) $(KFLAGS) test/m0-memory.c
	$(CC) $(CLANG_FLAGS) $(SRC) build/domain.c
	$(CC) $(CLANG_FLAGS) $(FRONT_TOOL)

kit: build/kit/build/langc build/kit/test build/kit/examples build/fronttool
	$(MAKE) -C build/kit -f ../../Makefile kit-run
	build/fronttool
	rg -n '\x{2013}|\x{2014}' . ; test $$? -eq 1

kit-run:
	sh test/gate.sh
	sh test/review.sh

# Relative names and line markers are part of the observed C11 stream.
# Keep these target probes separate from the host builds.
# Run the fixed layout probes on each build or profile check.
build/layout.txt: memory/layout.c memory/layout.txt Makefile check-host
	$(TCC) -std=c11 -Wall -Werror memory/layout.c -o build/layout-tcc
	$(CC) -std=c11 -Wall -Werror memory/layout.c -o build/layout-clang
	build/layout-tcc > build/layout.tcc
	build/layout-clang > build/layout.clang
	cmp memory/layout.txt build/layout.tcc
	cmp memory/layout.txt build/layout.clang
	cp build/layout.tcc $@

check-profile: check-host build/layout.txt
	cmp memory/layout.txt build/layout.txt
	mkdir -p build/c11/evidence/profile build/c11/evidence/logs build/c11/scratch
	cp profiles/carry.c profiles/words.c profiles/macros.c build/c11/evidence/profile/
	ln -sfn /Library/Developer/CommandLineTools/SDKs/MacOSX.sdk/usr/include build/c11/sdk
	$(MAKE) -C build/c11 -f ../../Makefile profile-run

profile-run:
	uname -m > evidence/logs/p-cpu.out
	sw_vers > evidence/logs/p-os.out
	$(TCC) -v > evidence/logs/p-tcc.out
	shasum -a 256 -c ../../profiles/headers.sha256
	$(TCC) -std=c11 -vv -E evidence/profile/carry.c > evidence/logs/p-search.out
	$(TCC) -std=c11 -E evidence/profile/macros.c > evidence/logs/p-mode.out
	$(TCC) -E evidence/profile/macros.c > evidence/logs/p-default.out
	$(TCC) -std=c11 -dM -E evidence/profile/carry.c > evidence/logs/p-pdefs.out
	$(TCC) -std=c11 -E evidence/profile/carry.c > evidence/logs/p-stream.out
	$(TCC) -std=c11 -E evidence/profile/carry.c > evidence/logs/p-stream2.out
	$(TCC) -std=c11 -MD -MF evidence/profile/carry.d -c evidence/profile/carry.c -o scratch/carry.o
	$(TCC) -std=c11 evidence/profile/words.c -o scratch/words
	./scratch/words > evidence/logs/p-values.out
	shasum -a 256 -c ../../profiles/fixture.sha256

check-pins: build/langc
	shasum -a 256 -c kernel/LOCK.sha256
	shasum -a 256 -c build/inputs.sha256

check-dim: check-host
	$(TCC) $(CFLAGS) $(KFLAGS) -o build/m0-dim test/m0-dim.c src/front/base.c \
		src/kernel/core.c src/kernel/eval.c src/kernel/kan.c src/kernel/dim.c
	build/m0-dim

check-memory: build/inputs.c build/prelude.c $(SQLITE)
	$(TCC) $(CFLAGS) $(KFLAGS) -o build/m0-memory $(MEMORY_TEST) $(SQLITE)
	build/m0-memory > build/m0-memory.log 2>&1

check-m0: check-pins check-dim check-memory
	mkdir -p build/m0
	$(TCC) $(CFLAGS) -run test/m0-limits.c
	$(TCC) $(CFLAGS) -run test/m0-digest.c
	$(TCC) $(CFLAGS) -o build/m0-tests test/m0.c
	build/m0-tests

check-store: check-pins
	$(TCC) $(CFLAGS) $(KFLAGS) -o build/s3-crash test/s3-crash.c $(KERNEL) build/prelude.c $(SQLITE)
	$(TCC) $(CFLAGS) $(KFLAGS) -o build/s3-tests test/s3.c $(SQLITE)
	build/s3-tests

# Plain ordered submissions. No imports, generated laws or new prelude.
R3 = build/r3/cell.lang build/r3/dual.lang build/r3/contexts.lang
# A newer scratch submission must never hide changes to a reviewed source.
.PHONY: $(R3) build/r3/counter.lang build/r3/repair.lang build/s4-tests
build/r3/cell.lang: proofs/r3/quotient.lang proofs/r3/table.lang proofs/r3/tree.lang proofs/r3/command.lang
build/r3/dual.lang: proofs/r3/quotient.lang proofs/r3/word.lang proofs/r3/monoid.lang \
                    proofs/r3/parity.lang proofs/r3/dual.lang proofs/r3/responses.lang
build/r3/contexts.lang: proofs/r3/quotient.lang proofs/r3/table.lang proofs/r3/word.lang \
                        proofs/r3/monoid.lang proofs/r3/contexts.lang proofs/r3/dual.lang \
                        proofs/r3/probes.lang
build/r3/counter.lang: build/r3/dual.lang test/r3/counter.lang
build/r3/repair.lang: test/r3/dual-change.lang proofs/r3/responses.lang
$(R3) build/r3/counter.lang build/r3/repair.lang: Makefile
	mkdir -p build/r3
	cat $(filter %.lang,$^) > $@.new
	mv $@.new $@

r3: $(R3) build/r3/counter.lang build/r3/repair.lang

build/s4-tests: test/s4.c test/s4-model.h | check-host
	$(TCC) $(CFLAGS) -o $@ test/s4.c

check-s4: check-pins r3 build/s4-tests
	build/s4-tests

# Only these fixed differential fixtures run as C11. Submitted C is data.
check-m1: check-pins check-profile
	$(TCC) $(CFLAGS) -o build/m1-tests test/m1.c
	$(TCC) -std=c11 -Wall -Werror -o build/model-tcc test/m1/model.c
	$(CC) -std=c11 -Wall -Wextra -Werror -pedantic -o build/model-clang test/m1/model.c
	build/m1-tests

check-m2: check-pins check-profile
	mkdir -p build/m2
	$(TCC) $(CFLAGS) -o build/m2-tests test/m2.c
	$(TCC) -std=c11 -Wall -Werror -o build/m2/model-tcc test/m2/model.c
	$(CC) -std=c11 -Wall -Wextra -Werror -pedantic -o build/m2/model-clang test/m2/model.c
	build/m2-tests

check-m3: check-pins check-profile
	mkdir -p build/m3
	$(TCC) $(CFLAGS) -o build/m3-tests test/m3.c
	$(TCC) -std=c11 -Wall -Werror -o build/m3/model-tcc test/m3/model.c
	$(CC) -std=c11 -Wall -Wextra -Werror -pedantic -o build/m3/model-clang test/m3/model.c
	build/m3-tests

.PHONY: check-m4
check-m4: check-pins check-profile
	mkdir -p build/m4
	$(TCC) $(CFLAGS) -o build/m4-tests test/m4.c
	$(TCC) -std=c11 -Wall -Werror -o build/m4/model-tcc test/m4/model.c
	$(CC) -std=c11 -Wall -Wextra -Werror -pedantic -o build/m4/model-clang test/m4/model.c
	build/m4-tests

.PHONY: check-m5
check-m5: check-pins check-profile
	mkdir -p build/m5
	$(TCC) $(CFLAGS) -o build/m5-tests test/m5.c
	$(TCC) -std=c11 -Wall -Werror -o build/m5/model-tcc test/m5/model.c
	$(CC) -std=c11 -Wall -Wextra -Werror -pedantic -o build/m5/model-clang test/m5/model.c
	build/m5-tests

.PHONY: check-m6
check-m6: check-pins check-profile
	mkdir -p build/m6
	$(TCC) $(CFLAGS) -o build/m6-tests test/m6.c
	$(TCC) -std=c11 -Wall -Werror -o build/m6/model-tcc test/m6/model.c
	$(CC) -std=c11 -Wall -Wextra -Werror -pedantic -o build/m6/model-clang test/m6/model.c
	build/m6-tests

.PHONY: check-m7
check-m7: check-pins check-profile
	mkdir -p build/m7
	$(TCC) $(CFLAGS) -o build/m7-tests test/m7.c
	$(TCC) -std=c11 -Wall -Werror -o build/m7/model-tcc test/m7/model.c
	$(CC) -std=c11 -Wall -Wextra -Werror -pedantic -o build/m7/model-clang test/m7/model.c
	build/m7-tests

# Pin cases independently of the records they produce. The checker
# inventory includes this Makefile. The case manifest excludes it.
CORPUS_V1 = b08d58db47a360751c49982bda8881c87e8d8d18f13e493aee61208c82f94b73
.PHONY: check-corpus-pins check-corpus
check-corpus-pins:
	printf '%s  corpus/v1.sha256\n' $(CORPUS_V1) | shasum -a 256 -c --quiet -
	shasum -a 256 -c --quiet corpus/v1.sha256

check-corpus: check-corpus-pins check-pins check-profile
	mkdir -p build/corpus
	$(TCC) $(CFLAGS) -o build/corpus-tests test/corpus.c
	build/corpus-tests

.PHONY: s9 check-s9
build/s9/checked.lang: $(WORD_LIB) $(S9_BASE) \
    proofs/m3/tick.lang proofs/m3/count.lang proofs/m3/carry.lang proofs/m3/natural.lang \
    $(S9_LIB) Makefile
	mkdir -p build/s9
	cat $(filter %.lang,$^) > $@.new
	mv $@.new $@

s9: build/s9/checked.lang

.PHONY: s10 check-s10
build/s10/checked.lang: build/s9/checked.lang $(S10_LIB) Makefile
	mkdir -p build/s10
	cat $(filter %.lang,$^) > $@.new
	mv $@.new $@

s10: build/s10/checked.lang

.PHONY: s11 check-s11
build/s11/checked.lang: build/s10/checked.lang $(S11_LIB) Makefile
	mkdir -p build/s11
	cat $(filter %.lang,$^) > $@.new
	mv $@.new $@

s11: build/s11/checked.lang

.PHONY: s12 check-s12
build/s12/checked.lang: $(S12_LIB) Makefile
	mkdir -p build/s12
	cat $(filter %.lang,$^) > $@.new
	mv $@.new $@

s12: build/s12/checked.lang

check-s9: check-host check-pins s9
	$(TCC) $(CFLAGS) -o build/test-native test/s9-native.c
	build/test-native > build/s9/native.txt
	cat build/s9/native.txt
	$(TCC) $(CFLAGS) -o build/s9-platform test/s9-platform.c
	build/s9-platform
	$(TCC) $(CFLAGS) $(KFLAGS) -o build/test-validator test/s9-validator.c \
		src/launch/validate.c src/front/base.c src/kernel/core.c src/kernel/eval.c \
		src/kernel/kan.c src/kernel/dim.c
	build/test-validator
	$(TCC) $(CFLAGS) -o build/test-s9 test/s9.c
	build/test-s9
	shasum -a 256 -c --quiet kernel/S9.sha256

check-s10: check-host check-pins check-profile s10
	$(TCC) $(CFLAGS) -o build/test-s10-field test/s10-field.c src/stark/field.c
	build/test-s10-field
	$(TCC) $(CFLAGS) -o build/test-s10-relation test/s10-relation.c $(FORM)
	build/test-s10-relation
	$(TCC) $(CFLAGS) -o build/test-s10-machine test/s10-machine.c $(FORM) src/run/scalar.c
	build/test-s10-machine
	$(TCC) $(CFLAGS) -o build/test-s10-public test/s10-public.c $(FORM) src/run/public.c src/run/service.c
	build/test-s10-public
	$(TCC) $(CFLAGS) -o build/test-s10-protocol test/s10-protocol.c $(FORM) $(STARK)
	build/test-s10-protocol
	$(TCC) $(CFLAGS) -o build/test-s10-fri test/s10-fri.c $(FORM) $(filter-out src/stark/prove.c,$(STARK))
	build/test-s10-fri
	mkdir -p build/s10/cases
	$(TCC) $(CFLAGS) -o build/test-s10 test/s10.c
	build/test-s10

# Compare each statement with the independently exercised STARK gate.
check-s11: check-s10 s11
	$(TCC) $(CFLAGS) -o build/test-s11-protocol test/s11-protocol.c $(FORM) $(STARK) $(LIGERO)
	build/test-s11-protocol
	$(TCC) $(CFLAGS) -o build/test-s11-trace test/s11-trace.c src/run/scalar.c \
		src/run/public.c $(FORM) $(STARK) $(LIGERO)
	build/test-s11-trace
	$(TCC) $(CFLAGS) -o build/test-s11-oracle test/s11-oracle.c $(FORM) \
		$(filter-out src/ligero/prove.c,$(LIGERO))
	build/test-s11-oracle
	$(TCC) $(CFLAGS) -DCCRandomGenerateBytes=fixtureRandom -o build/test-s11-entropy \
		test/s11-entropy.c $(FORM) $(LIGERO)
	build/test-s11-entropy
	mkdir -p build/s11/cases
	$(TCC) $(CFLAGS) -DTEST_LIGERO -o build/test-s11 test/s10.c
	build/test-s11
	cmp build/s10/receipts build/s11/receipts

check-s12: check-host check-pins check-profile r3 s11 s12
	$(TCC) $(CFLAGS) -Ibuild/sqlite -o build/test-s12 test/s12.c build/sqlite/sqlite3.o
	build/test-s12

# Separate measurement on the trusted examples in study/. Requires the
# pinned offline tokenizer, Python and rustc. Never part of make check.
.PHONY: check-study
check-study: build/langc
	shasum -a 256 -c --quiet study/inputs.sha256
	mkdir -p build/study
	$(CC) $(CLANG_FLAGS) study/client.c
	$(TCC) $(CFLAGS) -o build/test-study study/client.c
	build/test-study
	cmp study/results.tsv build/study/results.tsv

check: check-corpus-pins check-clang check-profile check-m0 check-store check-s4 check-m1 check-m2 check-m3 check-m4 check-m5 check-m6 check-m7 check-corpus check-s9 check-s10 check-s11 check-s12 kit

clean:
	rm -rf build
