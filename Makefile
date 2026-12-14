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
KERNEL = src/front/base.c src/front/lexer.c src/front/parser.c \
         src/kernel/core.c src/kernel/dim.c src/kernel/check.c \
         src/kernel/eval.c src/kernel/kan.c src/kernel/scalar.c src/kernel/module.c \
         src/kernel/replay.c
KH = src/front/ast.h src/front/base.h src/front/front.h src/front/lexer.h \
     src/front/parser.h src/kernel/digest.h src/kernel/dim.h src/kernel/entry.h \
     src/kernel/kernel.h src/kernel/limits.h src/kernel/replay.h
DRIVER = src/kernel/main.c $(KERNEL) build/prelude.c
MEMORY_TEST = test/m0-memory.c $(filter-out src/front/base.c src/kernel/main.c,$(DRIVER))
KFLAGS = -DWARRANT_KERNEL
PROFILE = profiles/darwin-arm64-c11.json profiles/compiler.sha256 profiles/headers.sha256 \
          profiles/fixture.sha256 profiles/carry.c profiles/words.c profiles/macros.c
INPUTS = Makefile PIN LICENSE-APACHE LICENSE-MIT docs/TRUST.md docs/REPLAY.md docs/SAFETY.md gen/embed.c \
         kernel/prelude.lang $(PROFILE) $(KH) $(DRIVER)

.PHONY: build check check-clang check-host check-profile profile-run check-pins check-dim check-memory check-m0 kit kit-run clean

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

build/langc: $(DRIVER) $(KH) build/inputs.c Makefile
	$(TCC) $(CFLAGS) $(KFLAGS) -o $@ $(DRIVER)

build/kit/build/langc: $(SRC) $(HEADERS) build/domain.c Makefile
	mkdir -p build/kit/build
	$(TCC) $(CFLAGS) -o $@ $(SRC) build/domain.c

build/kit/test build/kit/examples:
	mkdir -p build/kit
	ln -s ../../$(@F) $@

build/fronttool: $(FRONT_TOOL) $(HEADERS) | check-host
	mkdir -p build
	$(TCC) $(CFLAGS) -o build/fronttool $(FRONT_TOOL)

check-clang: build/domain.c build/prelude.c build/inputs.c
	$(CC) $(CLANG_FLAGS) $(KFLAGS) $(DRIVER)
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
# Keep these probes separate from both C99 builds.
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

check-memory: build/inputs.c build/prelude.c
	$(TCC) $(CFLAGS) $(KFLAGS) -o build/m0-memory $(MEMORY_TEST)
	build/m0-memory > build/m0-memory.log 2>&1

check-m0: check-pins check-dim check-memory
	mkdir -p build/m0
	$(TCC) $(CFLAGS) -run test/m0-limits.c
	$(TCC) $(CFLAGS) -run test/m0-digest.c
	$(TCC) $(CFLAGS) -o build/m0-tests test/m0.c
	build/m0-tests

check: check-clang check-profile check-m0 kit

clean:
	rm -rf build
