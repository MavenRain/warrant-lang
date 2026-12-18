# Working on warrant-lang at S13

S13 publishes [terms](docs/PRICING.md) for `check_proof`. No service is
deployed and nothing is charged. The S13 gate is open. The local tools
from S12 still work offline.

Start with the [carry sample](README.md#try-the-sample). Check the
[trust inventory](docs/TRUST.md) before changing a rule.
Keep [the design](design/DESIGN.md) byte for byte. Use plain English
and ASCII hyphens in the other files.

Use the [S1 rulings](SPEC.md#9-open-items) when reading the plan.
The [probe](probe/CAPABILITY.md) describes the original kit. Its
comparison binary under `build/kit/` can trap. Keep it out of the M0
checker and all proof or executable paths.

## Commands and changes

Work from the repository root. Use this checkout's `build/langc`.
A bare `langc` may run a different language. See [PIN](PIN) for
versions and the [kit guide](docs/host/README.md) for background.

| Command | Expected result |
|---|---|
| `make build` | TinyCC builds `build/langc` and `build/fronttool`. |
| `build/langc check test/kernel/adder.lang` | The checker prints `ok`. |
| `build/langc bounds proofs/safe.lang` | Print checked bounds and the module hash. |
| `make check-profile` | Verify the C11 observations and complete header list. |
| `make check-m0` | Verify the release pins, arithmetic, dimensions, diagnostics, safety and replay. |
| `make check-sqlite` | Verify both decoded SQLite sources against the S1 hashes. |
| `make check-store` | Check reuse, obligations, queries, rollback, concurrent access and standalone export. |
| `make r3` | Assemble the ordered proof sources and controls under `build/r3/`. |
| `make check-s4` | Prove and replay the finite laws, reject bad terms and test the three stored packages. |
| `make check-m1` | Check the closed C fragment, carry laws, negative controls, replay and stored updates. |
| `make check-m2` | Check guarded division, scopes, conversions, calls, sequencing and callee edits. |
| `make check-m3` | Check the sidecar, inductive sum, termination proof and partial claims. |
| `make check-m4` | Check measured layout, initialization, array updates, field copies and the block prefix. |
| `make check-m5` | Check pointer bounds, permissions, framed copying, failure and cleanup. |
| `make check-m6` | Compare calls and inlining under one strategy. Check both failure sites and silent progress. |
| `make check-m7` | Check converted ranges, generic demand, assertions, alignment and both scan proof routes. |
| `make check-corpus-pins` | Verify the versioned manifest and each pinned input. |
| `make check-corpus` | Check the direct proof, mutation, unsupported and limit cases against their declared outcomes. |
| `make s9` | Assemble the scalar, arithmetic, wire and emission proofs. |
| `make check-s9` | Check the native code, reservation, offline laws, module validation, mutations and four-way comparisons. |
| `make s10` | Assemble the execution and FRI laws after the complete S9 model. |
| `make check-s10` | Check eight goals, refusals, arithmetic and protocol controls and 53 offline execution proofs. |
| `make s11` | Assemble the Ligero laws after the complete S10 model. |
| `make check-s11` | Include the S10 gate, check seven goals, 15 refusals, an independent sender and both protocols on the same 53 cases. |
| `make s12` | Assemble the three independent local agent laws. |
| `make check-s12` | Check formatting, JSON diagnostics, the pinned carry job, offline replay and the local MCP client. |
| `make check-study` | Run the [separate comparison](study/README.md) with its pinned tokenizer and trusted examples. |
| `make check` | Also check C warnings and the S1 kit. Run before handoff. |

Use [the Skill](SKILL.md) for worked examples. Print Warrant source
with `build/langc fmt FILE`. Review output before replacing source.
For a failed check read the first diagnostic and the completed prefix
from `build/langc check --json FILE`. A plain check cannot establish a
C claim. For that job compare the [pins](docs/AGENT.md#carry-pins)
independently. Use `--proof` on both `c-prove` and `c-replay`.
Keep untrusted inputs out of the separate study. Never expose the local
stdio process on a network.

Write paths and refusal cases first. Run the checker and verify the
intended failure. Use one outer Path over precise domain types for
related observations with the same assumptions. Keep independent laws and
diagnostics separate. Review the premises, reductions and trust cost
of each rule before relying on it. Internal rules grant no public
former. Keep the first-use gates in SPEC sections 5 and 6.

Read the [M1 ledger](docs/M1.md) before editing a C rule. Check
the frozen profile with `make check-profile`. Compare the source,
typed nodes, terms and independent [goals](kernel/goals/m1).
Do not run submitted C. Keep fixed C models under `test/m1/`,
`test/m2/` and `test/m3/`. Keep proof terms in the corresponding
directories under `proofs/`. Preserve every order and definedness
obligation. Keep host tests in C99 and target comparisons in C11.

Read the [control flow ledger](docs/FLOW.md) for the `flow-*`
commands. Check the actual division or shift site after conversions.
Inspect the callee arguments, contract and dependency edges. Bind
loop sidecars to the original bytes and the position of `while`.
Review the proof at each back edge and the measure separately.
An exit law alone cannot justify a total result. Recompute each
[M2](kernel/goals/m2) and [M3](kernel/goals/m3) goal from the
source and any sidecar before writing a record.

Read the [memory ledger](docs/MEMORY.md) before changing an array,
struct or pointer rule. The fixed C11 models in `test/m4/` and
`test/m5/` are separate from the submitted C. Compare both layout
probes with the pinned observations. Check local lifetimes and masks,
the source of each grant, the zero path and both allocator outcomes.
Review the wrapper assumptions and cleanup. Rebuild each
[M4](kernel/goals/m4) and [M5](kernel/goals/m5) goal with `mem-goal`
before proposing a record. Replay both ways between clean exports.

Read [TRACE](docs/TRACE.md) for `trace-*` and [C11](docs/C11.md)
for `c11-*`. Review the exact service hypothesis and every event,
including failed attempts. Preserve the full history on both sides.
Check skipped associations for type and zero demand. Review arithmetic
after promotions and conversions. Derive [M6](kernel/goals/m6) and
[M7](kernel/goals/m7) goals from source. Use the same independent
pin for manual and certified scan proofs. A suggestion is never a
premise. The fixed models in `test/m6/` and `test/m7/` run separately.

Read [the checked entry guide](docs/WASM.md) before changing the
launcher. Keep the Warrant evaluator, linked plan, validated Wasm
and independent Node checks distinct. Review the reverse source
match, all four capacity limits, the native disassembly and the
single call into the engine. Preserve pre-entry refusal and keep
the reservation until the response is checked. Derive [S9 goals](kernel/goals/s9)
before proving them. Review [the executable pins](kernel/S9.sha256)
separately from statement and release pins.

Read [the execution contract](docs/EXECUTION.md), [STARK](docs/STARK.md),
[its security review](docs/SECURITY.md) and [Ligero](docs/LIGERO.md).
Derive the [S10 goals](kernel/goals/s10) and [S11 goals](kernel/goals/s11)
before reading proposed records. Rebuild each public run statement
on the receiver. Compare deterministic receipts
and check both sets of randomized proofs. Never pin a random proof,
reuse masking coins or treat an execution verdict as a new C theorem.
Keep proof work outside the S9 reservation and public replay offline.

Review [the local release](docs/RELEASE.md) before changing any
fixture, proof or gate. Preserve refusals, open obligations and the
first failure. A false acceptance stops release until the affected
claims are invalidated, the cause is fixed and the reproducer is a
permanent test. Review corpus pins before the separate checker lock.

Read the [R3 ledger](docs/R3.md) before extending an observer.
Edit the sources in `proofs/r3/`. Keep counterexamples in `test/r3/`.
Check every response and continuation and both orders of observation.
Keep [the goals](kernel/goals/r3) independent of the proposed records.
For a second clean export use its records with the [offline test](docs/REPLAY.md#r3-records).

Follow the [replay procedure](docs/REPLAY.md) for independent goals
and release locks. Never refresh a goal to accept an unexpected
statement. Review source changes and the input manifest before
updating a lock. Compare clean builds and offline replays. Preserve
the first failing input, code, span and actual result. Check that a
refused build leaves new and existing output paths untouched.

Use [the store guide](docs/STORE.md) for `build/langc --db FILE`.
Keep a specific root for reads and edits. Inspect changes before
retrying a stale edit. Never use a copy of the live main file as a
snapshot. Keep store fixtures under `build/`. Do not stage databases,
SQLite sidecars or generated files. The small `.spec` files in
`test/` are source inputs. Use one thread per SQLite process.
Keep source checking and the frozen C11 profile independent of the
host SQLite build.

## Slices

The [plan](docs/PLAN.md) includes commands that do not exist yet.

| Slice | Planned work |
|---|---|
| S1 | Rulings, specification and host measurements. The kit is unchanged. |
| S2 | Pin the cubical kernel and target C profile. Reject unsafe programs (M0). |
| S3 | Store checked definitions and update them in transactions. Query types, callers, dependents and matching signatures. |
| S4 | Check cell monads, duals, finite observational quotients and twisted finite monoids. |
| S5 | Bind source to the pinned C profile, import unsigned functions and replay the carry warrant (M1). |
| S6 | Check branches, calls and loops (M2 and M3). |
| S7 | Check arrays, structs and heap access (M4 and M5). |
| S8 | Compare effects and traces, prove refinement and replay the checked profile and corpus (M6 and M7). |
| S9 | Validate and run bounded scalar Wasm with an explicit entry and reserved resources. |
| S10 | Prove executions with a hash-based STARK and FRI. |
| S11 | Add Ligero over the same trace. |
| S12 | Add `langc fmt`, `langc check --json`, `SKILL.md`, `langc mcp` and a token comparison with Python and Rust. |
| S13 | Publish terms, discovery files and sponsorship metadata for a check of a proposed proof against a pinned claim. No service is deployed. Deployment, payment configuration and usage measurement need later approval. The gate is open. |

Support [MavenRain on GitHub Sponsors](https://github.com/sponsors/MavenRain).
GitHub Sponsors is the primary channel. [FUNDING.yml](.github/FUNDING.yml),
[funding.json](funding.json) and [ai-donate.json](.well-known/ai-donate.json)
describe the same channel. There is no wallet and no other channel.
