# warrant-lang

Two C functions report the carry from an unsigned 64-bit addition.
Do they agree for every input?

One tests `a + b < a` after the sum wraps to 64 bits. The other tests
`a > UINT64_MAX - b` before adding. The [first planned proof](design/DESIGN.md#the-carry-proof)
ties both results to the same carry bit. Change `<` to `<=` and the
inputs `(0, 0)` distinguish the functions. A checker should explain
that failure and let a reader replay it against the same C source.

**S1.** The [specification](SPEC.md) records the decisions and the
[host probe](probe/CAPABILITY.md) records what the kit can do. Only
the arithmetic sample runs. It can trap on overflow. This checkout
cannot import C or check the carry proof yet.

warrant-lang will check proofs about a documented subset of C11.
The [plan](docs/PLAN.md) requires the compiler to reject every
warrant-lang program that could fail at run time. It calls for a
single file of checked definitions, a Wasm executable and post-quantum
zero-knowledge proofs of executions without lattice assumptions.

## When to use warrant-lang

| Task | Use | Example |
|---|---|---|
| Try the kit today | This checkout | Compare `addPrice` in the evaluator and Wasm. |
| Check a claim about C11 | Read the design now. The first source proof is planned for S5. | Show that both carry tests agree on all input pairs. |
| Automate files, processes or HTTP today | errand-lang | Run a check and collect diagnostics. |

## Try the sample

From the repository root, use the tools in [PIN](PIN). The existing
test scripts also use ripgrep and awk.

```text
make build
build/langc check examples/entries.lang
build/langc eval examples/entries.lang addPrice 19 23
build/langc build examples/entries.lang -o build/entries.wasm
node test/run-wasm.mjs build/entries.wasm addPrice 19 23
make check
```

The checker prints `ok`. The evaluator and the Wasm export each print
`42`. The full gate also counts matching traps as agreement. Passing
that gate leaves the run-time safety requirement open.

## Files

- [AGENTS.md](AGENTS.md) lists working commands and planned slices.
- [The plan](docs/PLAN.md) records requirements and milestones.
- [The design](design/DESIGN.md) gives the proof contract and C rules.
- [S1 decisions](SPEC.md#9-open-items) distinguish rulings from open proofs.
- [The kit guide](docs/host/README.md), [type formers](formers/FORMERS.md)
  and [Wasm support](formers/tcc-wasm.md) describe the starting kit.
- [Status](docs/STATUS.md) and [validation](docs/VALIDATION.md) record
  what works and what the tests cover.

## License

[MIT](LICENSE-MIT) OR [Apache-2.0](LICENSE-APACHE).
