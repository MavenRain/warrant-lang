# warrant-lang status

**S6, 2026-12-15.** The [rulings](../SPEC.md#9-open-items) stand.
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

The [definition store](STORE.md) checks Warrant submissions and closed
C proof groups. It can export the same C record as the file checker. Rename
changes one binding. Updates reuse unchanged interfaces and replay
affected computations. A changed interface requires fresh checks of
the whole affected set. Tests, specifications, proofs and the scalar
gate can each block publication. Old roots and their queries remain
available. The process tests exercise interruption, a competing writer,
a pinned reader and a standalone snapshot with committed WAL pages.

## Next gate

S7 covers arrays and structs at M4, then heap access at M5. Preserve the
[trust boundary](../SPEC.md#8-host-and-target), M0, the checked
transactions, the R3 checks and the M1 through M3 replay gates. Each proposed
surface form or new observer still needs its own derivation.

## Later work

- S7 and S8 end at the M7 source profile. C machine code is outside this plan.
- S9 must check a Wasm export, inputs and resources before entry.
  S10 and S11 use a common execution trace including checker replay.
  Neither prover exists here. There is no zero-knowledge claim.
- Local agent tools come first. Ruling 8B selects checking a proposed
  proof against a pinned claim as the first later priced job. No
  service, publication or payment is part of this release.
