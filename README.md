# warrant-lang

**Checked source claims for the documented sequential TinyCC C11 profile on AArch64 Darwin.**

Profile SHA-256
`bd297a81fd0d61c44173f5011dc383f8d50bf36d4213a7cc9bd7d701b1cc146c`.
The [local release](docs/RELEASE.md) covers the listed source
productions. It excludes full ISO conformance, general concurrent C
and guarantees about compiled binaries.

To prove **one execution**, see the [launch and replay examples](docs/EXECUTION.md).
[STARK with FRI](docs/STARK.md) and [Ligero](docs/LIGERO.md)
accept the same statement and private launch fields. A public
checker proof requires local replay. Review the [STARK](docs/SECURITY.md)
and [Ligero](docs/LIGERO.md#quantum-hash-assumptions) assumptions,
public leakage and open work.

Two C functions report the carry from an unsigned 64-bit addition.
Do they agree for every input?

**Yes, for the [two C definitions](profiles/carry.c) on the pinned
profile.** One tests `a + b < a` using the low 64 bits of the sum.
The other tests `a > UINT64_MAX - b`. The [S5 proof](proofs/m1/carry.lang)
identifies both returns with the same carry word for arbitrary inputs.
Change `<` to `<=` and the first returns one at `(0, 0)`. The second
still returns zero. Both results replay from source.

The [guarded divide](test/m2/divide.c) also agrees with Errand's
conditional for every pair of words. The proof checks why division
is defined at the point of use. The [sum loop](test/m3/sum.c)
returns the sum of all indices below its input, modulo 2^64. The
checker proves termination even at the largest bound.

The [memory examples](#inspect-a-block-and-a-copy) cover a bounded
array, a by-value struct and disjoint word regions. A successful
allocation must be released before the copy client returns.

The checker imports [closed C11 fragments](docs/RELEASE.md#coverage). It verifies
cubical proofs and checks bounds before it emits scalar Wasm.
The [checked launcher](docs/WASM.md) validates the exact module,
export and argument bytes and reserves the execution resources.
The executable fragment accepts Warrant source only.
The [definition store](docs/STORE.md) keeps checked versions and their
proofs in SQLite. An edit that breaks a proof leaves the previous root
in place. The [R3 examples](docs/R3.md) show which observations a
finite summary preserves.

The [plan](docs/PLAN.md) requires the compiler to reject every
warrant-lang program that could fail at run time. It calls for a
single file of checked definitions, a Wasm executable and post-quantum
zero-knowledge proofs of executions without lattice assumptions.

## When to use warrant-lang

| Task | Use | Example |
|---|---|---|
| Format a declaration or diagnose a failed proof | [Local agent tools](docs/AGENT.md) | Print the canonical text and locate the first failed endpoint with `check --json`. |
| Check a proposed proof against a specific C source | [Carry job](#check-a-proposed-carry-proof) | Supply a typed declaration, pin the source and profile, then replay offline. |
| Use a local agent client | [Skill](SKILL.md) or [MCP over stdio](docs/AGENT.md#local-mcp) | Look up the carry pins, check a proof and explain the first failure. |
| Read the terms for a priced check | [Terms](docs/PRICING.md), [openapi.json](openapi.json) and [llms.txt](llms.txt) | One `check_proof` verdict is priced at USD 0.02. No service is deployed. Nothing is charged. |
| Replay a proof today | This checkout | Check the sum and carry of a one-bit adder together. |
| Check a history summary | This checkout | Parity survives adding a prefix and a suffix. Exact count distinguishes zero events from two. |
| Change a checked definition | This checkout | Query its callers, try an edit and retrieve the failing obligation by key. |
| Try bounded arithmetic today | [Checked Wasm](docs/WASM.md) | Compare a capped `addPrice` in the evaluator, common machine and launcher. |
| Check a claim about C11 | This checkout and the [pinned host](PIN) | Reprocess the C files and replay the carry theorem offline. |
| Review a guard or loop | This checkout and the [flow rules](docs/FLOW.md) | Locate a missing premise or replay a sum proof with its sidecar. |
| Check a memory claim | The [memory rules](docs/MEMORY.md) | Inspect a region contract and replay allocation failure or success. |
| Compare observable calls | The [trace rules](docs/TRACE.md) | Check order, failure and final state for two writes. |
| Check selected C11 features | The [integer and proposal rules](docs/C11.md) | Inspect skipped arms or replay a two-slot loop certificate. |
| Automate files, processes or HTTP today | errand-lang | Run a check and collect diagnostics. |

## Try the sample

Work from the repository root on the [pinned host](PIN). Use the
local binary. A bare `langc` may run another language. The last
command also runs the original kit tests, which need ripgrep and
awk or compatible adapters.

```text
make build
make check-profile
build/langc c-prove profiles/carry.c --expect kernel/goals/m1/carryLaw.goal -o build/carry.record
build/langc c-replay profiles/carry.c --expect kernel/goals/m1/carryLaw.goal --offline build/carry.record
build/langc check test/kernel/adder.lang
build/langc prove test/kernel/adder.lang --expect kernel/goals/adder.goal -o build/adder.record
build/langc replay test/kernel/adder.lang --expect kernel/goals/adder.goal --offline build/adder.record
build/langc bounds proofs/safe.lang
build/langc eval proofs/safe.lang addPrice 19 23
build/langc machine proofs/safe.lang addPrice 19 23
build/langc build proofs/safe.lang -o build/safe.wasm
build/langc entry proofs/safe.lang addPrice ww:w -o build/price.entry
build/langc pack proofs/safe.lang addPrice ww:w -o build/price.in 19 23
build/langc launch proofs/safe.lang addPrice ww:w --expect build/price.entry --module build/safe.wasm --input build/price.in
wasm-validate build/safe.wasm
node test/run-wasm.mjs build/safe.wasm addPrice 19 23
make check-store
make r3
build/langc check build/r3/contexts.lang
build/langc prove build/r3/contexts.lang --expect kernel/goals/r3/suffixOrder.goal -o build/suffix.record
build/langc replay build/r3/contexts.lang --expect kernel/goals/r3/suffixOrder.goal --offline build/suffix.record
make check-s4
make check-m1
make check-m2
make check-m3
make check-m4
make check-m5
make check-m6
make check-m7
make check-corpus
make check-s9
make check-s10 check-s11 check-s12
make check
```

Each source check prints `ok`. For each example, proof and replay print
`PROVED` with the same four identities. The [adder goal](kernel/goals/adder.goal) comes
from a separate review of the [statement](test/kernel/adder.lang).
The record carries no authority to pick its own goal.

The execution gates prove and verify the same 53 runs with each
protocol. They compare statement bytes and receipts, and reject
the other protocol in both directions. Fresh masks change the
proof bytes. A verified `OPEN` run does not settle the source claim.

The [carry goal](kernel/goals/m1/carryLaw.goal) also binds the input
file, target, admitted inputs, environment and observer. The M1 gate
replays the function equality, checks the three isolated helpers and
compares all 65,536 narrowed byte pairs. To replay the separate negative
case after the gate, run this command. It exits 1 and prints
`REFUTED carryEquivalent` with inputs `0,0` and outputs `1,0`.

```text
build/langc c-replay test/m1/bad-source.c --expect kernel/goals/m1/zeroWitness.goal --offline build/m1/zeroWitness.record
```

[The program](proofs/safe.lang) caps each price at 100 before adding.
The evaluator, common machine and Node smoke test print `42`.
The launcher prints `RETURN 42` and the encoded response. It checks
the two unsigned words and the result schema `ww:w` against the
chosen export. A refused launch has no response. See [the entry
guide](docs/WASM.md) for status values, limits and host assumptions.
The compiler checks every export on all unsigned 64-bit inputs.
The original uncapped addition
in `examples/entries.lang` is refused by M0. The separate S1 comparison
still tests the old kit's matching traps.

## Check a proposed carry proof

After the build and profile checks, compare the source digest and
derived goal with the [independent pins](docs/AGENT.md#carry-pins).
The proposed declaration uses the checked C translation as its context.

```text
build/langc fmt --check examples/agent/carry.lang
build/langc check --json examples/agent/step.lang
shasum -a 256 profiles/carry.c
build/langc c-goal profiles/carry.c carryLaw
build/langc c-prove profiles/carry.c --proof examples/agent/carry.lang --expect kernel/goals/m1/carryLaw.goal -o build/agent.record
build/langc c-replay profiles/carry.c --proof examples/agent/carry.lang --expect kernel/goals/m1/carryLaw.goal --offline build/agent.record
build/langc mcp < examples/agent/lookup.jsonl
```

Expect two checked definitions and one law for `step.lang`.
The proof and replay answers should agree in full, with `search=0`.
The last command checks the same pins in a local tool session.
Try a [failing proof](SKILL.md#3-check-the-local-pins-and-try-a-proposal)
or inspect the [four-task token comparison](study/README.md).

S13 publishes [terms](docs/PRICING.md) for this job under the tool name
`check_proof`. One check of one proposed proof against one pinned claim
is priced at USD 0.02 per verdict, stated in USDC on Base mainnet.
These are terms only. No service runs and nothing is charged. Payment
never changes a verdict. The commands above stay local, offline and
free. The S13 gate is open.

## Inspect a guard and a loop

After the sample, use the records just checked by M2 and M3. These
commands print the independent goal for each example and replay the
proof with the local checker.

```text
build/langc flow-goal test/m2/divide.c divideEuclidean
build/langc flow-replay test/m2/divide.c --expect kernel/goals/m2/divideEuclidean.goal --offline build/m2/divideEuclidean.record
build/langc flow-goal test/m3/sum.c --spec test/m3/sum.spec sumLaw
build/langc flow-replay test/m3/sum.c --spec test/m3/sum.spec --expect kernel/goals/m3/sumLaw.goal --offline build/m3/sumLaw.record
```

The first law establishes `x = q*d + r` and `r < d` for nonzero
`d`. The second uses induction on the checked execution. See the
[other goals](docs/FLOW.md#reviewed-goals) for the zero cases,
function equality and the separate termination proof.

To see what blocks a proof, run the next two commands separately.
Each exits 1. The first reports `OPEN FLOW_DIVISOR` at the early
division. The second reports `OPEN FLOW_DESCENT` at the loop
with no increment.

```text
build/langc flow-import test/m2/early-divide.c
build/langc flow-import test/m3/missing.c --spec test/m3/missing.spec
```

## Inspect a block and a copy

The [block loop](test/m4/prefix.c) has a four-word array inside
a struct passed by value. Its full prefix agrees with the four-term
expression. The prefix and a disjoint frame stay unchanged. The
[copy client](test/m5/client.c) checks the byte count and handles
allocation failure. On success it copies the original source to
fresh storage and releases it. Only its status escapes.

After the sample, try a modular sum. The tag is 7. The first two
words add to zero modulo 2^64, so the result is `word 5`. Then
replay the edge law and both allocation outcomes.

```text
build/langc mem-eval test/m4/prefix.c --spec test/m4/prefix.spec sum_block 7 18446744073709551615 1 2 3 4
build/langc mem-replay test/m4/prefix.c --spec test/m4/prefix.spec --expect kernel/goals/m4/blockEdges.goal --offline build/m4/blockEdges.record
build/langc mem-replay test/m5/client.c --spec test/m5/client.spec --expect kernel/goals/m5/clientFailure.goal --offline build/m5/clientFailure.record
build/langc mem-replay test/m5/client.c --spec test/m5/client.spec --expect kernel/goals/m5/clientSuccess.goal --offline build/m5/clientSuccess.record
```

The next two commands each exit 1. The non-strict guard permits
index four. Without a separation premise the checker leaves the
copy obligation open. See the [memory rules](docs/MEMORY.md) and
[offline procedure](docs/REPLAY.md#memory-records).

```text
build/langc mem-import test/m4/weak.c --spec test/m4/weak.spec
build/langc mem-import test/m5/copy.c --spec test/m5/alias.spec
```

## Watch a failed write

The [two callers](test/m6/prefix.c) both write x and then x+y.
The second call occurs only after success. With inputs 1 and 1,
plan `10` accepts the first write and rejects the second. Both
attempts appear in the trace. The status is zero, the store is
one and the frame is unchanged. The [proof](proofs/m6/emit.lang)
allows the response to depend on the entire visible history.

```text
build/langc trace-eval test/m6/prefix.c --spec test/m6/prefix.spec helper 0 0 1 1 10
build/langc trace-eval test/m6/prefix.c --spec test/m6/prefix.spec inlined 0 0 1 1 10
build/langc trace-replay test/m6/prefix.c --spec test/m6/prefix.spec --expect kernel/goals/m6/emitEquivalent.goal --offline build/m6/emitEquivalent.record
```

## Inspect a selection and a loop certificate

[The generic selection](test/m7/generic.c) returns -7. The control
and the unchosen arm are typed but skipped. The [calibration](test/m7/independent.c)
uses signed division and returns -19. For the [loop](test/m7/scan.c),
compare the proposed rows with [the checked input](test/m7/scan.cert).
Both replays use the same independently supplied goal.

```text
build/langc c11-eval test/m7/generic.c constant
build/langc c11-eval test/m7/independent.c constant
build/langc c11-suggest test/m7/scan.c --steps 4
build/langc c11-replay test/m7/scan.c --expect kernel/goals/m7/scan.goal --offline build/m7/scan.record
build/langc c11-replay test/m7/scan.c --cert test/m7/scan.cert --expect kernel/goals/m7/scan.goal --offline build/m7/scanCert.record
```

## Why suffix order matters

Put one suffix around another. The inner suffix lies next to the history. The
[example](proofs/r3/contexts.lang) uses two constant functions that
give different answers if swapped. The [second goal](kernel/goals/r3/suffixOrder.goal)
compares the combined action with the two nested actions. One
[negative case](test/r3/bad-suffix.lang) tries the wrong order.

`make check-s4` also checks command trees and finite response queries.
It proves the [zero and two example](proofs/r3/parity.lang) and expects
`REFUTED BIT_WITNESS` for a separate false claim. The proof terms
use internal types. They add no executable operation or public former.

## Try a checked edit

`make check-store` uses fresh databases and the same local checker.
The [walkthrough](docs/STORE.md#try-an-edit) shows the commands.
Change `n` from zero to one. The first edit reuses five dependents and
checks the test, specification and proof. In a snapshot of the original
root, add a proof that `n` is zero. Repeat the edit. Conversion fails at
`refl`. Query the failure and the unchanged binding without reopening
the source file. Use `export` to move one complete database file.

## Files

- [AGENTS.md](AGENTS.md) lists working commands and planned slices.
- [The plan](docs/PLAN.md) records requirements and milestones.
- [The design](design/DESIGN.md) gives the proof contract and C rules.
- [S1 decisions](SPEC.md#9-open-items) distinguish rulings from open proofs.
- [Trust](docs/TRUST.md), [replay](docs/REPLAY.md),
  [scalar safety](docs/SAFETY.md), [C expressions](docs/M1.md),
  [control flow](docs/FLOW.md), [memory](docs/MEMORY.md),
  [observable effects](docs/TRACE.md), [selected C11](docs/C11.md)
  and [local release](docs/RELEASE.md)
  describe the guarantees and limits.
- [The kit guide](docs/host/README.md), [type formers](formers/FORMERS.md)
  and [Wasm support](formers/tcc-wasm.md) describe the starting kit.
- [Status](docs/STATUS.md) and [validation](docs/VALIDATION.md) record
  what works and what the tests cover.
- [The terms](docs/PRICING.md), [openapi.json](openapi.json) and
  [llms.txt](llms.txt) publish the S13 price and discovery data.
  No service is deployed. The S13 gate is open.
- [FUNDING.yml](.github/FUNDING.yml), [funding.json](funding.json) and
  [ai-donate.json](.well-known/ai-donate.json) describe sponsorship.
  `.nojekyll` tells GitHub Pages to serve these files unchanged.

## License

[MIT](LICENSE-MIT) OR [Apache-2.0](LICENSE-APACHE).
The bundled [SQLite source](vendor/sqlite/README.md) is public domain.
