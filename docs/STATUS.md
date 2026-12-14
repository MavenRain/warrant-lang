# warrant-lang status

**S3, 2026-12-14.** The [rulings](../SPEC.md#9-open-items) stand.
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
as a comparison in the tests. No R3 library is exposed.

The [C11 profile](../profiles/darwin-arm64-c11.json) pins the measured
target and fixture bytes. The [S1 probe](../probe/CAPABILITY.md)
checked eight carry examples.
No C theorem has been proved.

The [definition store](STORE.md) checks real M0 submissions. Rename
changes one binding. Updates reuse unchanged interfaces and replay
affected computations. A changed interface requires fresh checks of
the whole affected set. Tests, specifications, proofs and the scalar
gate can each block publication. Old roots and their queries remain
available. The process tests exercise interruption, a competing writer,
a pinned reader and a standalone snapshot with committed WAL pages.

## Next gate

S4 must justify proposed surface forms through finite observations
and their duals. Internal proof structure grants no surface constructors.
Preserve the [trust boundary](../SPEC.md#8-host-and-target), the M0
gate and the checked transactions.

## Later work

- S5 starts source verification with the unsigned carry proof. S6 to
  S8 end at the M7 source profile. C machine code is outside this plan.
- S9 must check a Wasm export, inputs and resources before entry.
  S10 and S11 use a common execution trace including checker replay.
  Neither prover exists here. There is no zero-knowledge claim.
- Local agent tools come first. Ruling 8B selects checking a proposed
  proof against a pinned claim as the first later priced job. No
  service, publication or payment is part of M0.
