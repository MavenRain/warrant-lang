# Validation

## S1, 2026-12-14

The live main branch, freshly fetched tracking ref and local main
agreed on `e7ca2e3f2fd7f4744bd765928a30cee8bf174c94`. The history
was complete. Its only commit had no parent. The 91-file tree was
`b6397d6fb3da2ba38786931fe4e7734916397037`. The working tree was
clean before S1. The [fixed choices](PLAN.md#1-requirements-and-fixed-choices)
and the 13 option rows match the seed. The [answers](../SPEC.md#9-open-items)
are A except for 8B.

### Kit gate

All six [README commands](../README.md#try-the-sample) exited 0 on
the target below. After `make build` found current outputs, a forced
TinyCC rebuild also passed. The checker printed `ok`. Evaluator and
Node output matched byte for byte at `42`. Emission was silent and
the module validated. Each command ran under [guard.py](../probe/guard.py)
with 1,024 MiB and 60 seconds except `make check`, with 2,048 MiB
and 300 seconds.

From the repository root, using the tools in [PIN](../PIN) and the
[README](../README.md#try-the-sample), a post-edit `make check` passed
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
The [next gate](STATUS.md#next-gate) is M0. There is no execution
prover or Wasm launcher in this slice.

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

All six [README commands](../README.md#try-the-sample) exited with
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
