# S0 validation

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
