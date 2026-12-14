# warrant-lang status

**S2, 2026-12-14. M0.** The [rulings](../SPEC.md#9-open-items) stand.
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
No C theorem has been proved. The SQLite test recovered a committed
change from a live WAL in a standalone snapshot. A copy of the live
main file alone was stale. The test used sample rows. There is no
checked definition store yet.

## Next gate

S3 must check definition transactions, invalidate dependents on
changes and support typed queries and portable snapshots. Preserve
the [trust boundary](../SPEC.md#8-host-and-target) and the M0 gate.

## Later work

- S4 must justify each exposed former through a finite observational
  quotient or its dual. Internal proof structure grants no surface
  constructors.
- S5 starts source verification with the unsigned carry proof. S6 to
  S8 end at the M7 source profile. C machine code is outside this plan.
- S9 must check a Wasm export, inputs and resources before entry.
  S10 and S11 use a common execution trace including checker replay.
  Neither prover exists here. There is no zero-knowledge claim.
- Local agent tools come first. Ruling 8B selects checking a proposed
  proof against a pinned claim as the first later priced job. No
  service, publication or payment is part of M0.
