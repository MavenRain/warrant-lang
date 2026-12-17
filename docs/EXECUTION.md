# One execution relation

A run statement describes **one execution** of a pinned machine. For
example, it may say that a checked Wasm program returns 100 on some
well-formed private word. Or it may say that replay on one record
returned `OPEN`. Verification of that run gives no C theorem.

[STARK](STARK.md) and [Ligero](LIGERO.md) use the same public
constructor and private assignment. Review their respective
[STARK](SECURITY.md) and [Ligero](LIGERO.md#quantum-hash-assumptions)
security arguments before using any private data. This is a research
implementation. Neither protocol has had an independent security audit.

## A launch from two desks

Work in a fresh, checked release. Here the preparer and receiver
independently run the following commands, each in their own tree.

```text
make build check-pins
build/langc build proofs/safe.lang -o build/cap.wasm
build/langc entry proofs/safe.lang cap w:w -o build/cap.entry
build/langc run-goal -o build/cap.run launch proofs/safe.lang cap w:w --expect build/cap.entry --module build/cap.wasm --result 100 private
```

The preparer supplies the complete, typed S9 tuple and uses fresh
randomness. The example word is public here for reproducibility.

```text
build/langc pack proofs/safe.lang cap w:w -o build/cap.in 101
build/langc stark-prove --statement build/cap.run -o build/cap.fri --input build/cap.in launch proofs/safe.lang cap w:w --expect build/cap.entry --module build/cap.wasm --result 100 private
build/langc ligero-prove --statement build/cap.run -o build/cap.lig --input build/cap.in launch proofs/safe.lang cap w:w --expect build/cap.entry --module build/cap.wasm --result 100 private
```

Give the receiver only the proof. Use the receiver's own statement,
checked source, manifest and module.

```text
build/langc stark-verify --statement build/cap.run --offline build/cap.fri launch proofs/safe.lang cap w:w --expect build/cap.entry --module build/cap.wasm --result 100 private
build/langc ligero-verify --statement build/cap.run --offline build/cap.lig launch proofs/safe.lang cap w:w --expect build/cap.entry --module build/cap.wasm --result 100 private
```

Run either pair or both. For Ligero require `protocol=W11LIG01` in
the proof receipt. A proof is valid only under its selected verifier.
Each verifier checks the same `.run` and prints the same statement hash.
Require exit 0 and `VERIFIED execution` with the expected statement
digest. The claim is existential. It does not identify the witness
as 101 or attest a particular physical run. Replace `private` by
`101` in **all three** commands to require that value. In general give
one disclosure per parameter in order. The application result is
always public. For a status result, 0 is FAILURE and 1 is SUCCESS.
Both are successful executions. Refusing a launch is different.
A proposed result can be false. Creating a statement checks its form
and resources but does not establish that a witness exists.

## A replay

The receiver obtains the expected goal independently of the proposed
record. Follow [the replay guide](REPLAY.md) to check that authority.
Here the producer makes an ordinary record. The receiver uses a copy
of that record and independently runs the second command.
For any C command first run `make check-profile` in **both** trees.
The checker requires that local evidence even for the counterexample.

```text
build/langc prove test/kernel/kan.lang --expect kernel/goals/kan.goal -o build/kan.record
build/langc run-goal -o build/kan.run replay test/kernel/kan.lang --expect kernel/goals/kan.goal --offline build/kan.record
build/langc stark-prove --statement build/kan.run -o build/kan.fri replay test/kernel/kan.lang --expect kernel/goals/kan.goal --offline build/kan.record
build/langc stark-verify --statement build/kan.run --offline build/kan.fri replay test/kernel/kan.lang --expect kernel/goals/kan.goal --offline build/kan.record
build/langc ligero-prove --statement build/kan.run -o build/kan.lig replay test/kernel/kan.lang --expect kernel/goals/kan.goal --offline build/kan.record
build/langc ligero-verify --statement build/kan.run --offline build/kan.lig replay test/kernel/kan.lang --expect kernel/goals/kan.goal --offline build/kan.record
```

Inspect the local `.run` for the exact response. Appending
`--fuel 0` to each run request, with fresh output names, proves a
different computation returning `OPEN CHECK_BUDGET`. Verification
still succeeds. The verifier sees the goal and record and reruns the
public checker. This route provides neither private checker inputs nor
a shortcut for checking a theorem. A checked counterexample stays a
counterexample. See [the executable cases](../test/s10.c) for the
`zeroWitness` evidence, conversion limits and service replies.

## Commands and limits

```text
langc run-goal -o STATEMENT [--rows N] RUN
langc stark-prove --statement STATEMENT -o PROOF [--rows N] [--input W9IN] RUN
langc stark-verify --statement STATEMENT --offline PROOF [--rows N] RUN
langc ligero-prove --statement STATEMENT -o PROOF [--rows N] [--input W9IN] RUN
langc ligero-verify --statement STATEMENT --offline PROOF [--rows N] RUN

launch FILE NAME SCHEMA --expect ENTRY --module WASM --result WORD [WORD | private]... [CAPACITIES]
check FILE
eval FILE NAME [WORD]...
machine FILE NAME [WORD]...
goal FILE NAME
prove FILE --expect GOAL [BUDGET]
replay FILE --expect GOAL --offline RECORD [BUDGET]
```

Use `--input` exactly for the launch prover, even when all fields
are public. W9IN must be a whole valid tuple for this entry. Capacities
are the S9 pairs `--memory N`, `--stack N`, `--fuel N`, `--native N`
in any order, once each at most. The default offer per resource is
2^64 - 1. A budget is either `--fuel N` or `--conversion N`.

The corresponding `c-`, `flow-`, `mem-`, `trace-` and `c11-`
operations for eval, goal, prove and replay take the ordinary arguments
of the selected evaluator or checker. Use its normal sidecar position
immediately after FILE (`--spec FILE` for flow, memory, trace or C11,
`--cert FILE` for C11 or `--proof FILE` for the pinned M1
[carry proposal](AGENT.md#carry-pins) on `c-prove` and `c-replay`).
A nested prove holds its record in memory.
No nested output option is allowed. The driver never executes submitted
C. File management, store queries, search, export, import inspection and
build tools are outside the relation. Machine inputs they produce enter
by value. The run commands never use a database or search. The
formatter, JSON display and local MCP transport have no run command.
Bind the underlying public check or replay instead. For example,
after checking the proposal use a fresh statement destination.

```text
build/langc run-goal -o build/agent.run c-replay profiles/carry.c --proof examples/agent/carry.lang --expect kernel/goals/m1/carryLaw.goal --offline build/agent.record
```

Use the same invocation after both proof commands and both verifier
commands. Here the proposal text, record and response are public.

* Use the shortest unsigned decimal. N for `--rows` is a power of two
  from 1,024 through 32,768. Omission selects the smallest allowed
  bound including halt. Specifying the same number gives the same
  statement. Larger bounds change the statement and the proof.
* Statements are at most 65,536 bytes and the checked response is at
  most 16,384 bytes. The common proof file limit is 32 MiB. The
  [Ligero format](LIGERO.md#exact-wire-protocol) allows at most
  3,383,456 bytes. Use regular files,
  distinct fresh output paths and an immutable local tree. The driver
  checks its inputs and bytes, writes a temporary file and links a
  complete output without replacement. Bad syntax exits 2. A refused
  request or failed verification exits 1. Do not use a stale file on
  any failure. In particular a prover can fail after guest exit.
* Check [Wasm safety](WASM.md) for the separate guest resource
  contract. The source check, statement construction, proof work,
  file I/O, clock and operating system are host operations. They are
  outside the guest reservation. A witness producer uses the unchanged
  single guarded execution after validation of all launch inputs, row
  capacity and exact public statement. An entry failure cannot issue
  an execution proof. The operator must also check the real result
  against the request. A good statement is necessary but insufficient.
  Neither statement creation nor verification enters a private guest.

## Public data and witness

Version 1 uses literal LF and ASCII fields. The constructor
([command](../src/run/command.c), [statement](../src/run/statement.c)
and [checker](../src/run/checker.c)) is the canonical encoder. The
receiver regenerates **all** the bytes from local data and compares
length and contents. It does not parse a proof for a program, goal,
file name, answer or resource limit. The transcript binds SHA-512 of
that exact text. Hex is lowercase, two characters per byte.
The statement omits the choice of prover. The verification command
selects one protocol and requires its versioned proof header.

1. The header is `warrant-run 1`, `relation W10-FORM`,
   `semantics warrant-s10-1` and the command. Pin the local checker's
   release, input inventory, rules, prelude and profile identities,
   SHA-512 of the executable checked at preflight and kernel limits.
   Use the original SHA-256 identities where the release already
   defines them. Additional digests below use SHA-512.
2. Bind source length and exact source bytes by hash. The definition
   is the hash of the eight bytes `W10-DEF1` followed by the hashes
   of the embedded prelude, source and selected name (empty for a
   whole file). Dependencies in the source are included even when
   a declaration happens to be unused. Bind a scalar projection by
   the export, index, exact module hash and length and resource counts.
   A checked launch also includes its complete S9 entry, offered
   capacities, each public argument or private marker, empty event
   list, typed public answer and canonical response wire.
3. For a public checker, hex encode each non-file operand after the
   source, including option names. Bind each file at consumption.
   In particular include the independent goal name and identity,
   record length and digest, specification, certificate or proposal digest,
   contract and binding identities where applicable. Include the
   checked response verbatim with its byte count, exit, diagnostic
   code if present, budget, work counters, declaration count and
   journal digest. This binds a replay verdict and its evidence,
   including theorem, assumptions and dependencies. At an early
   budget stop the record bytes remain bound even if the checker
   did not establish those claims. No authority flows from the
   record alone. Diagnostic prose, paths and timing are host output.
4. End with the public constraint digest, total and live rows, equation
   and term counts and the literal `end` line. A length field counts
   bytes, including any LF within the counted response. Warrant `.lang`
   source paths and auxiliary artifact paths (`--expect`, `--module`,
   `--input`, `--cert`, `--proof`, `--offline`, and statement or proof output paths)
   can change without changing a statement. C commands (`c-`, `flow-`,
   `mem-`, `trace-` and `c11-`) bind the submitted C source path and any
   `--spec` sidecar path inside `binding` and require the same relative
   paths on producer and receiver.

The witness is a triple of field elements per row. In a launch it
includes all decoded private parameters, intermediates and any
auxiliary values satisfying the equations. W9IN is the producer's
input format. The unique encoding follows from the entry and tuple.
There is no private filename, unbound host choice, proof-selected
program counter, or private store oracle. Public replay has no secret
parameters. The live count is public. The complete scalar schedule,
including both arms of a select, is fixed before private data is
supplied. Public evaluation exposes its inputs too. No supported
case has a secret-dependent control length. A future language with
such control would need a bound independent of the witness, a hidden
halt selector and constrained inactive rows before admitting that case.

## W10-FORM

Use the field and canonical 32-byte little-endian encoding in
[STARK.md](STARK.md). The public instance fixes n ordered rows and
an ordered list of linear equations. In row i the wires numbered
3i, 3i+1, 3i+2 hold A, B, C with A B = C. Each additional equation
is a constant plus a sum of coefficient times wire, equal to zero.
A fixed wire, a copy, and subtraction are instances. These are the
only equations a proof backend needs. Row labels and addresses
come from local construction. There is no assignment to them.

The constraint digest hashes the following concatenation. Integers
are unsigned little endian. Wire, row and term indices start at zero.

* Eight bytes `W10-FORM` followed by four u32 counts for n, live rows
  including halt, equations and terms.
* One u32 action (the numbered [Action](../src/run/form.h) enum) and
  one u64 address per row.
* For each equation its first term index as u32 and its field constant.
  The next start, or total terms at the end, is the exclusive stop.
* For each term its u32 wire number and field coefficient.

Initialize row zero to (0,1,0). Copies use (x,1,x) linked to the
source. A bit uses (b,b,b), so b is zero or one. The last live row
copies the final returned value and fixes C to the public result.
No frame, external request or mutable cell survives halt. All
remaining rows copy **all three** wires of the preceding halted row.
Neither a new result nor a shorter run can be substituted. Capacity
is 131,072 equations and 393,216 terms. All construction must fit
the fixed arrays. Excess is refusal, never truncation.

## Scalar correspondence

Assume the [S9 checker, lowering and validator](WASM.md). In particular
the module matches the checked definitions, is closed and acyclic and
has the validated stack effects and arithmetic bounds. The proof
constructor walks the decoded module. It never uses a prover-supplied
trace of opcodes. The following gives a two-way argument by induction
on expanded instruction count.

Initially there is one frame. Each parameter has a wire decomposed
as the weighted sum of 64, 4 or 1 bits for a word, nibble or bit.
This fixes a unique in-range integer since the field exceeds 2^64.
Public inputs also have fixed wires. Parameter order and declaration
come from the entry. Each scratch slot points at the zero wire and the
operand stack is empty.

Maintain a mapping for every live local and stack slot to the wire
of its latest write. The mapped values equal those of the Wasm abstract
machine. The frame stack, program counters and operand depths depend
only on the decoded instructions. The label at an instruction packs
the decoded pc, function, operand count, depth minus one and expanded
step at bit offsets 0, 20, 32, 40 and 45. The module and checked
limits fix their ranges. The constructor advances the pc and checks
stack use before forming each transition.

* A constant is fixed. GET copies the mapped local. SET consumes
  the top wire and replaces exactly one scratch mapping. It does
  not change previous reads. Popping removes names from the live
  stack. A fresh push never uses stale stack data.
* Addition and subtraction use exact linear equations. The product
  uses its two factor wires. Static S9 bounds exclude overflow.
  Natural subtraction lowers to a comparison, selection and ordered
  subtraction. Wrap and extension see only Booleans and require
  equality and a bit. These operations therefore agree with Wasm
  words. This argument does not extend to arbitrary Wasm modules.
* For unsigned x <= y constrain bit b and a 64-bit d with
  d + x - y = 2^64 (1 - b). If x <= y only b = 1 is possible.
  Otherwise only b = 0 works. For equality constrain u = x - y,
  u v = 1 - b and u b = 0. If u is nonzero this forces b = 0 and
  v = 1/u. Otherwise b = 1 and v can be arbitrary. Selection
  constrains result - no = b (yes - no). The validated condition
  is a bit. No integer equality can alias via field reduction in
  these comparisons or bounded arithmetic.
* A call checks the direct target and copies the ordered argument
  suffix to a fresh frame, zeroes scratch, and suspends the rest of
  the caller. Return requires the final instruction and a singleton
  operand stack. Its wire transfers back to the suspended caller,
  leaving that caller's locals intact. Root return must consume the
  exact schedule with the prescribed frame, peak stack and cumulative
  byte counts. It feeds halt and therefore the complete canonical
  result. Scalar Wasm has no imports, shared memory or other events.

Thus a real execution supplies the wires, choosing zero for an unused
inverse. Conversely the bit and arithmetic equations and latest-write
induction determine the same result for any satisfying assignment.
S9 validation and the checked frame layout relate this abstract state
to the interpreter and the exported Wasm function. Correctness of
that implementation and its host is still a trust assumption.

The scalar cost fits. Let T <= 1,024 count the expanded instructions
and P the number of GETs and constants. Across all frames, a call
consumes the callee arity and a non-root return moves one operand
without changing the total. So P is one plus the number of SETs,
binary operations, twice the selects and the sum of callee arities.
Each LE needs its own following extension or select. Hence T >=
3 times the number of LEs plus two (including the final return),
giving at most 340. Besides initialization and halt allow 12 * 65
input rows, T instruction rows, T argument transfers, T extra
equality or selection rows and 340 * 64 comparison bits. This is
at most 25,614 rows. Each step uses at most four equations per row
including copies, charging each decomposition bit's coefficient to
its bit row. Even counting both copy endpoints this takes fewer
than twelve terms per row on average. Padding needs three equations
and six terms per row.

## Public checker correspondence

Here the verifier does more work. One part of W10-FORM is a
**deterministic public computation**. Fixing all its inputs lets
both parties evaluate it before building the rows. This includes
the actual kernel, environment, conversion, memory, evaluator and
record checks. It is essential to run this constructor. Accepting
a supplied journal, constraint digest or summary instead would
remove the link to the checker. There is no circuit for an untrusted
private checker or for the C host implementation.

Start with the pinned release and an empty kernel. Load the same
source, prelude, authority, side inputs and budgets as direct
checking. For each kernel transition the only possible successor
is the one computed locally, reading the receiver's own latest
environment and memory. Inductively the local state equals the
ordinary run after each transition. Observation adds no kernel
allocation, fuel or conversion. It updates a separate journal.
Refusal stops at the actual transition, including the interrupted
depth. Local preflight, recording and construction must succeed.
The reference implementation and correct capture of its result
are trusted. No proof message supplies any of those transitions.

* Record each kernel entry, head step, conversion, leave and depth
  refusal debit using [StepKind](../src/run/steps.h). Each event
  has six little-endian u32 fields for kind, fuel spent, conversions,
  depth, serial and completed declarations. Its u64 detail is the
  head node id above its tag, or the left id above the right id
  for conversion, with 32 bits each. Otherwise it is zero. The
  observer separately advances counters, checks every update and
  compares the final state even on exhaustion.
* Hash `W10-STEP`, the previous 64-byte digest (initially zero)
  and the ordered events in blocks of 8,192, including any short
  final block. An empty run has one empty block. In a block row fix
  B to the first 31 digest bytes as a little-endian integer. Require
  A to advance from the preceding clock by the locally computed
  change. The clock packs fuel spent, conversions and depth at bit
  offsets 0, 22 and 44. Address is block number above event count,
  32 bits each. The full chained digest is public. At the kernel
  limits there are at most 12,000,000 events, or 1,465 rows.
* Bind stdout in order as fixed little-endian chunks of up to eight
  bytes, addressed by exclusive byte end. Bind the final clock.
  For ordinary checker results fix the exit status at the last step.
  Successful scalar eval and machine runs also build the public
  validated image, feed the public arguments through the same
  scalar equations and bind the printed integer to the last return.
  Even adding 2,048 response rows and the clock to the scalar and
  journal bounds fits 32,768 rows.
* For M6 the receiver also computes the strategy from public data
  and the preceding actions. Check each reply, read argument and
  write argument against the evaluator's own output. For each
  event constrain after - before = enable * (argument - before),
  with enable the success bit for writes and zero for reads.
  Chain the latest store, require the original frame and bind the
  resulting prefix and return. This covers history dependence and
  failed writes. No arbitrary service transcript is trusted.

It follows that a satisfying public assignment denotes the locally
observed run, and the run constructs such an assignment. The full
trust boundary includes local reconstruction even when the arithmetic
proof verifies. The [Warrant laws](../proofs/s10) check small,
specified parts of these arguments. They do not verify the C
implementation, all Wasm semantics or the cryptography.
