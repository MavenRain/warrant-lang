# M0 scalar safety

The [M1 C model](M1.md#execution-and-safety), [flow model](FLOW.md),
[memory model](MEMORY.md), [finite observer](TRACE.md) and
[selected C11 model](C11.md) have separate source rules. Modular
operations, partial correctness, induction, pointers and conditional
allocation add no new operations to Warrant scalar entries. The
checker interprets a bounded model for diagnostics. It never runs
submitted C or emits it as an executable entry. A source termination
proof supplies no Wasm resource reservation. The M5 service contract
does not authorize a host allocation on behalf of a submitted unit.

M6 service calls are steps in a finite model. The CLI uses a
supplied response plan. It performs no external write. The running
tag for the empty loop does not start an ongoing computation.
M7 restricts signed operations to checked conversions and ranges.
Its four proposal steps spend a separate budget. Reaching a limit
produces no theorem. None of these forms changes scalar lowering,
loader obligations or the bounds below. The corpus wall deadline
is a host test of noncompletion. It gives no source time bound.

Run `build/langc bounds proofs/safe.lang` from the root. One row
describes one export on **every** admitted input. All rows name the
same module by byte length and SHA-256. Recompute them from the
source. A row supplied by a caller has no authority.

## What can run

`check` checks internal definitions and proofs. For `eval`, `bounds`
and `build` the checker also constructs the same instruction plan
and encodes the same Wasm bytes. There is no selective export. Every
user definition needs an explicit type, one to twelve Nat parameters,
a matching lambda prefix and one Nat result. Nat here ranges from
zero through M = 2^64 - 1. The host command accepts exactly one
canonical unsigned decimal per parameter. It checks each multiply
and addition in the decimal conversion. This command evaluates the
source and checks the answer against the static result bound.

The target uses i64 bit patterns for unsigned words. It has no
imports, start function, tables, indirect calls, memory, globals,
heap or loops. The encoder writes type, function, export and code
sections. Calls must be saturated and target earlier definitions.
This strict decrease in index proves termination by induction. The
only other work is a finite straight-line list per definition.
No user assumption can supply a resource or termination claim.

## Values and operations

In the kernel, [arithmetic](../src/kernel/eval.c) checks bounds even
inside proofs. [Lowering](../src/kernel/scalar.c) separately derives
an inclusive upper bound for each expression. The induction is on
earlier declarations and then on the expression.

- A literal bounds itself. A parameter has bound M. A call checks all
  arguments and uses the callee's bound for arbitrary words.
- For operand bounds a and b, addition requires a <= M - b.
  Multiplication requires b = 0 or a <= floor(M / b). Nonnegative
  operands then give bounds a + b and a * b. The emitted operations
  cannot wrap on these inputs.
- `natSub x y` is truncated subtraction. Evaluate both operands before
  spilling to two scratch locals. Select y if x <= y and x otherwise,
  then subtract y. Even the intermediate subtraction cannot underflow.
  The result is bounded by the bound of x.
- Equality and unsigned comparison produce 0 or 1. Zero extension
  preserves the value. An internal Bit is a digit, a comparison or
  a selection between bits. Wrapping that digit to i32 is exact.
  A constant-motive `elimBit` selects the b1 arm on 1 and b0 on 0.
  Both arms execute. Check and charge both, even for a literal
  condition. Use the larger result bound.
- Reject all other terms at lowering. A dependent proof can pass
  `check` and still have no executable interpretation. Imprecise
  bounds can reject safe programs. There is no unchecked fallback.

The induction shows that a list leaves one word, denotes the source
expression and has no partial operation. [Instruction analysis](../src/kernel/scalar.c)
checks each stack effect, scratch initialization, the single result,
the immediate consumption of each i32 condition and every call index.
[The encoder](../src/kernel/module.c) only needs this instruction set.
It and the lowering rules are trusted compiler code.

## Resource calculation

The accounting model uses a fixed-arity tuple of little-endian words
and one output word. Arity a is in 1..12. Input size B = 8a is at
most 96 bytes. Input and output occupy separate buffers. The count
of byte addresses is B + 8. Offsets are at most B - 1 and 7
respectively. The module uses no linear memory addresses.

Charge two shape checks, one accumulator initialization per word and
four operations per byte (fixed offset, fetch, shift, combine). Charge
one output setup and four operations per byte (offset, shift, mask,
store). Offsets and shifts are fixed for the unrolled codec. This
defines the logical cost of entry and exit. It excludes reading text
on the host, validation of a module and engine startup.

For a function f let C be the list of called functions, with one
occurrence per call. Let s count peak local operand slots. Count each
instruction including call and end once in n. A frame reserves the
arguments, both scratch locals, s slots and four control words for
the function, instruction position, stack position and caller.

```text
wasm_steps(f) = n + sum(wasm_steps(c) for c in C)
decode = 2 + a + 4B
total_steps = decode + wasm_steps(f) + 33
frames(f) = 1 + max(frames(c) for c in C)
frame(f) = 8 * (a + 2 + s + 4)
stack_bytes(f) = frame(f) + max(stack_bytes(c) for c in C)
alloc(f) = frame(f) + sum(alloc(c) for c in C)
io = 2B + 24
peak_bytes = stack_bytes(f) + io
allocated_bytes = alloc(f) + io
resident_bytes = peak_bytes + module_bytes
```

An empty sum or maximum is zero. Calls execute sequentially.
Retain the whole parent frame during each child. Count all frames
over time for allocation, even if storage could be reused. The I/O
allowance retains input bytes, decoded words, output and two working
words. The immutable module is already present at entry.

Check additions and products before performing them, including cost
sums over the call graph. A failed operation leaves the destination
alone. A bound overflow or unknown cost refuses the program. Enforce
at most 1,024 total steps, 32 frames, 128 local operand slots per
function and 1 MiB of encoded module. Check the complete plan and
resident sizes before publishing output. The [example](../proofs/safe.lang)
entry `choose` has result bound 300, 92 Wasm steps, 193 total steps,
3 frames, 328 peak bytes and 520 allocated bytes.

## Stored entries

An ordinary [store](STORE.md) submission uses the M0 proof checker,
including arithmetic and index checks. A stored definition has no
execution authority. No separate resource annotation is required.
The `--entries` add option marks a complete file of explicitly typed
exports. Their bindings keep that role across updates and renames.
Run the scalar analysis over all designated entries in dependency
order before publishing an add or update. A call must resolve to a
previously checked entry. Other definitions cannot supply unchecked
callees. An unused entry can still block the transaction.

The checker reserves 63 bytes for every export identifier during its
module size check. Any valid rename fits. The store emits no module
and offers no execution command. Use the file commands above to
check an actual program and its exact module bytes.

## Loader obligation under 3A

These are logical costs. The [gate](VALIDATION.md) compares the rows
with disassembly. Wall time, polled process memory and a successful
Node call do not establish a reservation. Use the [S9 launcher](WASM.md)
for entry. It reconstructs the M0 certificate, validates the entire
module against the checked plan and checks the selected schema and
external tuple. It accounts for validation, decoding, execution and
the response. It checks addresses and separation and reserves the
instance, stack and fuel before the first program step. It runs a
fixed interpreter in the loaded host image. Keep the reservation
through completion. No allocation, fuel extension or trap recovery
may be needed in that interval. See the [host conditions](WASM.md#reservation-and-trust-boundary)
for the exact OS and compiled code assumptions.

The [execution prover](EXECUTION.md) uses this same entry edge.
It validates disclosures, constructs the public schedule and checks
the statement before entry. The engine performs no proof work.
After release the prover compares the actual result, builds the
private assignment and self-verifies before publishing. Insufficient
host memory, random bytes or storage can still prevent a proof.
The verifier reconstructs the schedule without a private input.
