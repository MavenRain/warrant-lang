# warrant-lang plan

A warrant should tell a reader exactly which C functions a claim covers,
which assumptions it needs and how to replay it. Start with the two
[carry tests](../design/DESIGN.md#the-carry-proof). A fresh checker
must recover the claim from the source and reject a changed comparison.

**S1 update.** Only the arithmetic kit runs. [Status](STATUS.md)
and [validation](VALIDATION.md) describe it. The [S1 rulings](../SPEC.md#9-open-items)
settle section 12 and take precedence over the seed proposals below.
The S numbers track warrant-lang work. The M numbers refer to the
[C design](../design/DESIGN.md).

## 1. Requirements and fixed choices

| ID | Requirement | Source |
|---|---|---|
| R1 | Refuse to compile any program that could cause a run-time error. | USER |
| R2 | Use TinyCC as the host compiler. | USER |
| R3 | Admit only first-class finite observational quotients of cell monads and their duals as type formers. Keep a univalent cubical architecture with Glue, computational paths, local truncation, twisted intervals as the computational interval and twisted finite monoids for bidirectional observation. | USER |
| R4 | Admit only the base types and operations needed to prove Paths and PathPs of C11 programs in the design. | USER |
| R5 | Produce a Wasm executable first. | USER |
| R6 | Make every execution zero-knowledge provable with post-quantum security and no lattice assumption. | USER |
| R7 | Keep typed, resolved and checked definitions in one portable file, as in Unison. Identify them by hash. Names are metadata. Rename in constant time with respect to callers. Text is input. | USER |
| R8 | Update in one checked transaction. Reuse typing for unchanged types. Require all affected tests, contracts and proofs to pass. Give precise diagnostics and queries. | USER |
| R9 | Make scripting in the language attractive to agents. Provide tools, graded examples, discovery, prices, funding information and measurements. | USER |

**USER decisions, 2026-12-14.** The name is `warrant-lang`. Wasm is
the only target for now. Use a hash-based STARK with FRI first and
Ligero (MPC-in-the-head) second over the same execution trace.
Publish one signed-off public seed commit under `MavenRain/warrant-lang`
and enable the Sponsor button. That approval ends with the seed.

## 2. Readings for S1

These readings reflect the first eight decisions in section 12.
[SPEC.md](../SPEC.md#9-open-items) records all 13 rulings and their effects.

### 2.1 Equality and execution

R3 asks for twisted intervals as the computational interval. The
[design](../design/DESIGN.md#cubical-design) uses Dedekind dimensions
for equality and separate twisted dimensions for directed steps.
The user approved this split (1A). Give the two roles distinct
substitution rules. A directed step between states does not give
an equality of those states.

For equality, start with 0, 1, names, meet and join. Compute `Path`
and dependent `PathP` along these dimensions. Derive path inversion
by filling. For a twisted dimension use the independent pair from
purview-lang's seed plan, section 2.2.

```text
zero               = (0, 1)
one                = (1, 0)
rev (p,n)          = (n,p)
meet (p,n) (q,m)   = (meet p q, join n m)
join (p,n) (q,m)   = (join p q, meet n m)
```

Substitute the pair together. Swapping twice restores it. There is
no complement law for the coordinates. A coordinate swap gives no
permission to reverse a write. Require the separate directed rule
at each step. Specify allowed maps and face restrictions. Check
mixed substitution, endpoints, composition, transport and Glue before
relying on this split. Reject an invalid face or a reversed step.
The exact face rules and computation tests remain open at M0.

### 2.2 Other S1 readings

| Decision | Ruling and scope |
|---|---|
| 2. Minimum base | Section 3 sets the C-claim ceiling through M7. Admit each item to C claims at its first gate with a design citation; S4 checks R3 structures earlier. |
| 3. Safety | Require total programs and checked bounds. The loader may refuse insufficient resources before entry. Treat imported C as data and never execute it during checking. |
| 4. Executions | Cover all warrant-lang runs, including checker replay, with one machine trace format. Require a proof before claiming quantum soundness. |
| 5. Database | Deliver one portable SQLite snapshot. Allow a temporary write-ahead log (WAL) and shared memory while open. Include committed log pages on export. |
| 6. Contracts | Check definition specifications and the C proof contract `(P,H,E,O)`. Blockchain contracts are outside this reading. |
| 7. Scope | End at checked source claims. M8, correspondence to generated C machine code, is outside the plan. |
| 8. Agent use | After local tools work, the first priced job checks a proposed proof against a pinned claim. S13 sets the price and publishes the terms. Deployment and payment configuration remain open. |

## 3. Minimum base types and operations (R4)

Use this inventory to decide what a proof needs, then derive what can
be derived. A row can describe kernel structure, a checked definition
or data in a replay bundle. It does not grant a new primitive or a
general type former. The last column gives the first C design gate
that uses the item in C claims; S4 checks section 4 R3 structures
before M1. Require a computation rule and refusal cases for any
trusted primitive.

| Item and operation | Design section | First milestone |
|---|---|---|
| Universes, dependent functions, application, pairs and projections for proof terms and joint checks | [M0.2](../design/DESIGN.md#m0-pin-the-kernel) | M0 |
| Dimensions, faces, substitution, path abstraction and application, `Path`, `PathP`, `hcomp`, `transp` and inversion by filling | [Cubical design](../design/DESIGN.md#cubical-design), M0.2 | M0 |
| Equivalences, Glue and univalence | [Cubical design](../design/DESIGN.md#cubical-design), M0.2 | M0 |
| Directed steps and their boundaries. Check allowed dimension maps. | [Cubical design](../design/DESIGN.md#cubical-design), M0 exit evidence | M0 |
| A bit with two constructors, case analysis, words, full-adder sum and carry | [M0.2 and M0.3](../design/DESIGN.md#m0-pin-the-kernel) | M0 |
| Profile, rule and prelude identities, assumption list, expected goal, replay limits and result codes | [M0.1 and M0.4](../design/DESIGN.md#m0-pin-the-kernel), [Evidence](../design/DESIGN.md#evidence-and-result-codes) | M0 |
| Frozen includes, tokens, spans, names, typed expressions and bindings. Reprocess, resolve and compare. | [Source to theorem](../design/DESIGN.md#from-source-to-theorem), [M1.1](../design/DESIGN.md#m1-prove-unsigned-functions) | M1 |
| Mathematical integers, width and decoding, `U64`, literals, promotions, casts, modular add and subtract, comparisons, conditional choice, truth and return conversion | [M1.2](../design/DESIGN.md#m1-prove-unsigned-functions), [Carry proof](../design/DESIGN.md#the-carry-proof) | M1 |
| Definedness, pure total evaluation, input witness, observer, paired return path and function path | [Proof contract](../design/DESIGN.md#the-proof-contract), [Declarations](../design/DESIGN.md#what-each-declaration-means), M1.3 and M1.4 | M1 |
| Local state, initialization, guarded branches, short circuit, assignment, return, sequenced calls and contracts. Check unsigned division, remainder and shifts. | [M2.1 to M2.4](../design/DESIGN.md#m2-add-branches-and-calls) | M2 |
| Loop steps, induction, invariant, frame, exit condition and well-founded descent for totality | [M3.1 to M3.4](../design/DESIGN.md#m3-prove-loops-terminate) | M3 |
| Fixed local arrays, structs, layouts, live objects, masks, bounded indexing, fields, reads, writes and disjoint update laws | [M4.1 to M4.4](../design/DESIGN.md#m4-model-arrays-and-structs) | M4 |
| Null, allocation identities, offsets, regions, ownership, read sharing, separation and framing. Allocate, copy, release and handle failure. | [M5.1 to M5.4](../design/DESIGN.md#m5-prove-heap-safety) | M5 |
| Finite commands, return, bind, responses, environment strategies, failure, traces, observable state, refinement and progress | [M6.1 to M6.4](../design/DESIGN.md#m6-compare-observable-effects) | M6 |
| History classes and dual observations when justified. Factor updates and queries through a finite observer. | [Richer structures](../design/DESIGN.md#add-richer-structures-when-a-theorem-needs-them), [M6](../design/DESIGN.md#m6-compare-observable-effects) | M6 |
| Local truncation where a proof needs irrelevance, checking the target level and identifying paths | [Richer structures](../design/DESIGN.md#add-richer-structures-when-a-theorem-needs-them), [M6](../design/DESIGN.md#m6-compare-observable-effects) | M6 |
| Limited signed words with range proofs, constant expressions, `_Static_assert`, restricted `_Generic`, `_Alignof`, checked certificates and corpus replay | [M7.1 to M7.4](../design/DESIGN.md#m7-publish-the-checked-profile) | M7 |

Use the [feature ledger](../design/DESIGN.md#c-feature-ledger) to
refuse syntax outside the active profile at its first unsupported
span. Pin the header closure, options, target choices, compiler and
preprocessed bytes. A source claim requires reprocessing. Tokens alone
support only a claim about those tokens. Check the typed tree, each
translation rule and the reconstructed statement independently.

## 4. Type formers (R3)

The [S1 inventory](../SPEC.md#3-type-formers) records the gaps.
Keep the checker's functions, pairs and universes internal as proof
structure (9A). At the surface, require a derivation through
the allowed formers or leave the form open. For example, a finite
signature alone cannot justify a quotient of all integer values.
The [kit catalogue](../formers/FORMERS.md) grants no exceptions.

Start with a cell signature for commands and a free monad for finite
syntax. Check the unit and associativity laws of return and bind.
Try a cocell signature with a cofree comonad for responses. Check
counit and coassociativity, productivity of observations and a finite
bound for each executable query. Begin with finite prefixes. A claim
about an ongoing process needs a separate progress argument.

Pass the signature, observer, finite image and its evidence together
as a first-class value. For each quotient require a bound and an
encoding of the reachable classes. Prove that related inputs stay
related under every operation and that every permitted observation
factors through the class map. Check the dual laws too. A proposed
set quotient has representatives, paths for related representatives
and local set truncation. Elimination must respect all three. Use
propositional truncation only where the particular witness may be
hidden. Keep paths elsewhere. Transport with Glue needs an equivalence
and separate proofs that the relevant operations commute with it.

For a finite monoid `M`, use `Tw M = M x M^op` (11A). A pair supplies a
prefix and a suffix around the history summary `x`.

```text
(a,b) * (c,d) = (a*c,d*b)
(a,b) . x     = a*x*b
x ~ y         iff o(a*x*b) = o(a*y*b) for all a,b in M
```

Check the identity, composition and reversal laws. Swapping factors
reverses products. Require the history summary to preserve composition.
For example, parity of the event count survives adding the same prefix
and suffix. A query for the exact count distinguishes zero events from
two. Reject that observer on the parity quotient. Never infer equality
of full logs from equality under a smaller observer.

## 5. Safety (R1)

### warrant-lang programs

Require termination, exhaustive cases, initialized reads and a proof
of every arithmetic, memory and conversion precondition. Make ordinary
failure a value that callers must handle. Refuse a reachable trap or
an unproved bound. A proof hole, unchecked axiom or exhausted conversion
budget cannot authorize code generation.

Check bounds for steps, stack, allocation, addresses, input decoding and
output space through lowering and Wasm emission. Use checked entry
arguments. Refuse entry if the checked bound cannot be met (3A).
No accepted run may depend on a trap for control flow. Today the kit
can accept `addPrice` and trap when adding one to the largest word.

### C programs under proof

A C loop can be the subject of a partial claim even if its termination
is unknown. The warrant-lang checker itself must finish. Fix the
[proof contract](../design/DESIGN.md#the-proof-contract) for each claim.
`P` is the C profile, `H` the admissible inputs and states, `E` the
environment and `O` the observations. Require a witness for `H` and
evidence of progress or an admitted execution. Check every permitted
order of evaluation or refuse the expression.

Distinguish safety, partial correctness and total correctness. For
refinement, prove safety on both sides and match every observed
implementation behavior to one allowed by the specification under
the same environment. Equivalence needs both inclusions. Only expose
a pure result function after proving definedness, purity, determinism
and termination. Use `PathP` when the result type varies along a path.
Mutual refinement alone supplies no path between representations.

For the [carry proof](../design/DESIGN.md#the-carry-proof), let
`carryBit a b` be one exactly when the mathematical sum reaches
`2^64`, and zero otherwise. For arbitrary `a,b : U64`, check a single
law after deriving both total evaluators.

```text
Path (Prod U64 U64)
  (pair (eval after a b) (eval before a b))
  (pair (carryBit a b) (carryBit a b))
```

Project, invert the second path, compose and abstract over both inputs.
Replay with search disabled. Replacing `<` by `<=` must yield a
checked counterexample at `(0,0)`. Replaying the old proof against a
changed file must give a different diagnostic. An exhaustive narrowed
8-bit comparison is a useful cross-check. The 64-bit proof remains
mandatory.

## 6. Database and transactions (R7, R8)

Text is a submission format. Parse, resolve and check each new definition
once. Replace each reference by its target hash. Store the canonical
syntax tree and the complete resolved type, including inferred parts.
Version the encoding, binder representation and hash scheme. Keep names,
source locations and time outside the identity. Compare the full record
on a hash match and refuse any disagreement.

A namespace maps names to hashes. Renaming changes only a binding and
takes constant work in the number of callers. Changing a function creates
an immutable record and proposes a new binding. Old records stay intact.

1. Start from one checked root. Build the candidate namespace, records
   and query indexes in private. Walk the full reverse dependency graph
   in dependency order, including contracts and proof dependencies.
2. For an unchanged resolved type, substitute the new reference hashes
   and rehash affected dependents without repeating their type checks.
   Keep evidence of which bodies were unfolded during conversion.
   Replay the affected conversion obligations. For example, if `n`
   changes from 0 to 1 at the same type, a proof by reflexivity that
   `n = 0` must stop the transaction. Refuse reuse if the evidence
   is insufficient.
3. If a type changes, including a change to an inferred result, require
   every affected dependent to be updated and checked. Apply the same
   decision at each dependent whose own resolved type changes.
4. Both routes require every affected test, specification contract and
   proof to pass. For C claims also bind the source, profile, assumptions,
   observer and expected statement. A changed body with the same signature
   invalidates the old source binding.
5. Publish all changes atomically only if the starting root is still
   current. A conflict, interruption or failed obligation leaves the
   old checked state available. Test readers during a write, competing
   writers, failed proofs, termination mid-update and recovery on reopen.

Proposed commands are `langc add`, `update`, `rename` and `query`.
Identify the exact definition, contract, proof or type constraint at
fault, with a span and a key for details. Let an agent fetch the type,
callers, dependents, matching signatures and failed obligation without
reading the source again.

The [SQLite 3.54.1 probe](../probe/CAPABILITY.md#sqlite-under-tinycc)
used TinyCC `-std=c11` and the five compile flags recorded there. A
copy of the main file missed a commit in the WAL. A standalone backup
kept it.
Repeat with checked definitions at S3. Reopen the snapshot alone in
a fresh directory and compare the complete root and queries. Temporary
WAL and shared memory files are allowed while open (5A).

## 7. Targets (R2, R5)

TinyCC builds the host tools. The kit uses C99. The proposed
[profile for C under proof](../design/DESIGN.md#c-dialect-and-target)
uses TinyCC `-std=c11` on AArch64 Darwin with one translation unit,
frozen headers and an explicit list of supported features.

**Wasm only for now (USER).** The kit emits modules with callable
exports. Use a small launcher with a checked export and input format
(13A). [S9](WASM.md) pins the encoding, resource limits and refusal
behavior for the scalar fragment on the Darwin host.
Compare the evaluator, the common machine and a validated executable
on the same cases. Show that lowering and emission preserve results,
resource bounds and freedom from traps. Node runs the sample module.

The other offered targets were C11 in the proved TinyCC profile, a JS
ES module and EVM verifier bytecode. The user selected none of them.
A theorem about C source gives no guarantee about machine code emitted
by a C compiler. That question belongs to M8.

## 8. Execution proofs (R6)

A C theorem can quantify over all inputs. An execution proof covers
one run of warrant-lang, including a run of the replay checker. Bind
the definition hash, machine program and semantics version, public
inputs, result, external observations and bounds. For replay also bind
the expected theorem, source and profile identities and the verdict.
A proof that replay returned `OPEN` gives no proof of the C claim.

Use one trace for both provers. Require an initial state, valid steps,
consistent memory reads and writes, a halt, constrained padding and a
result tied to the last live state. Prove the existence of the private
inputs and trace. Define the public and private fields explicitly.
Bound and pad length when the actual step count is private. The Wasm
claim needs the correspondence argument in section 7.

1. **S10, USER first choice.** Build a hash-based STARK with FRI.
   Specify the field, constraints, hash commitments, low-degree test,
   transcript, challenges, masking, randomness and parameters.
2. **S11, USER second choice.** Express the same relation for Ligero
   (MPC-in-the-head). Reuse the statement and trace fixtures. Document
   each protocol's encoding and assumptions separately.

Test changes to the program, memory, steps, public result and padding
with both verifiers. Require explicit soundness and zero-knowledge
arguments for a quantum adversary, including the challenge transform,
opened values and leakage from public data. Exclude lattice assumptions.
Passing tests cannot establish those properties. Neither S0 nor S1 has a
prover, verifier or security claim.

S10 and S11 implement [one bounded relation](EXECUTION.md).
[STARK](STARK.md) and [Ligero](LIGERO.md) prove the same public
statements. Review the [STARK assumptions](SECURITY.md) and
[Ligero assumptions](LIGERO.md#quantum-hash-assumptions) separately.
Public replay requires local checking.

## 9. Agent adoption, discovery and funding (R9)

Start with a concrete job. Given a pinned C source digest, profile and
carry claim, check a proposed proof against that claim and explain the
first unmet obligation. Keep local offline replay of warrants.

S12 provides this job [locally](AGENT.md#carry-pins). Use the
[Skill](../SKILL.md), [stdio tools](AGENT.md#local-mcp) and
[measurement procedure](../study/README.md). S13 publishes the terms
and discovery files named below. Deployment, payment configuration
and measurement remain outside this release.

- Give each operation one canonical form. Check `langc fmt` for
  idempotence and round trips. Have `langc check --json` report spans,
  fix hints and counts for `parsed`, `typed` and `laws_discharged`.
- Write `SKILL.md` with name and description frontmatter and three to
  five graded examples. Keep the README use table and agent guide
  current. Compare tokens, retries and correct results for the same
  tasks in warrant-lang, Python and Rust with a named tokenizer.
- Write `langc mcp` in TinyCC-compatible C. Expose proof checking
  against a pinned claim, local replay, explanation and lookup. Prepare
  an entry for public MCP registries, publish the Skill, and describe
  any HTTP interface in OpenAPI.
  S13 keeps the Skill at `SKILL.md` and describes `check_proof` in
  [openapi.json](../openapi.json). The registry entry is not approved.
- For the first priced job, check a proposed proof against a pinned
  claim (USER 8B). Keep local replay. State the x402 unit, amount
  and terms in discovery data and in the HTTP 402 response. Consider
  USD 0.01 to 0.20 per use, with heavier work quoted separately.
  USER 2026-12-17 sets USD 0.02 per verdict. That is 20000 base units
  of USDC (6 decimals) on Base mainnet, network `eip155:8453`. The
  [terms](PRICING.md) give the unit, the billable verdicts and the
  free cases. The recipient is set at deployment. No 402 response
  exists before a deployment.
- Keep human sponsorship primary. Prepare `.github/FUNDING.yml` and
  `funding.json`. On a project site provide `llms.txt` and, where
  useful, `.well-known/ai-donate.json` with purpose and terms. Track
  requests, completed checks, repeat use, payment counts and costs
  without collecting private source or witnesses. Review the results
  before proposing an escrow milestone on AgentFund or a similar service.
  S13 provides [FUNDING.yml](../.github/FUNDING.yml),
  [funding.json](../funding.json), [llms.txt](../llms.txt) and
  [ai-donate.json](../.well-known/ai-donate.json). GitHub Sponsors is
  the primary channel. There is no wallet and no other channel. No
  tracking, campaign or escrow is approved.

This checkout keeps the Sponsors link from S0. No service, registry
listing, price, charge or campaign is live in S0 or S1.

S13 publishes terms only (USER 2026-12-17). One billable unit is one
check of one proposed proof against one pinned claim. `PROVED`,
`REFUTED`, `OPEN`, `UNSUPPORTED` and `INVALID` are billable. A
pre-entry refusal and `ERROR` are free. A retry with the same request
id is charged once. An unwanted verdict gets no refund. Payment never
changes a verdict. No service is deployed and nothing is charged.
Local offline replay stays available and free. The S13 gate is open.
A registry entry, deployment, payment configuration, any charge or
live test, a campaign or escrow, and traffic or cost data each need
their own approval.

## 10. Slices

For each slice record its inputs, accepted cases, refusals and open
obligations. Run the local gate and update the status and validation
records. Write laws before behavior and see the expected refusal first.
Combine related checks under one outer `Path` when their assumptions
match. Preserve every assertion. Keep independent proofs separate.

| Slice | Work | Evidence needed to finish |
|---|---|---|
| S0 | Seed kit, design and plan | Reproduce the sample and the full kit gate. |
| S1 | Rulings, specification and host probes | Record section 12 decisions, probe results, unsupported features and their consequences. |
| S2 | Cubical kernel, target C profile and unsafe-program refusal (M0) | Pin kernel and C profile inputs, rebuild, replay path endpoints, Glue, univalence and a symbolic full-adder step. Refuse invalid faces, reversed directed edges, stale evidence and reachable traps. |
| S3 | Codebase database and transactions | Exercise rename, the same-type route, inferred type changes, proof invalidation, rollback, readers and portable reopen. |
| S4 | Cell monads, duals, finite observational quotients and twisted finite monoids | Check laws, finite bounds and both contexts. Reject the exact-count query on parity. |
| S5 | Source binding, importer, unsigned functions and carry warrant (M1) | Replay the source-bound 64-bit theorem offline against the pinned C profile. Check 65,536 narrowed 8-bit pairs and distinguish the mutant, missing narrowing and stale source. |
| S6 | Branches and calls (M2), loops (M3) | Check guarded division and loop induction. Expose an early division and a missing descent step. |
| S7 | Arrays and structs (M4), heap (M5) | Check read after write, disjoint frames, copying and both allocation outcomes. Refuse invalid reads and double release. |
| S8 | Effects, traces and refinement (M6), checked profile and corpus (M7) | Distinguish reordered events and failures. Replay offline in another clean checkout and compare theorems and assumptions. |
| S9 | Wasm executable | Check entry behavior, agreement with the machine and resource bounds. |
| S10 | STARK with FRI | Check traces including replay, reject mutations and review the security arguments. |
| S11 | Ligero | Check the same statements and traces with the second prover and review its arguments. |
| S12 | Formatter, JSON checks, Skill, TinyCC MCP server and token study | Reproduce examples, counts, tool calls and the Python and Rust comparison. |
| S13 | Discovery, pricing, funding and one paid endpoint | Verify published metadata, 402 terms, proof check and traffic measurements after approval. S13 publishes the terms, discovery files and funding metadata. No endpoint is deployed. The gate is open. |

## 11. Risks and release checks

| Risk | Check and response |
|---|---|
| A false endpoint checks or a twist reverses an execution | Stop before C import. Isolate the reduction or face rule and require a negative regression. |
| An encoding exceeds R3 or loses observations | Demand the derivation and the factorization law. Leave the feature open if either is missing. |
| An empty input set or impossible environment makes the proof vacuous | Require an admissible witness and progress. Replay a case the observer must distinguish. |
| Source, prelude, layout or profile changes | Bind all inputs to the bundle. Swap a same-signature definition and require rejection. Suspend disputed rules. |
| Reuse hides a failed conversion or storage exposes a partial edit | Change an unfolded constant, interrupt publication and reopen. Compare the complete root and indexes. |
| A proof or execution runs past a bound | Record steps, peak memory and time. Refuse unsafe programs. Return `OPEN` on proof budget exhaustion. |
| A trace reveals secrets or proves the wrong machine | Review public data, padding, simulation, soundness and target correspondence before making a claim. |

Use the [design verdicts](../design/DESIGN.md#evidence-and-result-codes)
for C claims. Only `PROVED` succeeds. Require a checked witness for
`REFUTED`. Keep unsupported syntax (`UNSUPPORTED`), missing evidence
(`OPEN`), inconsistent bundles (`INVALID`) and tool failures (`ERROR`)
distinct. A solver may suggest a term or certificate. Replay it locally
against an independently supplied goal without search. A false acceptance
blocks release. Publish the supported profile and unresolved cases.

## 12. Questions for S1

These are the original questions. The user selected A except for
8B on 2026-12-14. See [the consequences](../SPEC.md#9-open-items).

| # | Decision | A | B |
|---|---|---|---|
| 1 | Where should twisted intervals compute? | Use Dedekind equality for `Path` and `PathP` and twisted directed pairs for executions, as in 2.1. | Use twisted dimensions for equality too and require new face and computation rules before M0. |
| 2 | How should the minimum base be admitted? | Use section 3 as the M0 to M7 ceiling and admit items at their first gate. | Approve only the M0 and M1 rows now and review each later group separately. |
| 3 | How should total programs secure resources before they run? | Require a checked bound and allow the loader to refuse insufficient resources before entry. | Require a fixed resource reservation at compile time. |
| 4 | Which runs should the common proof trace cover? | All warrant-lang runs including checker replay. | Also cover the surrounding host tool operations, with an explicit model of their inputs. |
| 5 | What must be a single file? | A portable SQLite snapshot. Allow temporary WAL and shared memory while open. | Require one file even during updates and test a different storage strategy if needed. |
| 6 | What does a contract cover? | Definition specifications and the proof contract `(P,H,E,O)`. | Also require explicit resource contracts for every stored definition. |
| 7 | Where should C verification end? | End at M7, with M8 outside this plan. | Commission a separate M8 plan after M7. |
| 8 | Which job should the first priced service offer after local tools work? | Replay a submitted warrant. | Check a proposed proof against a pinned claim. |
| 9 | How should proof structure fit R3? | Keep kernel functions, products and universes internal and justify each exposed form through R3. | Require an encoding through R3 even for that internal structure before extending the kit. |
| 10 | How should a quotient supply finite evidence? | Pass an observer with an explicit finite image and factorization proofs. | Pass a verified finite enumeration of reachable classes and derive the image. |
| 11 | How should bidirectional observation work? | Use the two-sided action of `M x M^op` in section 4. | Require separate forward and backward actions with a checked compatibility law. |
| 12 | Which encoding should the first carry proof use? | Compose checked bit and full-adder lemmas. | Use proved modular arithmetic normalization. |
| 13 | How should a Wasm executable start? | Use a small launcher with a checked export and input format. | Use a WASI command entry with a pinned interface. |

## 13. Sources

- The user request and four answers of 2026-12-14 supply section 1.
  Section 2 reflects the rulings. Section 12 preserves the options.
- [Proving paths of C programs](../design/DESIGN.md#proving-paths-of-c-programs),
  revision 1, supplies the proof contract, M0 to M7 gates and
  [technical references](../design/DESIGN.md#technical-references).
  Its external examples and solver results are background. The kit
  gate does not run those checks.
- The [purview-lang seed plan](https://github.com/MavenRain/purview-lang/blob/a3988180d451502c5bbe33b0b31c6570b6569b86/docs/PLAN.md)
  gives the pair construction in section 2.2 and proposes the
  two-sided monoid action in section 2.3. Recheck both proposals
  here before adoption.
- The [SQLite 3.54.1 probe](../probe/CAPABILITY.md#sqlite-under-tinycc)
  records the verified `sqlite3.c` and `sqlite3.h` SHA-256 hashes and
  the five TinyCC `-std=c11` compile flags used for the storage check.
- The [TinyCC Wasm kit](host/README.md) from `lang-template` supplies
  the sample. See the [tool versions](../PIN) and
  [validation results](VALIDATION.md).
