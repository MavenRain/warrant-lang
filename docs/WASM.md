# Checked Wasm entries

The S9 launcher is part of `build/langc`. It interprets validated
WebAssembly 1 modules in the [M0 fragment](SAFETY.md). It does not
run submitted C. A C warrant grants no execution authority. Only this
launcher, on the [pinned host](../PIN) with the assumptions below,
provides the entry guarantee. A raw module or a Node call cannot.

## Run an entry

Work at the root of a trusted release with a private build
directory. The caller chooses the source, name and
schema independently of the supplied files. Keep trusted inputs out
of output paths. Run each command separately.

```text
make build
make check-pins
build/langc build proofs/safe.lang -o build/price.wasm
build/langc entry proofs/safe.lang choose ww:w -o build/price.entry
build/langc pack proofs/safe.lang choose ww:w -o build/price.in 7 12
build/langc eval proofs/safe.lang choose 7 12
build/langc machine proofs/safe.lang choose 7 12
build/langc launch proofs/safe.lang choose ww:w --expect build/price.entry --module build/price.wasm --input build/price.in
```

The first two calculations print `19`. The launcher prints
`RETURN 19` followed by `wire=` and the lower-case hex of the
complete binary response. The diagnostics include `executed=92`.
Use `unpack FILE NAME SCHEMA OUTPUT` to validate a **binary** response.
This checks structure, identity and bounds. It cannot authenticate a
computation. The launcher produces and checks the response itself.

```text
make check-s9
build/langc launch test/s9/entry.lang sameStatus bt:s --expect build/s9/status.entry --module build/s9/entry.wasm --input build/s9/status.bin
build/langc unpack test/s9/entry.lang sameStatus bt:s build/s9/reply.bin
```

These commands use 1 and 15. The completed answer is `FAILURE 0`.
A status consumer must distinguish this case from `SUCCESS 1` and
from an absent answer. All three declared result forms exit 0.
A rejected launch exits 1 with a diagnostic and no result. Usage,
host I/O and internal faults can exit 2. Failure to deliver a completed
answer is a host fault. Never reinterpret a fault as refusal or a
declared status. The guest has no other external effect.

## Authority and format

[The command](../src/launch/entry.c) runs the regular checker, plans
all definitions, regenerates the module and verifies the running
binary and full embedded inventory by [release preflight](REPLAY.md).
The checker hashes the same source snapshot it checked. The manifest
is canonical ASCII with LF including the final LF. Version 1 has one
serialization, the format in `manifest`, with no ignored fields.
Decimals have no sign or padding. The checked [gate](../test/s9.c)
compares the example's exact bytes against [independent product
pins](../kernel/S9.sha256). The manifest binds the release and
source hashes, module SHA-256 and length, export name and index,
function count, exact signature, absence of imports and start,
target, engine and observer versions, argument and result types,
wire lengths and complete cost certificate. The launcher recomputes
and compares every byte. It also compares the entire Wasm image.
Changing a digest in tandem with a module does not grant authority.
This scheme requires a trusted caller choice and release. A digest
alone is neither a signature nor proof of origin.

The argument tags, a colon and the result tag form one schema.
Each denotes a refinement of an M0 word. The source plan still
establishes safety on the full unsigned range, with no caller-supplied
axiom. Even for a restricted input the all-input result maximum
must fit the result tag.

| Tag | Bytes | Meaning |
|---|---:|---|
| `w` | 8 | Unsigned 0 through 18446744073709551615, little endian. |
| `b` | 1 | Bit, exactly 0 or 1. |
| `t` | 1 | Existing [R3](R3.md) table rank, 0 through 15. Rows 00, 01, 10 and 11 have weights 8, 4, 2 and 1. No new observer. |
| `s` | 9 | Result only. One status byte, then the full word. Both are 0 for failure or both 1 for success. |

Packing uses exactly one canonical unsigned decimal per parameter.
No address, erased proof, index or type occurs in a payload.
An ordinary word result may be zero. Only `s` selects the status
convention. Changing any tag changes the entry identity.

[The binary codec](../src/launch/wire.c) uses the following offsets.
All integer fields are unsigned little endian. Input and output
are distinct private buffers.

| Offset | Width | Required contents |
|---:|---:|---|
| 0 | 4 | ASCII `W9IN` or `W9OU` according to direction |
| 4 | 2 | Wire version 1 |
| 6 | 2 | Field count, 1 through 12 for input and 1 for output |
| 8 | 4 | Exact total byte length including this header |
| 12 | 32 | Raw SHA-256 of the complete canonical manifest |
| 44 | variable | Fields in order, each one ASCII tag, one length byte and exactly that many bytes |

The maximum sizes are 2,048 manifest bytes, 164 input bytes, 55
output bytes and 1 MiB of Wasm. An export whose canonical manifest
exceeds 2,048 bytes is refused with `ENTRY_MANIFEST` (exit 1).
Require bounded regular files for both the S9 source input and all
four entry artifacts. Read through the end into private storage. Reject
growth, short reads, extra fields, trailing data, aliasing of input and
output storage, symlink destinations, unknown tags and unused codes. The schema fixes each
offset before reading any value. Test total size before reading the
header. Check each remaining span before access. The longest payload
shift is 56. No tuple byte controls a native address or a loop limit.

## Preservation argument

Fix a successfully checked file, an export and a validated tuple.
Give each source parameter the unsigned value of its corresponding
word. The claim is equality of value and declared observation, an
unchanged suspended stack, exact Wasm work and no reachable trap.
Take the source equations in [SAFETY](SAFETY.md), including truncated
subtraction, unsigned comparison and constant-motive bit elimination.
Use ordinary natural numbers for mathematical bounds.

### Erasure and lowering

The checker admits only a chain of explicit Nat binders followed by
a Nat body. The only intermediate sort other than Nat is Bit. A
reference consumes its complete argument list. The two representations
are identity on words and `flag` on bits. Constants, operands and
bounds survive. Binder types and a constant motive carry no run-time
choice. There are no proof-valued parameters, dependent results,
unchecked casts or proof-driven dead branches. A richer internal term
cannot acquire an export by dropping inconvenient content. The
`eraseChoice` path also projects a witness out of a constant family
of certified values. It gives no permission to erase a dependent test.

Induct first on increasing function index and then on the expression.
Start above any typed stack suffix. Each expression pushes exactly
one correctly represented result, preserving that suffix.

1. A literal pushes the same bits. A variable reads the corresponding
   initialized parameter. The translation checks the identity of each
   binder. Each takes one instruction.
2. Run the left operand, then the right above it. Pop right first.
   Addition and multiplication are monotone on nonnegative integers.
   With the checked upper bounds, the largest sum or product is at
   most M = 2^64 - 1. The zero multiplier case needs no division.
   Thus the low 64 bits equal the mathematical operation. Every prefix
   in the repeated-addition specification of multiplication also fits.
   In particular its accumulated carry is zero. The implementation
   uses a single multiplication instruction.
3. For subtraction, write y then x into the two private scratch slots
   after both arguments have finished. The four gets push y, x, x, y.
   Unsigned comparison consumes the last two and select keeps y for
   x <= y, x otherwise. Reload y and subtract. The minuend is at least
   y in both cases. This gives exactly max(x - y, 0), at most the
   bound on x. Scratch use needs four operand slots above the suffix
   and ten instructions after the children. Nested uses cannot
   overwrite a saved operand.
4. Equality and unsigned less-or-equal each produce exactly i32 zero
   or one. Zero extension preserves the flag. For elimination, push
   the one arm, the zero arm, then the test. Both arms are checked
   and charged, even for a literal test. Only zero and one reach the
   wrap. Select returns the same arm as source reduction. Its bound
   is the larger arm bound. No effect or fault can be hidden in the
   other arm. Each comparison or choice adds two instructions.
5. Inductively push arguments in declaration order. Call copies them
   to the earlier function's private locals. The induction hypothesis
   for that function applies at these values. It returns one word,
   within the callee bound. Restore the saved suffix and add the
   returned word. Charge call, the body and end. Decreasing indices
   exclude recursion. Each individual body is a finite list.

The [checked syntax](../proofs/s9/scalar.lang) indexes a closed M0 fold
by source type, representation and erasure, with concrete constructors
for literals, addition, multiplication, saturating subtraction, equality,
unsigned comparison, argument tuples, bit elimination and calls. No
caller-supplied operation or cost is accepted. `Built` supplies the
finite safe induction principle, requiring explicit zero-overflow proofs
for addition and multiplication; it does not assume compiler correctness.
The [source fold and target fold](../proofs/s9/folds.lang) interpret the
same derivation. The former pairs a value, unbounded mathematical
decoding and a clock action. The latter runs typed stack operations with
two private scratch slots (`Scratch`), fixed M0 Wasm instruction counts
and full-width 32-bit `nonZero32` selection. [compilerAgreement](../proofs/s9/compiler-law.lang)
discharges lowering, stack suffix preservation, scratch non-interference,
exact instruction counts and overflow-free mathematical decoding via
`sumFits`, `productFits`, `subtractSafe`, `compareBits`, `selectFrame`
and `specializedCall`. Quantifying over actions avoids any bounded
counter assumption.

The [arithmetic laws](../proofs/s9/arithmetic-law.lang) use M1 word
equations and M3 non-wrapping induction. `sumFits` and `productFits`
observe exact decoding under arbitrary successor actions with the
zero-carry premises above. `subtractSafe` retains the final borrow.
`compareBits` retains the full `U32` i32 test, its full-width
`nonZero32` bit and the extended `U64` word. The [wire
laws](../proofs/s9/codec-law.lang) verify both round-trip directions and
positional little-endian `decodeOctets` agreement with `decode64` over
all byte tuples (`wireRoundTrip`), full 8-bit wire bytes, full 64-bit
flag words and full-width `nonZero64` status observation
(`statusRoundTrip`), and bidirectional canonical-byte round-trips
(`tableRoundTrip`). `chunkRoundTrip` verifies both 7-bit chunk
directions and positional `decode8` agreement. [observerWire](../proofs/s9/observer-law.lang)
anchors `classByte` via M1 `decode8` to the R3 rank (weights 8, 4, 2, 1),
range and observation. [statusProgram](../proofs/s9/sample-law.lang)
derives the answer of `sameStatus` for every pair from the closed M0
constructors, including its unchanged suffix and the ninth instruction,
end.

### Emission, validation and execution

[The encoder](../src/kernel/module.c) emits unsigned indices in
groups of seven low bits. After k groups the unconsumed quotient
is floor(x / 2^(7k)). The groups already written give the remainder.
For i64.const interpret the bits as a signed integer. Arithmetic
right shift, implemented by unsigned shift and explicit fill, gives
the same quotient rule even for negative values. Stop precisely
when the quotient is zero with sign bit clear or minus one with sign
bit set. In either case extending the last sign restores the original
bits. The width bounds give at most five index bytes and ten constant
bytes. In byte ten all seven payload bits must be equal. No C shift
has count 64. The two tests for redundant final groups are exactly
the stopping tests at the previous group.

[The validator](../src/launch/validate.c) reads forward from the
offered bytes. Lengths delimit subcursors. Require the exact preamble
and just the type, function, export and code sections in that order.
Require complete consumption at every level. Match every name,
index, arity, i64 type, single return and two scratch locals.
This excludes custom sections, imports, start, memory, globals,
indirect calls, tables and all unknown instructions. Even a different
valid encoding of the same module is ineligible.

The decoder reconstructs each opcode and immediate, compares both
against the linked plan, checks operand types, height, local
initialization and earlier calls, then recomputes each cost. Require
one function per user definition. Derive the decoder charge as
`2 + 33 * arity` and logical I/O storage as `24 + 16 * arity`.
Check the M0 total, peak, cumulative storage, addresses and resident
bytes for every function against the plan. At most
one i32 is live, on top, consumed immediately. End consumes no
operand and requires exactly one i64 and no trailing bytes. A second
traversal matches the decoded postfix body backwards against the
checked source and recomputes result bounds. Its cursor consumes the
parent expansion first and then the children in reverse order, down
to the beginning of the body. Thus every instruction belongs to the
corresponding source case. No scalar program can supply an alternative
translation witness. This check precedes instantiation of any export.

The [emission law](../proofs/s9/emit-law.lang) lifts per-instruction
agreement through arbitrary finite streams, state types and transition
functions. Use the equality of opcode and operand established at
validation. Calls expand into matched earlier streams. Relate each
[linked-machine](../src/launch/machine.c) activation to one
[interpreter](../src/launch/engine.c) frame. The next instruction
and local words agree. The first h operand slots contain the same
values. On call the suspended frame stores the resume PC, remaining
height and function index. The child stores the parent offset. On end
restore them, placing the result above the same suffix. By induction
every transition preserves this relation. Slots above h and unused
scratch cannot be read. A return from the outer frame leaves the
same unsigned word. The response uses its checked result schema.
Header, length, status and decoded payload are checked inside the
execution interval. Guest stack, arithmetic, clock and result error
returns in the interpreter are unreachable under these invariants.
They report internal faults, never recovered traps or extra fuel.

## Capacity before entry

The exact [logical recurrences](SAFETY.md#resource-calculation) apply to
every reachable invocation. The straight-line instruction count
includes call and end. Sum all children for cumulative bytes and
steps. Use the largest child for peak bytes and depth. The parent
stays live for the entire child. This is an induction on function
index. In particular, allocating a single stack of the computed peak
suffices even when the cumulative count is larger. `reserveSplit`
records the symmetric corollary of `sumFits` for splitting any
non-overflowing word budget under a clock action. The absolute limits
are 1,024 total M0 steps, 32 simultaneous frames and 128 operand slots
per frame.

[The launcher](../src/launch/reserve.c) adds the following S9 charges.
Let F be the function count, I the number of decoded instructions
in the whole module, M its byte size, G the entry's exact Wasm steps
and a its arity. Let Q and R be the actual input and response lengths.
Let D be the size of the execution mapping. All sizes are bytes.
These formulas use checked unsigned arithmetic or operands already
bounded by small constants. The process is single-threaded.

* The front end retains the original 1 MiB source limit, 4,096
  declarations including the prelude, depth 384, 4,000,000 checker
  steps and 4,000,000 conversions. Preflight reads the fixed release
  inventory under its existing limits. Validation and setup can
  refuse. Their memory, including the source, plan, module copies,
  writer scratch, at most 72F function bytes and at most 16M decoded
  bytes, comes from the 256 MiB checked arena. At most 4,096 chunks
  add 32 bytes each. Every allocation is checked before entry.
* D is the 16 KiB page ceiling of the 472-byte, 8-byte-aligned Instance,
  72F bytes for validated functions, 16I bytes for decoded Wasm and
  exactly `stack_bytes` guest bytes. The struct includes the fixed
  input, parameter, response and response-template buffers. Use
  actual `sizeof` and check the ABI. D is at most 20 MiB. No frame
  allocation occurs while running. Each guest slot is eight bytes.
  Child offsets increase by the complete parent frame. Even the
  largest simultaneous sum fits in 32 * (12 + 6 + 128) * 8 bytes.
* The memory allowance adds D, 8 MiB for the main image and 64 MiB
  for the main thread stack to the arena and chunk headers. Direct
  launches and children of `make` can have different stack limits.
  Charge the same ceiling to both and check the actual extent. Count
  the page-rounded text, constant data, data and link-edit mappings.
  The page-zero guard holds no data. The pinned image has no other
  loaded segments. Text alone is limited to 4 MiB. The separate
  execution stack limit is guest peak plus the 65,536-byte native
  window. These regions are already included in the memory total.
  The bound covers launcher-managed storage. Process startup,
  dynamic libraries, allocator metadata outside arena chunks, I/O,
  OS resources and scheduling remain platform assumptions. This
  number is not a process RSS limit.
* Fuel is a logical tariff. Charge the validator
  `4*2048 + 16*M + 32*F + 16*I`. Count a bounded field, byte,
  stack transition or parameter comparison as one unit. The first
  term covers the manifest construction, hash, read and compare.
  The byte passes include read, hash, parse and exact comparison.
  The function term covers type and binder walks (at most twelve
  each). Each instruction is decoded and matched once, including
  at most twelve parameter comparisons at a leaf. Section and body
  lengths consume their own bytes. A call's argument walk charges
  each child at its own root. No code expansion is needed.
  Charge the adapter `decode + 33 + 8*(Q+R) + D + (4194304+65536)/16384`.
  This retains M0 codec costs, covers fixed passes over envelope
  bytes, setup of the instance and page touches. Copies and the
  guest's execution have separate accounts. The reserved fuel is
  both charges plus G. Debit setup before entry and allow exactly G
  dispatches. No option can enlarge that counter. Pre-entry kernel
  checking and the pinned release inventory have their own limits.
* A second ceiling counts native instructions during `interpret`.
  The linked AArch64 [audit](../test/s9-native.c) decodes Mach-O
  `LC_SEGMENT_64`, `LC_SYMTAB` and raw 32-bit instruction words directly
  from `build/langc` without invoking `/usr/bin/otool`. It checks the
  exact five segments, scans all of `__TEXT,__text` to confirm that
  `_run_reserved`'s single `bl _interpret` is the only direct call or
  branch into `_interpret`, audits `_run_reserved` through its bare
  `ret`, and checks that `_interpret` has at most 2,048 instructions,
  prologue-only stack growth before any branch, no calls or indirect
  branches, one bare `ret` (`0xd65f03c0`) and direct branches confined
  to the function after the prologue, together with built-in negative
  self-tests. Each interval between taken backward
  branches runs at most that many instructions. The single dispatch
  edge is taken at most G times. Each of the five bounded loops has
  two backward edges in this TinyCC build. Allow an extra test per
  loop. Initial argument copies cost at most a+1 iterations. Calls
  use at most 13G. Response checks and byte conversions use at most
  47+9+9. Therefore reserve
  `2048 * (1 + G + 2*(a+1 + 13*G + 47+9+9))`.
  Review the branch offsets and stack prologues on a compiler or
  code change. The native ceiling is an instruction count under
  this code-generation assumption. Neither ceiling predicts time.

Optional `--memory N`, `--stack N`, `--fuel N` and `--native N`
may each appear once after the request. They restrict admission.
Use the same units as `memory`, `stack`, `fuel` and `native_ops` in
the manifest. Every comparison is inclusive. A limit does not
supply a reservation. No host scheduling deadline is inferred.

### Reservation and trust boundary

[The platform adapter](../src/launch/platform.c) checks the loaded
main image (walking its `LC_SEGMENT_64` load commands to verify only
the five expected segments and zero-filesize `__PAGEZERO`), page size
and main stack extent. It checks ranges before
adding lengths and verifies pairwise disjoint half-open spans. Kernel
buffers live in independent allocations. One private anonymous mapping
holds the entire instance, including decoded instructions. Check the
function, code, adapter and guest stack regions and the individual
adapter spans. Fault in each writable page and each native text page.
Lock the data mapping and the four-page native stack window with
`mlock`. If either lock fails, release any partial reservation and
refuse. Check the linked caller up to its direct call, and the leaf
through return. Their fixed frames together fit within one page. The
window covers the caller's anchor and at least two pages below it.

The main executable is already mapped by dyld. Darwin can deny
`mlock` for executable read-only pages. The guarantee relies on the
loader and OS retaining that immutable file mapping and providing
its contents on demand. It does not require uninterrupted physical
residency of text or establish a latency bound. The writable stack
and instance locks must remain effective. The process must have a
stable release, ordinary working hardware, a functioning C runtime
and adequate host resources for checking and reporting. Exclude
external interruption, concurrent mutation, media failure and loss
of OS reservations. No allocation, host call, imported operation,
JIT, trap handling or new fuel is needed between entry and the
completed response. Release the locks after completion. Console
delivery is outside the interval.

The machine-checked laws are about the explicit Warrant models.
The structural argument and translation checks connect those models
to this implementation. The parser, kernel, checked plan, validation,
erasure map, C arithmetic and layout, interpreter, adapter, compiler,
Darwin ABI and OS remain in the [trust boundary](TRUST.md).
There is no machine-checked refinement of the native binary or proof
of the OS. The independent Node runs, WABT checks, mutation tests,
native audit and measurements are regression evidence. They cannot
substitute for a proof or a successful reservation. There is no
guarantee here for a general Wasm engine, C binaries, another target
or a service.

## Execution evidence

The [S10 relation](EXECUTION.md#scalar-correspondence) expands the
same validated instruction stream into field constraints. Its prover
passes the checked tuple through the reserved interpreter once.
The receiver independently validates the program and public statement.
The [proof](STARK.md) is about the corresponding machine computation.
It does not attest the producer's hardware, runtime or reservation.
Both the pre-entry check and the post-release proof use host resources
outside the guest charges.
