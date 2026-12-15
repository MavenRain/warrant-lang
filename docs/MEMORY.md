# M4 and M5. Typed memory and source proofs

[Sum a block](../test/m4/prefix.c) or [copy a buffer](../test/m5/copy.c).
The checker handles the source forms below on the pinned C11 target.
It translates a submitted unit without running it. TinyCC builds the
checker as C99. [Replay](REPLAY.md#memory-records) gives the commands.
This ledger is an input to the memory rules.

## Source contract

- **P** combines the seven [profile files](../profiles), the [M1](M1.md)
  scanner and binding rules, the [memory importer](../src/mem), this
  ledger, [layout probes](../memory) and the ordered proof library.
  The memory grammar stands on its own. Do not combine it with other
  forms accepted by the scalar or control flow commands.
- **H** requires initialized arguments of the declared types. The
  sidecar specifies any bound or permission. A pointer argument must
  be a determinate value, including on a branch that ignores it.
  Additional requirements apply only under the indicated conditions.
- **E** admits one sequential invocation with no concurrent or volatile
  accesses. Only the client has external calls; its theorem assumes the
  two returning services described below. Operand-order independence on
  the closed productions is a reviewed C11 semantics assumption rather
  than a kernel-checked M1/M2 `Schedule` proof (see
  [the trust boundary](TRUST.md#memory-boundary)).
- **O** observes the specified result, live fields and frame. Padding,
  timing and automatic addresses are hidden. The client also accounts
  for its allocation and release. An internal branch flag describes the
  checked control path. It makes no claim about an external trace.

### Binding a source

Keep the [M1 byte and header restrictions](M1.md#source-and-type-ledger).
The importer consumes every token of one production. It checks the
preprocessed stream against the original tokens, including expansions
and positions. It records both streams, object identifiers, accesses,
conversions and obligations. The selected production and its typed
operands determine the emitted definitions. In particular, read the
four constant subscripts from the body. A changed subscript changes
the expression checked by the kernel.

Local arrays take no sidecar; all other productions require a sidecar.
Start with `source`, a space, the lower-case SHA-256 of the exact source
bytes and LF. Match
the remaining lines in the order shown in the corresponding fixture,
with a single space between fields and a final LF. Update the one-based
line and column of each `while` when the source moves. Access spans
use zero-based byte offsets and exclude their end. No sidecar supplies
Warrant syntax or discharges a proof.

### C11 rules used here

The clause numbers refer to [WG14 draft N1570](https://www.open-std.org/jtc1/sc22/wg14/www/docs/n1570.pdf).
The restrictions in this table belong to this profile.

| Form | Checked rule |
|---|---|
| Automatic object and array declaration | 6.2.1, 6.2.4, 6.7.6.2, 6.7.9. Check scope, constant length and initializer count. No initializer means no readable elements. A partial list initializes the rest to zero. |
| Struct and subobject | 6.2.6.1, 6.2.8, 6.5.2.3, 6.7.2.1. Measure size, alignment and member offsets. Keep padding outside the value. |
| Subscript | 6.3.2.1, 6.5.2.1, 6.5.3.2, 6.5.6. Convert an array to its first element pointer at this site. Require a live aligned base and a strict bound for the access. |
| Pointer | 6.3.2.3, 6.5.6, 6.5.9. The only explicit addition forms the end of a known array. Only the allocator result is compared with the null pointer constant `0`. |
| Stored word | 6.5 paragraphs 6 and 7, 6.5.16.1. Read only initialized words with matching effective type. A store through the word lvalue establishes that type in raw storage. |
| Arithmetic and control | 6.3.1.8, 6.5.5 to 6.5.9, 6.8.4, 6.8.5. Convert small unsigned constants to the word type for word arithmetic and comparisons. The shift uses a promoted 64-bit left operand and the count 61. Test for nonzero. |
| Calls and return | 6.5.2.2, 6.8.6.4, 6.9.1. Check full signatures and argument order. Arguments only read stable values. Return constants convert to the declared result. |
| Allocated storage | 6.2.4, 7.22.3. Require the stronger wrapper policy below. The profile has no call to a general allocator or deallocator. |

All reads used as operands are free of side effects. A store follows
both value computations. The only dependence on the previous value
of a scalar at an assignment is an ordinary read before its update.
Initializer expressions can be evaluated in any order. The copy
requires distinct live allocations, so computing its lvalue cannot
interfere with the right operand. Statements are sequenced. The
client cannot call the copier before checking the result of reserve.

## Automatic objects

TinyCC and Clang (`$(CC)`, not hash-pinned by `check-host`) separately
compile and run the fixed C11 [layout probe](../memory/layout.c) during
`make build` and `make check-profile`. Both results and the accepted
copy must equal the [observations](../memory/layout.txt). Each import
computes the model again and compares the static `build/layout.tcc`,
`build/layout.clang` and `build/layout.txt` files on disk without
re-running `memory/layout.c`. A mismatch
withholds the memory rules. A byte, word, word pointer, pointer to
const word and `size_t` occupy 1, 8, 8, 8 and 8 bytes respectively,
with the same alignments. An array of four words occupies 32 bytes
and has alignment 8.

Accept a sequence of `uint64_t local_NAME(uint64_t x)` definitions.
The suffix contains lower-case letters and underscores. Each body
has nested compounds, local word arrays a through d, single element
assignments and one final return. Length is one through four. Use a
single decimal digit as a subscript. A right operand is x, 0u, 1u
or UINT64_MAX. A return may also read a slot. The initializer list
is nonempty. It zero-fills omitted elements. An absent list leaves
all elements indeterminate. No initializer can depend on an array.
A new declaration may hide an outer object. It gets a fresh identity.
Retire all its slots before resolving names in the parent scope.

The only aggregate has a uint8_t tag and four uint64_t words. See
`test/m4/fields.c` for the declaration. The first word starts at
byte eight. Seven bytes are unobservable padding. Observe a copy by
its tag and four values, with an arbitrary padding choice per copy.
Inputs of this type are fully initialized by value. The read-only
loop preserves the input block and every framed word and mask.
A replacement needs k below four. A prefix needs n at most four.
The latter means that each i below n is below four. A sidecar binds
the exact source digest, layout and any bound, loop site, invariant,
modified locals, variant and result. Match its lines in order.

Only the closed signatures and productions in the M4 examples are
supported for structs. Variations in whitespace, comments and the
four constant subscripts still go through independent token binding.
The subscript rule converts its array to a pointer to the first
element of that subobject. It does not decay a struct copy. Each
address calculation uses an aligned base and the checked stride.
Unions, bit-fields, variable extents, type punning and comparison of
object representations have no rule.

### What the block proofs check

Each declaration gets a new number. The checker records the base
offset, length, alignment and a bit per initialized word. It treats a
fixed automatic lifetime as one entry and one exit of the enclosing
block. Nothing can refer to that object before its declaration. A
word write sets one bit. The checker emits an access check against
the current mask and a retirement check for each object. The tag
has a separate initialization flag. There is no padding bit.

The [update proof](../proofs/m4/update-law.lang) views the chosen
word first, then its neighbor and both words in the other half, and
discharges the bounded index round-trip and `auto1V0` initialization
check via [index conversion](../proofs/m4/index-law.lang).
[Elimination on both selector bits](../proofs/m4/quad-law.lang)
covers the four cases. The same equality covers the written value,
the other three, the tag and the bounded slot.

The [representation](../proofs/m4/index.lang) extends the four words
to a function on word indices. Only its first four values matter.
The [scan proof](../proofs/m4/scan.lang) reuses the [prefix](../proofs/m3/prefix.lang)
and the M3 gap and termination lemmas, and [the block loop](../proofs/m4/safe.lang)
threads the input block and disjoint frame through `BlockState`.
Each enabled read uses a valid index. Only the index must increase
without wrap. The accumulator sums modulo 2^64. [The prefix law](../proofs/m4/scan-law.lang)
quantifies over any exiting execution and projects the final sum,
input block and frame from the loop state.
[The edge law](../proofs/m4/ends.lang) compares the empty and full
runs, including the input and a disjoint frame. It uses the actual
four-term body. A weak guard admits a read at four when n is four.

Use zero for the local parameter. [A concrete block and frame](../proofs/m4/input.lang)
admit [index zero](../proofs/m4/admit.lang). The [empty and full bounds](../proofs/m4/safe.lang)
also have checked inhabitants. These are examples of legal inputs.
The laws quantify over all inputs meeting their premises.

| M4 source and annotation | Independent claims |
|---|---|
| [locals](../test/m4/local.c), [alternate](../test/m4/alternate.c), no sidecar | `localLaw` for both translations, `accessLaw`, `maskLaw` for the first |
| [fields](../test/m4/fields.c) and [layout](../test/m4/fields.spec) | `layoutLaw`, `fieldLaw` |
| [update](../test/m4/update.c) and [bound](../test/m4/update.spec) | `quadUpdate`, `slotRoundTrip`, `updateLaw` |
| [prefix](../test/m4/prefix.c) and [loop](../test/m4/prefix.spec) | `blockExecution`, `blockPrefix`, `blockEdges` |

The local result law requires the three names and order in the
fixture. The alternate proof has its own `alternate.goal`. Import
and evaluation can also check other names in the local grammar.

## Word regions

Accept the four M5 translation units below, including their names,
signatures, declaration order and bodies. Formatting and comments
can change if the user supplies the matching source digest and
locations. The importer checks the productions token by token.
A formula for the result alone cannot stand in for these checks.

### Pointers and permissions

A [pointer](../proofs/m5/pointers.lang) has a presence bit, a
region and an offset in words. A region contains a generation,
an abstract address label and a length. A null value has no usable
grant. A non-null argument denotes a base under the stated premise.
The only subobject here is the whole array of n words. The offset
may equal n for formation. It must be strictly smaller for a read
or write. Arithmetic never crosses a subobject boundary.

Address labels have no integer arithmetic. Two successive lifetimes
can use the same address with distinct generations. [Provenance](../proofs/m5/provenance-law.lang)
proves directly against `attached` that neither a fresh grant at a reused
address nor a retired grant can attach a stale pointer. No cross-object ordering,
integer casts, subtraction, pointer mutation, interior base,
arbitrary aliasing or pointer-containing struct has a rule.

[Grants](../proofs/m5/permissions.lang) refer to a particular
region. Each grant records liveness, alignment and read and write
permission. An owning or shared grant may lend two read views. Neither
view can authorize `MayWrite`, and both preserve `MayRead`. A store requires the exclusive
grant. Composition uses distinct live allocation identities. The
model has no rule for two writable slices of a single allocation.
A frame can choose any identity apart from the one being changed.

For positive lengths the caller supplies the grants stated in the
sidecar. The importer specializes a grant to its canonical live,
aligned form under this premise. The kernel checks attachment to the
region, the byte bound, offset and rights. Host code restricts grant
construction and use to the checked scopes. There is no general
linear type system. Missing separation leaves an open obligation.
An allocation in the client supplies separation by freshness.

The abstract heap maps generations and indices to cells. A cell
has an effective type bit, an initialization bit and a word. Ignore
the placeholder word of an unreadable cell. Raw storage begins with
both bits clear. A typed store sets both. A load requires both and
preserves the entire heap. A [store](../proofs/m5/store-law.lang)
changes only one cell. A [call](../proofs/m5/call-law.lang)
reinstalls the modified region and preserves every disjoint view.

### End, sum and copy

- `end_words` returns its input at zero. Otherwise it returns
  `xs + n`. The proof permits this one-past formation and excludes
  that offset from the readable set.
- `sum_words` needs an initialized shared span only when n is
  positive. At zero the first guard fails. At every enabled step
  [the access proof](../proofs/m5/reads.lang) supplies a checked
  read. The [result](../proofs/m5/sum-law.lang) pairs the modular
  sum with a no-write flag and the original heap.
- `copy_words` returns immediately at zero. Even two null arguments
  need no pointer formation, storage access or grants on that path.
  Otherwise it requires an initialized shared source, exclusive
  destination and separation. The [invariant](../proofs/m5/copy-invariant.lang)
  describes every destination cell as a typed copy of the original
  source below i and its old value elsewhere. [Insertion](../proofs/m5/insert.lang)
  extends the prefix by one. The [execution](../proofs/m5/copy-run.lang)
  combines the exact exit, descent and both permissions. At exit i
  equals n. [One path](../proofs/m5/copy-law.lang) observes any copied
  cell, the complete original source and an arbitrary disjoint frame.

Both loops use the M3 entry, preservation, exit and well-founded gap
rules. No finite test bound restricts n in either proof. Every live
span must fit the target byte count.

### The wrapper contract

The service declarations in [the client](../test/m5/client.c)
are prototypes. Their implementations are assumptions. Both services
return and leave unrelated caller memory alone. Generation tokens
are 64-bit names. History marks all previously issued tokens, including
all live input allocations. A successful reserve requires a fresh token.
If none is available, only failure is admissible.

For a positive length, test `n >> 61u` before `n * 8u`.
[The guard](../proofs/m5/guard-law.lang) detects the three carries
from doubling three times. With no carry, [the byte count](../proofs/m5/bytes-law.lang)
decodes to eight repetitions of the count for n, for every successor
operation and seed. Both the unsigned word and the measured
`size_t` can represent that count.

| Branch | Return | Resource result |
|---|---|---|
| n = 0 | 1 | No reserve, copy, release or dereference |
| n at least 2^61 | 0 | No request, no storage access |
| Valid positive count, null result | 0 | One request, no name issued, no access to the source |
| Valid positive count, success | 1 | One fresh raw allocation, one copy, one release, no handle escapes |

[Reserve](../proofs/m5/reserve.lang) yields an exclusive live base
for exactly n words, aligned to eight, or a null result, while
preserving all prior history and disjoint caller allocations. The source
must be readable for n words on success. The [client](../proofs/m5/obtain.lang)
derives separation from freshness. [Transfer](../proofs/m5/transfer.lang)
establishes the typed copied cells before release. Release requires
the live owned base. [Cleanup](../proofs/m5/cleanup.lang) nulls the
internal handle, revokes the grant, erases the released internal view,
retains the spent generation and all prior history (including the
source and every disjoint frame) and preserves disjoint caller cells.
The C code never reads the indeterminate pointer
after release. Only the status escapes. The source and every disjoint
frame keep their original values.

Check [both sides of the guard](../proofs/m5/admit.lang) with one
and the largest unsigned word. For zero length take null arguments.
For a successful one-word call, the [sample source](../proofs/m5/region-sample.lang)
has generation zero and the destination has generation one. The
[history](../proofs/m5/alloc-sample.lang) marks even generations spent.
The [admission term](../proofs/m5/client-input.lang) inhabits all the
success premises. The source itself is a valid choice of frame.
A null reserve is also permitted for one word.

| M5 source and annotation | Independent claims |
|---|---|
| [end](../test/m5/end.c) and [span](../test/m5/end.spec) | `provenanceLaw`, `endLaw`, `endZero` |
| [sum](../test/m5/sum.c) and [read grant](../test/m5/sum.spec) | `shareLaw`, `loadLaw`, `wordsExecution`, `wordsLaw`, `wordsZero` |
| [copy](../test/m5/copy.c) and [separation](../test/m5/copy.spec) | `storeLaw`, `regionCall`, `copyExecution`, `copyLaw`, `copyZero` |
| [client](../test/m5/client.c) and [services](../test/m5/client.spec) | `byteGuard`, `exactBytes`, `freshLaw`, `reserveLaw`, `releaseLaw`, `clientZero`, `clientOverflow`, `clientFailure`, `clientSuccess` |

## Limits and evaluation

The source and sidecar each have a 32,768-byte limit. The importer
has space for 4,096 tokens, 32 functions, 48 nested scopes, 128
automatic objects in the unit and bounded text buffers. The kernel
and record limits still apply. A budget refusal leaves the claim open.
See [validation](VALIDATION.md) for the negative controls.

`mem-eval` interprets the checked production for comparison with
fixed experiments. Use at most 16 canonical unsigned decimal words.
It never supplies proof evidence or runs a service.

| Function | Operands |
|---|---|
| Local definitions | x |
| `keep_fields`, `sum_four` | Byte tag and four words |
| `replace_word` | Tag, four words, k and v |
| `sum_block` | Tag, four words and n |
| `end_words` | n, with no dereference |
| `sum_words`, `copy_words` | n and n source words |
| `copy_client` | n and the allocation choice, 0 for failure or 1 for success. Append n source words only for a successful positive request. |

The fixed C11 programs compare return values, field views, copies and
branch counts. The Warrant terms establish the quantified results.
See the [trust inventory](TRUST.md#memory-boundary) for the remaining
translation assumptions.
