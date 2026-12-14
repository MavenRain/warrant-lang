# Working on warrant-lang at S1

Only the arithmetic sample in [examples/entries.lang](examples/entries.lang)
runs. Start with [when to use warrant-lang](README.md#when-to-use-warrant-lang).
Keep [the design](design/DESIGN.md) byte for byte. Use plain English
and ASCII hyphens in the other files.

Use the [S1 rulings](SPEC.md#9-open-items) when reading the plan.
The [probe](probe/CAPABILITY.md) separates the kit's current limits
from the requirements for M0.

## Kit commands

Work from the repository root. Use this checkout's `build/langc`.
A bare `langc` may run a different language. See [PIN](PIN) for
versions and the [kit guide](docs/host/README.md) for background.

| Command | Expected result |
|---|---|
| `make build` | TinyCC builds `build/langc` and `build/fronttool`. |
| `build/langc check examples/entries.lang` | The checker prints `ok`. |
| `build/langc eval examples/entries.lang addPrice 19 23` | The evaluator prints `42`. |
| `build/langc build examples/entries.lang -o build/entries.wasm` | The compiler writes a Wasm module. |
| `node test/run-wasm.mjs build/entries.wasm addPrice 19 23` | The Wasm export prints `42`. |
| `make check` | The full kit gate exits with status 0. Run it before handoff. |

Keep the trap cases in the comparison. Report any mismatch with the
input, expected result and actual result. A matching overflow trap
shows why the safety work is still needed. The examples under
`examples/` belong to the kit. The C examples in the design describe
future checks.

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
| S9 | Produce a Wasm executable. |
| S10 | Prove executions with a hash-based STARK and FRI. |
| S11 | Add Ligero over the same trace. |
| S12 | Add `langc fmt`, `langc check --json`, `SKILL.md`, `langc mcp` and a token comparison with Python and Rust. |
| S13 | After approval, offer a check of a proposed proof against a pinned claim. Measure usage. |

Support [MavenRain on GitHub Sponsors](https://github.com/sponsors/MavenRain).
