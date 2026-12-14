# warrant-lang status

S0 supplies the TinyCC Wasm kit, the [C design](../design/DESIGN.md)
and the [language plan](PLAN.md). Only the arithmetic sample in
[domain](../domain/) runs today. Try the [sample commands](../README.md#try-the-sample).

## What works

- The front end in `src/front/` parses, checks and evaluates the kit
  examples. It lowers eligible entries to a first-order representation.
- `src/wasm.c` writes Wasm modules. The Node runner calls their exports.
  [Validation](VALIDATION.md) records the comparison with the evaluator.

## Limits and next steps

The kit accepts programs that can trap on overflow. The compiler still
needs the safety checks in the plan. A callable module also leaves the
Wasm executable entry and resource limits open.

The cubical kernel, finite observational quotients, checked database,
C importer, proof replay and execution provers are future work.
No C theorem has been checked here. The carry proof is the first
planned source theorem, at S5.

S1 starts with the [decisions in section 12](PLAN.md#12-questions-for-s1),
including the roles of twisted and Dedekind intervals. It fills
[SPEC.md](../SPEC.md) and records [host probes](../probe/CAPABILITY.md).
Both files are templates at S0.
