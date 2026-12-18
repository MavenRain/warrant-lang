---
name: warrant-lang
description: Format and check local Warrant definitions, diagnose an unfinished proof, or check and replay a proposed carryLaw proof against the pinned TinyCC C11 profile. Use the checkout's build/langc or its local MCP tools.
---

# Work with a local warrant

Start in a reviewed checkout on the [pinned host](PIN). Run each command
from the repository root. A bare `langc` may select a different language.

```text
make build
make check-pins
make check-profile
```

Stop on a failed pin. Never derive the expected goal from the record
being checked. The submitted C is data. Do not compile or execute it.
Use the [store](docs/STORE.md) for persistent edits and
[checked Wasm](docs/WASM.md) for scalar execution.

## 1. Read a checked definition

```text
build/langc fmt --check examples/agent/step.lang
build/langc check --json examples/agent/step.lang
```

The formatter exits zero without output. Expect `CHECKED`, two parsed
and typed definitions, one discharged law and no diagnostics. The law
checks a pair of observations. Plain checking issues no proof record.

## 2. Locate a failed proof

```text
build/langc fmt test/s12/progress.lang
build/langc check --json test/s12/progress.lang
```

The first command prints the canonical text. The second should exit 1
with `TYPE_REFL` at `wrong`, line 3, columns 31 through 34. Four
declarations parsed. Only two completed checking. The first law still
counts. Inspect the endpoints before changing the proof.

## 3. Check the local pins and try a proposal

```text
shasum -a 256 profiles/carry.c
build/langc c-goal profiles/carry.c carryLaw
build/langc c-prove profiles/carry.c --proof test/s12/bad-carry.lang --expect kernel/goals/m1/carryLaw.goal -o build/agent.record
```

Compare the digest and goal with the [independent pins](docs/AGENT.md#carry-pins).
The goal also binds the profile. The final command should exit 1 with
`INVALID TYPE_REFL`. Reflexivity alone cannot identify the two returns
with the specified carry. No record is replaced.

## 4. Prove and replay the same statement

```text
build/langc fmt --check examples/agent/carry.lang
build/langc c-prove profiles/carry.c --proof examples/agent/carry.lang --expect kernel/goals/m1/carryLaw.goal -o build/agent.record
build/langc c-replay profiles/carry.c --proof examples/agent/carry.lang --expect kernel/goals/m1/carryLaw.goal --offline build/agent.record
```

The [proposal](examples/agent/carry.lang) applies the existing pointwise
proof at a fresh interval variable. Both answers must say `PROVED
carryLaw` and match in full. Look for `search=0` on stderr. Retain the
exact proposal bytes with the record. Use `--proof` even for replay.

## 5. Compare a local tool session

```text
make check-s12
build/langc mcp < build/s12/tools.in > build/s12/again.out
cmp build/s12/tools.out build/s12/again.out
```

The C test client generates the transcript and compares its answers
with the CLI. The second run must match byte for byte. In a live local
session use `lookup`, compare pins, send the proof to `check_proof`
with `include_record` set to true and pass the returned record and the
same proof to `replay`. Use `explain` on a failed input. The
[protocol guide](docs/AGENT.md#local-mcp) describes arguments and
limits. A checked counterexample is `REFUTED`. Missing evidence is
`OPEN`. Neither establishes the requested claim.

## Published terms

S13 publishes terms for `check_proof`. They are terms only. No service
is deployed and nothing is charged. The five examples above stay local,
offline and free.

One billable unit is one check of one proposed proof against one pinned
claim. The price is USD 0.02 per verdict. That is 20000 base units of
USDC (6 decimals) on Base mainnet, network `eip155:8453`. `PROVED`,
`REFUTED`, `OPEN`, `UNSUPPORTED` and `INVALID` are billable. A pre-entry
refusal and `ERROR` are free. A retry with the same request id is
charged once. An unwanted verdict gets no refund. Payment never changes
a verdict. The recipient is unset until deployment.

Read the [terms](docs/PRICING.md), [openapi.json](openapi.json) and
[llms.txt](llms.txt). The S13 gate is open. A registry entry, deployment
and payment configuration are not approved.
