# Finite observations

## Interface and assumptions

The initial state has an arbitrary service word and a disjoint, unchanged
frame word. Both are uint64_t. Both log slots are empty. The input words
and the initial state are the same on both sides. All are visible. There
are no pointers, allocations or fresh names here. Compare word identities
literally. Do not rename, reorder or discard events. No histories are
merged. A strategy may inspect the whole visible state, including both
slots, and the next operation and argument. It is a total function to a
bit. Compare programs under the same function. It may respond differently
on different histories even when the store is the same.

Each call returns once. Each attempt appends one event with its tag,
uint64_t argument, response bit as a uint64_t, and the service word
before and after. The frame stays fixed. The external contracts are

* `uint64_t read_flag(uint64_t key)` returns one on a positive reply
  and zero on a negative reply or failure. Neither changes memory.
* `uint64_t write_record(uint64_t value)` returns one on success and
  replaces the service word with value. On zero it leaves the old word.
  **A failed write is recorded.**

There are no other effects, callbacks, faults or timeouts in these
assumptions. The observer sees the ordered log, termination, returned
status on return and final words. Status zero is a returned failure.
Helper entry and exit, argument evaluation, local steps, timing, stack
locations and resource usage are hidden. No law hides divergence.
This observer admits at most two requests. An attempt beyond capacity
is outside the protocol. It cannot certify a successful truncated run.

## Source and claims

Use [M1's input phases and profile](M1.md). The only include is the
initial `#include <stdint.h>` line. The lexer bounds, macro exclusions,
two token streams, header checks and final LF apply. There is one
closed production per unit below. Names, types and punctuation are
literal. Spaces and comments between tokens may vary. The checker
consumes the entire unit and records all token spans and expansions.
The service declarations are prototypes. The sidecar is exactly
`source SHA256` with the lowercase raw source digest, LF, the matching
line below and LF. The assumed service is the only external dependency.

~~~text
service write_record returns 0 unchanged or 1 replace record attempts preserve frame
service read_flag returns 0 or 1 unchanged record attempts preserve frame
~~~

* [Prefix](../test/m6/prefix.c) declares the writer, defines the
  file-local helper, then defines the caller and its inlined version.
  Each call in a caller takes `x`, `y` or `x + y`. Its failure branch
  is either `return 0u;` or a block containing a call with discarded
  result followed by that return. Calls in helper use emit. Calls in
  inlined use write_record. The helper body itself is fixed.
* [Read](../test/m6/read.c) declares the reader and returns its reply.
  `probeLaw` checks its event, transition, status and completion for every
  key, initial state and permitted strategy.
* [Empty and silent](../test/m6/empty.c) has no sidecar or external
  declaration. One function returns one. The other has a constant-true
  loop with empty body before that same return. `silentContrast`
  proves the one-step distinction and preservation of the running
  observation along every finite prefix. The result makes no assertion
  of productivity or equivalence of ongoing protocols.

The typed grammar fixes the bindings and effects. In
[C11 draft N1570](https://www.open-std.org/jtc1/sc22/wg14/www/docs/n1570.pdf)
see 6.2.5, 6.3.1, 6.5.2.2, 6.5.6, 6.5.9, 6.8 and 6.8.4 to 6.8.6.
Addition here is unsigned modulo 2^64. Both its operands are pure.
Each call has one argument. There is at most one effect per full
expression. A full expression finishes before the next. The comparison
converts 0u to uint64_t. Its true arm runs exactly on reply zero.
The constant returns convert exactly. The constant condition in silent
excludes the permission in 6.8.5 paragraph 6 to assume termination of
certain loops. No variable-guard loop is admitted by this production.

## Evidence

The trusted importer in `src/trace` resolves these productions and
lowers each argument, operation and control edge. It constructs a
Warrant command for each body from the parsed calls. It does not infer
equivalence from the function names. This small translation boundary
and the service contracts remain trusted. Each replay reconstructs the
lowering and checks the emitted terms, including the source-specific
law. Replacing either command changes the statement or invalidates
the proof. Ground evaluation is a test tool outside the proof.

The first use of finite commands for C claims follows
[M6.1 to M6.4](../design/DESIGN.md#m6-compare-observable-effects).
It specializes the [R3](R3.md) signature and finite tree to requests
with bit replies. No type former or execution primitive is added.
`sequencingLaw` specializes substitution under a fold for every
postcondition. The guard returns on failure before the next command.
`stopFailure` retains the attempted event. A full log yields an
out-of-protocol tag on another request. A completion proof rules that
out. The command library in `proofs/m6` uses the checked M1 word
operations. No equality of costs or equality of internal steps is used.

For exactly two inputs, the two prefixes of the design's modular sum
are x and x + y. The independent `specified` function constructs the
expected records and state directly, without a command interpreter.
`firstCase` splits on the first reply. In the success branch the
second reply is obtained from the actual history and second prefix.
The disjoint frame is quantified. Each strategy determines one outcome.
A behavior is an observation with evidence that it equals that outcome.
`bothWays` transports the very same observation in either direction.
`emitEquivalent` supplies both paths to the specification, both
behavior maps and completion of both source programs for all inputs
and strategies. This is a finite length-two specialization. It does
not quantify over arbitrary arrays or streams.

`emitExamples` uses x = y = 1, an initially zero service and frame
and three total strategies. Both programs have the following results.

| Replies | Attempts (value, reply) | Return | Final word |
| --- | --- | --- | --- |
| 11 | (1,1), (2,1) | 1 | 2 |
| 0 | (1,0) | 0 | 0 |
| 10 | (1,1), (2,0) | 0 | 1 |

The zero frame is preserved. A read admits key one and the same initial
words with either constant strategy. Empty and silent admit the same
initial words. Each mutation has a checked positive witness of the
discrepancy. `swappedWitness` compares the first argument's low bit,
`duplicateWitness` the last, and `continueWitness` the presence of
the second event after a failed first call. Each includes equal returned
statuses. None authorizes publishing `emitEquivalent` for that source.

## Commands

Run from the pinned checkout. The `trace-` commands use the flow
forms in [REPLAY](REPLAY.md). Keep `--spec` immediately after the file.

~~~text
build/langc trace-import test/m6/prefix.c --spec test/m6/prefix.spec
build/langc trace-terms test/m6/prefix.c --spec test/m6/prefix.spec emitEquivalent
build/langc trace-eval test/m6/prefix.c --spec test/m6/prefix.spec helper 0 0 1 1 10
build/langc trace-goal test/m6/prefix.c --spec test/m6/prefix.spec emitEquivalent
build/langc trace-prove test/m6/prefix.c --spec test/m6/prefix.spec --expect kernel/goals/m6/emitEquivalent.goal -o build/prefix.record
build/langc trace-replay test/m6/prefix.c --spec test/m6/prefix.spec --expect kernel/goals/m6/emitEquivalent.goal --offline build/prefix.record
~~~

Evaluation takes the function, old word and frame, then the two inputs
and a two-bit reply plan or `history`. The latter accepts the first
write and replies with its argument's low bit on the second. A probe
takes a key and one reply after the frame. Empty and silent take no
more inputs. A silent result reports the loop rule without running it.
See [STORE](STORE.md) for transactional add and update. The same
checker and record limits apply. `make check-m6` compares a fixed
C11 model with the evaluator, checks all seven statements, exercises
refusals and replay and tests rollback. Submitted C is never run.
