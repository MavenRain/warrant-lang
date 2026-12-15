# M2 and M3. C control flow

The [division example](../test/m2/divide.c) returns zero for a zero
divisor. For any other divisor it returns the unsigned quotient. The
[sum example](../test/m3/sum.c) terminates and returns the modular sum
of the indices below its input. See the [replay procedure](REPLAY.md#flow-records)
and [tests](VALIDATION.md). This ledger is a release and semantic
profile input. It covers the `flow-*` commands.

## Source contract

- **P** uses the seven [profile files](../profiles), the M1 and flow
  importers and ledgers, and the ordered base proof library for the
  selected rules. Record the translation and full program separately.
  Keep the [M1 source and type rules](M1.md#source-and-type-ledger)
  for bytes, include closure, preprocessing, names, literals, unsigned
  types, conversions and checked intervals. The M1 commands still
  require their original expression-only grammar.
- **H** admits every tuple of the declared unsigned parameters, subject
  to the listed precondition. Use zeroes for the witness, except for
  a nonzero parameter. Use one there and check the corresponding bit.
  The loop witness is the empty run at zero.
- **E** is closed. Admit all permitted operand orders. Parameters and
  automatic locals are private to each invocation. No pointer can
  escape. There are no external actions, events or input memory.
- **O** observes the returned word. There is no visible final write.
  Timing, stack use and compiler output are outside this observation.
  A partial loop proof covers safety of finite prefixes and the result
  of any exit. A total proof also establishes an exit and termination.

Inspect `flow-import` for the original and expanded tokens, spans,
slots, types, conversions, control edges, contract and obligations.
Byte ranges are zero-based and half-open. Lines and columns start
at one. `flow-terms` prints the checked Warrant program. Generated
names use indices. No annotation fragment is parsed as a term.

## First use of branches and calls

Clause numbers refer to [C11 draft N1570](https://www.open-std.org/jtc1/sc22/wg14/www/docs/n1570.pdf).
Each row restricts the indicated C rules. The [parser](../src/flow/parse.c)
uses the M1 scanner, type operations and name restrictions.

| Input | Clause and admission rule |
|---|---|
| Block and declaration | 6.2.1, 6.2.4, 6.7.9, 6.8.2. One automatic unsigned object per declaration. A fresh slot becomes visible before its optional initializer. Reject duplicates in one scope. A nested block can shadow an outer name. |
| Load and assignment | 6.3.2.1, 6.5.16.1, 6.8.3. Read only initialized slots. A simple assignment is a full statement with an effect-free right side. Convert before writing. No increment, compound assignment or write in an expression. |
| Selection and return | 6.8.4.1, 6.8.6.4, 6.9.1. Type both branches. Test for nonzero. Bind an `else` to the nearest unmatched `if`. Convert each return to the declared result. Require a return on every reachable exit. |
| Boolean expressions | 6.5.3.3, 6.5.13 to 6.5.15. Give `!`, `&&` and `||` the C `int` values zero and one. Only a true left operand of `&&` or false left operand of `||` reaches the right. Execute one arm of `?:` after deriving a common type. |
| Arithmetic | 6.2.5, 6.3.1, 6.5.5, 6.5.6, 6.5.8, 6.5.9. Keep M1 comparison, add and subtract rules. For `/` and `%` require unsigned operands after the usual conversions and a nonzero divisor at that site. The quotient always fits. |
| Shifts | 6.5.7. Promote each operand independently. Require an unsigned left operand and a nonnegative count strictly below its promoted width. Keep the low result bits for a left shift. Insert zero at the high end for a right shift. |
| Function application | 6.5, 6.5.2.2, 6.9.1. Direct name, earlier complete definition, exact arity, converted arguments and checked premises. No recursive, forward, indirect, hidden or external call. Use `void` for an empty parameter list. |

The [block checker](../src/flow/control.c) gives the remaining
statements to each successor with its own slot values and facts.
A return consumes no further statements. A statement after a join
therefore sees exactly the writes on its path. A declaration clears
the slot before evaluating the initializer. The [value checker](../src/flow/values.c)
retains the test even when the two answers agree. A skipped arm
needs evidence of the opposite guard. Type and name checks still
apply there.

The [sequencing terms](../proofs/m2/sequence.lang) build on the
M1 schedule model. `Total A x` includes a schedule, definedness for
every schedule and agreement with `x`. `followed` keeps the proof for
the earlier expression even if its value is discarded. `guarded` uses
bit elimination to check the selected computation under its own path.
`demand` adds a proved condition to every schedule. Facts can come
from a tested bit, its negation, a true conjunction, a false
disjunction or a proved comparison. Matching syntax only proposes a
proof. Every candidate must typecheck.

For ordinary operands, project a permitted execution onto the two
operand schedules. There is no shared write or external effect.
Interleaving cannot affect either projection. The M1 `combine`
proof covers both orders and all pairs of projections. Nest the same
construction over the argument tuple. Apply the callee only after
all its arguments finish. This reduction to projections relies on
the effect restrictions. No such rule is offered for interfering
operands.

### Arithmetic at a site

The [nonzero proofs](../proofs/m2/nonzero.lang) use equality
soundness and completeness. They transport a guard through promotion
and zero extension. Narrowing needs evidence about the narrowed
value. The [borrow proof](../proofs/m2/comparison.lang) converts a
failed reverse comparison into a strict upper bound. The count type
and the left width can differ. Signed intermediates in this fragment
are nonnegative by the M1 interval check.

The [word operations](../proofs/m2/unsigned.lang) use the M1 binary
iterator. Left shift iterates doubling. Right shift passes one bit
between adjacent halves from high to low. For 32-bit operations,
zero extend the promoted inputs and project the low half of the
result. The site condition still uses the original promoted width.

The two [guarded forms](../proofs/m2/divide.lang) have equal total
evaluators. The C definitions of `nl_div` and `nl_mod` use the
conditional bodies from Errand's C99 emitter. In each case the
selected operation needs a path to the false zero test. A result
of zero alone says nothing about definedness.

For positive `d`, count the units of `x`. Each complete block of
`d` units adds one to `q` and resets `r`. The [invariant](../proofs/m2/tally.lang)
states the reconstruction equation together with `r < d` and
`q <= x` for the units processed so far. The [bounds](../proofs/m2/counters.lang)
show that both increments fit at the point of use. The [induction](../proofs/m2/reconstruct.lang)
also checks the `x < d` shortcut. For every successor action and
starting point, iterating it `d` times per quotient unit, then
`r` times, equals iterating it `x` times. Taking mathematical
successor at zero gives `q*d + r = x` exactly. With the remainder
bound this specifies the unsigned quotient uniquely. The
[source law](../proofs/m2/euclidean.lang) uses the actual return
from `divide`. The importer never evaluates a large numeral to
establish this equation.

### Callee contracts

Use a separate ASCII file with one space between words, one clause
per line and a final LF. No empty lines or comments. The
[example](../test/m2/calls.spec) states both forms.

```text
requires ratio nonzero d
ensures ratio quotient x d
```

The [resolver](../src/flow/contracts.c) accepts at most one nonzero
premise on a 32-bit or 64-bit parameter per definition. The optional
postcondition uses `quotient` or `modulus` with two `uint64_t`
parameters and a `uint64_t` return. Require the premise on the
denominator and the indicated result after translation. Check the
callee's value and safety before any caller. An explicit postcondition
requires a separate equality proof. The call consumes that proof
and the safety proof at its converted arguments. Without an explicit
postcondition the call uses the exact checked body.

## First use of while

The [loop checker](../src/flow/loop.c) admits one outer `while` in a
single unary `uint64_t` function. It has exactly three live unsigned
64-bit slots at the head and one immediate return after the loop.
Temporary body locals die before the next test. Reject nested loops,
`for`, `do`, `break`, `continue`, jumps and early loop exits.

Apply [6.8.5 and 6.8.5.1](https://www.open-std.org/jtc1/sc22/wg14/www/docs/n1570.pdf#page=168)
as guarded source steps. Test before every body execution. Paragraph
6 permits an implementation to assume termination of certain loops
without observable operations. The model makes no such assumption.
In particular the [stutter control](../test/m3/stutter.c) is useful
only for a partial statement about this source relation. Draw no
conclusion about a compiler's treatment of a divergent loop.

The [sidecar](../test/m3/sum.spec) starts with `source`, the function
name and the lowercase SHA-256 of the complete C file. Then give
the position of the `while` token. The remaining clauses use names
visible at that head. They obey the same byte rules as call contracts.

```text
source sum a428237ee13652f3efa66e549268d68a0a24e784dadf0fe4f07065a8204ac56a
while sum 5 5
invariant sum bounds i n
invariant sum prefix acc i
writes sum i acc
ensures sum prefix acc n
variant sum gap n i
```

The bound is the input. The index and accumulator are distinct
locals. Reject a write to the bound even if it is undone. Persistent
writes in the body require explicit permission. Each annotation has
its own span and the evidence records the entire loop range. Omitting
the variant allows a partial claim only.

1. Translate entry to `start0`. Prove both locals start at zero and
   the bound is unchanged. The [invariant](../proofs/m3/prefix.lang)
   requires `i <= n` and equality of the whole state with `series i`.
   This fold starts at zero. Each step adds the old index to the
   accumulator modulo 2^64, then advances the index.
2. Translate the guard to `test0` and the body to `body0`. Check
   safety for every state at the guard and for every enabled step.
   The [bound lemma](../proofs/m3/bounds.lang) derives no carry and
   `i + 1 <= n` from `i < n`, including at the largest bound.
3. Check the final state at **each** back edge. Admit a common
   successor matching the fold, or a common unchanged state for
   partial claims. Keep the guards and branch safety proofs even
   at an equal join. The kernel checks `preserved0` against the
   translated transformer. The [successor equation](../proofs/m3/tick.lang)
   connects the index increment with one more fold step.
4. Check `observe0` on an inactive state. The false guard and
   invariant imply `i = n`. The prefix equality then gives the
   required returned word. Without the prefix the exit fact is
   missing.

The [execution relation](../proofs/m3/execution.lang) defines
`Reaches` by elimination into any small predicate closed under the
initial and guarded step rules. `Exits` adds a false guard at the
target. Instantiating the predicate with the invariant proves
`invariantRule`. The [checked instance](../proofs/m3/checked.lang)
packages the four phase safety proofs with the exit result.
An empty derivation with the false initial test proves the zero case.

For a total claim, [decode the difference](../proofs/m3/measure.lang).
Iterating by the index and then by the gap equals iterating by the
bound. The gap is a word, hence nonnegative. Its new value plus
one equals its old value with **zero carry**. This holds for every
enabled step of the translated body. [Word induction](../proofs/m3/count.lang)
builds rows from the two binary digits up to 64 bits, without a
step from maximum to zero. The [predecessor order](../proofs/m3/well-founded.lang)
is well founded by this induction, cancellation and absence of a
predecessor at zero. The [termination rule](../proofs/m3/access.lang)
gives induction back from any final state. Use it to construct an
actual forward derivation to the specified sum. Only the
[completed evaluation](../proofs/m3/completion.lang) exposes the
pure return. No finite unrolling or constant iteration bound is used.

## Reviewed goals

For stage `M`, take inputs from `test/M/` and pins from
`kernel/goals/M/`, with `M` equal to `m2` or `m3`. The stem is
the claim name unless a separate stem is listed. Claims on the same
C functions can have different quantifiers and require different
proofs. Inspect the [M2](../test/m2.c) and [M3](../test/m3.c) tables
before accepting a pin.

| Input and optional sidecar | Claims and meaning |
|---|---|
| `m2/divide.c` | `divideLaw` pairs both returns. `divideEquivalent` is the function path. `divideZero`, `divideNonzero` and `divideSmall` specialize the domain. `divideEuclidean` checks exact reconstruction and the remainder bound. |
| `m2/blocks.c` | `blockLaw` compares a scoped assignment with early return. |
| `m2/short.c` | `shortLaw` pairs guarded remainder, short circuit and shifts. |
| `m2/compound.c` | `compoundLaw` compares conjunctive and negated disjunctive guards. |
| `m2/calls.c`, `calls.spec` | `callLaw` checks two callers. Use stem `updated` for `updated.c` with the same contract. |
| `m2/arguments.c`, `narrow.spec` | `argsLaw` checks a three-argument call with nested calls and narrowing. |
| `m2/wide.c`, `m2/promotions.c` | `wideLaw` checks a widened divisor. `mixedLaw` checks byte and halfword guards and two different shift widths. |
| `m3/sum.c`, `sum.spec` | `sumLaw`, `sumExecution`, `sumTerminates`, `sumEmpty`, `largestBound`, `rankExact0`, `rankDrops0` and `sumPartial` (stem `pairedPartial`). |
| `m3/sum.c`, `partial.spec` | `sumPartial` with no variant. Use stem `still` for `stutter.c` and `still.spec`. |
| `m3/branches.c`, `branches.spec` | `sumLaw` with two checked back edges, stem `branches`. |

## Limits

Use the [checker limits](REPLAY.md) and M1 limits. Source and optional
sidecar each have a separate 32,768 byte limit. Allow at most 4,096
C tokens, 2,048 expression nodes, depth 48, 32 functions, eight
parameters and 63 bytes per identifier. Limit each function to 64
slots including parameters and the unit to 256 statements including
blocks. Limit active facts to 32 and path expansion to 8,192 visits.
The translation, terms and contract each have a 1 MiB buffer.

`flow-eval` takes a function name and one to 256 complete decimal
tuples, or no words for a nullary function. It checks two orders
with the same visit limit per order and tuple. It is a diagnostic
interpreter. Its limit can be reached on a proved terminating loop.
An unmatched premise leaves an obligation open. A missing grammar
or claim rule is unsupported. See [result codes](REPLAY.md).
