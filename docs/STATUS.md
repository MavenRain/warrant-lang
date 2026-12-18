# warrant-lang status

**S12.** The [rulings](../SPEC.md#9-open-items) stand.
See [validation](VALIDATION.md) for the tested cases and the
[trust inventory](TRUST.md) for the limits of the result.

## What runs

Use the [README sample](../README.md#try-the-sample) to replay a proof
or run a checked scalar program. The local checker handles dependent
terms, paths, composition, transport, Glue and univalence. It checks
direction separately from paths. An edge needs evidence. The symbolic
adder proof covers all three input bits. The [replay check](REPLAY.md)
reconstructs the expected statement and its dependencies offline.

The [scalar gate](SAFETY.md) accepts a small total language. It checks
both branches and all exported declarations, including unused ones.
It refuses the original overflowing addition. The old kit runs only
as a comparison in the tests.

The [R3 derivations](R3.md) use ordinary proof terms. A cell with a
dependent response family has 16 classes for all bit postconditions.
A two-state responder implements parity for every finite request.
The two-sided example has 32 states and 16 classes. A hidden bit can
change without changing any permitted answer. The checker rejects a
wrong suffix order and refutes the exact-count claim on parity.
Each package passes through a function, a store edit and a snapshot.
No public constructor, new kernel rule or ongoing process is claimed.

The [M1 importer](M1.md) rechecks the [target measurements](../profiles/darwin-arm64-c11.json)
and source closure. The checker proves that both carry functions
return the same canonical word on all pairs of 64-bit inputs. It
also proves the results of the three extracted Errand helpers. A
changed comparison has a replayable counterexample at zero. Omitting
the byte cast changes the promoted comparison. An old record for
changed source is invalid even if the old proof still typechecks.

The [M2 checker](FLOW.md#first-use-of-branches-and-calls) tracks
local reads and writes, return paths, guards and acyclic calls.
The two guarded divisions agree at every input. For positive
divisors the exact quotient and remainder reconstruct the numerator.
Moving the division above the test leaves its nonzero premise open.
Changing a callee invalidates the earlier source record.

The [M3 checker](FLOW.md#first-use-of-while) uses a sidecar for
one outer loop. It proves the sum below every 64-bit bound with
modular accumulation. The index cannot overflow while the guard
holds. Its mathematical distance to the bound decreases by one.
Partial proofs have separate records and can apply even to an
unchanged loop state. A total proof also needs strict descent.
Other loop forms and exits have no rule here.

The [M4 checker](MEMORY.md#automatic-objects) accepts short local
arrays and a fixed struct passed by value. It checks lifetime, masks
and layout. The block prefix proof covers zero through four words,
modular addition, the unrolled expression and the unchanged block
and frame. A guard that permits index four leaves a bounds obligation.

The [M5 checker](MEMORY.md#word-regions) proves a read-only sum
and a copy between disjoint word regions. It permits a one-past end
pointer and rejects reads there. The client handles zero length,
byte overflow and a null reserve. On success it copies the original
source to fresh storage and releases it exactly once. Only a status
escapes. This assumes the [two external contracts](MEMORY.md#the-wrapper-contract).
Neither the allocator implementation nor arbitrary aliasing is covered.

The [definition store](STORE.md) checks Warrant submissions and closed
C proof groups. It can export the same C record as the file checker. Rename
changes one binding. Updates reuse unchanged interfaces and replay
affected computations. A changed interface requires fresh checks of
the whole affected set. Tests, specifications, proofs and the scalar
gate can each block publication. Old roots and their queries remain
available. The process tests exercise interruption, a competing writer,
a pinned reader and a standalone snapshot with committed WAL pages.

The [M6 checker](TRACE.md) proves agreement of two writes and their
inlining for every common strategy over the visible history. It
records failures and proves specific discrepancies for three edits.
The empty-loop result distinguishes a running state from successful
return on all finite prefixes. No ongoing protocol is certified.

The [M7 checker](C11.md) checks typed constant expressions and a
selected service wrapper. It checks both a manual proof and local
certificates for a two-slot loop. The [release](RELEASE.md) gives
the exact scope, corpus counts, commands, profile digest and package
procedure. Every additional production still needs its own review.

The [Wasm launcher](WASM.md) checks the M0 program, the selected
export, complete module, entry, external tuple and capacity before
entry. It interprets the validated code on the pinned Darwin host.
The checked program can return a declared failure. Refusal produces
no program result. The [proofs and correspondence argument](WASM.md)
cover this scalar fragment under the listed host assumptions.

The [execution commands](EXECUTION.md) use W10-FORM for both
[STARK with FRI](STARK.md) and [Ligero](LIGERO.md). A checked launch
can keep selected tuple fields private. The public checker path runs
locally with the receiver's goal and evidence. An `OPEN` run grants
no C theorem. A checked counterexample stays refuted. Compare the
[STARK review](SECURITY.md) with the [Ligero argument](LIGERO.md#soundness-in-the-public-coin-game)
before relying on either protocol.

## Local agent use

Follow the [five graded examples](../SKILL.md). The
[local tools](AGENT.md) format parsed Warrant source, report structured
progress and check an alternative proof for the pinned carry claim.
The CLI and stdio MCP client use the same checker and record format.
Lookup also covers the existing counterexample. The tools never run
submitted C. The [separate study](../study/README.md) compares four
small word functions with Python and Rust.

S13 publishes [terms](PRICING.md), an [OpenAPI description](../openapi.json)
and [llms.txt](../llms.txt) for `check_proof`. One verdict on one
proposed proof against one pinned claim is priced at USD 0.02. That is
20000 base units of USDC (6 decimals) on Base mainnet, network
`eip155:8453`. `PROVED`, `REFUTED`, `OPEN`, `UNSUPPORTED` and `INVALID`
are billable. A pre-entry refusal and `ERROR` are free. These are
terms only. No service is deployed, no recipient is set and nothing is
charged. Payment never changes a verdict. The CLI and stdio tools stay
local, offline and free, with the same limits and trust boundaries.

## Later work

- The M7 profile covers source. C machine code is outside this plan.
- Independent cryptographic review and a full quantum reduction remain
  open for both protocols. The two verifiers share the public constructor.
- Ruling 8B selects checking a proposed proof against a pinned claim
  as the first priced job. S13 publishes its terms. No service or
  payment is part of this release.
- The S13 gate is open. A registry entry, deployment, payment
  configuration, any charge or live test, a campaign or escrow, and
  traffic or cost data each need their own approval.
