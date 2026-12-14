# warrant-lang

Two C functions report the carry from an unsigned 64-bit addition.
Do they agree for every input?

One tests `a + b < a` after the sum wraps to 64 bits. The other tests
`a > UINT64_MAX - b` before adding. The [first planned proof](design/DESIGN.md#the-carry-proof)
ties both results to the same carry bit. Change `<` to `<=` and the
inputs `(0, 0)` distinguish the functions. A checker should explain
that failure and let a reader replay it against the same C source.

**S3.** The local checker proves one step of the adder for arbitrary
bits. It checks cubical proofs, replays them offline and checks bounds
before it emits scalar Wasm. The [definition store](docs/STORE.md)
keeps checked versions and their proofs in SQLite. An edit that breaks
a proof leaves the previous root in place. The C11 inputs are pinned.
C import and the proof about the two C functions are still ahead.

warrant-lang will check proofs about a documented subset of C11.
The [plan](docs/PLAN.md) requires the compiler to reject every
warrant-lang program that could fail at run time. It calls for a
single file of checked definitions, a Wasm executable and post-quantum
zero-knowledge proofs of executions without lattice assumptions.

## When to use warrant-lang

| Task | Use | Example |
|---|---|---|
| Replay a proof today | This checkout | Check the sum and carry of a one-bit adder together. |
| Change a checked definition | This checkout | Query its callers, try an edit and retrieve the failing obligation by key. |
| Try bounded arithmetic today | This checkout | Compare a capped `addPrice` in the evaluator and Wasm. |
| Check a claim about C11 | Read the design now. The first source proof is planned for S5. | Show that both carry tests agree on all input pairs. |
| Automate files, processes or HTTP today | errand-lang | Run a check and collect diagnostics. |

## Try the sample

Work from the repository root on the [pinned host](PIN). Use the
local binary. A bare `langc` may run another language. The last
command also runs the original kit tests, which need ripgrep and
awk or compatible adapters.

```text
make build
build/langc check test/kernel/adder.lang
build/langc prove test/kernel/adder.lang --expect kernel/goals/adder.goal -o build/adder.record
build/langc replay test/kernel/adder.lang --expect kernel/goals/adder.goal --offline build/adder.record
build/langc bounds proofs/safe.lang
build/langc eval proofs/safe.lang addPrice 19 23
build/langc build proofs/safe.lang -o build/safe.wasm
wasm-validate build/safe.wasm
node test/run-wasm.mjs build/safe.wasm addPrice 19 23
make check-store
make check
```

The checker prints `ok`. Both proof commands print `PROVED` with
the same four identities. The [goal](kernel/goals/adder.goal) comes
from a separate review of the [statement](test/kernel/adder.lang).
The record carries no authority to pick its own goal.

[The program](proofs/safe.lang) caps each price at 100 before adding.
Both runs print `42`. The compiler checks every export on all unsigned
64-bit inputs. The Node call is a smoke test. Reserving real resources
before entry belongs to the S9 loader. The original uncapped addition
in `examples/entries.lang` is refused by M0. The separate S1 comparison
still tests the old kit's matching traps.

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
- [Trust](docs/TRUST.md), [replay](docs/REPLAY.md) and
  [scalar safety](docs/SAFETY.md) describe the M0 guarantees and limits.
- [The kit guide](docs/host/README.md), [type formers](formers/FORMERS.md)
  and [Wasm support](formers/tcc-wasm.md) describe the starting kit.
- [Status](docs/STATUS.md) and [validation](docs/VALIDATION.md) record
  what works and what the tests cover.

## License

[MIT](LICENSE-MIT) OR [Apache-2.0](LICENSE-APACHE).
The bundled [SQLite source](vendor/sqlite/README.md) is public domain.
