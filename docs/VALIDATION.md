# Validation

## S12

Use two fresh exports and the [package procedure](RELEASE.md). Keep
the complete S11 campaign below. Verify both inventories before using
the checker. Derive the 232 inherited pins plus the three [new
statements](../kernel/goals/s12) from their local sources. Check both
scan certificates and the alternate client too. Use the independent M1
pin for both carry routes.

Run `make check-s12` and repeat it under `make check`. The
[C client](../test/s12.c) runs the local TinyCC checker in child
processes. It tests these boundaries.

| Check | Expected result |
|---|---|
| Models | Each law fails without its dependency. Complete all three, replay offline and reject the peer, count and first-error mutations. |
| Printer | Require a byte-stable second print, unchanged goal digests and preserved comments. Keep a type error failing. Refuse syntax, depth and size violations without partial text. |
| JSON | Parse answers independently with the pinned SQLite JSON reader. Check token spans, hints, the completed prefix, applied aliases, inferred laws, a pair of proofs and a bare proposition. |
| Carry | Check the alternative proof, then replay with the exact source, profile and goal. Refuse a wrong type, an extra declaration, an incorrect proof, an open hole, stale inputs, altered or truncated evidence and output aliases. Check 32768 bytes and one byte over. |
| [MCP](../test/s12-mcp.h) | Compare the file and stdio receipts, proposal bytes and counterexample. Test initialization, tool schemas, silent notifications, malformed text, duplicate keys, pins, IDs, message and nesting bounds, frame recovery and EOF. |

Repeat [the Skill](../SKILL.md) and the [separate study](../study/README.md).
Compare all tool transcripts across fresh builds. Keep all generated
answers, keys, logs, databases, binaries and proof artifacts out of the
index. Exchange 236 records in each direction with zero search. Require
235 proved routes and one refutation. Keep both store revisions apart.
Derive a common execution statement locally for each replay. Prove it
under STARK and Ligero and check the peer proof in both directions.
Retain the two launcher states, 53 offline cases, public refusals and
the six row bounds. Compare complete receipts and deterministic
products independently of fresh proof randomness.

## S11, 2026-12-16

Run the [release procedure](RELEASE.md) on two independent exports.
Keep the S10 checks below. Run `make check-s10 check-s11` and repeat
under `make check`. The S11 target includes S10. Each invocation uses
its own TinyCC checker. No submitted C is executed.

| Check | Required evidence |
|---|---|
| [Model](../proofs/s11) | Check seven independent pins and 15 declaration-specific failures. Prove and replay every law with matching identities and zero search. |
| [Protocol](../test/s11-protocol.c) | Use independent assignments, a receiver without a witness and fresh masks. Change shape, address, statement, protocol, coefficients, salts, path, framing, products, first equation and padding. |
| [Independent sender](../test/s11-oracle.c) | Link without the production prover. Accept last degrees 1791, 2814 and 3582. Reject each next degree, bad sum, remainder, field aliases, wrong weight, relation and transcript with newly constructed paths. |
| [Entropy](../test/s11-entropy.c) | Fail each of 75 calls in a deterministic minimum example. Test 511 and 512 rejected candidates and zero verifier draws. Never link the fixture into the checker. |
| [Trace mutations](../test/s11-trace.c) | Preserve every gate product and the public digest. Both verifiers must reject changes to initialization, a write, a read, halt, final padding, step, response and verdict. |
| [Shared gate](../test/s10.c) | Check the same 40 launch and 13 public cases. Compare all statements and receipts. Repeat the file, syntax, resource and semantic [refusals](../test/s10-mutations.h). Reject each proof under the other verifier. |

Use the [offline procedure](REPLAY.md#execution-records) in both
directions. Compare 232 ordinary records, 231 proved routes and the
same checked counterexample. Keep revision controls separate. Compare
the complete identities. Require zero search and verify each execution
proof with local statements, including every replay and all six row
bounds. Preserve both launcher fixtures and distinguish fresh commitments
from deterministic products. Read the [Ligero review](LIGERO.md)
and [STARK review](SECURITY.md) for remaining obligations.

## S10, 2026-12-16

Start with a clean release. Verify the corpus, build and S9 locks
separately. Independently derive goals before seeing records. Run
`make check-s10` and repeat under `make check`. The new gate uses
TinyCC for the checker and C99 host tests. It runs no C submission.

| Check | Required evidence |
|---|---|
| [Laws](../test/s10-laws.h) | Check the combined model, all eight statement pins and 16 declaration-specific failures. Prove and replay each law with matching identities and zero search. |
| [Field](../test/s10-field.c) | Check uninitialized fail-closed guards, canonical residues, independent byte arithmetic, roots, inverse transforms and shifted evaluation. |
| [Rows](../test/s10-relation.c) | Check the exact bound and first failure. Change each of the 3,072 cells of the minimum instance. |
| [Machine](../test/s10-machine.c) | Check word boundaries, calls, scratch reads and result consistency. |
| [Public steps](../test/s10-public.c) | Check journal counters, response, service history, read and write arguments, store and frame. |
| [Protocol](../test/s10-protocol.c) | Check uninitialized fail-closed guards, distinct proofs and reject bad assignments, commitments, paths, challenges, truncation and trailing bytes. |
| [Independent FRI](../test/s10-fri.c) | Link without the production prover. With valid openings accept degree 2,047 and reject degree 2,048 and a wrong fold. |
| [Commands](../test/s10.c) | Prove and verify all 40 S9 comparison and boundary cases, then 13 public executions. Include replay, the checked counterexample, both budget stops and service responses. |
| [Refusals](../test/s10-mutations.h) | Check manifest and machine, records, verdict, public result, disclosure, resources, file bounds, symlinks, FIFOs, ENOENT, empty destinations, syntax exit codes, projection isolation, proof bytes and output preservation. Distinguish pre-entry refusal from a result mismatch after entry. |

Repeat the [offline exchange](RELEASE.md#offline-exchange) in both
directions with each receiver's checker, inputs and pins. Compare
225 ordinary records including 224 proved routes and one checked
counterexample. Keep revision controls separate. Compare 53 run
statements and receipts and verify both randomized proof sets.
See [the security review](SECURITY.md) for the limits of these tests.

## S9, 2026-12-15

Start at the reviewed S8 commit
`bd67551d337c00163acaead3e79ae0671223b09e`. Preserve its statement,
profile and prelude bytes. Repeat every S8 gate below. At this
baseline the command and case counts in the S8 table still apply.
Keep the two trace directions, silent progress, signed conversions,
selection, counterexample, alternate client and both scan routes.
Check the [corpus](RELEASE.md#corpus-v1) separately from the build
and [example locks](REPLAY.md#changing-the-release).

Use two clean exports. Follow the [checkout guide](../AGENTS.md)
and [launcher example](WASM.md). Derive the [independent goals](REPLAY.md#checked-wasm-records)
before looking at proposed records. Run `make check-s9` separately
and as part of `make check` in each export.

| Check | Required evidence |
| --- | --- |
| [Warrant](../test/s9-proof.h) | Check the complete model, verify goal and fixture directory inventories, reject 19 wrong laws at their pinned declarations, prove and replay 18 independent statements with zero search, and refuse four damaged S9 replay controls. |
| [Comparison](../test/s9-compare.h) | Compare the evaluator, common machine, Node and checked launcher on 37 rows and three [boundary cases](../test/s9-limits.h), validate emitted modules with `wasm-validate`, and check value, declared status, cost and canonical response bytes. |
| [Mutations](../test/s9-mutations.h) | Pin 213 damaged artifacts. Require 68 manifest, 32 module, 54 request and 59 response refusals. Include every manifest field, changed functions and valid Wasm with an import or a trapping start. Never instantiate a mutation. |
| [Limits](../test/s9.c) | Require all 660 commands. Test unsafe sources, CLI syntax refusals, `machine` refusals, pre-existing output preservation, long-export manifest refusals, symlink and FIFO refusals, 12 and 13 parameters, 32 and 33 frames, 128 and 129 operand slots and 1,024 and 1,025 M0 steps. Check all four capacity options at the exact requirements and one below. |
| [Validator](../test/s9-validator.c) | Change 14 plan fields, omit a definition and alter the plan and module together. Only the identity and its restoration pass. |
| [Reservation](../test/s9-platform.c) | Check disjoint, adjacent, overlapping and wrapping addresses, exact 64 KiB stack window, segment-table audits and denying each lock in turn. Verify cleanup after partial failure and retention through a successful reservation. |
| [Native audit](../test/s9-native.c) | Decode Mach-O segments, symbols and AArch64 instructions directly from `build/langc`, run 13 negative self-tests, verify no extra callers into `_interpret`, audit `_run_reserved` and `_interpret` prologue-only stack use and bare return, and compare branch offsets, counts and stack use with the reviewed pin. |

Check the exit, diagnostic and empty result of each rejected launch.
The accepted status examples return both success and failure. Review
the single entry edge and the [proof and capacity argument](WASM.md).
Host tests and disassembly alone cannot establish it. Compare the
nine generated products against [their pins](../kernel/S9.sha256).
The S9 [exchange](RELEASE.md#offline-exchange) covers 217 records
in each direction. Require byte equality, matching theorem,
assumption and dependency identities and zero search. Also reject
a stale S8 record. Repeat the package check in two fresh directories.

## S8, 2026-12-15

Start at the reviewed S7 commit
`9ca6a8ee1e1603750c85002c1fa9a2efcef2a147`. Keep the earlier
statement files, prelude and profile bytes fixed. Verify the review
changes, including the alternate client. The [release procedure](RELEASE.md)
separates corpus pins, the [build lock](REPLAY.md#changing-the-release)
and independently reviewed goals. A new rule inventory changes theorem
identities. Rebuild earlier records. Reject stale S7 records.

Use two clean exports and the checker built in each. Run the
[commands](../AGENTS.md), including individual gates, before
`make check`. Verify these denominators.

| Gate | Required evidence |
| --- | --- |
| Host and M0 | Compiler, layout, header and preprocessing pins, Clang checks, 393 M0 checks and the separate limits, dimensions, memory and digest tests |
| Store | 628 commands, 30937 checks, 37 obligation refusals and 46 unchanged views |
| S4 | 353 commands, 104 replayed proofs, 44 rejected terms, four preserved roots and one finite refutation |
| M1 | 313 commands, eight goals including the witness, 70 grammar refusals and 65536 byte pairs |
| M2 | 222 commands, 14 goals and 4864 model cases |
| M3 | 138 commands, 11 goals and 512 model cases |
| M4 | 224 commands, 12 goals and 68 model cases |
| M5 | 334 commands, 22 goals and 82 model cases. Also prove and replay the alternate client in corpus v1. |
| [M6](../test/m6.c) | 295 commands, seven goals and 164 model cases |
| [M7](../test/m7.c) | 452 commands, eight goals, two more certificate routes and 180 model cases |
| [Corpus v1](RELEASE.md#corpus-v1) | 165 named cases, 261 commands. Verify all outcome counts and the content list. |
| Kit | 813 original comparisons, zero mismatches. Keep its checker isolated from Warrant claims. |

For M6 inspect the source translation, both two-word commands,
the independently specified outcome and the maps in both directions.
Check success, failure at either site, history-dependent responses,
the frame, log capacity, swapped or repeated output, continuation
after failure and silent running. Require the exact contract and
mutate the program, record and observer. Preserve the prior store
root on failure. Replay the renamed record after export.

For M7 check signed endpoints and promotions, negative division,
remainder, narrow unsigned conversion, compatible types, typed but
skipped expressions and selected effects. Mutate the type, demand
and value of individual nodes. Check bad syntax, stale certificates,
changed guards, word wrap, all loop heads and both disjoint reads.
Damage each proposal row independently. Exercise the manual route
without a proposal. Check matching goals, theorem and assumptions
and different dependency hashes for the two proof routes. Refuse
the other route's record. Check store replacement and rollback.

Only fixed C11 models run on the two compilers. Compare their grids
with the evaluator. Use [cross replay](REPLAY.md#trace-and-c11-records)
for every proof and the carry counterexample with the receiving
checker's own goals. Compare records, identities and zero search.
Preserve the first failure. A false acceptance blocks the release.

## S7, 2026-12-15

The starting point is the reviewed S6 commit
`6351e4641abc21f2bd9030ac1def625c395403f9`. Preserve every earlier
statement pin, the prelude and the seven profile files. Review the
[ledger](MEMORY.md), [trust additions](TRUST.md#memory-boundary),
[lock](REPLAY.md#changing-the-release) and independent goals separately.

Run `make check-profile`, `make check-m1`, `make check-m4` and
`make check-m5`. Run `make check` for the cumulative gate. In each
fresh export use the local `build/langc`. Recompute each goal from
source and the matching sidecar before reading an offered record.
The [driver](../test/flow.h) checks the complete pin directory,
emitted proof terms, translation, proof and offline receipt. Inspect
`commands.log`, `grid.txt`, programs, source maps and records under
`build/m4/` and `build/m5/`. Use [cross replay](REPLAY.md#memory-records)
in both directions. The prior release must fail the new identity check.

| Gate | Required checks |
|---|---|
| Layout | Compare both C11 probes with the pinned text. In the [private profile test](../test/m1/profile.h) alter each measurement and the accepted copy separately. Require a stale result, then check clean import. |
| [M4](../test/m4.c) | 224 commands, 12 independent goals. Check scopes, shadowing, zero fill, masks, retirement, the four disjoint update cases with index round-trip and `auto1V0` checks, padded struct copies, every prefix length with threaded `BlockState` and four-term equality. |
| M4 refusals | Check the exact read at index four, an uninitialized read, a dead object, an unchanged variant and a wrong field offset. Exclude unions, bit-fields, variable extents, type punning, byte comparison, unsupported `local_` syntax, sidecars on locals, surplus annotations, dangling or repeated `--spec` and source, sidecar, scope and object ceilings. Change a returned word and a term of the unrolled expression and require proof failures. |
| [M5](../test/m5.c) | 334 commands, 22 independent goals. Check provenance non-attachability against `attached`, end formation, `MayWrite`/`MayRead` sharing permissions, sum, disjoint copy, frames, fresh storage, prior-history preservation, byte count, both allocation outcomes, internal-view erasure, cleanup and no escape. |
| M5 refusals | Require distinct `MEM_SEPARATION`, `MEM_ONE_PAST`, `MEM_AFTER_RELEASE`, `MEM_DOUBLE_RELEASE` and `MEM_CLEANUP` diagnostics with source locations (including pre-copy live-allocation exits). Also test raw storage, read-only writes in sidecars and C bodies, alignment, pointer casts, cross-object ordering at the operator token, missing or weak overflow guards, wrong byte count, surplus annotations, loop location, writes, variant and external-prototype or arity `mem-eval` refusals. |
| [Fixed comparisons](../test/memory.h) | Compare TinyCC and Clang on 68 [M4](../test/m4/model.c) and 82 [M5](../test/m5/model.c) defined cases. Compare every row with the typed interpreter. Include zero, wrap, local arrays and `alternate.c`, the last byte count, the first overflow, simulated allocation failure and small real allocations. |
| Controls | Check bad proofs of bounds, masks, type, frame, `BlockState` preservation, freshness, post-release history, stale and retired `attached` grants, permission and release with exact declaration and mismatch diagnostics. Change record body and header fields (`source`, `annotations`, `submission` at zero steps) and truncate records. Swap success and failure. Enforce both budgets and preserve an existing output on failure. Test [store updates](STORE.md#arrays-structs-and-regions) including `--spec`, `--repair`, `rename`, standalone `export` and offline replay of exported records, and inspect rollback obligations. |

The fixed models are separate C11 programs. Never compile or run
the submitted fixtures as tests. An example comparison cannot
establish a quantified claim. The admission and execution proofs
remain part of the checked programs.

## S6, 2026-12-15

S6 starts at `87af0bbba29a1d5d01570a04e9c11334eb9dc5ae` with
the S5 review changes. Keep all earlier statement pins, the M0
prelude and the seven target inputs. Review the [source ledger](FLOW.md),
[trust boundary](TRUST.md#flow-boundary) and [release changes](REPLAY.md#changing-the-release)
separately from the new goals.

Run `make check-m2` and `make check-m3`. The [C99 driver](../test/flow.h)
checks the pin inventory, derives each expected statement without a
record and compares it with the reviewed pin. It checks the complete
generated Warrant file again with `check`, proves the named claim,
inspects the translation and compares all four identities after
offline replay. Inspect `build/m2/` and `build/m3/` for `commands.log`,
the translated programs, source maps, records and comparison tables.
Use [fresh checkouts](REPLAY.md#flow-records) for cross replay.

| Gate | Required checks |
|---|---|
| [M2](../test/m2.c) | 222 commands, 14 independent goals. Check equality, both divisor cases, a zero quotient below the divisor, exact reconstruction, the remainder bound, scopes, callers, repairs and mixed widths. |
| [Defined expressions](../test/m2/grid.h) | Compare the typed interpreter in two orders with TinyCC and Clang on 19 fixed binary functions at all 256 input pairs, including both endpoints, promotion and shift boundaries. |
| M2 refusals | Require the span and missing premise for early division, remainder, unsafe shifts, an unset read, missing return, narrowing and failed calls. Reject bad order, hidden functions, recursive and external calls. Check slot, statement, guard, visit and sidecar limits. |
| [M3](../test/m3.c) | 138 commands, 11 independent goals. Check phase safety, preservation on one and two back edges, the partial result, descent, termination, actual execution, zero and the maximum bound. Compare both bodies at 0 through 255 for 512 cases. |
| M3 refusals | Reject wrong source, location, frame, writes, initialization, guard, back edge, body safety and exit. Check the weak invariant and missing increment separately. Refuse other loop forms and exits. Attempt the rank proof on an unchanged body. |
| Proof controls | Require kernel diagnostics for invalid guard, order, counter reset, width, rank, induction, exit and unrolling proofs. Exhausting the interpreter on maximum input cannot decide the theorem. |
| Records and updates | Change source, sidecar, dependencies, terms and proof evidence. Require rejection, including after truncation. Check reduced budgets, failed output publication and atomic rollback. Check both old and new records after a successful update. |

Only fixed, defined C11 models enter the two compiler comparisons.
Do not compile the negative fixtures. The universal results come
from checked terms. Run `make check` for all gates together.

## S5, 2026-12-14

S5 starts at `ea66b9dc684a7fdd7bdbc2d6e7783e8fcd3deb13` with the
S4 review changes. It retains the M0 prelude, profile measurements
and all M0 and R3 statement pins. The [new trust inputs](TRUST.md)
cover conversion, source binding, C semantics and stored groups.
The [release procedure](REPLAY.md#changing-the-release) compares
fresh builds, records and identities.

Run `make check-m1`. The [C driver](../test/m1.c) invokes the
local checker and independent models in separate processes. The
suite runs 313 commands (including 5 S7 layout-probe commands in
`test/m1/profile.h`) and includes 70 grammar refusals. It checks
the inventory of goals and fixtures before testing. Read
`build/m1-tests.log` for arguments, exits, sizes, diagnostics,
measurements and small outputs. Inspect `build/m1/` for the complete
proof terms, records, identities and byte table. Run `make check`
for the earlier gates and the original kit as well.

| Check | Required result |
|---|---|
| [Source](../test/m1/cases.h) | Reject disallowed syntax, names, literals, directives, conversions and possible signed overflow at the expected sites. Reject changed include search, macro, stream and claim-module evidence before proof checking. |
| [Limits](../test/m1/ceilings.h) | Accept 32,768 source bytes and eight parameters. Require `OPEN CHECK_LIMIT` for oversized input, token length or count, arity, depth, function count and node count. |
| [Typing and runs](../test/m1/evaluation.h) | Inspect types, conversions and spans. Compare evaluation with fixed C11 models built by TinyCC and Clang. Check 65,536 narrowed byte pairs against independent integer addition and division. |
| [Independent goals](../kernel/goals/m1) | Compare `c-goal` with each pin before record generation. Check the generated source with the ordinary kernel too. Prove and replay seven claims and replay a checked refutation. Match all identities with search zero. |
| [Proof controls](../test/m1/refusals.h) | Check all 12 failing submissions again after repairing one subterm in each, plus a positive dead-arm `choicePlan` control. Require all repairs to pass at the same budget. The original `bad-tie` stays open at `CHECK_BUDGET` and `bad-weight` stays open at `CHECK_DEPTH`. The byte controls reject the incorrect equations directly. |
| [Replay](REPLAY.md#m1-records) | Refuse a swapped or edited record, a stale statement and a renamed or edited source. Check the raw header and reconstructed submission at zero proof steps. Reject truncated or appended bytes. Preserve an existing output on failure. |
| [Transactions](../test/m1/bindings.h) | Verify the sealed record after add, replacement, rename and export. Reuse two callers on a spelling change and check U64/base64 callers under store tracing. Require repair on a changed interface. Check public names, collision blame, rollback, stale roots and retained history. |

The source add checks 276 bindings including 48 proofs. A separate
submission adds two callers. Respelling rechecks the 276 members,
rehashes both callers and replays 23 premises. The changed conversion
requires repair and checks all 279 bindings. A rename changes one
binding with zero typing or replay. On success the driver removes
its private scratch directory and retains the log and proof products.

The [mathematical proof](M1.md#arithmetic-and-carry) uses the
symbolic adder, exact decoding and the joint comparison induction.
The paired law, canonical flags, function path, three boundary pairs
and isolated helper laws all check. Only the comparison mutation
supplies a counterexample to equality. Its replay at (0,0) reports
`REFUTED` with (1,0). Omitting byte narrowing changes the model.
It gives (0,1) at (255,1) and `UNSUPPORTED C_NARROWING` for the
byte table. A stale binding gives `INVALID STALE`. An exhausted
checker leaves the obligation open.

## S4, 2026-12-14

S4 starts at `260753c6cea911121702b020c8c8e636d2856ed9`. It keeps
the S3 review changes and all previous goals. Run `make check-s4`.
The [TinyCC driver](../test/s4.c) starts one local checker per command.
It logs arguments, exit status, output size, diagnostics, measurements
and small results in `build/s4-tests.log`. It compares large views in
full. The pinned candidate ran 353 commands.

| Source | Proved and replayed | Rejected terms | Store bindings on add |
|---|---:|---:|---:|
| Commands | 35 | 19 | 128 |
| Finite responses | 42 | 18 | 181 |
| Two-sided contexts | 27 | 7 | 219 |

The [ledger](R3.md) explains the statements. The [expected goals](../kernel/goals/r3)
were selected from the declared types and their dependencies, before
record generation. The tests never refresh them. Each successful
proof and replay must agree on theorem, goal, assumptions and
dependencies, with zero search. A low conversion budget gives
`OPEN CONVERSION_LIMIT`. A substituted record or changed source gives
`INVALID STALE`. A separate closed claim about zero and two events
gives `REFUTED BIT_WITNESS` and no record. Recheck both directions
using [offline replay](REPLAY.md#r3-records).

Each [invalid term](../test/r3) is appended separately. Require its
error code and declaration. Cases include missing induction, a lost
reply or continuation, a non-set target without evidence, too few
slots, a wrong decoder, a hidden counter, an incorrect residual,
one-sided observation and reversed suffix order. Each proof program
must refuse scalar lowering without creating or replacing output.

The [independent finite model](../test/s4-model.h) checks all 16
command classes with all 256 continuations and all pairs of them.
For 32 monoid states it compares every state pair under all 1,024
contexts. Exactly 64 ordered state pairs agree everywhere. These
tests catch mistakes in the examples. Only the checker can prove
the quantified claims.

Each store case attaches a test and a specification. The command
edit spells zero as `bitNot b1`. The context edit changes the private
bit on all representatives. These edits reused three and five
dependents respectively. In the response case the new transition
changes a dependent interface. The checker requests a repair at
`noChange` and accepts the update with the 36 response definitions
resubmitted. The other three refusals change failure to success,
ignore an event or erase the representative. All four refusals
preserve the previous root and complete view. Reopen each obligation,
read the old object at the new root and compare the exported snapshot.

The reviewed release input changes cover the Makefile, trust inventory
and replay guide. The prelude and implementation are unchanged. Two
clean builds matched. Records made with the prior checker for the same
adder and cell sources were stale under the new release. Run the full
`make check` to include the earlier checks below.

## S3, 2026-12-14

S3 starts at `11f0af43c9c9c0bf5c8d127dbe9ab4eeb7e4926d`.
The S2 review changes and independent M0 goals are retained. Run
`make check-sqlite` to compare both decoded upstream sources with
the S1 hashes. Use `make check-store` to run the
[C driver](../test/s3.c) and the [interruption writer](../test/s3-crash.c).
The driver uses a new process for every CLI command. It logs arguments,
exit status, byte count and diagnostics in `build/s3-tests.log`.
Keep temporary databases under `build/`. The full gate includes this
test. See [the store guide](STORE.md) for the commands and limits.

| Check | Required observation |
|---|---|
| Identity | Alpha-renamed functions, local shadowing and equal callees share the expected object bytes. Distinct bindings keep their own callers. Reject a forced digest hit with different bytes. |
| Queries | Reopen all 12 positive kernel files and decode them for signature matching. Follow a prelude reference by hash. Remove scratch submissions before later queries. |
| Rename | With one and 512 callers, add one history row, zero editions, zero objects and zero edges. Retain prior roots and allow a vacated name to be reused. Reject a redirected or missing live binding. |
| Reuse | In the [base example](../test/store/base.lang), type one declaration and rehash five dependents. An unrelated binding stays unchanged. Switch an inferred type provider or a proof read between equal aliases, then change only one alias. |
| Refusals | Reject direct and indirect false reflexivity, a changed type head, a failed Bit test or specification, a broken universal specification, unsafe arithmetic, an invalid index and unsupported lowering. Check the site, details and old view. |
| Repair | An inferred result changes from Nat to Bit. Refuse a partial repair and a false proof. Accept all four replacements. Also check a changed `Fin` interface, a type hidden by an intermediate and persistent roles during repair. |
| Integrity | Full reads and edits detect changed source, release, object bytes, history and live names, missing edges and truncated evidence, and never publish from these damaged views. Rename checks the tip root and both named live and history bindings without walking unrelated records. |
| Concurrency | Pause a separate writer after private rows and root have reached the WAL. Reject a rival writer. Kill the first writer. Reopen and verify integrity, counts and the original view. Pin a reader across the successful edit. Reject a stale edit. |
| Export | An intact main-file copy misses a committed WAL change. Export the pinned view. Copy only that file into an empty directory. Compare current and historical queries, object contents, evidence, signatures and a saved refusal. Check integrity, DELETE journal mode and file count. Preserve occupied paths and sidecars. |

## S2, 2026-12-14

Start with the [README commands](../README.md#try-the-sample) on
the [pinned host](../PIN). Use [guard.py](../probe/guard.py) around
each command, with 1,024 MiB and 60 seconds for individual checks
and 2,048 MiB and 300 seconds for the full gate. The proof runs
also fit the smaller 512 MiB and 30 second envelope. The guard
reports wall time, polled memory and child high water. These describe
one run. See [scalar safety](SAFETY.md) for checked bounds.

The starting commit was `a9bf98507b1655af1f4b550823b815f50b4c49f5`.
Its forced build and kit gate passed. The gate reproduced S1 stdout
byte for byte in 7.907 seconds with 50.9 MiB peak sampled memory.
The unchanged shell tests ran with two temporary compiled Errand
adapters for the exact grid and text operations. They reproduced the
S1 controls, including the 646-row grid, a Unicode hit and rejection
of mismatches. The adapters are local test tools and supply no proof
rules. On other hosts the original scripts require their usual tools.

### Cumulative gate

`make check` runs corpus pin verification, strict Clang syntax checks,
the TinyCC C11 fixture, the M0, S3, S4, M1, M2, M3, M4, M5, M6, M7,
corpus v1, S9, S10 and S11 gates and the original kit in separate build paths. Use
`build/m0/tests.log` for each trial's command, exit and diagnostics.
The [C driver](../test/m0.c) checks 393 assertions including stale
vendor and memory inventory inputs and bounded speculative conversion. The arithmetic,
digest, dimension and allocation tests also run as separate native binaries.

| Gate | Checks |
|---|---|
| Target | The pinned compiler, support archive, 20 header digests, include order, macro dump, dependency file, layout probes and both line-marked streams agree. |
| Internal kernel | 12 accepted files, 56 refusals with expected diagnostics, and two independent changes to the symbolic proof. Check paths, filling, mixed substitutions, Glue, univalence, Bit, words and the adder. |
| Dimensions | The [finite test](../test/m0-dim.c) checks six independent axes over 729 partial assignments. Collapsing the two directed coordinates fails the control. |
| Allocation | The [C test](../test/m0-memory.c) checks that a zero-byte arena gives OPEN and a simulated host allocation failure gives ERROR. See `build/m0-memory.log`. |
| Scalar refusals | 20 programs fail before emission. Each test checks an absent path and an existing sentinel. The S1 overflow and proof-trap cases are among the controls. |
| Scalar acceptance | Two validated modules, 10 exports audited against disassembly, 17 evaluator and Node comparisons. Include zero, maximum words, both branches and nested calls. |
| Replay | Ten independent positive goals checked and replayed. All six verdicts exercised. Try stale inputs, altered proof and goal, a missing dependency, a changed body at the same type, and work and conversion exhaustion. |
| Kit | 10 examples, 9 parse refusals, 19 check refusals, 32 evaluations, 10 IR lowerings, 13 valid modules, 813 comparisons with zero mismatches. The review and domain regressions pass. |

The S1 trap agreement remains useful as a control. The new checker
rejects unsafe arithmetic before evaluation or output. Legacy
examples with unsupported features can fail earlier. Only the new
bounded subset is executable through `build/langc`. The [proof
example](../test/kernel/adder.lang) covers arbitrary bits. Changing
the weight on carry to one or removing a successor tick breaks
`byCases`. The previous weaker statement pin also fails.

For the independent check, export the entire index twice into empty
directories. Verify the source digests before building. Run the full
gate from each root with no sibling checkout in the build. Compare the
four [lock entries](../kernel/LOCK.sha256), exchange all ten records
and replay offline in both directions. Compare the complete records
and all four reported identities. See [replay](REPLAY.md) for the
format and [trust](TRUST.md) for the boundary. The local run archive
holds the exact source manifests, raw diagnostics and measurements.

## S1, 2026-12-14

The live main branch, freshly fetched tracking ref and local main
agreed on `e7ca2e3f2fd7f4744bd765928a30cee8bf174c94`. The history
was complete. Its only commit had no parent. The 91-file tree was
`b6397d6fb3da2ba38786931fe4e7734916397037`. The working tree was
clean before S1. The [fixed choices](PLAN.md#1-requirements-and-fixed-choices)
and the 13 option rows match the seed. The [answers](../SPEC.md#9-open-items)
are A except for 8B.

### Kit gate

All six S1 README commands exited 0 on
the target below. After `make build` found current outputs, a forced
TinyCC rebuild also passed. The checker printed `ok`. Evaluator and
Node output matched byte for byte at `42`. Emission was silent and
the module validated. Each command ran under [guard.py](../probe/guard.py)
with 1,024 MiB and 60 seconds except `make check`, with 2,048 MiB
and 300 seconds.

From the repository root, using the tools in [PIN](../PIN) and the
S1 README, a post-edit `make check` passed
in 7.84 seconds with 50.3 MiB peak sampled memory (43.5 MiB child high
water). The full stdout matched the S0 gate below byte for byte,
including all 813 comparisons and zero mismatches. The compiler, tests
and Makefile are unchanged. Earlier S1 checkout and clean-export gate
runs also exited 0 with matching counts.

### S1 evidence and limits

The [host probe](../probe/CAPABILITY.md) gives inputs, times,
resident memory and refusal codes. Its fresh repeat matched all
183 expected outcomes. The separate, unpublished S1 run record outside
this repository retains the initial observations, commands, raw streams
and guard reports.

| Check | Result | Limit |
|---|---|---|
| Ten host questions | Single ordered file, bounded iteration, Sigma eta and generic Eq observed. Dynamic trees and closures can fail lowering. | No Path, PathP, Glue or transitive assumption report. |
| Arithmetic and resources | Overflow can print `trap` at exit 0. A large fold separately reached timeout, resident limit and evaluator fuel. | Trap agreement and timings do not establish safety. |
| Size series | Three builds at each of 100 and 1000 definitions gave stable module hashes. | Flat definitions on a shared host. |
| C11 target | TinyCC reported 201112L. All 20 header hashes verified. Preprocessing reproduced the same bytes. Both returns matched on eight cases. | No import, definedness proof or all-input theorem. |
| SQLite 3.54.1 | Writer conflict, rollback, reader isolation and transfer passed. A main-file copy kept r0. The standalone backup and its caller query gave r1. | Sample data on one host. Typed transactions and crash recovery remain open. |

The full [design](../design/DESIGN.md) retains SHA-256
`cc4557a84c93b2dd4288f2d51ba357d6bc10f04a664078270dde2d7805e28db0`.
At S1 the next gate was M0. There was no execution prover or Wasm
launcher in that slice.

## S0 validation

On 2026-12-14, `make check` exited with status 0 on AArch64 Darwin
using the [versions in PIN](../PIN). TinyCC built `build/langc` and
`build/fronttool`. Clang checked both with warnings treated as errors.

| Check | Result |
|---|---|
| Sample programs | 10 checked, 0 failures |
| Expected parser refusals | 9 checked |
| Expected checker refusals | 19 checked |
| Evaluations | 32 checked |
| Lowering | 10 cases |
| Wasm modules | 13 validated and inspected |
| Evaluator compared with Wasm | 813 cases, 0 mismatches |
| Review and domain regressions | Both passed |

All six S0 README commands exited with
status 0. The checker printed `ok` and the compiler wrote
`build/entries.wasm`. The evaluator and the Wasm export both printed
`42` for `addPrice 19 23`.

With inputs `18446744073709551615` and `1`, both reported `trap`.
The evaluator also reported `EVAL_OVERFLOW`. Matching traps count as
agreement in this gate. The sample still fails the planned safety rule.
These tests cover the kit alone. They establish no C or execution proof.

The 624 lines below the separator in [the design](../design/DESIGN.md)
match the supplied plan byte for byte. The SHA-256 of that body is
`8d227d96e5b903b8a0ea0ff8e97ad1dd63d2556c66626161a4e19af9d2484230`.
