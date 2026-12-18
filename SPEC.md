# warrant-lang specification

S12. The S1 decisions stand. Statements about the kit
describe the [baseline](probe/CAPABILITY.md). See the
[trust inventory](docs/TRUST.md) for the current checker.

## 1. Purpose

A program states what a piece of C means and supplies evidence for
a claim about that meaning. The first claim asks whether two unsigned
functions return the same carry bit on every pair of 64-bit inputs.
A warrant records the claim, its assumptions and a proof that a fresh
checker can replay.

- **Required** means [R1 to R9 and the fixed choices](docs/PLAN.md#1-requirements-and-fixed-choices)
  or a [user ruling](#9-open-items). The name is warrant-lang. TinyCC
  builds the host. Wasm is the only compilation target for now.
- **Kit** means observable behavior of the seed. Only the arithmetic
  examples run. The kit accepts possible traps. It checks no C claim.
  See the [host measurements](probe/CAPABILITY.md).
- **Proposed** covers the notation, representations and checks below
  where no ruling fixes them. They specify work for later gates.
  **Open** means a rule, derivation or test is still owed.

The compiler must check resolution, types, proofs, totality and resource
bounds. It stores checked definitions, produces replay evidence for claims
and emits Wasm for executable entries. It admits only the core types and
operations needed by the [C design](design/DESIGN.md). Sections 5 and 6
give their first C milestone gates. A row permits C-claim use at that
gate. R3 checks in S4 precede C-claim use at M6. A row gives no
automatic license to add a primitive or expose a type former.

## 2. Programs

### Input and refusal

The kit reads one file of ordered definitions after its embedded domain.

```text
def NAME : TYPE := TERM
```

Use earlier definitions, builtins and domain names. The program cannot
declare `family`, assert `axiom`, use `def rec`, refer to itself or a
later definition, or redefine a core, domain, prelude, reserved or
existing name. The kit offers `fold` and bounded `unfold`. It has no
target escape. See the
[refusal rules](formers/FORMERS.md#2-programs-and-refusal-rules), the
[kit guide](docs/host/README.md#source-language) and the
[TinyCC Wasm realization](formers/tcc-wasm.md). Their local R numbers
differ from those in the language plan.

In the proposed [proof language](design/DESIGN.md#the-proof-language),
a C claim starts by fixing a profile and the source closure. Resolve
imported symbols by name, type and content. Check the source as data.
Never run imported C while checking. There is no universal leading
size definition. Word widths come from the profile. A definition is
pure and total. A claim is a type. A proof supplies a term. A
`require` clause creates a goal. A hole keeps it open.

### Safety before entry (R1)

Require termination on all admitted inputs, exhaustive cases, initialized
reads and safe arithmetic, conversions and memory access. Check every
reachable branch. Demand evidence for unreachability. Represent expected
failures as values and require callers to handle them. A reachable trap,
an unchecked axiom, missing evidence or an unknown bound blocks emission.

For each entry check a total bound as a function of validated inputs.
Cover decoding, steps, stack depth and bytes, peak live memory, allocated
space, address calculations and output size. Check the bound calculation
itself for overflow. Account for lowering, temporary storage and the
actual target instructions. The loader checks the module and input,
computes the bound and secures the resources before calling the export.
Reject malformed input or insufficient resources before entry. No accepted
run may depend on a later successful allocation, fuel extension or trap.
Keep the platform assumptions explicit, including that a reservation
remains available. A sample cost measurement cannot establish a bound.

### Claims about C

Use the [proof contract](design/DESIGN.md#the-proof-contract) for every
claim. Fix the profile `P`, admissible inputs and initial states `H`,
environment strategies `E` and observer `O`. Give a witness for `H` and
show that runs exist or make progress under the assumptions. Cover all
permitted evaluation orders or reject the expression. Record what a
caller sees, including returns, relevant final memory, events and failure.
When applicable distinguish termination, silent divergence and infinite
visible behavior. State whether timing, resources and fresh names count.

| Claim | Obligation for every allowed input and environment |
|---|---|
| Safe | No execution reaches undefined behavior or an unmodeled operation. |
| Partial | Safe, with the postcondition on every terminating run. |
| Total | Partial, with termination on every permitted run. |
| Refines(f,g) | Both safe. Match each observed behavior of f with an allowed one of g under the same strategy. |
| Equivalent | Both inclusions. For deterministic total results exhibit a path between the observed functions. |

C under a partial claim may diverge. The checker must finish. Expose
a pure evaluator only after proving definedness, purity, determinism
and termination. A path compares specified meanings. Mutual refinement
alone supplies no path between arbitrary representations.

## 3. Type formers

R3 permits only first-class finite observational quotients of cell
monads and their duals as exposed formers. The kernel uses functions,
dependent products, pairs and universes internally for proofs (9A).
Its cubical judgments support computation in proofs. Neither role
grants a public constructor. Demand a checked R3 derivation for each
exposed form, including any familiar notation that expands to one.
A finite signature does not make its terms or observations finite.

The [kit catalogue](formers/FORMERS.md) describes the starting tools.
The table separates their limits from admission. The [S4 ledger](docs/R3.md#derivations-and-exclusions)
records the checked instances and exclusions. No general surface
constructor in this table is admitted.

| ID | Kit behavior or limit | R3 treatment and open item |
|---|---|---|
| F1 | Products and projections | Internal paired observations. Public products need a finite encoding and both projections through it (O14). |
| F2, F3 | Sum and Option | Prove that tags and permitted payload queries descend. Open even for a proposed error type (O14). |
| F4 | Lists | An unbounded list with exact length has no finite image for that query. Specify a bound or a smaller observer (O14). |
| F5 | Monad on Option, Sum E and List | None by inheritance. Check the signature, monad laws and congruence of bind (O15). |
| F6 | Folds over Nat, List and domain families. A dynamic branching tree can fail lowering. | Require an algebra constant on classes and a cost proof (O15, O16). |
| F7 | Unfold into List with a Nat limit | Require a bounded observation and dual laws. A bound alone proves no productivity (O15). |
| F8 | Filter on Option and List | No general filter requested. A predicate must respect the quotient (O14). |
| F9, F10 | Functions, including dependence on Nat and Type 0. A run-time closure can fail lowering. | Internal abstraction and application. Exposing function spaces requires separate finite evidence (O14, O16). |
| F11 | Sigma, pack, projections and eta. The tested pattern failed to parse. | Use dependent evidence internally. Recheck conversion in the new kernel (O17). Public Sigma needs a derivation (O14). |
| F12, F13 | Eq, refl, symm, trans, transport and cong (`rule_eq` places `Eq A x y` in `Type 0` for any universe of `A`) | Equality of the kit collapses `Eq` on higher universes into `Type 0` and supplies no cubical computation rule (O17). |
| F14 | Type 0 and Type 1, no cumulativity | Internal levels. Check universe and Glue rules. No public universe of unrestricted constructors (O17). |
| F15 | Partial. Only the embedded domain declares families, with uniform parameters per constructor (no constructor-refined indices) and no recursive fields in parameterized families (`DOMAIN_FAMILY`). | A checked index alone gives no quotient. Generic families stay open (O14, O17). |

### Two kinds of dimension

Use [Dedekind equality and directed execution](docs/PLAN.md#21-equality-and-execution)
(1A). Equality dimensions are generated by 0, 1, names, meet and join.
Substitute a dimension expression for a name. Restrict faces at endpoints.
Check the agreement of partial elements on overlaps. Use `PathP` for a
varying type and `Path` for a constant one. Apply at either endpoint.
Derive path inversion by filling. A pointwise proof gives a function
path by using the same dimension at every argument.

Twisted dimensions compute directed steps. Substitute both independent
coordinates together. Use the following pair operations.

```text
zero = (0,1)                       one = (1,0)
rev (p,n) = (n,p)
meet (p,n) (q,m) = (meet p q, join n m)
join (p,n) (q,m) = (join p q, meet n m)
```

Swapping twice is identity. There is no complement equation. A swap
cannot reverse a write. Admit a directed map only with a checked
boundary and direction. A commuting square needs independence as well.
Keep the two sorts distinct in mixed substitutions. Pin the permitted
maps and face calculus at M0. Test endpoints, composition, transport
and Glue after substitution. Reject mismatched faces and reverse edges.

Use Glue and univalence to transport along checked equivalences. Prove
that each read, write and observation commutes with the map. Apply
truncation locally. Hide a witness by propositional truncation only
when elimination permits that loss. In a set quotient prove that
elimination respects representatives, identifying paths and the set
truncation. Keep other paths. The [cubical rules](design/DESIGN.md#cubical-design)
have [M0 computation tests](docs/VALIDATION.md). S4 derives sethood
for the actual class codes and checks descent into a specified set.
The [construction](proofs/r3/quotient.lang) assumes no general truncation rule.

## 4. Structures

The proposed carriers follow [the design](design/DESIGN.md#add-richer-structures-when-a-theorem-needs-them).
The kit provides none of the following general constructions.
The [S4 checks](docs/R3.md) are internal M0 terms. They cover finite
command observations, finite response requests and a two-sided
history summary. They do not extend the scalar target.

- A cell signature specifies commands and a response family. Start with
  finite command trees. A leaf returns a value. A node continues from
  a response. Check left and right unit and associativity for return
  and bind. Derive map by bind and return. Fold with a checked algebra.
  Prove the interpreter preserves sequencing and propagates failure.
- For the dual, use a cocell signature and a cofree comonad for
  responses. Check the two counit laws and coassociativity of duplicate.
  Unfold only to a bounded query or finite prefix at first. Prove
  productivity and divergence-sensitive simulation or coinduction
  before claiming ongoing behavior. Each executable query still ends.
- There is no default filter carrier. Adding filter to a quotient
  requires a need in the design and a proof for the selected observer.

### First-class finite evidence (10A)

Pass a value containing the signature, observer, explicit finite image,
class map `q`, bound, codes and proofs. Check distinct codes, coverage,
reachability of the stated image and the link between observations
and identified representatives. An implementation may use a table.
Do not infer a bound from the size of a sample or the command alphabet.

For every allowed query `f`, supply `f'` with `f x = f' (q x)`.
For every update `u`, supply `u'` with `q (u x) = u' (q x)`.
Check the initial class, all argument positions, every response and
every allowed continuation of bind. Prove the corresponding laws for
dual observations and transitions. Two representatives that agree now
but admit different future responses cannot share a class. Preserve
the proofs when passing or storing this value. S4 checks these
conditions for `checkedCell`, `checkedDual` and `checkedContexts`.
The evidence covers only their specified operations and observers.

### Two-sided observation (11A)

Use a finite monoid `M` with a checked multiplication table and unit
`e`. A summary of histories sends empty to `e` and concatenation to
multiplication. For a permitted observer `o` use both contexts.

```text
Tw M          = M x M^op
(a,b) * (c,d) = (a*c,d*b)
(a,b) . x     = a*x*b
x ~ y         iff o(a*x*b) = o(a*y*b) for every a,b in M
```

The unit acts as identity. Acting first by `(c,d)` and then by
`(a,b)` gives `a*c*x*d*b`. Swap reverses product order and is an
involution. Proposed operations are `summarize : history -> M` and
`act : Tw M, M -> M`. Check these laws and congruence on the classes.
Include a noncommutative example so that suffix order matters. Parity of
event count survives any common prefix and suffix. Exact count separates
the empty history from two events. Reject that query on parity. No
equality of full logs follows. This structure comes from R3 and
Ruling 11A via the purview-lang seed plan, section 2.3, rather than the
C design in `design/DESIGN.md`.

## 5. Core types

This and the next section refine the [minimum base](docs/PLAN.md#3-minimum-base-types-and-operations-r4)
(2A). The gate is the earliest C milestone that uses each item in C
claims. Language slice S4 checks the section 4 cell-monad, dual,
quotient and twisted-monoid laws before M1, ahead of their C-claim use
at M6. Two-sided monoid structure (`Tw M`, `summarize`, `act`) is
specified in section 4 under R3 and stays outside the R4 tables below.
F numbers name comparable kit forms. All other representations below
are proposals. A judgment is internal to checking. A record is checked
data or replay metadata. Neither adds a public type former. Derive each
item first. A trusted primitive needs a computation rule, justification,
positive cases and refusals.

| Type or judgment | Meaning and proposed representation | Design section | First |
|---|---|---|---|
| Universe, dependent function, product, dependent pair | Internal sorts, binders and evidence tuples. F1 and F9 to F11, F14 give kit syntax only. | [M0.2](design/DESIGN.md#m0-pin-the-kernel) | M0 |
| Equality dimension, face, system, Path, PathP | Dimension terms, boundary formulas, compatible partial elements and lines with endpoints. Probe-forced separate from kit Eq. | [Cubical design](design/DESIGN.md#cubical-design) | M0 |
| Equivalence, Glue | Map with equivalence evidence, type glued on a face. Open in the kit. | [Cubical design](design/DESIGN.md#cubical-design), M0.2 | M0 |
| Twisted dimension, directed step | Paired coordinates and a judgment between specified states with a boundary. | [M0 exit](design/DESIGN.md#exit-evidence) and [Cubical design](design/DESIGN.md#cubical-design) | M0 |
| Bit, word of width w, sum and carry | Two cases, a fixed sequence of bits, an internal pair of bits. Probe-forced distinct from trapping Nat arithmetic. | [M0.2 and M0.3](design/DESIGN.md#m0-pin-the-kernel) | M0 |
| Profile manifest, assumptions, goal, limits, proof and verdict | Versioned replay records. Include kernel, prelude, trusted rule and target identities. | [M0.1 and M0.4](design/DESIGN.md#m0-pin-the-kernel), [Evidence](design/DESIGN.md#evidence-and-result-codes) | M0 |
| Source, header closure, tokens, spans, names, bindings, typed C expression and function | Frozen bytes, source map and scoped trees with explicit types and conversions. | [Four boundaries](design/DESIGN.md#four-boundaries-to-review), [M1.1](design/DESIGN.md#m1-prove-unsigned-functions) | M1 |
| Mathematical integer, width, unsigned C value, U64, C truth | Exact proof integers, width and rank tags, words with decoding. Truth from a comparison has C type int. | [M1.2](design/DESIGN.md#m1-prove-unsigned-functions), [Carry](design/DESIGN.md#the-carry-proof) | M1 |
| P, H, E, O, input witness, definedness, postcondition, evaluation and claim | Relations, functions and evidence under the fixed profile. Trivial state and environment suffice for pure inputs. | [Proof contract](design/DESIGN.md#the-proof-contract), [M1.3 and M1.4](design/DESIGN.md#m1-prove-unsigned-functions) | M1 |
| Local state, guard, exit and call contract | Scoped slots with initialization flags, control outcomes and preconditions and postconditions bound to callees. | [M2.1 to M2.4](design/DESIGN.md#m2-add-branches-and-calls) | M2 |
| Loop step, invariant, frame, variant | Inductive runs, predicates on states, permitted writes and a well-founded measure. | [M3.1 to M3.4](design/DESIGN.md#m3-prove-loops-terminate) | M3 |
| Fixed arrays, by-value structs, layout, live object, mask, bounded index and abstract sequence | Identity, size, stride, alignment, offsets, lifetime and initialized subobjects. Padding stays hidden. | [M4.1 to M4.4](design/DESIGN.md#m4-model-arrays-and-structs) | M4 |
| Pointer, region, permission and allocation outcome | Null or allocation identity with bounds and offset. Track ownership, read sharing, separation, failure and frame. | [M5.1 to M5.4](design/DESIGN.md#m5-prove-heap-safety) | M5 |
| Command, response, environment strategy, event, trace and observable state | Finite syntax, response families and histories with failure and progress. Include rules for fresh names. | [M6.1 to M6.4](design/DESIGN.md#m6-compare-observable-effects) | M6 |
| Dual observation Co A and finite quotient | Section 4 gives the response structure, history classes and allowed queries. S4 checks these for the three finite images in section 4; reopen before other observers or ongoing behavior. | [Richer structures](design/DESIGN.md#add-richer-structures-when-a-theorem-needs-them), [M6](design/DESIGN.md#m6-compare-observable-effects) | M6 |
| Local truncation | Local proposition or set condition when a proof needs irrelevance. S4 derives local sethood for the section 4 class codes and checks nondependent descent into small sets for split finite images; propositional truncation and general truncation elimination remain open beyond M7. | [Richer structures](design/DESIGN.md#add-richer-structures-when-a-theorem-needs-them), [M6](design/DESIGN.md#m6-compare-observable-effects) | M6 |
| Selected signed words, constant expression, generic association, certificate and corpus | Exact signed ranges, typed syntax, checked proof steps and pinned expected outcomes. | [M7.1 to M7.4](design/DESIGN.md#m7-publish-the-checked-profile) | M7 |

## 6. Core operations

The signatures describe obligations and results. A comma separates
arguments. A judgment must be discharged before using its conclusion.
A partial C operation carries its definedness premise. There is no
unchecked cast or implicit proof of success.

| Operation and type | Required meaning | Design section | First |
|---|---|---|---|
| `form : context, type -> level`, `abstract : body -> Pi`, `apply : Pi A B, a:A -> B a` | Check levels, bind and substitute without capture. | [M0.2](design/DESIGN.md#m0-pin-the-kernel) | M0 |
| `pair : a:A, B a -> Sigma A B`, `fst : s -> A`, `snd : s -> B (fst s)` | Introduce and project evidence. Use constant B for products. | [M0.2](design/DESIGN.md#m0-pin-the-kernel) | M0 |
| `meet, join : Dim, Dim -> Dim`, `restrict : term, face -> term`, `subst : term, map -> term` | Check dimensions, maps, face overlap and mixed substitution. | [Cubical design](design/DESIGN.md#cubical-design), M0.2 | M0 |
| `line : (i -> A i) -> PathP A a b`, `at : PathP A a b, i -> A i` | Check both endpoints. Specialize to Path. Derive pointwise abstraction, congruence, composition and inversion by filling. | [Cubical design](design/DESIGN.md#cubical-design), M0.2 | M0 |
| `hcomp : system, compatible base -> cap`, `transp : family, extent, A 0 -> A 1` | Compose a homogeneous box and transport in a varying family constant on the extent. Check boundary computation. | [Cubical design](design/DESIGN.md#cubical-design), M0.2 | M0 |
| `Glue : base, face equivalences -> type`, `glue : compatible data -> glued term`, `unglue : glued term -> base term`, `ua : Equiv A B -> Path Type A B` | Check equivalences, agreement and transport computation. Check each operation separately. | [Cubical design](design/DESIGN.md#cubical-design), M0.2 | M0 |
| `rev : Twist -> Twist`, `meet, join : Twist, Twist -> Twist`, `checkStep : edge, map -> judgment` | Use section 3. Check endpoints, direction and independence for diagrams. | [Cubical design](design/DESIGN.md#cubical-design), [M0 exit](design/DESIGN.md#exit-evidence) | M0 |
| `b0, b1 : Bit`, `elimBit : (P : Bit -> Type), P b0, P b1, b:Bit -> P b`, `fullAdd : Bit, Bit, Bit -> Prod Bit Bit` | Eliminate bits with a dependent motive. Use constant P for non-dependent `caseBit`. Compute sum and next carry. Check all eight rows and one symbolic step. | [M0.3](design/DESIGN.md#m0-pin-the-kernel) | M0 |
| `pin : inputs -> manifest`, `replay : manifest, goal, evidence, limits -> verdict` | Verify identities, assumptions, proof and budget without search. | [M0.1 and M0.4](design/DESIGN.md#m0-pin-the-kernel), [Evidence](design/DESIGN.md#evidence-and-result-codes) | M0 |
| `preprocess : P, closure -> tokens, spans`, `resolve : P, tokens -> typed tree`, `translate : tree -> meaning, obligations` | Compare exact bytes, reparse, type and bind every node. Check the translation witness. | [Boundaries](design/DESIGN.md#four-boundaries-to-review), [M1.1](design/DESIGN.md#m1-prove-unsigned-functions) | M1 |
| `width : type -> integer`, `decode : word -> integer`, `literal, cast : type, value -> value`, `promote, convert : operands -> typed operands` | Derive ranks, promotions, usual arithmetic conversions and return conversion. Require an approved rule. | [M1.1 and M1.2](design/DESIGN.md#m1-prove-unsigned-functions) | M1 |
| `add, sub : Uw, Uw -> Uw`, `compare : Uw, Uw -> int`, `truth : scalar -> Bit`, `choose : test, expr, expr -> value` | Reduce modulo 2^w. Convert the selected branch only after typing both. Use exact integer add, subtract, powers of two and order in proofs. | [M1.2](design/DESIGN.md#m1-prove-unsigned-functions), [Carry](design/DESIGN.md#the-carry-proof) | M1 |
| `defined : expression, input -> proposition`, `eval : pure total function, input -> value`, `observe : run -> observation`, `carryBit : U64, U64 -> U64` | Check witnesses and progress. Form the paired return law and derive the function path below. | [Declarations](design/DESIGN.md#what-each-declaration-means), [M1.3 and M1.4](design/DESIGN.md#m1-prove-unsigned-functions) | M1 |
| `readLocal : state, name -> value`, `assign : state, name, value -> state`, `branch, return, call : tree, state -> outcome` | Track scope, initialization, early exits, guards and short circuit. Prove contracts for acyclic calls and sequencing of arguments. | [M2.1 to M2.4](design/DESIGN.md#m2-add-branches-and-calls) | M2 |
| `div, rem : Uw, Uw -> Uw`, `shift : Uw, count -> Uw` | Require a nonzero divisor or a nonnegative count below promoted width at the evaluation site. | [M2.2](design/DESIGN.md#m2-add-branches-and-calls) | M2 |
| `loopStep : loop, state -> successor or exit`, `induct : invariant, frame, step proofs -> partial claim`, `descend : variant, decrease -> termination` | Prove entry, guard and body safety, preservation and exit. Totality also requires strict descent on every back edge. | [M3.1 to M3.4](design/DESIGN.md#m3-prove-loops-terminate) | M3 |
| `layout : P, type -> layout`, `index, field : live object, selector -> subobject`, `load : state, subobject -> value`, `store : state, subobject, value -> state` | Check lifetime, array conversion, bounds, alignment and masks. Prove read after write and disjoint preservation together. Relate blocks to sequences. | [M4.1 to M4.4](design/DESIGN.md#m4-model-arrays-and-structs) | M4 |
| `offset : pointer, displacement -> pointer`, `split, frame : regions, permissions -> evidence`, `allocate : size, heap -> outcome`, `copy, release : owned inputs, heap -> heap` | Check size multiplication, provenance, effective type and access rights. Exclude one-past reads. Handle zero length and allocation failure. Prove cleanup and frame. | [M5.1 to M5.4](design/DESIGN.md#m5-prove-heap-safety) | M5 |
| `return : A -> Cmd A`, `bind : Cmd A, (A -> Cmd B) -> Cmd B`, `respond : strategy, command, state -> response, state` | Interpret finite commands in sequence. Label visible steps, record responses and propagate failures. | [M6.1 and M6.2](design/DESIGN.md#m6-compare-observable-effects) | M6 |
| `project : run -> trace, status, state`, `match : behavior, strategy -> matching behavior and evidence` | Check refinement, both directions for equivalence and progress for ongoing protocols. | [M6.3 and M6.4](design/DESIGN.md#m6-compare-observable-effects) | M6 |
| `map : (A -> B), Cmd A -> Cmd B`, `fold : algebra, Cmd A -> B` | Derive map with bind and return. Check the algebra on returns and command continuations. Require it to respect the chosen classes. | [Richer structures](design/DESIGN.md#add-richer-structures-when-a-theorem-needs-them), [M6](design/DESIGN.md#m6-compare-observable-effects) | M6 |
| `counit : Co A -> A`, `duplicate : Co A -> Co (Co A)`, `prefix : bound, Co A -> finite observation` | Extract the current value and expose the residual structure at each position. Check both counit laws and coassociativity. Bound executable observations. | [Richer structures](design/DESIGN.md#add-richer-structures-when-a-theorem-needs-them), [M6](design/DESIGN.md#m6-compare-observable-effects) | M6 |
| `q : history -> class`, `query : class -> observation`, `update : class, event -> class` | Section 4 requires finite evidence and factorization through the quotient. Check that empty history, updates and queries agree on identified histories. | [Richer structures](design/DESIGN.md#add-richer-structures-when-a-theorem-needs-them), [M6](design/DESIGN.md#m6-compare-observable-effects) | M6 |
| `truncate : A -> local truncation of A`, `eliminate : compatible map, level proof -> map` | Enforce the local target level and all identifying paths. | [Richer structures](design/DESIGN.md#add-richer-structures-when-a-theorem-needs-them), [M6](design/DESIGN.md#m6-compare-observable-effects) | M6 |
| `signedOp : converted operands, range proof -> signed word`, `constant : expression -> value`, `_Static_assert : constant -> judgment`, `_Generic : type, cases -> expression`, `_Alignof : type -> alignment` | Check representability. Reject signed overflow and minimum divided by minus one. Type all generic arms and evaluate only the selected one. | [M7.1](design/DESIGN.md#m7-publish-the-checked-profile) | M7 |
| `checkCertificate : goal, steps -> judgment`, `replayCorpus : manifest -> receipts` | Check every premise and compare goals, assumptions and outcomes offline on a second clean build. | [M7.2 to M7.4](design/DESIGN.md#m7-publish-the-checked-profile) | M7 |

### First source law (12A, M1)

S5 checks this law for [the pinned source](profiles/carry.c).
The [M1 ledger](docs/M1.md) gives the admitted grammar, evidence,
exact arithmetic and limits. The [checked terms](proofs/m1/carry.lang)
use a pair defined by `Sigma` and the M0 `Bit` eliminator.

Use the [two fixtures](design/DESIGN.md#the-carry-proof) under the same
profile. H allows every pair of U64 words, with witness (0,0). E is
trivial. O reads the returned U64. Show that both pure functions are
defined and total. Type the comparison as C int, the alternatives
`1u` and `0u` as unsigned int and the return as U64.

For decoded inputs let `M = 2^64` and `s = a + b` in exact integers.
Define `carryBit` as the word one if `s >= M`, zero otherwise. Check
the bit lemma `x + y + c = sum + 2 * next` by cases. Compose 64 such
steps from carry zero. Prove by induction that the low k bits plus
`2^k` times the outgoing carry equal the sum of the two k-bit prefixes.
For `s < M`, the wrapped sum is at least a and `a <= M - 1 - b`.
Otherwise `s - M < a` and `a > M - 1 - b`. The subtraction is exact.
Use the proved decoding and comparison rules to check one law.

```text
carryLaw (a b : U64) :
  Path (Prod U64 U64)
    (pair (eval after a b) (eval before a b))
    (pair (carryBit a b) (carryBit a b))
```

Project both paths. Compose the first with the inverse of the second.
Abstract at one dimension over both inputs to obtain the function
path. Replay the 64-bit source proof with search disabled.

- Include zero, exact maximum and wraparound. Independently check all
  65,536 byte pairs with the promoted sum narrowed before comparison.
- Change `<` to `<=`. Rebind and replay (0,0). Results one and zero
  refute the new claim. Removing narrowing from the byte model changes
  its semantics. On (255,1) the promoted 256 fails the wrap test.
  Diagnose that conversion and check the witness separately.
- Replay old evidence against changed source, even at the same name
  and type. Reject the binding as INVALID before checking the proof.
  A solver answer or the byte comparison cannot close M1.

### Control flow and loop proofs (M2 and M3)

The [S6 ledger](docs/FLOW.md) states the admitted forms, their C11
clauses, checked constructions and refusals. Keep each test and
earlier full expression in the execution. Check a partial operation
under exactly the guards reaching it. Apply parameter conversions
before proving a direct call's precondition. Bind all earlier
definitions used by the call. The [division proof](proofs/m2/euclidean.lang)
checks the mathematical equation and remainder bound together.

An [inductive exit](proofs/m3/execution.lang) consists of a reachable
head and a false guard. The partial result covers every such exit.
For a [total claim](proofs/m3/total.lang), also check a well-founded
predecessor for each active step and produce an actual exiting run.
No rule for machine code, new surface type, memory or effects follows.

### Typed memory proofs (M4 and M5)

Use the [S7 ledger](docs/MEMORY.md) for the exact productions and
first-use rules. The same kernel checks all paths. For [automatic
objects](src/mem/layout.c) require matching target observations,
fresh identities, fixed extents and initialized reads. Keep padding
outside the field observer. Prove the selected update and all disjoint
reads in [one path](proofs/m4/update-law.lang). Bound every enabled
read of the [prefix](proofs/m4/run-law.lang) and check both endpoints
against the source bodies.

[Pointer formation](proofs/m5/pointers.lang) allows a justified
one-past value. Access requires a strict bound and a live, aligned
grant. Specialize the positive-length grants only under the caller's
stated premises. A write requires exclusive access. Keep separation
open until the contract or a fresh allocation establishes it. The
[copy proof](proofs/m5/copy-law.lang) relates all initialized words
to the original source and preserves a disjoint frame. Check the
zero path without a storage premise.

Assume the client services return according to the [wrapper contract](docs/MEMORY.md#the-wrapper-contract).
Check zero and overflow before the call. Treat a null result as a
completed failure. On success prove transfer before release, retirement
of the owned object, preservation of remaining regions and no escape.
Replay [both outcomes](docs/REPLAY.md#memory-records) independently.
These are source claims. There is no general effect or trace rule.

### Observable effects (M6)

Apply the [finite observer](docs/TRACE.md) to the exact admitted
programs. Specialize the R3 response family and finite tree to
one-bit replies. Initial inputs, service state and frame are shared.
Keep the entire visible history. Count attempted writes even on
failure. Check sequencing, return, the failure continuation and
completion before publishing a terminating protocol. No allocation
identity is generated in these productions.

Require an observation-preserving behavior map under the same
strategy. Require both directions for equivalence. The [prefix
claim](proofs/m6/emit.lang) covers two words, including both write
failures. For the silent loop require the [running invariant](proofs/m6/progress-law.lang)
on every finite prefix. This supplies no rule for productive streams.
No quotient of the strategy input, general effect primitive or new
public former is admitted.

### Selected source features and local evidence (M7)

Use the [integer and loop grammar](docs/C11.md). Type the control
and every association. Check demand separately. Check exact target
alignment and type compatibility, including distinct equal-width
ranks. Require truth of each static assertion. For every evaluated
signed operation check its operands after conversion, the local
equation and the representable result. Check the quotient even for
remainder. Use [bounded domain types](proofs/m7/types.lang) for
type codes, generic choices and alignment.

The manual and proposed [scan derivations](proofs/m7/scan-law.lang)
have one common statement. Reconstruct word, guard, loop-state and
frame evidence as local paths. Check the proof of the whole result.
A proposal is optional. Replay has zero search. Enforce the
[versioned corpus](docs/RELEASE.md#corpus-v1) with separate positive,
mutation, unsupported and limit cases. The [coverage table](docs/RELEASE.md#coverage)
states the source boundary. No correspondence to C binaries follows.

## 7. Target and instance encoding

### Executable (R5, 13A)

The kit exports eligible first-order definitions from a Wasm module.
A closed data definition alone need not have an export. The kit uses
i64 words for Nat and Flag. It erases types, indices and proof contents
but retains trap flags. Its Node runner is a sample client.

The [S9 launcher](docs/WASM.md) implements 13A for M0. It checks
the export and input format. Pin the module digest, semantics
version, export name and exact signature, argument and result schemas,
imports and resource certificate in the entry manifest. Validate before
instantiation. Forbid an implicit start or an undeclared import. Perform
the checks in section 2 before any program step.

| Value | External encoding and check |
|---|---|
| Instance | Entry identity and a versioned, length-delimited tuple in declared order. Check total size, arity and full consumption. |
| Bit and word | 0 or 1 in one byte for Bit. For U64 use eight little-endian bytes. Preserve unsigned bits across the i64 boundary. |
| Finite class | Canonical code under the pinned observer and image. Reject an unused code. |
| Result | Declared status and payload. Distinguish a modeled failure from a loader refusal. Check the output bound. |
| Type, index or proof | No payload after checking if proved irrelevant to execution. Keep any needed tag, bound, dictionary or observer. Keep proof evidence for replay. |

Reject bad lengths, tags, types and versions. Prove that erasure and
lowering preserve values, observations, bounds and freedom from traps.
Compare the evaluator, common machine and validated Wasm on identical
cases. No Wasm execution guarantee follows from a C source proof.

### Checked store (R7, R8, 5A, 6A)

Text is input. Parse, resolve and check each submitted definition.
Store immutable canonical syntax with all references replaced by target
hashes and all inferred types resolved and stored. Version the syntax
encoding, binder representation and hash algorithm. Include the full
type in the identity. Compare canonical records on a hash match and
refuse a collision. Keep names, locations and timestamps separate.

A namespace maps names to hashes. Rename touches only the binding,
in constant work with respect to caller count. A change creates a new
record and proposes a new binding. Preserve old definitions.

1. Start from one checked root. Build the new records, namespace and
   query indexes in private. Walk the full reverse dependency closure
   in dependency order. Include types, unfolded bodies, contracts,
   tests, proof dependencies and source and profile identities.
2. On an unchanged resolved type substitute new hashes and rehash
   dependents without repeating their type checks. Replay affected
   conversion obligations from saved unfolding dependencies. Refuse
   reuse if evidence is incomplete. Changing `n` from 0 to 1 must
   invalidate a proof of `n = 0` even when its type as a number stays
   fixed.
3. On a changed type, including an inferred result, require updates
   and fresh checks for every affected dependent. Repeat the type
   decision at each changed interface. Both routes require all affected
   tests, definition specifications, C contracts and proofs to pass.
4. Publish records, bindings and indexes in one transaction only if the
   starting root is still current. Readers see a complete checked root.
   Roll back a failure or conflict. After interruption reopen to a whole
   committed state. Test competing writers and readers across a commit.
5. Report the exact definition, contract, proof or type constraint at
   fault, a span and a key for details. Query by identity, type, callers,
   dependents, matching signature or failed obligation at a named root.

The portable unit is one SQLite snapshot. Temporary WAL and shared
memory may exist while open. Export one consistent read transaction,
including committed log pages. Close and verify the standalone copy
in a fresh directory. Check integrity and compare the root and queries.
The [SQLite probe](probe/CAPABILITY.md#sqlite-under-tinycc) found an
intact but stale root in a copy of the live main file alone.
[S3](docs/STORE.md) reproduces the control with checked M0 definitions.
See the [process tests](docs/VALIDATION.md#s3-2026-12-14).

### One trace for all executions (R6, 4A)

Cover every warrant-lang run including checker replay. Host tool
operations outside that machine are outside this ruling. Bind their
relevant inputs as data. A proof covers one run. A C theorem may
quantify over every input. A proved run returning OPEN proves no C
claim.

Pin the definition and machine program hashes, semantics, public input,
result, visible events and bounds. For replay bind the independent goal,
source, profile, assumptions and verdict. Specify the private inputs
and trace witness. Constrain initialization, each transition, memory
consistency, external responses, halt and result at the last live state.
Constrain padding to preserve that state. Pad to a public bound if
the live length is private. Require correspondence with Wasm.

Use a hash-based STARK with FRI first, then Ligero over the same relation.
Specify each encoding, commitment, challenge transcript, randomness,
masking, parameters and leakage. Reject mutations to program, memory,
steps, output and padding with each verifier. Require soundness and
zero-knowledge arguments against quantum adversaries, including the
challenge transform. Exclude lattice assumptions. S1 makes no security
claim.

[W10-FORM](docs/EXECUTION.md) is shared by S10
[W10FRI01](docs/STARK.md) and S11 [W11LIG01](docs/LIGERO.md).
Both permit private launch fields and public replay. The
[STARK](docs/SECURITY.md) and [Ligero](docs/LIGERO.md#quantum-hash-assumptions)
security arguments are conditional and need independent review.

## 8. Host and target

### Trust at M0

The seed is `e7ca2e3f2fd7f4744bd765928a30cee8bf174c94`.
[PIN](PIN) identifies TinyCC 0.9.28rc, mob@0fb54300, AArch64 Darwin.
The kit uses C99 for its host. The proposed source profile uses
`-std=c11` on that target and one translation unit. See the
[probes](probe/CAPABILITY.md) and [C feature ledger](design/DESIGN.md#c-feature-ledger).
A successful C compilation alone admits nothing to the profile.

1. Inventory all required source, generated inputs, licenses, tools
   and prelude by content. Include any staged reference inputs used
   in a port. Rebuild in isolation and account for binary differences.
   Run only the pinned local checker. Record the execution platform,
   checker, conversion rules, assumptions and every extra primitive
   with its mathematical justification. Check dependencies transitively.
   Reject unlisted assumptions. The kit has no such audit.
2. Pin compiler bytes, target, flags, include order, macros, transitive
   headers, preprocessed bytes and source map. Record ranks, widths,
   signedness, endianness, typedefs and alignments. Add layout evidence
   before admitting aggregates. Tie each semantic rule to a C11 clause,
   a target choice or a restriction. Suspend disputed rules. A change
   makes a new profile and requires reprocessing and rechecking.
3. Rebuild and replay the Kan and univalence examples. Check both
   endpoints in one outer `Path (Prod A A)`, inversion by filling,
   substitution, Glue and the symbolic full-adder step. Reject a wrong
   endpoint, invalid face, reversed step, stale prelude and reachable
   trap. Exhaustion must leave the obligation open. Block C import on
   false acceptance or a missing symbolic rule. Review each new rule
   before relying on it.

### Source binding and replay

At M1 add the pinned preprocessor for source claims, restricted importer,
type rules and C semantics to the trust inventory. Reprocess the frozen
closure and compare bytes. Tokens alone support only a token claim.
Reparse and consume the whole input. Reconstruct bindings, types, spans,
conversions and layouts. Reject the first unsupported feature at its
location. Check each translation to steps and obligations against the
typed syntax. Reconstruct the theorem against an independently supplied
statement or pinned digest.

Save the inputs, relative paths, dependencies, versions, typed tree,
translation witnesses, P, H, E, O, safety and termination requirements,
assumptions and witnesses, precise goal and closed terms or certificates.
A digest binds bytes. Proof search, rewrite suggestions and solvers have
no authority. Check each certificate rule locally with a stated soundness
argument and trust status. Reconstruct a proposed counterexample and run
it in the source semantics. A spurious model leaves the claim open.

Replay offline without search. Separate search and replay limits.
Record the verdict, spans, unmet obligations, replay command, proof
size, steps, peak memory and time outside the canonical theorem identity.
Recheck a second time and compare goal and assumption identities.
Use the [design verdicts](design/DESIGN.md#evidence-and-result-codes).

| Result | Condition |
|---|---|
| PROVED | Every obligation and the expected theorem replay. Only this result gives proof success. |
| REFUTED | A checked admissible witness falsifies that claim. |
| UNSUPPORTED | No active rule covers the feature. |
| OPEN | Missing proof, failed search or exhausted proof or conversion budget. |
| INVALID | Malformed evidence or a mismatched source, manifest or statement. |
| ERROR | Tool failure. Preserve diagnostics and discard the run. |

## 9. Open items

### Decisions closed in S1

These are the answers to [the single S1 dialog](docs/PLAN.md#12-questions-for-s1).
They leave section 1 of the plan intact.

| Item | Decision | Consequence |
|---|---|---|
| O1 | RULED 2026-12-14 (USER) 1A | Dedekind Path and PathP. Twisted pairs compute executions. Check mixed substitution at M0. |
| O2 | RULED 2026-12-14 (USER) 2A | Plan section 3 is the M0 to M7 ceiling for C claims. Gate C-claim admission at first milestone use; S4 checks R3 structures earlier. |
| O3 | RULED 2026-12-14 (USER) 3A | Prove bounds. Allow the loader to refuse insufficient resources before entry. |
| O4 | RULED 2026-12-14 (USER) 4A | Use one trace for all warrant-lang runs including replay. Exclude surrounding host operations. |
| O5 | RULED 2026-12-14 (USER) 5A | Deliver a portable SQLite snapshot. Permit temporary WAL and shared memory while open. |
| O6 | RULED 2026-12-14 (USER) 6A | Check definition specifications and (P,H,E,O). No separate resource annotation on every stored definition. R1 still applies. |
| O7 | RULED 2026-12-14 (USER) 7A | End C verification at M7. Machine-code correspondence at M8 is outside the plan. |
| O8 | RULED 2026-12-14 (USER) 8B | The first priced job after local tools work checks a proposed proof against a pinned claim. Keep offline replay. USER 2026-12-17 approves publication of the [terms](docs/PRICING.md) at USD 0.02 per verdict. No service, deployment or charge is authorized. |
| O9 | RULED 2026-12-14 (USER) 9A | Keep kernel functions, products and universes internal. Require R3 evidence for each exposed form. |
| O10 | RULED 2026-12-14 (USER) 10A | Pass the observer, explicit finite image and factorization proofs as a value. |
| O11 | RULED 2026-12-14 (USER) 11A | Use the two-sided action of M x M^op. Check both contexts. |
| O12 | RULED 2026-12-14 (USER) 12A | Compose checked bit and full-adder lemmas for the first carry proof. |
| O13 | RULED 2026-12-14 (USER) 13A | Start Wasm through a small launcher with a checked export and input format. |

### Evidence for O14 and O15

S4 accounts for F1 to F15 in the [derivation ledger](docs/R3.md#derivations-and-exclusions).
The scope of O14 is the set of proposed forms. No general kit form
gets a public spelling. The checked packages discharge O15 for the
three finite images in section 4. The proofs include a local set
eliminator, arbitrary permitted continuations, logical step counts
on canonical representatives and finite prefixes, and both contexts. See the [independent goals](kernel/goals/r3)
and [validation](docs/VALIDATION.md). Reopen the relevant obligation
before extending the signature, operations or observations. Ongoing
behavior still needs progress and divergence-sensitive evidence.

### Evidence for O18 and O19

M0 pins the [C11 profile](profiles/darwin-arm64-c11.json).
M1 binds the file and header closure to a typed translation and
checks the [carry proof](#first-source-law-12a-m1). Each new rule,
target or observation still needs review before use.

S3 checks typed transactions, conversion reuse, concurrency, recovery
and export on the [definition store](docs/STORE.md). The tests cover
the M0 language. S5 adds a closed [source submission](docs/STORE.md#source-claims)
with replay evidence and atomic repair of ordinary callers. S6 extends
stored claims and offline replay to [branches, calls and loops](docs/FLOW.md)
(`flow-*`). S7 adds the C11 [layout probes](memory/layout.c) and
[typed memory claims](docs/STORE.md#arrays-structs-and-regions) (`mem-*`).
S8 adds [finite effect and selected C11 claims](docs/STORE.md#finite-effects-and-selected-c11)
(`trace-*` and `c11-*`) and the pinned [corpus v1](docs/RELEASE.md#corpus-v1)
regression matrix.

### Evidence still owed

- O16. M0 checks [scalar safety and bounds](docs/SAFETY.md) and refuses
  unsupported lowering. S9 adds [checked scalar Wasm entry](docs/WASM.md),
  the machine comparison and the correspondence argument under the pinned
  host assumptions; its packet binds the exact module and external schema.
  Extend [scalar safety and bounds](docs/SAFETY.md) and
  [target correspondence](docs/WASM.md) with each new operation
  before admitting it. Recheck the host mapping on any ABI change.
- O17. M0 replaces the kit's collapsed Eq with a separately checked
  cubical kernel. It includes dependent bit elimination, the assumption
  audit and [offline replay](docs/REPLAY.md). Check each further rule
  before relying on it.
- O20. Define the trace machine and discharge the obligations of both
  proof systems. Agent tools and any paid service remain later work.

## 10. Milestones

S numbers track [language slices](docs/PLAN.md#10-slices). M numbers
track the C design. Each gate keeps earlier laws and negative controls.
Write each new law first, observe the intended refusal and keep the law
through implementation. Count all outcomes. A false acceptance blocks
release.

| Slice | C gate | Evidence required |
|---|---|---|
| S0 | Before M0 | Reproduce the arithmetic sample and kit gate. |
| S1 | Before M0 | Record rulings, specification, host probes and limits. |
| S2 | M0 | Pin the kernel and profile inputs. Check cubical computation, the adder step, replay and safety refusals. |
| S3 | Before M1 | Check the definition store, transactions, reuse, queries and standalone export. |
| S4 | Before M1 | Check R3 derivations, finite evidence and dual laws. Reject exact count on parity. |
| S5 | M1 | Replay the unsigned source proof and distinguish the three negative cases. |
| S6 | M2, M3 | Guard division, check calls, prove a loop invariant and descent. |
| S7 | M4, M5 | Check layout, array updates, copying, ownership and both allocation outcomes. |
| S8 | M6, M7 | Compare effects, then replay the supported sequential C11 corpus offline in a clean workspace. |
| S9 | Outside C gates | Validate the Wasm executable, its bounds and correspondence. |
| S10, S11 | Outside C gates | Prove the same runs with STARK and FRI, then Ligero. |
| S12 | Outside C gates | Local checks, stdio tools and the separate token study. |
| S13 | Outside C gates | Publish terms, discovery files and sponsorship metadata for the job in O8. No service is deployed. The S13 gate is open. Deployment, payment configuration and measurement require later approval. |

For [R9](docs/PLAN.md#9-agent-adoption-discovery-and-funding-r9), give
each operation one canonical form. Test round trips and idempotence
with `langc fmt`. Require spans, fixes and counts for `parsed`, `typed`
and `laws_discharged` in `langc check --json`. Provide three to five
graded Skill examples and a local TinyCC `langc mcp`. Compare tokens,
retries and correct results on the same tasks in warrant-lang,
Python and Rust.
Keep local checking available. O8 selects the priced job. S13
publishes its [terms](docs/PRICING.md), [openapi.json](openapi.json)
and [llms.txt](llms.txt) for the operation `check_proof`. Charge per
verdict. One unit is one check of one proposed proof against one
pinned claim. `PROVED`, `REFUTED`, `OPEN`, `UNSUPPORTED` and `INVALID`
are billable. A pre-entry refusal and `ERROR` are free. Payment never
changes a verdict. No service is deployed and the recipient is unset.
The S13 gate is open.
The [S12 implementation](docs/AGENT.md) accepts a proposed Warrant
declaration against the existing carry goal. It preserves the
M1 source contract, separate checker and launcher pins and both
execution protocols. The original proof is unavailable to the
replacement. A format or plain check never issues a C verdict.
See the [replay instructions](docs/REPLAY.md#agent-records) and
[measurement inputs](study/functions.tsv).

**2026-12-14, S5.** M1 covers the unsigned source fragment and
carry theorem. S4's R3 structures retain their original gates.
[Status](docs/STATUS.md) and [validation](docs/VALIDATION.md) describe
the checks. Branches, calls and loops belong to S6.

**2026-12-15, S7.** S6 added branch, call and loop proofs. S7 adds
[typed memory](docs/MEMORY.md) through M5. The M6 and M7 gates
remain open. Keep the earlier release and replay checks in S8.

**2026-12-15, S8.** S8 closes M6 ([finite observations](docs/TRACE.md))
and M7 ([selected C11](docs/C11.md) and [corpus v1](docs/RELEASE.md#corpus-v1))
with offline replay and stored `trace-*` and `c11-*` claims. Earlier
release and replay gates remain intact. S9 (Wasm target and correspondence)
and later slices remain open.

**2026-12-15, S9.** S9 adds a [checked Wasm executable](docs/WASM.md)
for the scalar fragment. The launcher rejects an invalid request or
failed reservation before entry. The execution provers and later
slices remain open.

**2026-12-16, S10.** The first execution prover checks bounded runs
including replay. It pins the checked machine, inputs, observations
and result. The second prover and later slices remain open.
