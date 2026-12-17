# Warrant trust inventory

This is the rule inventory for the local S12 checker. Its exact bytes
identify the rule set in a [replay](REPLAY.md). The build separately
binds every implementation file. These are internal proof forms and a
restricted scalar test language. No general constructor or eliminator
has passed the R3 gate. A C theorem also depends on the
[M1 source boundary](#m1-source-boundary) and [admission ledger](M1.md).
For branches, calls and loops also review the [flow boundary](#flow-boundary)
and [flow ledger](FLOW.md). For arrays, structs and heap operations see
the [memory boundary](#memory-boundary) and [memory ledger](MEMORY.md).
For observable calls see the [trace boundary](#trace-boundary).
For constant expressions, selection and loop proposals see
[selected C11](#selected-c11-boundary).

## Local agent boundary

[The local job](AGENT.md) adds no typing rule, C production, store
transaction or execution target. The TinyCC host includes the
[agent implementation](../src/agent). Review the following parts
as well as the unchanged M1 contract.

* The CLI and stdio reader select the existing checker. The reader
  accepts bounded JSON messages. The client must trust its own source,
  profile and goal pins. Lookup checks the local installation. A reply
  from an unknown server cannot authenticate that installation.
* The [proposal adapter](../src/agent/proposal.c) checks the three pins
  against the closed local table. The receiver imports the C file
  under M1, removes the built-in proof and its clients and admits one
  typed declaration. Only the trusted template type is compared.
  Its body never enters the candidate's checking context. Require
  syntax equality with the original statement, ordinary typechecking,
  the independently reconstructed goal and complete record equality
  on replay. No submitted C runs. No store root changes.
* The [formatter](../src/agent/format.c) reparses before printing.
  A successful round trip gives syntax equality. Use a fresh pin
  review and fresh evidence after any byte change. Diagnostics,
  progress counts and suggested repairs have no proof authority.
* A [public execution](EXECUTION.md) can bind the proposal as an
  auxiliary input. The receiver reconstructs the execution and uses
  the same relation for both protocols. Stdio transport, formatting,
  token counting and JSON reporting are outside the relation.

The [three laws](../proofs/s12) cover evidence paired with a statement,
progress transitions and first-failure selection in small typed models.
The [host tests](../test/s12.c) compare actual file and transport
behavior. Neither is a proof of the C implementation or transport.
The [study](../study/README.md) uses reviewed examples only. Its
tokenizer, interpreters and Rust compiler are outside the trusted build.

## Provenance and build

The design observed Purview at `a3988180d451502c5bbe33b0b31c6570b6569b86`
with staged additions. The recovered review tree was
`cf2df778d9755f1920972fa874f0a71a7abf8737`. An isolated reconstruction
reproduced its checker, SHA-256
`1c6e247bd2f764c549a196218f0d88a08e22bd113c676cc37886e22705ab1bfd`.
The subsequent Purview commit
`ce1757b64435e5e53d702606e21430ec1f7eabef` contains reviewed changes
to binder comparison, typed congruence and the external classifier.
Use that commit as the source of the port. Later staged changes and
the installed checker play no part in this build.

[PURVIEW.sha256](../kernel/PURVIEW.sha256) lists original files at
that commit, including comparison fixtures. The paths are relative
to that source tree. They are provenance, never a build dependency.
The port adapts the front end, scope, conversion, dimensions, Kan
rules, the first part of the prelude and kernel tests. Retain
Copyright (c) 2026 Onyeka Obi under [MIT](../LICENSE-MIT) OR
[Apache-2.0](../LICENSE-APACHE). The license files match byte for byte.

The [Makefile](../Makefile) lists the complete local closure in
`INPUTS`. The M0 host uses C99 as specified in [PIN](../PIN),
`-DWARRANT_KERNEL`, the local lexer, parser and arena,
[src/kernel](../src/kernel), [src/store](../src/store),
[src/m1](../src/m1), [src/flow](../src/flow), [src/mem](../src/mem),
[src/trace](../src/trace) and [src/c11](../src/c11).
The last five directories translate C source. The executable also
links the [scalar Wasm launcher](../src/launch).
SQLite is compiled separately. The port omits the other project's
storage, evidence format and unrelated rules. It has its own driver,
Bit eliminator, direction checks, bounded arithmetic, lowering and
replay. These changes require a different binary lock. The S1
evaluator, equality rule, domain and Wasm backend stay outside M0.

[The embedder](../gen/embed.c) encodes the prelude into
`build/prelude.c` and the ordered input hashes into `build/inputs.c`.
Both generated files and the binary are pinned in
[LOCK.sha256](../kernel/LOCK.sha256). See [release checks](REPLAY.md#changing-the-release).
No external proof library is loaded. Trust the reviewed checkout and
expected goal, build tools, compiler and runtime, host headers, OS
and filesystem, loader path lookup, libSystem including CC_SHA256,
and SHA-256 collision resistance. The lock detects drift within this
model. It assumes stable local files during checking.

The lexer, parser, elaborator, scope, substitution, reduction,
conversion, face normalization, proof audit, hashing and I/O are in
the proof trust boundary. The scalar gate also trusts the interval
and instruction analyses and the encoder. See [safety](SAFETY.md).
The examples, test driver, host probes, disassembler, WABT validator
and Node calls are checks on this code. They cannot prove a goal.
The compiler and metatheory have no machine-checked soundness proof.

## Execution evidence

Neither execution verifier is a kernel rule. A run statement or proof
cannot discharge an ordinary goal. Trust the local source, prelude,
profile, independent goal, checker, stable host files, actual executable,
build, toolchain and operating system as for direct replay or launch.
Both protocols also rely on the [public constructor](EXECUTION.md),
correct observation and output capture, field operations, SHA-512,
fresh system randomness for hiding and secure handling of private
data. Preserve the original release checks including the SHA-256 pins.
A proof cannot repair a false pin.

For a launch the hidden assignment supplies decoded words and
intermediates. The receiver reconstructs the constraints from validated
Wasm. For public checking, all inputs including the record are public
and both parties execute the same deterministic checker. Omitting that
computation or relying on a proof-supplied summary breaks the argument.
Verification certifies neither an OS reservation on a remote host nor
that the prover ran a particular binary.

W10FRI01 relies on its [FRI verifier](STARK.md) and
[folding, masking and quantum arguments](SECURITY.md).
W11LIG01 relies on its [Ligero verifier](LIGERO.md) and
[affine projections, masked openings and quantum arguments](LIGERO.md#soundness-in-the-public-coin-game).
The verifiers have distinct transcripts. They share the relation,
field, hash and bounded proof I/O. Agreement cannot detect a shared
error. The [S10](../proofs/s10) and [S11](../proofs/s11) laws cover
their stated models. Neither laws nor tests establish the cryptographic
assumptions. Both need independent review and a complete quantum
reduction for their concrete encodings.

## S9 checked execution

Use the [entry contract and proof](WASM.md) with a trusted local
release, source, export and schema. The launcher recomputes the plan,
manifest and module and checks the entire request. The selected
source fixes the authority. Matching untrusted hashes alone cannot
grant entry. The trusted [validator](../src/launch/validate.c)
decodes the exact bytes, checks all functions against the plan and
reconstructs the instruction and stack bounds. Only the resulting
private representation can reach the [engine](../src/launch/engine.c).

Trust the M0 equations and bounds, the typed erasure argument,
the validator, codec, interpreter, reservation arithmetic and host
integration. The [Warrant laws](../proofs/s9) check explicit models
of observations, compilation, data and resource use. Their connection
to C and to linked AArch64 code uses a structural proof and a review
of the pinned implementation. The [linked code audit](../test/s9-native.c)
decodes Mach-O `LC_SEGMENT_64` load commands, `LC_SYMTAB` entries and
raw 32-bit AArch64 instruction words directly from `build/langc` without
invoking `/usr/bin/otool`, checking the five expected segments, the
single direct call into `_interpret` across `__TEXT,__text`, fixed
prologue stack bounds, bare `ret` and direct branch confinement. The
separate example lock is a regression check. Neither can establish
correctness of an arbitrary compiler, interpreter or OS.

Darwin must retain the mapped image and honor data and stack locks
through the completed response. Text can be paged back in. Trust
the ABI, file stability, OS memory management and a functioning host
before and after execution. See [reservation and trust](WASM.md#reservation-and-trust-boundary)
for the exact interval. The launcher can refuse before entry. No
accepted computation needs trap recovery, a late import, more fuel
or another allocation. Delivery of the answer still depends on I/O.

## S4 derived structures

The [R3 library](R3.md) is ordinary checked input. S4 changes no
kernel code, reduction, prelude, scalar operation, C profile or
store rule. The [ordered sources](../proofs/r3) are concatenated
without preprocessing. A replay binds their exact assembled bytes.
The program author supplies a term. The reviewer supplies a separate
[expected goal](../kernel/goals/r3). The C test driver and its small
finite model contribute no rules or evidence to conversion.

Trees and words pair a higher-order fold with induction evidence for
small predicates. Substitution acts on both fields. Conversion checks
the unit and associativity paths by reduction and eta. The uniqueness
arguments use the induction fields. There is no axiom of parametricity,
general recursion, implicit induction, proof erasure or new type former.
The concrete tree has finite branching. The generic fold equations do
not bound arbitrary response families.

Local sethood is a term relating parallel paths. The proof for Bit
uses dependent elimination, transport and composition. Products use
coordinate paths. Descent requires a section, a set of classes, a set
target and a proof that the query respects class equality. Its beta
path and agreement on paths are checked terms. There is no judgmental
quotient reduction, global proof irrelevance or change to Glue or the
directed calculus. No equivalence transports a new program operation.

The two-sided example uses the same dual with pairs of contexts as
requests. A commuting transition lifts to finite words by the supplied
induction evidence. A one-request experiment recovers each context.
The bounds count class codes and logical transitions. They give no
machine time, space or stack guarantee. Only formed finite requests
enter the observation theorem. A raw fold or response function carries
no such guarantee by itself. S4 adds no Wasm entry or claim of
productivity for an ongoing process.

The build recipe and the trust and replay guides are pinned inputs.
Changes to them change the embedded manifest and binary. A previous
release's records and databases require the corresponding old release.
No migration is provided.

## Checked transactions

The [store format and procedure](STORE.md) are release inputs.
Every store command first checks the same local pins as proof replay.
The SHA-256 of the embedded input manifest binds each root to the
implementation, rules, prelude, compiler pins and C11 profile.
Object hashes preserve syntax and complete resolved types across
renames. Root hashes also cover the name history, source digests,
spans, roles, relocation data, obligations and dependency indexes.
Prior editions stay immutable. A root is local evidence. Trust the
initial database, the directory, the writer and the chain of checked
updates. Hashes detect drift relative to that history. They cannot
authenticate a replacement database and a replacement root together.

For an unchanged interface the checker trusts the previous typing
derivation under substitution of references of that type. It must
repeat every affected computational premise. This adds the following
code to the boundary for stored results.

- [Evaluation](../src/kernel/eval.c) records conversions, weak heads,
  Glue views and bounds. The outer premise collects all nested reads.
  This includes speculative reductions. A read outside a premise
  during recording is an internal error.
- [Encoding](../src/store/codec.c) preserves binder distances, sorts,
  ambient faces, type providers, operands and actual body reads.
  Local domains are already instantiated in the operands. Replay uses
  the local sorts to recover the dimension indices. Compare a repeated
  head structurally. A changed shape requires fresh elaboration.
- [Candidate checking](../src/store/check.c) and [C claims](../src/store/claim.c)
  follow the whole old reverse closure and order the new graph. Changes
  of resolved type force fresh checks through that closure. Enforce roles,
  conversions and [scalar bounds](SAFETY.md#stored-entries) before commit.
  No new type former or execution path is admitted here.
  C claims follow the closed-group rules in the [M1 source boundary](#m1-source-boundary),
  [flow boundary](#flow-boundary), [memory boundary](#memory-boundary),
  [trace boundary](#trace-boundary) and [selected C11 boundary](#selected-c11-boundary).
- [Publication](../src/store/history.c) and [queries](../src/store/query.c)
  rely on the seals and indexes. A full read verifies the ordered
  root history, selected editions and resolved objects. The current
  view must agree with the live table. Rename checks the two indexed
  names against their latest history without rereading caller evidence.
  A refusal can append a diagnostic outside the checked state.

The [SQLite layer](../src/store/sql.c) relies on the pinned
[3.54.1 sources and flags](../vendor/sqlite/README.md), base64, gzip,
the TinyCC C11 host build of that library and local filesystem locking
and durability. This use of C11 is separate from the target fixture.
SQLite runs with THREADSAFE=0 and extension loading omitted. Never
share it between threads. The crash and snapshot tests exercise
process interruption and committed WAL recovery on the pinned host.
They supply no proof about power loss, hostile database files, network
filesystems or the SQLite implementation. The release links SQLite.
The ordinary M0 proof path never consults a database.

## Internal types and conversion

Read [check.c](../src/kernel/check.c) with [core.c](../src/kernel/core.c)
and [eval.c](../src/kernel/eval.c). Resolve each definition in the
context of earlier checked definitions. Track uses in its type and
body. No axiom declaration, recursive binding or unchecked family may
extend this environment. Missing proof evidence cannot produce success.

* Use two named, noncumulative universes. Type 0 lives in Type 1.
  Type 1 has an internal higher classification. No universe contains
  itself. Take the larger level for a dependent function, Sigma or
  product. Contexts can also bind dimensions and Edge hypotheses.
  A function with such a domain is external. External judgements
  cannot serve as fields or fibrant types.
* A lambda checks against a domain and a family in a fresh variable.
  Substitute a checked argument in the codomain. For Sigma check
  the payload after substituting the witness. Products have constant
  second type. `pack`, `witness`, `payload`, `pair`, `first` and
  `second` implement introduction and projections.
* Use binder identities and simultaneous capture-free substitution.
  A bound variable hides its mapping. Substitute through types, terms
  and guards. Unfold references, apply lambdas and reduce projections
  at weak head. Compare under fresh variables. Typed eta compares
  functions and paths by application and pairs by both projections.
  Compare neutral terms by congruence with their checked arguments.
  A structural fingerprint only filters candidates. Equality still
  needs identity or binder-aware comparison. The checker is bounded
  and can leave terms neutral.
* S5 first tries up to 64 bounded single-step reductions (within a 4,096
  work-step cap) in a shared conversion attempt, never calling unbounded
  weak-head reduction on speculative arguments. Unfold aliases, substitute lambda arguments
  and reduce projections, known bit eliminations and endpoints by the
  existing rules while recording every unfolded reference under store
  tracing. Stop when the two terms agree structurally (keeping bare
  top-level reference chains unfolding while recording store traces so
  substitution certificates retain the head alias read). For
  applications of the same definition require matching arity, node
  shape, external flags, domains and every argument by structure or
  the same reductions. This is congruence. No injectivity of the
  definition is assumed. Skip the shortcut near depth or fuel limits
  and resume ordinary conversion on the original terms on a miss.
  Kernel costs still apply.
* Nat is the discrete interval of integers from 0 to 2^64 - 1.
  `Fin n` is an indexed discrete type for checking transport. No
  general finite enumeration or natural-number recursor is assumed.
  Evaluate closed comparisons and truncated subtraction on this set.
  Admit addition and multiplication only after a bound check on every
  occurrence, even in a proof. Use full range for unknowns and the
  larger arm bound for a neutral Bit elimination. See the
  [argument for these rules](SAFETY.md#values-and-operations).

## Paths, faces and direction

[Dimensions](../src/kernel/dim.c) use the free bounded distributive
lattice. I has endpoints i0, i1, meet and join. Its normal form is
an antichain of conjunctions joined together. Absorption removes
supersets. Substitution is lattice substitution. Testing for i1
requires a whole conjunction. Testing for i0 requires a zero factor
in every conjunction. There is no involution on I.

`PathP L x y` requires a line of guest types, x at its start and y
at its end. `Path` uses a constant line. The path stays at the level
of its fibres. Check the abstraction in the generic interval and
check both restrictions against their prescribed endpoints. Application
by `@` substitutes the dimension or gives the declared endpoint.
`refl` requires a constant line and convertible endpoints. A path
can be inverted by [filling](../test/kernel/kan.lang).

The [face calculus](../src/kernel/kan.c) represents a principal cell
by disjoint zero and one masks. Unspecified axes stay generic.
`top` has the empty constraint and `bot` has no cells. Intersections
combine compatible constraints. Unions retain minimal alternatives.
The two endpoints of a free axis together need not cover the generic
cell. Check agreement on every nonempty intersection under the ambient
restriction. Keep the guards as terms so a substitution pulls them
back. Refuse an overlarge cover instead of dropping alternatives.

Each `D 1` contributes fresh independent generators p and n in a
separate namespace. The order increases p and decreases n. Endpoints
t0 and t1 are (0,1) and (1,0). Meet takes (meet, join) and join
takes (join, meet). `rev` swaps the pair. It gives no equation
between p and n. The faces `d0` and `d1` test both coordinates.
Normalize both components before checking a directed substitution.
The positive component may use only positive axes and the negative
component only negative axes. This implies monotonicity. Require
endpoint pairs at both extreme inputs. Constants can restrict a
diagram. A step must preserve the start and finish. The unary table
`dtable` only abbreviates a constant, identity or swap. The reverse
table fails with `DIM_MAP`. There is no independence or square rule.

## Composition, transport and Glue

Use the homogeneous boundary and transport rules in
[kan.c](../src/kernel/kan.c) together with the formation checks in
[check.c](../src/kernel/check.c). For `hcomp` check the tubes on
their faces, all overlaps and the cap at the starting end. A forced
tube gives its value at the finishing end. For `transp` check the
source and that the family is constant over the specified extent,
with a fresh generic variable. On that extent return the source.
Also return it on a definitionally constant discrete Nat, Bit or
Fin line. In particular, the Fin index must agree at the generic
point. The Back forms exchange the ends of the rule. Otherwise
these operations stay neutral. No general regularity axiom is used.

`Equiv A B` expands to a function with contractible fibres. The
fibre over y pairs x with a path from y to f x. Require a centre
and paths from that centre to every member. This expands a type,
without introducing a witness. `Glue` requires partial types in the
same universe with checked equivalences to the base. Check compatible
systems, exact extent for the introduction and equality of the
mapped partial elements with the base value. On a forced face the
type and element restrict to that arm. There `unglue` uses its
equivalence. Else it projects the base of an introduction. Eta checks
the base projection and every partial element. Comparing projections
alone would assume judgemental injectivity.

These are the boundary, contraction and gluing rules used in the
ported cubical examples. [The prelude](../kernel/prelude.lang)
checks identity equivalence, the universe line, `ua` and its
transport path at both levels as ordinary definitions. The
[univalence proof](../test/kernel/univalence.lang) contracts the
type of pairs (X, Equiv X B) to (B, idEquiv B) by filling. No
primitive univalence constant, equality reflection, general
truncation, quotient or proof irrelevance is available.

## Review of Bit before use

The kernel needs one new elimination rule. A constant return type can
select a value, but the arithmetic statement depends on the input bit.
This is the two-point family, with disjoint nullary constructors
`b0` and `b1` at `Bit : Type 0`. Given a checked family P into a
universe and terms u at P b0 and v at P b1, check b at Bit. The
conclusion `elimBit P u v b` has type P b. There is no recursive call.
The two computation rules select u at b0 and v at b1. On a neutral
bit the term stays neutral. Conversion compares the family under a
fresh variable, both branches at their own fibres and the bit itself.
This is justified by the disjoint union of two singletons. The cases
cover the carrier, including constant families. There is no reflection
rule for equations of bits and no unique proof principle.

Trust cost is formation and introduction, checking the dependent
premises, two reductions and neutral congruence. Check both computation
rules together in test/kernel/bit.lang. Refuse a non-type motive, an
incorrect unused branch, a non-bit argument, a wrong result, a claim
that a variable reduces to zero and a change to just one neutral branch.
These controls precede use in the adder. The adder and its proof are
ordinary checked definitions.

[Words](../test/kernel/words.lang) use little-endian binary products
of 2, 4, 8, 16, 32 and 64 bits. No word primitive is needed.
The [adder](../test/kernel/adder.lang) checks all eight closed rows
in a single product. Separately `fullAdderStep` quantifies x, y and c,
a type, a successor action and a starting point. It pairs the result
of the two half adders with two arithmetic observations. Compare the
low bit and carry together against an independent incrementing
counter. For every successor action compare one tick per set input
with one per set sum bit and two per set carry bit. Also check
`x + y + c = sum + 2 * next` after mapping b0 and b1 to 0 and 1.
Both sides are at most three, so bounded Nat computes ordinary
integer arithmetic here. The proof `byCases` eliminates each of the
three bits with the remaining variables in its motive. Each leaf
reduces to reflexivity. No table lookup or adder axiom proves the law.

## Direction before relying on steps

Keep an ordinary diagram over D distinct from an assumed transition.
Even a backwards equality path can fill a box on two disjoint directed
faces. The resulting function has the desired endpoints. Treating every
such function as transition evidence would permit that box to authorize
an undo. The regression is test/kernel/bad-path-step.lang.

The internal context may have a variable of external classifier
`Edge A x y`. Check A is a guest type and both endpoints have that type.
This is an explicit premise of the surrounding function, never a new
closed fact. No constructor, conversion from a diagram or path, guest
universe, Kan operation or reversing map supplies it. It stands for an
already authorized transition with a specified observation at each point
of the directed interval. There is no semantics of C steps at M0.

Given evidence e, check the proposed source and destination against its
indices. Check the direction map d separately. The observation
`checkStep e x y d` has type A. It computes to x or y on the respective
endpoint faces. Else it stays neutral. Compare neutral observations
using the evidence, indexed classifier and both coordinates of the map.
Substitution into d may restrict an observation to a face. An observation
has no authority to discharge a new Edge premise. The additional trust is
this external context rule, boundary check and two observation rules.
Test each endpoint together, a positive meet, an arbitrary diagram,
a path as evidence, changed boundary, collapsed map and swapped map.

## C11 observation boundary

The [profile](../profiles/darwin-arm64-c11.json) records the measured
choices for [carry.c](../profiles/carry.c). The target name matches
the host triple and TinyCC's reported AArch64 Darwin target. Warrant's
own host sources use C99. The vendored SQLite object is compiled
separately with `-std=c11` as a host dependency (see
[Checked transactions](#checked-transactions)). The C profile,
preprocessing and fixed differential models also use `-std=c11`.
There are no added defines or include flags. Search the compiler
installation's include directory first, then the Command Line Tools
SDK. The 20 actual headers all resolve in the SDK.

`make check-profile` checks the compiler and support archive before
the fixture probes. It checks the include order, [headers](../profiles/headers.sha256),
dependency list, traversal, target macros, word observations and two
copies of the exact preprocessed byte stream with line markers against
[the pins](../profiles/fixture.sha256). The paths in these digests
are relative to `build/c11`. The SDK link only locates the files to
hash. The preprocessor uses its own search order. The stream and
line markers are evidence for the fixture. M1 repeats the checks
below before relying on a C binding.

Use [C11 draft N1570](https://www.open-std.org/jtc1/sc22/wg14/www/docs/n1570.pdf)
to distinguish the language rules from the observations.

| Dependency of the fixture | Rule or choice |
|---|---|
| Bytes, widths and layout | 5.2.4.2.1 and 6.2.8 give limits and alignment rules. The byte order, plain char sign, actual widths and alignments are target observations. |
| Exact widths and maximum | 7.20.1.1 and 7.20.2.1. This target supplies uint64_t as unsigned long long and UINT64_MAX as its largest value. |
| Rank and arithmetic type | 6.3.1.1 and 6.3.1.8. The profile records the rank order, typedef choices and promotion probes. Both arithmetic results use unsigned long long. |
| Sum and difference | 6.5.6 and 6.2.5 paragraph 9. The unsigned result is reduced modulo 2^64. |
| Comparison, conditional, return | 6.5.8, 6.5.15 and 6.8.6.4. Compare to produce int. Choose between unsigned int constants, then convert the result to the return type. |

The M0 measurement covers the ASCII fixture and the indicated
header. It supplies no general C evaluator or aggregate layout rule.
Changed target inputs or choices require a new identity, fresh
preprocessing and fresh checking. A disputed rule blocks its use.

## M1 source boundary

The [ledger](M1.md) fixes the grammar, C clauses, arithmetic and
observation. It is a release input. Trust the following connections.

1. [Profile checking](../src/m1/profile.c) binds the installed TinyCC
   and support archive, OS, SDK, header bytes and frozen measurements.
   It finds TinyCC on an absolute search path, hashes the executable
   and uses its absolute name. It calls the pinned preprocessor with
   an empty environment in a private directory. The source has one
   literal include. Compare both header traversals and expansions,
   the macro dump and the complete expanded body. Trust the target
   measurements, host utilities, compiler installation, file stability
   and preprocessor's implementation of this profile. No user-supplied
   command, option, include directory or macro is executed.
2. The [lexer](../src/m1/tokens.c) and [parser](../src/m1/parser.c)
   check the original file, a token-by-token source map, scopes,
   widths, ranks, literal selection and explicit and implicit conversions.
   Trust their correspondence to C. The interval checker must reject
   every possibly negative or overflowing signed operation. M1 uses
   signed int only in its proven nonnegative range. Unsigned results
   use reduction modulo the base at their own width.
3. Trust the [translation](../src/m1/terms.c) to state the right
   execution plan for each node. Check the term that satisfies it.
   A bit selects the evaluation order of two operands. The two local
   schedules cover all interleavings because parameters are immutable
   and no operation has an effect. Typing both arms and requiring
   both safe permits conditional evaluation of just the chosen one.
   A new effect, call or partial operator must reopen this argument.
   The kernel checks the schedule witness, definedness and equality
   of observations in the submitted model. The model's correspondence
   with C and the mathematical reading of iterated successors are
   reviewed arguments. There is no machine-checked C metatheory.
4. Trust [claim selection](../src/m1/claim.c), independent goal review,
   the returned-word observation and the association of the checked
   proof with the original source. A changed body, file name, profile,
   translation rule or contract cannot reuse a warrant. The generated
   terms and [library](../proofs/m1) have no proof authority. The M0
   checker checks them in full. A concrete interpreter can report a
   discrepancy. A recorded refutation also needs a checked joint
   witness of distinct canonical results. Host examples, the byte
   table and an external verdict cannot establish a universal law.
5. The [store](STORE.md#source-claims) rechecks the whole C group on
   replacement. It trusts the group membership and name-to-slot map,
   dependency closure, record seal and transaction checks. Ordinary
   callers still need their conversion premises or explicit repairs.
   A database never supplies an expected statement to offline replay.

The result concerns source execution under the stated P, H, E and O.
No claim extends to compiled machine code, other targets or later
milestones.

## Flow boundary

The [ledger](FLOW.md) states the first-use restrictions for M2 and
M3. The kernel checks the same internal terms as before. There is
no primitive C division, loop induction, recursion, mathematical
integer or new executable form. Reuse the five M1 connections above
with the following changes.

1. Review the [structured parser](../src/flow/parse.c), its use of
   the unchanged M1 scanner and conversion code, scope resolution
   and the match between tokens, slots, calls and the original
   bytes. Trust [the binding](../src/flow/import.c) to associate
   each template with the intended signatures and observer. Check
   [annotation resolution](../src/flow/contracts.c) against the
   independently reviewed C source. A user name never supplies a
   proof, a type or a trusted formula.
2. Trust the translation of private state, joins and conditional
   execution in [control](../src/flow/control.c) and
   [values](../src/flow/values.c). Check that each reachable
   evaluation and site premise appears in the correct context.
   The kernel checks the generated premises. It cannot detect a
   translator that silently omits an evaluation. The reduction of
   every unsequenced pure execution to projections onto independent
   operands relies on there being no observable interference.
   Callees have no access to their callers' slots. The choice of
   observation and the completeness of this projection are reviewed
   C semantics.
3. Check the C interpretation of shifts, promoted widths and the
   mathematical meaning of word iteration. For nonzero divisors
   the [reconstruction proof](../proofs/m2/reconstruct.lang) checks
   the exact equation and strict remainder bound using successor
   actions. The interpretation by mathematical naturals and the
   uniqueness of Euclidean quotient and remainder connect this to
   C. Neither host division nor a grid of results enters the proof.
4. Trust [loop translation](../src/flow/loop.c) to cover all paths,
   frame the bound, account for each live slot and associate entry,
   test, body and exit with the given sidecar. The kernel checks
   safety, preservation, exit, induction and any claimed descent
   against those functions. Review the interpretation of finite
   reachability by closed predicates and termination by induction
   from leaves. No inference from C11's permission to assume loop
   termination is made. The stuttering partial claim has no total
   evaluator or compiled-code guarantee.
5. The store checks a whole closed group with the supplied goal.
   Changing a callee, loop, contract or sidecar requires rebinding.
   Trust the record encoding and transaction checks as for M1.
   Replay reconstructs all definitions from the local release and
   supplied sources. A log, translation dump or database entry alone
   cannot establish a statement.

## Memory boundary

The [ledger](MEMORY.md) covers the M4 and M5 commands. No new kernel
rule or scalar execution form is required. Review these additions to
the C trust boundary.

1. [Source reconstruction](../src/mem/import.c),
   [local arrays](../src/mem/local.c) and [claim selection](../src/mem/claim.c)
   use the M1 scanner, preprocessor checks, exact tokens and source
   positions. Trust the closed productions, their resolution of
   identifiers and source sites, conversions, action order, claim
   selection and sidecar premises. Unlike M1 and M2, M4 and M5 do not
   emit kernel-checked `Schedule` proofs for operand evaluation order;
   operand-order independence rests on the closed productions'
   effect-freedom and separation as a reviewed C11 semantics assumption.
   Each accepts a restricted sequence of typed operations. The
   translation records host decisions. The kernel checks their emitted
   terms. There is no verified general C front end.
2. [Layout](../src/mem/layout.c) reconstructs the array and struct
   extents. Trust the choice of C11 declarations and the consistency
   of TinyCC and Clang observations on this host. Unlike TinyCC
   (`profiles/compiler.sha256`), Clang (`$(CC)`) is not hash-pinned or
   version-checked by `check-host`, `c_profile` or `mem_layout`. At
   import and replay time, `mem_layout` compares the computed result
   with the pinned `memory/layout.txt` and the pre-existing static
   `build/layout.tcc`, `build/layout.clang` and `build/layout.txt`
   files produced by `make build` or `make check-profile` without
   re-executing `memory/layout.c`. The [access checks](../src/mem/access.c)
   use those offsets and alignments. They emit `access*` mask and
   `endObject*` lifetime checks for the typed slots; for local arrays
   and block units, those declarations are enforced by whole-program
   checking (`checked-program` in the record) rather than as
   dependencies inside `localLaw`, `fieldLaw` or `blockEdges`. The
   [block rules](../src/mem/block.c) enumerate four choices for a
   symbolic access. The proof recovers the original bounded selector.
   Struct observations do not cover padding bytes.
3. [Region rules](../src/mem/heap.c) require the indicated span and
   permissions only on the specified paths. The host ties these
   assumptions to concrete pointer uses and rejects unproved
   separation. Trust that live regions denote actual aligned arrays,
   distinct generation names identify disjoint live allocations and
   the history covers issued names. This is a conditional proof.
   The checker cannot inspect a caller's real heap.
4. The [client grammar](../src/mem/client.c) requires two returning
   services with their [published contract](MEMORY.md#the-wrapper-contract).
   It checks zero, byte arithmetic, the null branch, the call with
   separate regions and exactly one cleanup on success. It prevents
   consumption of a spent grant. The kernel checks the byte identity,
   history and frame laws, the typed copy, the four branches and the
   return observations. The external implementation, exhaustion
   policy and physical allocator internals remain outside the proof.
5. [Elaboration](../src/mem/program.c) specializes the loop,
   allocation and permission rules. Review all generated source
   steps, grants and proofs with the [memory records](REPLAY.md#memory-records).
   A fixed model comparison checks selected observations only.
   Store transactions and offline reconstruction use the same
   importer, assumptions and independent statement as a fresh proof.

## Trace boundary

The [M6 observer](TRACE.md) uses the internal response family and
finite tree checked in [R3](R3.md). It adds no kernel primitive,
public constructor, scalar opcode or external execution authority.
The following choices matter to a source claim.

1. The [importer](../src/trace) shares the M1 input and preprocessing
   boundary. Trust its closed productions, type and binding decisions,
   call sites, argument order, control edges and translation to commands.
   Like M4 and M5 and unlike M1 and M2, M6 emits no kernel-checked
   `Schedule` proofs for binary operands; operand-order independence
   rests on the reviewed pure-operand and single-effect-per-full-expression
   C11 assumptions. The connection between this translation and C
   evaluation is reviewed code. The kernel checks the resulting Warrant
   definitions and laws. The fixed [C11 model](../test/m6/model.c) runs
   only in tests, compiled with pinned TinyCC and unpinned Clang (`$(CC)`),
   against [ground evaluation](../src/trace/evaluate.c). Like the M1,
   flow and memory evaluators, `src/trace/evaluate.c` is compiled into
   `build/langc` and hashed into `INPUTS` and `semantic-rules` even
   though offline replay never invokes it.
2. The [service contract](TRACE.md#interface-and-assumptions) is a
   hypothesis. Calls return exactly once. Every attempted call is
   logged, including failure. A successful write replaces one word.
   On failure that word is unchanged. A read preserves both words.
   The frame is disjoint. No claim covers another service behavior.
3. The [command proofs](../proofs/m6) quantify over the same total
   strategy on the full visible history. The interpreter records log
   capacity failure. Completion excludes that case. The proof checks
   both behavior inclusions without conflating histories. The silent
   loop proof uses a step and a finite-prefix invariant. No productive
   stream, cost, scheduling or fresh-allocation theorem follows.

## Selected C11 boundary

Use the [M7 grammar and contract](C11.md). Each rule is local to
its production. There is no unrestricted composition of the C fragments.

1. Trust [parsing](../src/c11/parse.c), [routing and contract binding](../src/c11/import.c),
   the target typedefs, source typing, operator choice, precedence, scope
   and the construction of the per-node obligations in
   [terms.c](../src/c11/terms.c). The [calculator](../src/c11/compute.c)
   supplies concrete candidates. The checker separately verifies the
   emitted type, promotion, selection, range, arithmetic and demand
   conditions. A skipped operation is still typed. Like M4, M5 and M6,
   M7 emits no kernel-checked `Schedule` proofs for binary operands;
   operand-order independence rests on the reviewed pure-operand and
   single-effect-per-full-expression C11 assumptions. The kernel cannot
   detect omission of an entire obligation by a faulty translator. The
   fixed [C11 model](../test/m7/model.c) tests this boundary on specific
   inputs under pinned TinyCC and unpinned Clang (`$(CC)`), outside the
   proof boundary.
2. The [signed and type rules](../proofs/m7) use bounded magnitudes,
   dependent pairs and paths. No host division, cast or overflow
   oracle is a kernel rule. The selected write law also relies on
   the trace boundary above. The [two-slot importer](../src/c11/scan.c)
   fixes local lifetime, lack of aliases, initialization, branch
   order and the links between each source statement and its step.
3. The [proposer](../src/c11/suggest.c) has no proof authority. It is
   compiled into `build/langc` and pinned in `INPUTS` and `LOCK.sha256`,
   and excluded from `semantic-rules` so proposer edits do not alter
   independent `kernel/goals/m7/*.goal` statement digests. The
   [reader](../src/c11/certificate.c) translates a closed vocabulary
   into checked paths. It cannot introduce a premise or change the
   statement. Each path has a required endpoint fixed by the
   independently translated loop. Their product must check against
   the same type as the manual proof. The top-level law is fixed.
   The kernel rechecks all definitions, including unused ones.
   Parsing and safe elaboration remain part of the host boundary.
   Offline replay uses neither the proposer nor a solver.
4. The [corpus](RELEASE.md#corpus-v1) pins reviewed inputs and checks
   outcomes. It adds regression evidence only. Hashes identify bytes
   under the existing collision-resistance assumption. Review the
   proposed inputs and independent statements before trusting a new
   lock or package. No claim covers the compiler's generated binaries.
