# warrant-lang status

**S1, 2026-12-14. Before M0.** The [specification](../SPEC.md) records
all 13 [rulings](../SPEC.md#9-open-items). The [probe](../probe/CAPABILITY.md)
covers the ten host questions, the C11 target and SQLite transfer.
[Validation](VALIDATION.md) gives the checks and their limits.

## What runs

Use the [README sample](../README.md#try-the-sample) for arithmetic.
TinyCC builds the checker and evaluator. Eligible functions lower to
Wasm exports. The kit can print `trap` and still exit 0. It does not
meet the run-time safety requirement. Its Eq and Sigma checks supply
useful examples for M0. There is no cubical kernel in this checkout.

The C11 test measured the target and checked eight carry examples.
No C theorem has been proved. The SQLite test recovered a committed
change from a live WAL in a standalone snapshot. A copy of the live
main file alone was stale. The test used sample rows. There is no
checked definition store yet.

## Next gate

S2 is M0. Freeze the source, target profile, prelude, rules and trusted
dependencies. Rebuild in isolation. Check Dedekind Path and PathP,
directed twisted pairs, Glue, univalence and a symbolic full-adder
step. Refuse a bad endpoint, invalid face, reversed step, stale proof,
unchecked bound and reachable trap. Record exhausted budgets separately.
See the [trust boundary](../SPEC.md#8-host-and-target).

## Later work

- S3 and S4 must check transactions on typed definitions and justify
  each exposed former through a finite observational quotient or its
  dual. Internal proof structure grants no surface constructors.
- S5 starts source verification with the unsigned carry proof. S6 to
  S8 end at the M7 source profile. C machine code is outside this plan.
- S9 must check a Wasm export, inputs and resources before entry.
  S10 and S11 use a common execution trace including checker replay.
  Neither prover exists here. There is no zero-knowledge claim.
- Local agent tools come first. Ruling 8B selects checking a proposed
  proof against a pinned claim as the first later priced job. No
  service, publication or payment is part of S1.
