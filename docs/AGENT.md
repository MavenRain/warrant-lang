# Local agent tools

Start at the repository root on the [pinned host](../PIN). Follow
the [five examples](../SKILL.md) to build the checker, inspect the
first error, check a proposal and reproduce the result offline.
For other edits, use [the definition store](STORE.md). For the
comparison with Python and Rust see the [separate study](../study/README.md).

## Carry pins

| Local selection | SHA-256 |
|---|---|
| [C bytes](../profiles/carry.c) | `4f6005ad56436171bc175dbb8a1ad69bcbafb628033300b9b148e2132f54c666` |
| [Profile](../profiles/darwin-arm64-c11.json), all seven entries in inventory order | `bd297a81fd0d61c44173f5011dc383f8d50bf36d4213a7cc9bd7d701b1cc146c` |
| [carryLaw](../kernel/goals/m1/carryLaw.goal) | `5b42f7856d8bb66faa14eb923e01ade7a682651a2cb889aef8f58c77ad2c0f76` |

Start with a reviewed source and profile. Compare the source hash and
the result of `c-goal` with this table. Independently pin these values
on the client. Neither a record nor a server can choose what the client
meant to check. The source name is part of the [M1 binding](M1.md).

```text
build/langc c-goal profiles/carry.c carryLaw
build/langc c-prove profiles/carry.c --proof examples/agent/carry.lang --expect kernel/goals/m1/carryLaw.goal -o build/agent.record
build/langc c-replay profiles/carry.c --proof examples/agent/carry.lang --expect kernel/goals/m1/carryLaw.goal --offline build/agent.record
```

Supply one explicit, nonrecursive `def carryLaw` with the same type,
including binder names. The [example](../examples/agent/carry.lang)
builds a path pointwise. It differs from the shipped proof. Its premises
are the locked library and the freshly translated C expressions.
The original proof and all later claims are removed from the checking
context. Names such as `after` and `before` refer to those translated
expressions. This declaration requires that context. Submitted C stays data.

The checker requires the exact local pins, compares the parsed statement
and typechecks the body. It then reconstructs the statement and dependency
closure through ordinary certification. Each step can refuse. A different
well-typed statement is stale. A hole leaves the job open. A failed
conversion invalidates the proof. A failed proposal never replaces an
existing record. The output must be distinct from all three inputs.
Preserve the exact proof bytes, including the final LF. Even a whitespace
edit changes the proposal digest and the checked program. A record for
the built-in proof cannot stand in for a proposal, or vice versa.
See [offline replay](REPLAY.md) for the complete comparison.

## Formatting and checking

`build/langc fmt FILE` parses Warrant declarations and buffers the result.
It reparses and compares every constructor, literal, name and child
before writing stdout. It has no in-place mode. `fmt --check FILE`
writes no source and exits 1 with `FMT_DIFF` if the bytes differ.
Use it before freezing a source digest. Both modes reject invalid syntax,
empty input, recursion, families and axioms. A printable file may still
fail typechecking. Only the ordinary checker decides that question.

Each definition occupies one line with a final LF. Use decimal numerals,
`(x : A) * B` for a dependent pair, separate typed binders, a single
`fun` for nested lambdas and the operators `@`, `/\`, `\/` in decreasing
precedence below application. Application and interval operations associate
left. Arrows associate right. Parentheses protect other groupings.
Comments retain their order. Inner comments move above the declaration.
Trailing horizontal whitespace is removed. Input and output each have
a 1 MiB ceiling. Printing stops at depth 384. No partial format is emitted
on a syntax, size or depth failure.

`build/langc check --json FILE` runs the same check as `check FILE`.
It emits one JSON object on stdout and keeps the diagnostic on stderr.
Read the exit status as well as the object. The success status is
`CHECKED`. A successful check does not issue a warrant. Usage errors
return 2 without a JSON object.

```json
{"schema":"warrant-check-v1","ok":true,"status":"CHECKED","file":"examples/agent/step.lang","counts":{"parsed":2,"typed":2,"laws_discharged":1},"diagnostics":[]}
```

| Field | Meaning |
|---|---|
| `parsed` | Complete user declarations. Lexing precedes parsing, so a lexer failure leaves zero. A parser error keeps the parsed prefix. |
| `typed` | Fully checked definitions before the first failed declaration. Parsing must first finish. |
| `laws_discharged` | Checked conclusions whose head is Path or PathP after parameters and type reduction. A pair of proofs, a Sigma witness and a bare statement of type Type contribute zero. |
| `diagnostics[0]` | The first failure. Read `code`, `file`, `def`, `message`, `span` and `hint`. An unassigned definition has the same placeholder as stderr. |

The prelude never counts. Reporting may inspect checked types with up
to four million separate reduction steps and the unused portion of the
256 MiB arena. If inspection stops early, `counts_complete:false` and
`count_note` identify a lower bound. Checking, search and proof traces
are unaffected. A source span uses one-based lines and byte columns,
with exclusive `end_line` and `end_col` coordinates. An empty span
marks EOF or a site without a token. Input failures without a location
use 1,1. Fix hints are suggestions, never proof terms.

## Local MCP

Run `build/langc mcp` from this checkout. It serves
[stdio](https://modelcontextprotocol.io/specification/2025-11-25/basic/transports)
only. Use UTF-8 JSON-RPC 2.0 with one object per LF and no raw embedded
line breaks. Follow the
[initialization sequence](https://modelcontextprotocol.io/specification/2025-11-25/basic/lifecycle).
Send `initialize`, wait for the reply, then send
`notifications/initialized`. The server offers revision `2025-11-25`.
It answers `ping`, `tools/list` and `tools/call`. It sends no replies
to notifications. Close stdin after the last complete frame.

```text
build/langc mcp < examples/agent/lookup.jsonl
```

The [sample input](../examples/agent/lookup.jsonl) produces two answers.
The second gives `FOUND`, the carry pins, the checked `type` and the
local goal path in `pin`. The server checks its own
local source, goal and profile on every call. Select a name from the
local table. Arguments never select a file, shell, database or network
address. Every operation is read only and has a fresh checker arena.

| [Tool](https://modelcontextprotocol.io/specification/2025-11-25/server/tools) | Arguments in `params.arguments` |
|---|---|
| `lookup` | `claim` only. Use `carryLaw` or the existing `zeroWitness` counterexample. |
| `check_proof` | `claim` equal to `carryLaw`, the three pins and `proof`. Optional boolean `include_record` returns the full evidence on success. |
| `replay` | `claim`, the three pins, `record` and the exact `proof` if this is a proposal. Leave out `proof` for an ordinary record. |
| `explain` | `claim`, the three pins and either the proposed proof or the replay inputs. Rechecks the request, including any supplied record. |

The three pins are `source`, `profile` and `goal`, each 64 lowercase
hex digits. Encode `proof` and `record` as JSON strings, with newlines
escaped. Read `result.structuredContent.verdict` and `diagnostics`.
Successful checks and completed refutations include the exact CLI
`identity`, including its LF. The evidence is in `record` when requested.
Check the returned identity against local replay. `search` is zero.
`isError` is true for a failed request to establish the claim, including
a refutation. Keep `REFUTED`, `INVALID`, `UNSUPPORTED`, `OPEN` and
`ERROR` distinct. Only `PROVED` establishes the pinned carry theorem.
The first unmet obligation carries the same code as local checking.
Read the hint in either the text reply or the structured diagnostic.
Proposal positions refer to `<proposal>`.

Messages have limits of 1 MiB before LF, 24 nested values and 512 JSON
values. Request IDs are strings of up to 256 decoded bytes or integers
from -9007199254740991 through 9007199254740991. Proposal text has
a 32768-byte bound. The stdio record bound is 524288 decoded bytes.
The CLI replay ceiling stays at 4 MiB. Reject NULs, invalid UTF-8,
unpaired surrogates, duplicate decoded keys and unknown tool arguments.
An oversized or unterminated frame ends the session after a parse error.
Other invalid frames leave the server ready for the next request.
Protocol errors use -32700, -32600, -32601 and -32602. Calls before
initialization get -32002. Tool verdicts are ordinary tool results.
