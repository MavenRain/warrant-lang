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
M1_LIB = test/kernel/adder.lang proofs/m1/words.lang proofs/m1/compare.lang \
         proofs/m1/decode.lang proofs/m1/prefix.lang proofs/m1/arithmetic.lang \
         proofs/m1/radix.lang proofs/m1/values.lang proofs/m1/flags.lang \
         proofs/m1/exact.lang proofs/m1/comparisons.lang proofs/m1/difference.lang \
         proofs/m1/ranges.lang proofs/m1/ties.lang proofs/m1/meaning.lang \
         proofs/m1/evaluator.lang proofs/m1/orders.lang proofs/m1/plans.lang \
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
KERNEL_INPUTS = src/front/base.c src/front/lexer.c src/front/parser.c \
         src/kernel/core.c src/kernel/dim.c src/kernel/check.c \
         src/kernel/eval.c src/kernel/kan.c src/kernel/scalar.c src/kernel/module.c \
         src/kernel/replay.c $(STORE) $(M1) $(FLOW)
# Both grammars use the file-private rules in the two M1 sources.
# flow/parse.c includes them. Keep them in the inventory in S5 order.
KERNEL = $(filter-out src/m1/parser.c src/m1/tokens.c,$(KERNEL_INPUTS))
KH = src/front/ast.h src/front/base.h src/front/front.h src/front/lexer.h \
     src/front/parser.h src/kernel/digest.h src/kernel/dim.h src/kernel/entry.h \
     src/kernel/kernel.h src/kernel/limits.h src/kernel/replay.h \
     src/store/store.h src/store/internal.h src/m1/m1.h src/flow/flow.h
DRIVER = src/kernel/main.c $(KERNEL) build/prelude.c
MEMORY_TEST = test/m0-memory.c $(filter-out src/front/base.c src/kernel/main.c,$(DRIVER))
KFLAGS = -DWARRANT_KERNEL -Ibuild/sqlite
PROFILE = profiles/darwin-arm64-c11.json profiles/compiler.sha256 profiles/headers.sha256 \
          profiles/fixture.sha256 profiles/carry.c profiles/words.c profiles/macros.c
INPUTS = Makefile PIN LICENSE-APACHE LICENSE-MIT docs/TRUST.md docs/REPLAY.md docs/SAFETY.md docs/STORE.md \
         docs/M1.md docs/FLOW.md gen/embed.c \
         kernel/prelude.lang $(PROFILE) $(KH) src/kernel/main.c $(KERNEL_INPUTS) build/prelude.c \
         $(M1_LIB) $(M1_CLAIMS) $(FLOW_LIB) $(LOOP_LIB) $(SQLITE_INPUTS)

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

build/langc: $(DRIVER) $(KH) build/inputs.c Makefile $(SQLITE)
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
	$(CC) $(CLANG_FLAGS) test/m2.c test/m3.c
	$(CC) $(CLANG_FLAGS) test/s4.c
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
check-profile: check-host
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

check: check-clang check-profile check-m0 check-store check-s4 check-m1 check-m2 check-m3 kit

clean:
	rm -rf build
