# Offline replay

Use an independently reviewed checkout, the [pinned build](../PIN)
and a goal obtained from the party stating the claim. Work in a
stable directory. Preserve the source, record and expected goal as
separate files. The proof term lives in Warrant source. For C,
rebuild it from the input, any annotation file and the checked
library. The record is a reproducible description of what to check.

## Stored objects and proof goals

The [store](STORE.md) uses a separate identity. Its object digest
omits names and spans and includes the complete resolved type. The
M0 declaration and statement digests keep names. A store root, object
hash, test result or saved conversion cannot stand in for a goal or
proof record. Store operations check the local release pins before
opening SQLite. Offline proof replay reads no database.

S12 changes the rule inventory and embedded input digest. All M0,
R3, M1 through M7, S9, S10 and S11 goal pins are unchanged. The theorem
identity includes the rule inventory. Use fresh records with the
independent goals. A record from another release is stale even if
the statement agrees.

## Agent records

Run `make s12`. Review the [three local models](../proofs/s12).
In each fresh checkout derive `pinnedReplay`, `checkedPrefix` and
`firstObligation` independently with
`build/langc goal build/s12/checked.lang NAME`. Compare the complete
lines with [the three pins](../kernel/goals/s12). Replay their ordinary
records as for M0. Require `search=0`.

Also replay the [proposed proof](AGENT.md#carry-pins) on the same M1
goal as the built-in carry proof. Read the peer record only after
deriving that goal. Keep the original C source name, the local pin
and a local copy of the proposal. Change only the record argument.

```text
build/langc c-replay profiles/carry.c --proof examples/agent/carry.lang --expect kernel/goals/m1/carryLaw.goal --offline OTHER/build/s12/proposal.record
```

The proposal route adds a `proposal SHA256` line after the profile
line, before the limits. It binds the exact declaration bytes.
The submission digest covers the new program. Its final text includes
the new declaration in place of the original and its later clients.
The goal, assumptions and theorem match the ordinary carry route
within the release. The proof, checked program and dependencies
distinguish the two routes. Compare each complete answer with the
matching local answer. A different proof file, an ordinary record
or any changed record byte fails. No search or fallback is available.

The [stdio tools](AGENT.md#local-mcp) read the same records as strings.
Use the complete returned text including the last LF. The
[client](../test/s12-mcp.h) compares the transport record and receipt
byte for byte with the file workflow. Repeat in each checked export.

## Execution records

Read the [eight S10 statements](../kernel/goals/s10) against the
[execution and FRI laws](../proofs/s10) and the
[seven S11 statements](../kernel/goals/s11) against the
[Ligero laws](../proofs/s11). Assemble with `make s11`. In each tree
use `build/langc goal build/s10/checked.lang NAME` for S10 and
`build/langc goal build/s11/checked.lang NAME` for S11. Compare the
complete line with the independent pin before reading records. Run
`make check-s11` in each fresh release. It includes `check-s10`.
Exchange and replay all fifteen ordinary records like the checked
Wasm records below. Use the checked source for each record's stage.

Exchange execution proofs separately. Each tree must already have
both sets of local cases. Replace OTHER by the other root. Preserve
the local logs and the initial machine and entry fixtures before
running the offline receivers. The final accepted boundary program
replaces the initial fixture during offline checking.

```text
cp build/s10/commands.log build/s10/local.log
cp build/s11/commands.log build/s11/local.log
cp build/s10/machine.wasm build/s10/local.wasm
cp build/s10/execution.entry build/s10/local.entry
cp build/s11/machine.wasm build/s11/local.wasm
cp build/s11/execution.entry build/s11/local.entry
build/test-s10 --offline OTHER/build/s10/cases
build/test-s11 --offline OTHER/build/s11/cases
cmp build/s10/receipts build/s10/received
cmp build/s11/receipts build/s11/received
cmp build/s10/received OTHER/build/s10/receipts
cmp build/s11/received OTHER/build/s11/receipts
cmp build/s10/received build/s11/received
```

The receiver derives all 53 statements locally and checks the public
bytes and every proof without the remote private tuple. The Ligero
gate also checks agreement with the STARK statements and rejects
the other protocol in both directions. Compare the statement digests
and require zero search. Randomness and authentication paths can
change proof size. Check fresh commitments separately. For one run
follow [the two-party example](EXECUTION.md). In the replay case
the proof binds the local expected goal, profile, evidence, verdict
and visible response. A verified `OPEN` run proves no C claim.

## Select the statement

For the [adder](../test/kernel/adder.lang), read `fullAdderStep`
and follow its types and definitions back to the primitive operations.
Compare the quantified inputs and all three outputs with the intended
law. The command below prints a candidate name and digest.

```text
make build
make check-pins
build/langc goal test/kernel/adder.lang fullAdderStep
```

Compare with [the reviewed goal](../kernel/goals/adder.goal). For a
new theorem, review the claim separately before accepting a candidate.
Do not take the expected name or digest from the proposed record.
A successful `goal` or `check` command alone gives no proof verdict.

```text
build/langc prove test/kernel/adder.lang --expect kernel/goals/adder.goal -o build/adder.record
build/langc replay test/kernel/adder.lang --expect kernel/goals/adder.goal --offline build/adder.record
```

Require exit 0 and `PROVED` on replay. Compare the complete stdout
lines across builds. For a negative control, append `--conversion 0`
to the replay command. The expected result is `OPEN CONVERSION_LIMIT`.
`--fuel N` instead lowers the total work limit. Neither option can
raise the compiled ceiling. The record names those ceilings. The
invocation log records any smaller budget.

## What is checked

1. [Preflight](../src/kernel/replay.c) looks up the executable through
   the Darwin loader, hashes its file and compares it to `build/langc`.
   It reconstructs [the release lock](../kernel/LOCK.sha256) in order,
   checks the embedded input manifest against its file and rehashes
   every listed input. The prelude must also match its embedded bytes.
   All paths to trusted inputs come from the checker. Replay never
   executes a tool named in a record.
2. Check the source hash, expected name and digest, checker, inventory,
   rules, prelude, profile and ceilings against the record prefix.
   Check all definitions again, starting with the embedded prelude.
   Parse the entire file. No cache, imported judgement, solver, network
   or search step supplies a proof.
3. A theorem needs an explicit type ending in Path (including PathP)
   or Sigma after its parameters. Traverse resolved references from
   both types and bodies backwards through the declarations. Edges
   must lead to checked earlier definitions. Include the transitive
   closure, even for a definition that computes away. Refuse axioms,
   recursion and unknown dependencies. Explicit hypotheses such as an
   Edge parameter remain visible in the statement.
4. Recompute the goal and all remaining fields in declaration order.
   Rebuild the entire record and compare length and every byte, including
   the final newline. Missing, repeated, changed or trailing data fails.
   `prove` writes a fresh record only after checking the expected goal.

## Identities

All digests are SHA-256. [The implementation](../src/kernel/replay.c)
specifies the versioned ASCII byte strings. Parsed trees use a prefix
encoding with node tag, numeric field, length-prefixed name and both
children including nulls. Hashes retain binder spellings. There is no
promise of stable hashes across syntax versions or renamings.

| Field | Input to the identity |
|---|---|
| goal | Name, declared type tree and all dependencies of the statement, including their types and bodies. |
| assumptions | The closed audit result `none`. Bound parameters are in the goal. Trusted rules are identified separately. |
| dependencies | Every required earlier type and body digest, tagged by whether the statement needs it or only the proof does. |
| theorem | Goal, assumptions, digest of [the rule inventory](TRUST.md) and profile. |
| profile | In-order lines for all seven `profiles/` inputs from the embedded manifest, including both spaces and each newline. |

A different proof may establish the same theorem. It must be checked
afresh. The proof tree, raw source, input manifest, release and
dependency list bind a particular record. Even a comment change makes
the old record stale. Host paths, addresses, timings, arena use and
actual check counts play no part in these four reported identities.
Save stderr for the span, proof and record bytes, check steps, conversions,
arena bytes and zero search count. Measure process time and peak memory
with [the guard](../probe/guard.py) outside the checker.

## Limits and verdicts

Search has zero budget. Checking has 4,000,000 work steps and a
separate ceiling of 4,000,000 conversion calls. The arena budget is
256 MiB. Maximum nesting is 1,000 parser levels and 384 kernel levels.
Source and record limits are 1 MiB and 4 MiB. Allow 4,096 declarations
including the prelude, 12 arguments in a bounded spine, 32 path names,
15 directed pairs and 64 cells per cover. A single release or goal
field buffer is 4,096 bytes. These local limits are independent of
[executable bounds](SAFETY.md).

| Verdict | Meaning at M0 |
|---|---|
| PROVED | The checker reconstructed the expected goal with a checked inhabitant. |
| REFUTED | For a pinned bare closed Bit equality in Type 0, the normalized endpoints are opposite constructors. The diagnostic gives both observations. |
| OPEN | A proof is missing or a work, conversion, space or structural checking budget ran out. A bare statement with equal endpoints still lacks a proof. |
| UNSUPPORTED | The requested claim or operation has no admitted rule. |
| INVALID | Stale, missing or malformed evidence, mismatched expectation, unchecked axiom or failed proof check. |
| ERROR | Tool failure, including input/output failure or a failed host allocation below the configured arena limit. Discard this run. |

At M0, only the narrow closed Bit check produces a counterexample. Its
goal binds the body that states the equality. Checked M1 refutation
witnesses are inhabited Path theorems whose goals bind their declared
type and emit replayable `warrant-m1 1` records (see [M1 records](#m1-records)).
All ordinary proof premises must typecheck. A failed proof does not
establish its negation. Non-success verdicts exit 1 except tool errors,
which exit 2. Invalid command lines print usage and exit 2. Discard
interrupted runs.

## R3 records

After `make build`, run `make check-s4`. The [driver](../test/s4.c)
checks the programs assembled by `make r3` against [reviewed declarations](../kernel/goals/r3).
It writes one record per proved goal under `build/r3/`. The file
`identities` in that directory lists the complete successful verdicts.
The [counterexample](../test/r3/counter.lang) has its own goal.
It yields `REFUTED BIT_WITNESS` and no proof record.

Run the same check in a second clean directory. Copy just its records
to a new directory called `build/received` in the first. Run from the
first directory, then repeat in the opposite direction.

```text
build/s4-tests --offline build/received
```

This mode runs the local `build/langc replay` for each received file.
It compares all four identities with the local results and checks the
records byte for byte. It never uses the other checkout's checker,
goals or database. Do this in both directions for M0 as well, using
the individual commands under [Select the statement](#select-the-statement).

## M1 records

Run `make build` and `make check-profile` in each checkout. Use
the [source ledger](M1.md) to review the input spelling, signature,
conversions, proofs and [pins](../kernel/goals/m1). For example,
run these commands with the local executable and a stable relative
source name.

```text
build/langc c-import profiles/carry.c
build/langc c-terms profiles/carry.c carryLaw
build/langc c-goal profiles/carry.c carryLaw
build/langc c-prove profiles/carry.c --expect kernel/goals/m1/carryLaw.goal -o build/carry.record
build/langc c-replay profiles/carry.c --expect kernel/goals/m1/carryLaw.goal --offline build/carry.record
```

The first three commands require no record. The goal commits to the
C binding, semantic profile, contract, checked type and all statement
dependencies. The binding includes the name of the submitted file,
its contents, profile evidence, raw and expanded tokens, typed nodes
and the source map. The semantic profile combines the original profile,
the importer and ledger digest, and the ordered proof library. A new
spelling or changed implicit conversion therefore needs fresh review.
Review the proposed statement and its dependencies before accepting
its digest. A record or a bare name cannot authorize a goal.

The `warrant-m1 1` header binds the raw file digest and the independent
statement to the release and limits. Replay checks this prefix first.
It then preprocesses again locally, reconstructs the submission and
checks the binding, semantic profile, contract, translation and
program digests before proof checking. It reads no instructions from
the record. It checks every declaration and recomputes the same
identities as for M0, with the explicit contract for assumptions
and the program and translation digests in the dependencies. It
compares the entire record, including the full translated Warrant
program, proof modules and trusted inputs, byte for byte.

Use `make check-m1` to create eight records and their identities.
Repeat `c-replay` with only the last path changed to the matching
record in the other checkout. Use `profiles/carry.c` for the four
main goals, `test/m1/helpers.c` for `helperLaw` and `test/m1/bad-source.c`
for `zeroWitness`. Use `test/m1/rebound.c` and `test/m1/respelled.c`
for the two corresponding `carryLaw` pins. The witness replay prints
`REFUTED` and exits 1. Its theorem identifies the checked witness.
The seven proofs print `PROVED` and exit 0. Compare the complete
identity lines in both directions. A stale record, unsupported
operation or exhausted budget supplies no counterexample.

## Flow records

Run `make build`, `make check-pins` and `make check-profile` first.
Read the [ledger](FLOW.md) and check each named statement against
its test file. Use the exact relative path for each input. For
example, run the following from the repository root.

```text
build/langc flow-import test/m2/divide.c
build/langc flow-terms test/m2/divide.c divideEquivalent
build/langc flow-goal test/m2/divide.c divideEquivalent
build/langc flow-prove test/m2/divide.c --expect kernel/goals/m2/divideEquivalent.goal -o build/divide.record
build/langc flow-replay test/m2/divide.c --expect kernel/goals/m2/divideEquivalent.goal --offline build/divide.record
build/langc flow-import test/m3/sum.c --spec test/m3/sum.spec
build/langc flow-terms test/m3/sum.c --spec test/m3/sum.spec sumLaw
build/langc flow-goal test/m3/sum.c --spec test/m3/sum.spec sumLaw
build/langc flow-prove test/m3/sum.c --spec test/m3/sum.spec --expect kernel/goals/m3/sumLaw.goal -o build/sum.record
build/langc flow-replay test/m3/sum.c --spec test/m3/sum.spec --expect kernel/goals/m3/sumLaw.goal --offline build/sum.record
```

`flow-goal` takes no record. Compare it with the corresponding
[M2](../kernel/goals/m2) or [M3](../kernel/goals/m3) pin. Check the
statement, observer, domain, guards and proof dependencies before
accepting a new digest. Review partial claims separately. A variant
changes the contract even for the same exit statement.

The `warrant-cf 1` prefix adds the annotation digest or `none` to
the release, profile, source, statement and limits. A prefix
mismatch is stale before checking terms. Reprocess the C source
locally. Rebuild the slot and node map, sidecar resolution,
statement edges, guards, site proofs and callee identities. The
semantic profile adds the flow importer and ledger to the M1
inputs. Reconstruct the contract and translation and check the
full Warrant program, including the induction and termination
proofs where applicable. Compare the entire record. No step uses
a proposed record to select a goal, an annotation or a path.

Run `make check-m2` and `make check-m3` in both clean directories.
For every [reviewed goal](FLOW.md#reviewed-goals), repeat
`flow-replay` with the receiving directory's checker, source,
sidecar and pin and the other directory's `build/m2/STEM.record`
or `build/m3/STEM.record`. Exchange in both directions. Compare
complete records and all four printed identities. Check for
`search=0`. A changed callee, guard, sidecar or proof requires
fresh verification. Lowering `--fuel` or `--conversion` can leave
the result open. It supplies no evidence against the claim.

## Memory records

Start with `make build`, `make check-pins` and `make check-profile`.
The [ledger](MEMORY.md) lists the sources, required sidecars and
claim names for [M4](../kernel/goals/m4) and [M5](../kernel/goals/m5).
For example, inspect the block proof and the two reserve outcomes.

```text
build/langc mem-import test/m4/prefix.c --spec test/m4/prefix.spec
build/langc mem-terms test/m4/prefix.c --spec test/m4/prefix.spec blockEdges
build/langc mem-goal test/m4/prefix.c --spec test/m4/prefix.spec blockEdges
build/langc mem-import test/m5/client.c --spec test/m5/client.spec
build/langc mem-goal test/m5/client.c --spec test/m5/client.spec clientFailure
build/langc mem-goal test/m5/client.c --spec test/m5/client.spec clientSuccess
```

Compare each goal with its independent pin before proposing a
record. Inspect the original and expanded tokens, loop locations,
grants, subobject bounds, lifetime transitions and checked terms.
Verify the layout and external assumptions for the selected program.

```text
build/langc mem-prove test/m4/prefix.c --spec test/m4/prefix.spec --expect kernel/goals/m4/blockEdges.goal -o build/block.record
build/langc mem-replay test/m4/prefix.c --spec test/m4/prefix.spec --expect kernel/goals/m4/blockEdges.goal --offline build/block.record
build/langc mem-prove test/m5/client.c --spec test/m5/client.spec --expect kernel/goals/m5/clientFailure.goal -o build/failure.record
build/langc mem-replay test/m5/client.c --spec test/m5/client.spec --expect kernel/goals/m5/clientFailure.goal --offline build/failure.record
build/langc mem-prove test/m5/client.c --spec test/m5/client.spec --expect kernel/goals/m5/clientSuccess.goal -o build/success.record
build/langc mem-replay test/m5/client.c --spec test/m5/client.spec --expect kernel/goals/m5/clientSuccess.goal --offline build/success.record
```

The `warrant-mm 1` prefix binds the release, profile, source,
annotation digest or `none`, statement and limits. Rebuild the
translation and the `closed-MM` contract from local inputs.
The semantic digest includes the M1 and memory rules and the
program's base library. The record carries the complete program
with the selected law. Verify all of it. An edited annotation,
changed layout, different proof or substituted branch is stale.
An open safety obligation is not a counterexample.

Run `make check-m4` and `make check-m5` in both fresh copies. Use
`build/m4/STEM.record` and `build/m5/STEM.record` from the other
copy with local source paths, checker, sidecars and pins. Exchange
both ways. Compare all record bytes, theorem, goal, assumptions and
dependencies. Require zero search. Neither the model grid nor a
stored success authorizes skipping an offline check.

## Trace and C11 records

Use the commands in [TRACE](TRACE.md#commands) and
[C11](C11.md#commands). Check the [M6](../kernel/goals/m6) and
[M7](../kernel/goals/m7) statements locally with `trace-goal` and
`c11-goal`. For a scan, first derive the goal without a certificate.
Compare the result with the proposed route and the independent pin.
Review the service line, initial state, events, guards, reachability,
type judgments and selected operations in the source translation.

| Family | Record | Contract | Additional source rules |
| --- | --- | --- | --- |
| `trace-` | `warrant-tr 1` | `closed-TR` | M1, trace importer and observer |
| `c11-` | `warrant-c7 1` | `closed-C7` | M1, trace and selected C11 |

In each family the checker hashes the ordered source rule files
and the library before adding the source-specific definitions.
`src/c11/suggest.c` is excluded from `semantic-rules` so proposer
edits do not alter M7 statement goals, while remaining compiled into
`build/langc` and pinned in `INPUTS` and `LOCK.sha256`. The ground
evaluators (`src/m1/evaluate.c`, `src/flow/evaluate.c`,
`src/mem/evaluate.c`, `src/trace/evaluate.c`) remain hashed in
`semantic-rules` even though offline replay never invokes them.
It binds the translation, original source, preprocessing evidence,
contract and complete proof program. A service sidecar affects the
translation and assumptions. Both command families require the raw
source digest in that sidecar. Omit it for closed units.

A scan certificate is proof input. The record prefix binds its
digest in `annotations`. The translation and assumed contract stay
the same. Both proofs end at `scanDerivation`, so the last proof
reference also has the same digest. The complete program, dependency
graph and records differ. The verifier reads the four rows, rebuilds
their local paths and checks the fixed claim. Replaying with the
other route, changing the source, removing a field or using a
different pin fails. There is no search fallback.

Run `make check-m6`, `make check-m7` and `make check-corpus` in each
fresh copy. Exchange `build/m6/*.record` and `build/m7/*.record`.
Use the receiving copy's `build/langc`, relative input names, local
sidecars and independent goals for every row. The two M7 files
`scanCert.record` and `reversedCert.record` use `scan.goal` and
`reversed.goal` respectively. Supply the corresponding `--cert` after
the C source. All other record stems match their goal stems. Check
the complete records, receipts and zero-search diagnostics in both
directions. See the [release procedure](RELEASE.md).

## Checked Wasm records

Build the [model](../proofs/s9) in the documented order with
`make s9`. Review the carrier, quantifiers and conclusions of
each of the [18 statements](../kernel/goals/s9). Derive the name
and digest from this source before considering a record. For example,
inspect `compilerAgreement` and the five construction cases it uses.

```text
make s9
build/langc goal build/s9/checked.lang compilerAgreement
build/langc prove build/s9/checked.lang --expect kernel/goals/s9/compilerAgreement.goal -o build/s9/compilerAgreement.record
build/langc replay build/s9/checked.lang --expect kernel/goals/s9/compilerAgreement.goal --offline build/s9/compilerAgreement.record
```

Run `make check-s9` in both copies. Exchange all 18
`build/s9/*.record` files. Use the receiving checker, local
`checked.lang` and local pin with only the final path changed
to the other record. Compare complete bytes and identities in
both directions. Require `search=0`. The [entry](WASM.md) is a
separate artifact. Rebuild it and check its release binding. A
valid proof record alone cannot authorize an invocation.

## Changing the release

Review changes against [the trust inventory](TRUST.md). Build in two
fresh directories on the pinned host. Review the ordered list from
`build/inputs.sha256` and both generated C files. Compare this candidate
lock from each directory with the checked-in bytes.

```text
shasum -a 256 build/langc build/prelude.c build/inputs.sha256 build/inputs.c
```

Resolve all differences. Only an intentional reviewed release change
warrants replacing the four lines of `kernel/LOCK.sha256`. Neither
`make build` nor the tests update it. Run `make check` in both copies,
exchange records, replay offline in both directions and compare the
identities. Review changed goals separately. The checkout, its locks
and the supplied goal are local trust inputs. A hash cannot authenticate
a checkout that an untrusted party can rewrite.

After reviewing the build lock, check the example bytes separately.
The entry includes the checker identity, so the [example list](../kernel/S9.sha256)
is outside the embedded input hashes. Its producers and test inputs
are pinned independently. Review the generated modules, status
exchange, comparisons, refusal digests and native audit in each
clean copy before accepting a change. Run this after the S9 tests.

```text
shasum -a 256 build/s9/arms.wasm build/s9/comparisons.txt build/s9/entry.wasm build/s9/mutations.txt build/s9/native.txt build/s9/reply.bin build/s9/safe.wasm build/s9/status.bin build/s9/status.entry
```
