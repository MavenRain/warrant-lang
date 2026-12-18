# Local source release

**Checked source claims for the documented sequential TinyCC C11 profile on AArch64 Darwin.**

Profile SHA-256
`bd297a81fd0d61c44173f5011dc383f8d50bf36d4213a7cc9bd7d701b1cc146c`.

Use this label only with the [pinned toolchain](../PIN), the seven
[profile files](../profiles), the [trust inventory](TRUST.md) and
the exact productions below. It excludes full ISO conformance,
general concurrent C and guarantees about generated binaries.
Each unit is checked under one grammar. Features from different
grammars cannot be freely mixed.

The [S9 executable](WASM.md) checks scalar Warrant programs and
their Wasm entries. Its host, format and limits are pinned separately.
It never runs a C submission.

The [two execution protocols](EXECUTION.md) cover bounded runs.
The [STARK](SECURITY.md) and [Ligero](LIGERO.md) security assumptions
are separate from the C source claims. Use fresh randomness for each proof.

## Quick check

Start at the source root on the pinned machine. Use the local
`build/langc`. Keep each command on its own line.

```text
make build
make check-pins
make check-profile
make check-corpus-pins
make check-corpus
make check-s9
make check-s10 check-s11
make check-s12
make check
```

The last command also runs the original kit. The [checkout guide](../AGENTS.md)
lists individual gates. The [README](../README.md#try-the-sample)
gives the complete examples. The host compiler uses C99. Only fixed
target comparison fixtures run as C11. Submitted C is data.

The S13 host tests have no make target. They are not part of
`make check`. After `make build`, run them by hand:

```text
mkdir -p build/s13
cat proofs/s13/billing.lang proofs/s13/billing-law.lang proofs/s13/settle.lang proofs/s13/settle-law.lang > build/s13/checked.lang
tcc -std=c99 -Wall -Werror -Isrc -Ibuild/sqlite -o build/test-s13 test/s13.c build/sqlite/sqlite3.o
build/test-s13
```

They cover the published S13 terms and discovery files. A pass leaves
the S13 gate open. No service is deployed.

## Command reference

Use an operation prefix from this table. The first row has no prefix.

| Input | Prefix | Example statement | Required sidecar |
| --- | --- | --- | --- |
| Warrant | empty | `fullAdderStep` in [the adder](../test/kernel/adder.lang) | None |
| M1 expressions | `c-` | `carryLaw` in [carry.c](../profiles/carry.c) | None |
| M2 and M3 flow | `flow-` | `divideEuclidean`, `sumLaw` | Contracts where used, loop specification for the sum |
| M4 and M5 memory | `mem-` | `blockEdges`, `clientFailure`, `clientSuccess` | The production's layout, grants or service contract |
| M6 observations | `trace-` | `emitEquivalent`, `probeLaw`, `silentContrast` | Service contract for calls |
| M7 selected C11 | `c11-` | `constantLaw`, `selectedPrefixes`, `scanCorrect` | Service contract for the wrapper. Optional scan certificate |

For example, prefix `trace-` and operation `goal` give `trace-goal`.
For C place any `--spec SIDECAR` or `--cert CERT` immediately after
the source. The same input names and bytes are used for replay.

| Operation and arguments | Result |
| --- | --- |
| `import FILE` for C | Checked source translation, type and location evidence |
| `terms FILE CLAIM` for C | Reconstructed Warrant program with the claim |
| `eval FILE FUNCTION ARGS...` | One concrete evaluation under the documented argument convention |
| `goal FILE CLAIM` | Statement to review before considering a record |
| `prove FILE --expect GOAL -o RECORD` | Check the expected statement and write the full record |
| `replay FILE --expect GOAL --offline RECORD` | Rebuild and recheck with zero search |
| `c11-suggest FILE [--steps N]` | Locally checked four-row proposal for the scan production |
| `--db FILE` followed by a [store command](STORE.md#command-reference) | Work with a checked version or query its evidence |

Proof and replay allow a smaller `--fuel N` or `--conversion N` at
the end. See [resource limits and verdicts](REPLAY.md#limits-and-verdicts).
Only a `PROVED` claim succeeds. A checked counterexample prints
`REFUTED` and exits one. A syntax refusal, damaged input or open
obligation also exits one with a distinct reason. Tool and usage
errors exit two and fail the gate. Import, evaluation and suggestion
output grant no proof status.

## Coverage

These are the admission rules. The linked host suites verify the
named cases and their diagnostics. Read the linked proof libraries
for the quantified statements. A ground model comparison alone
never certifies an input.

| Feature and source rules | Checked semantics | Accepted example | Negative control |
| --- | --- | --- | --- |
| [M0 kernel](TRUST.md#internal-types-and-conversion) | [Paths, direction, Glue and words](../test/kernel) | `fullAdderStep`, `univalence.goal` | [Bad faces, reversed direction and stale inputs](../test/m0.c) |
| [Finite R3 structures](R3.md) | [Response trees, observations and two-sided actions](../proofs/r3) | `suffixOrder` | [Reversed suffixes](../test/r3/bad-suffix.lang) |
| [M1 identifiers, expressions, conversions and carries](M1.md) | [Typed evaluation and bit arithmetic](../proofs/m1) | `carryLaw`, `helperLaw` | [Changed comparison](../test/m1/bad-source.c) gives a checked witness |
| [M2 blocks, branches, sequencing, calls, division and shifts](FLOW.md) | [Guard premises and call summaries](../proofs/m2) | `divideEuclidean`, `callLaw` | [Early divide, unset read, order and excessive shift](../test/m2.c) |
| [M3 loops](FLOW.md) | [Inductive execution, invariants, descent and partial claims](../proofs/m3) | `sumLaw`, `sumPartial`, `largestBound` | [Weak invariant, missing increment and wrong location](../test/m3.c) |
| [M4 automatic objects, structs, arrays and the fixed block](MEMORY.md) | [Layout, masks, update, frame and prefix paths](../proofs/m4) | `quadUpdate`, `blockEdges` | [Wrong offset, dead or unset read and admitted index four](../test/m4.c) |
| [M5 word regions, copying and allocation](MEMORY.md#word-regions) | [Provenance, bounds, grants, lifetime and byte counts](../proofs/m5) | `wordsLaw`, `copyLaw`, both client outcomes | [One-past load, alias, unchecked reserve, use after release, double release and leak](../test/m5.c) |
| [M6 service calls](TRACE.md) | [Finite bind, world transitions, completion and both behavior maps](../proofs/m6) | `probeLaw`, `emitEquivalent`, `emitExamples` | [Swap, repeat and continue on failure](../test/m6.c) |
| [M6 empty return and silent loop](TRACE.md#source-and-claims) | [Running invariant](../proofs/m6/progress-law.lang) | `silentContrast` | [False silent law](../test/m6/bad-silent.lang) |
| [M7 assertions and alignment](C11.md#integer-constants) | [Compatible types, promotions, alignment and casts](../proofs/m7/types.lang) | [Alignment](../test/m7/alignment.c) and [conversions](../test/m7/conversion.c) | [False assertion](../test/m7/false.c) and [wrong alignment](../test/m7/bad-align.c) |
| [M7 signed operators](C11.md#integer-constants) | [Sign, range, quotient and remainder](../proofs/m7/range.lang) | [Signed boundaries](../test/m7/signed.c) | [Overflow, zero divisor and minimum divided or reduced by -1](../test/m7.c) |
| [M7 generic expressions](C11.md#selection-and-demand) | [Selection](../proofs/m7/checks.lang), [demand](../src/c11/terms.c) and [calls](../proofs/m7/selected.lang) | `generic.goal`, `selectedPrefixes` | [Dead duplicate](../test/m7/dead-duplicate.c), [selected zero divisor](../test/m7/selected-zero.c), [reversed calls](../test/m7/wrong-selection.c) |
| [M7 two-slot scan and optional proposals](C11.md#a-two-slot-loop) | [Counters, branches, heads, frame and return](../proofs/m7/scan.lang) | Manual and certified `scanCorrect` in both orders | [Alter each row, truncate it or exhaust a budget](../test/m7.c) |

The four functions `nl_eq`, `nl_le`, `nl_carry` and `nl_div`
in [helpers.c](../test/m1/helpers.c) and [divide.c](../test/m2/divide.c)
come from Errand's C99 generator. The extracted function bodies match
`src/c99.c` lines 249 to 254 at
`6e2f63ef95ab55cdcb1518089db327af6e8160a0`, file SHA-256
`02635d4e63307cb41b3a0151b92676d6f7868da7e756418770d02ab3cdd721d0`.
Decode the generator's newlines and compare the four definitions
without the surrounding include, blank lines and comparison function.
The [calibration](../test/m7/independent.c) is independently written.
These files ship with the package. No checkout of Errand is needed
for their proofs.

## Corpus v1

[The matrix](../corpus/v1.cases) gives the class, unique case
name, required result, checker arguments and, on every negative
non-timeout row, the expected diagnostic site and reason in each row. The
[driver](../test/corpus.c) owns the record path. It obtains the
claim name and digest from the reviewed goal file. It starts fresh
checker processes and requires the exact outcome, exit, witness and reason.
For every positive and the checked counterexample it compares the
full receipt with an offline replay. An unexpected success fails
the gate. The log is `build/corpus/commands.log`. Compare
`build/corpus/outcomes.txt` with the first three fields of the matrix.

| Case class | Cases | Proved | Refuted | Invalid | Unsupported | Open |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| Required proofs | 94 | 94 | 0 | 0 | 0 | 0 |
| Mutations and missing premises | 42 | 0 | 1 | 21 | 0 | 20 |
| Unsupported input | 21 | 0 | 0 | 0 | 21 | 0 |
| Resource limits | 8 | 0 | 0 | 0 | 0 | 8 |
| **Total** | **165** | **94** | **1** | **21** | **21** | **28** |

The 94 proof routes include the alternate allocator client with
[its own goal](../corpus/client-alt.goal) and two additional
certificate routes. The carry counterexample is a checked witness
to a false claim. Each trace discrepancy is a positive theorem about
a difference. The attempted agreement on those inputs stays open.
An open result never implies falsity. The matrix includes missing
evidence, unsupported syntax, wrong contracts and a one-byte
truncation of a newly produced record.

The eight limits force conversion or check exhaustion, a wall
deadline, nine assertions and each of the four suggestion
boundaries. The test driver opens a FIFO, waits for the checker to
connect, writes one source byte, and holds the stream open. After
50 ms it terminates and reaps that child and verifies empty output
and absence of a record. `OPEN TIMEOUT` is the driver's classification
of this interrupted run. No theorem is inferred from a timeout.

[The content list](../corpus/v1.sha256) pins 1,126 files under
`corpus`, `domain`, `examples`, `formers`, `kernel/goals`, `memory`,
`probe`, `profiles`, `proofs` and `test`, excluding the list itself.
This covers the exact mutation drivers and their starting inputs
as well as static fixtures. The version is locked in the
[Makefile](../Makefile), itself in the checker inventory. After
reviewing a change, compare a candidate list generated in a clean
source tree with the pinned one. This maintenance command requires
`fd`, zero-delimited sorting and `xargs`.

```text
fd --hidden --no-ignore --type f --exclude v1.sha256 --print0 . corpus domain examples formers kernel/goals memory probe profiles proofs test | env LC_ALL=C sort -z | xargs -0 shasum -a 256 > build/candidate.sha256
diff -u corpus/v1.sha256 build/candidate.sha256
shasum -a 256 build/candidate.sha256
```

Resolve every difference before changing the list or its digest.
Then review [the checker lock](REPLAY.md#changing-the-release)
separately. No test refreshes a pin. The direct cases supplement
the complete [per-stage suites](VALIDATION.md). In particular the
104 finite R3 records have a separate test driver and offline gate.
The release exchange covers 236 records per direction, with 235
proved routes and one checked counterexample. The three S12 laws
and the carry proposal extend the 232 earlier routes. Each scan
and the carry statement have two derivations. Keep
the two temporary store revision controls separate. Use matching
relative paths when comparing those changed-source records.

## Rebuild the package

Use the reviewed Git **tree** ID as `TREE` below. For a staged
candidate use `git write-tree`. For a recorded version obtain the
tree with `git rev-parse HEAD^{tree}`. Use a new output directory
outside the checkout as `OUT`. The recipe uses Git 2.50.1 (Apple
Git-155) and Apple gzip 479. Fix the time, permission mask, path
prefix and compression metadata. Do not include a Git directory,
local builds, databases, logs or offered records. The archive names
keep `warrant-s12`. S13 adds terms and metadata and no new package
format. The published S13 tree has tag `v0.13.0`.

```text
git -c tar.umask=0022 archive --format=tar --mtime=2000-01-01T00:00:00Z --prefix=warrant-s12/ --output=OUT/warrant-s12.tar TREE
gzip -n -9 -c OUT/warrant-s12.tar > OUT/warrant-s12.tar.gz
shasum -a 256 OUT/warrant-s12.tar.gz
tar -xzf OUT/warrant-s12.tar.gz -C OUT
```

Repeat in a second fresh directory and compare archive bytes.
Compare each extracted source with the independent index manifest.
Inside each extracted root run the quick check above. The build and
tests require the [local tools](../PIN). No proof server or network
access is needed. Run the examples from the package root so source
names and preprocessing evidence stay stable.

### Offline exchange

1. Rebuild in two clean directories. Compare all four locked
   products and the generated evaluator and model results. Verify
   the [seven original profile inputs](../profiles), target layout
   and preprocessing observations. Review each independent goal
   using its source and sidecar before accepting any record.
2. Run the [per-stage gates](../AGENTS.md) and the cumulative gate.
   Save the complete records. The [matrix](../corpus/v1.cases)
   enumerates the direct proof calls. Append `-o RECORD` to a
   proof invocation to keep its result. Use the checked witness
   row too. Include the [R3 records](REPLAY.md#r3-records),
   [18 S9 records](REPLAY.md#checked-wasm-records),
   [eight S10 and seven S11 records](REPLAY.md#execution-records)
   and [four S12 routes](REPLAY.md#agent-records). Check the
   [example lock](../kernel/S9.sha256) in both directories.
3. In the receiving directory keep the local input paths and
   `--expect` pin. Replace `prove` by `replay` in the operation and
   `-o RECORD` by `--offline OTHER_RECORD`. Use the receiving
   checker. Require `search=0`. Compare the complete record bytes
   and all theorem, goal, assumption and dependency identities.
   Preserve the proposal bytes for the extra carry route. Repeat
   in the opposite direction. Compare the [Skill](../SKILL.md) examples,
   structured check results and local tool transcripts too.
4. Separately [exchange execution proofs](REPLAY.md#execution-records)
   for STARK and Ligero both ways. Compare the public statements and receipts.
   Keep each set of randomized proofs with its own measurements.
5. Preserve any discrepancy. An unexpected acceptance stops release.
   Invalidate dependent results, keep the reproducer as a regression
   and repeat the affected gates before releasing again.

This is a local source package. The host and preprocessing trust
boundary, external service contracts and bounded grammars still
apply. The target remains the checked scalar Wasm launcher.
This package includes the S13 terms and discovery files as text.
It includes no service, deployment or payment configuration.
The S13 gate is open.
