# warrant-lang domain design

> Paste the domain design below the line, verbatim. Do not edit it.

This file is the only source of the core types and the core operations of
warrant-lang. `SPEC.md` sections 5 and 6 cite its sections. Do not add a core
type or a core operation that this file does not give.

When the design changes, paste the new version. Then record the change as an
open item in `SPEC.md` section 9.

---
# Proving paths of C programs

**Engineering plan · M0 through M7 · Revision 1 · 14 December 2026**

A Dedekind cubical language for checking claims about C source accepted by a pinned TinyCC toolchain.

> **Build the first proof before expanding the language.** Start with two real carry tests from Errand and Purview. Require a clean checker to recover the theorem from the C files, reject a one-character mistake and explain which assumptions it used.

### What the team will deliver

1. **Import** a documented subset of sequential C with explicit types, execution rules and machine assumptions.
2. **Prove** definedness and the requested property under stated preconditions, using checked paths for equality.
3. **Replay** each accepted claim from its inputs with proof search switched off. Report unsupported constructs, open obligations and counterexamples separately.

The release ends at the source level. Machine-code correspondence belongs to M8. The milestone names, interfaces, policies and budgets below are proposals. The [evidence register](#evidence-and-references) distinguishes local observations from planned work.

**Jump to** · [Roadmap](#roadmap-and-reading-guide) · [First theorem](#the-carry-proof) · [Effort estimates](#work-packages-and-estimates) · [First work queue](#first-work-queue)

## Roadmap and reading guide

**Use the milestones as gates.** Each one must retain earlier theorems, explain any new trusted assumption and pass its own negative tests. Work on test data can overlap. A dependent claim waits for its prerequisites.

| Gate | Capability added | Demonstration required to close |
| --- | --- | --- |
| [M0](#m0-pin-the-kernel) | Reproducible Dedekind kernel | Check path inversion and refuse a reversed directed edge. |
| [M1](#m1-prove-unsigned-functions) | Pure unsigned C | Prove the two carry predicates agree for all inputs. |
| [M2](#m2-add-branches-and-calls) | Locals, branches and calls | Prove a guarded division and identify its broken guard. |
| [M3](#m3-prove-loops-terminate) | Inductive invariants and variants | Prove a modular sum for every admitted length. |
| [M4](#m4-model-arrays-and-structs) | Bounded storage and layout | Relate a block of words to a mathematical sequence. |
| [M5](#m5-prove-heap-safety) | Pointers, allocation and ownership | Copy a buffer and preserve its source and the frame. |
| [M6](#m6-compare-observable-effects) | Effects, traces and refinement | Distinguish equal returns with different event orders. |
| [M7](#m7-publish-the-checked-profile) | Selected C11 features and automation | Replay a versioned corpus without solvers or network access. |

### How to use this plan

- **Start a build** with the [first work queue](#first-work-queue), [target profile](#c-dialect-and-target) and [language design](#the-proof-language).
- **Review a theorem** against the [proof contract](#the-proof-contract), [carry example](#the-carry-proof) and [replay rules](#proof-search-and-replay).
- **Plan a release** using the [feature ledger](#c-feature-ledger), [acceptance suite](#regression-and-release-gates) and [work estimates](#work-packages-and-estimates).

> **First decision point** · Fund M0 and M1 together. Continue to a broader C front end once source binding, proof checking and the negative control all work end to end.

## The proof contract

**A path identifies specified meanings.** A C execution follows directed steps. Equality of the resulting observations is a separate theorem. A path between two syntax trees would usually answer the wrong question.

### State the claim before proving it

Let `P` fix the C profile, `H` the allowed inputs and starting states, `E` the environment contract and `O` the observation function. Each theorem names all four. For a pure function, the state and environment can be trivial.

| Claim | What the checker must establish |
| --- | --- |
| `Safe(f)` | From every state satisfying H, no permitted execution reaches undefined behavior or an unmodeled operation. |
| `Partial(f,Q)` | Safety holds and each terminating run satisfies postcondition Q. Divergence remains possible. |
| `Total(f,Q)` | Partial correctness holds and every permitted run terminates under the named environment assumptions. |
| `Refines(f,g)` | Both sides meet their safety obligations. Every observable behavior of implementation f is allowed by specification g for the same input and environment. |
| `Equivalent(f,g)` | Both refinements hold. For deterministic total functions, give a path between their observed result functions. |

### Prevent vacuous or overly strong conclusions

Require an admissible input witness for each published example. Establish that the semantics admits executions or has progress under its assumptions. An impossible branch can be discharged as unreachable only with evidence. Empty behavior sets cannot silently make a proof succeed.

Record returns, relevant final memory and externally visible events. Where divergence is in scope, distinguish termination, silent divergence and infinite visible behavior. Preserve every permitted evaluation order or reject the expression. A single favorable schedule cannot establish universal safety.

> **Review question** · Could a caller tell these functions apart by looking at something the observation function hides? If so, narrow the claim on its face or strengthen the observer and prove it again.

## C dialect and target

**Freeze one deployment profile.** Use TinyCC's C11 mode on AArch64 Darwin for the first release. Track the supported subset independently of compiler acceptance. The [TinyCC manual](https://github.com/TinyCC/tinycc/blob/mob/tcc-doc.texi#L632-L662) describes individual features and extensions.

### Baseline observed locally

| Property | Observation or proposed policy |
| --- | --- |
| Compiler | `0.9.28rc 2026-09-04 mob@0fb54300`, AArch64 Darwin |
| Mode probes | Default, `-std=c17` and `-std=c23` reported `199901L`. Both `-std=c11` and `-std=gnu11` reported `201112L`. |
| Initial widths | Compile-time checks accepted eight-byte `uint64_t` and eight-byte pointers. The preprocessor expanded `UINT64_MAX` to `18446744073709551615ULL`. |
| Admission | Use `-std=c11`, one translation unit, a pinned header set and explicit feature rules. Refuse unknown extensions even if TinyCC compiles them. |

### What M0 must capture

1. Record compiler and header hashes, include search order, target triple, flags, macro definitions and the exact preprocessed bytes. Capture the full dependency closure of any allowed include.
2. Probe `CHAR_BIT`, integer ranks, signedness of plain `char`, widths, endianness, alignments and typedefs. Add layout probes before admitting aggregates. Record each implementation-defined choice separately.
3. Associate each rule with a clause of the [C11 committee draft N1570](https://www.open-std.org/jtc1/sc22/wg14/www/docs/n1570.pdf), a documented target choice or an explicit restriction. Reject any case for which these disagree until the discrepancy is resolved.

> **Change policy** · A new compiler, header, target choice or semantic rule produces a new profile identity. Reprocess affected inputs, recheck proofs and publish the changed coverage before carrying claims forward.

## From source to theorem

**Bind the proof to the exact program.** A path about a handwritten model is useful evidence about the model. The release claim also needs a checked connection from the submitted C to that model.

### Four boundaries to review

| Boundary | Produced artifact | Required check |
| --- | --- | --- |
| C files to tokens | Files, include closure, options, preprocessed stream and source map | Rerun the pinned preprocessor and compare bytes for a source claim. Replay from tokens alone warrants a token-level claim. |
| Tokens to typed C | Parsed tree with bindings, promotions, conversions, spans and layouts | Reparse inside the trusted importer. Reject unknown constructs, implicit assumptions and unconsumed tokens. |
| Typed C to semantics | Explicit steps, control flow, memory actions and verification conditions | Define the meaning on typed syntax. Check a translation witness or prove each lowering rule preserves it. |
| Semantics to theorem | A closed proof term and its exact statement | Reconstruct the goal independently. Check the proof against that goal, the active profile and the allowed assumptions. |

### Trusted components

The first release trusts the pinned preprocessor for original-source claims, the restricted importer and type rules, the definitions of C behavior, the cubical checker and its execution platform. Maintain an explicit list of any extra trusted primitives and their mathematical justification. A digest detects changed inputs. It cannot establish the correctness of a parser or a theorem.

Proof search, invariant suggestions, optimizing rewrites and external solvers may propose evidence. Each proposal must elaborate to a checked term or pass a certificate checker with an explicit soundness argument and trust status. Require a checked link from the verification conditions back to the source theorem.

> **Critical test** · Replace the source with a different valid function while preserving the exported name and type. Replay must refuse the stale bundle even when the old proof remains well typed.

## Cubical design

**Keep computation and equality separate.** A write to memory has a direction. Two implementations can still determine the same observable function. The kernel must preserve both facts.

### Reuse the part that exists

Purview's S2 kernel uses Dedekind equality dimensions generated by 0, 1, names, meet and join. It computes with `Path`, `PathP`, `hcomp` and `transp`. Path inversion is derived by filling. Directed twisted dimensions have separate rules. The [local evidence](#evidence-and-references) covers specific checks and describes remaining metatheory.

- Use **paths** for equalities of values and total functions. A pointwise proof gives a function path by applying each pointwise path at the same interval variable.
- Use **directed transitions** for executions. Begin with a checked step relation. Admit a diagram of commuting steps only after proving its boundary and independence conditions.
- Use **Glue and univalence** to transport across proven representation equivalences. Separately prove that reads, writes and observations commute with the representation map.

### Add richer structures when a theorem needs them

Model finite command syntax and sequencing with a cell monad. A cocell signature and its cofree comonad can describe ongoing responses. General signatures and productive duals are future work in the observed kernel. Start with explicit syntax, relational semantics and finite prefixes. Require a productivity or coinduction argument before claiming infinite behavior.

A finite observational quotient is useful when all future observers factor through it. For a stream whose only query is parity, two histories with the same parity remain indistinguishable after each common suffix. Prove that the empty history, each update and each observation respect the quotient. Adding an exact-count query invalidates this shortcut.

> **Design rule** · Apply truncation locally when the theorem needs proof irrelevance. Mutual refinement alone does not construct a cubical path between arbitrary representations of behavior sets.

## The proof language

**Keep C as the input language.** Write specifications, definitions and proofs in a separate, total cubical language. A proof file imports C symbols by name and type. Importing a symbol never executes its C implementation during type checking.

### An example of the proposed surface

The following sketch shows the intended user experience. The names and syntax are provisional. The [carry proof](#the-carry-proof) spells out the central lemma.

```text
profile darwin-arm64-c11
import "carry.c" exposing (after, before)

def carryBit (a b : U64) : U64 =
  if toInt a + toInt b >= 2^64 then 1 else 0

claim carryEquivalent :
  Path (U64 -> U64 -> U64) (total after) (total before)
proof
  require pureAndTotal after
  require pureAndTotal before
  exact functionPath2 (joinProjections carryLaw)
```

### What each declaration means

- **Profile and import** resolve to immutable dependencies. A mismatch in parameter type, return type, target or definition invalidates dependent claims.
- **Definitions** use pure total computation. Mathematical integers and C words have distinct types. Conversions and truncations are explicit. The implementation may encode unbounded values by inductive structures.
- **Claims** elaborate into types. Here `pureAndTotal` establishes definedness, absence of side effects, determinism and termination so `total` can expose a function. The two `require` lines generate goals. They cannot introduce axioms.
- **Proofs** elaborate to kernel terms. `joinProjections` constructs pointwise equality from a common result. `functionPath2` abstracts over both arguments. Prove these library combinators once. Holes keep the declaration open.

At M2 add contracts for calls. At M3 attach invariants to loops using file identity and a checked syntax location. At M5 add region predicates. At M6 require an explicit observer for effectful claims.

## M0. Pin the kernel

**Outcome** · A fresh checkout reproduces the proof boundary, recognized C profile and expected refusals. Start from the recorded Purview worktree, including staged files.

### Build in order

1. **M0.1 · Freeze inputs.** Inventory tracked, staged and required generated files. Record exact content hashes, build inputs, compiler identity, licenses and prelude. Rebuild in an isolated directory. Explain any difference between the observed and rebuilt binaries.
2. **M0.2 · Establish kernel laws.** Port the smallest supported surface for dependent functions, products, words, paths, transport, composition and universes. Check path endpoints together in one outer `Path (Prod A A)`. Check inversion by filling, mixed substitutions, invalid faces and the univalence examples.
3. **M0.3 · Test expressive power.** Represent a bit as a two-constructor type and check a full-adder truth table. Prove a symbolic carry step with an explicit case split. Record missing recursors, reflection rules or conversion limits before committing to a word encoding.
4. **M0.4 · Define replay.** Specify the profile manifest, result vocabulary and rule inventory. Pin the test runner to the new local checker and verify it rejects stale inputs and exhausted conversion budgets.

### Exit evidence

| Accept | Refuse or leave open |
| --- | --- |
| `kan.lang`, `univalence.lang`, product endpoints and the full-adder cases replay after a clean rebuild. | Reversing a directed edge, mismatching a path endpoint or substituting an invalid face fails for the expected reason. |
| A second run reproduces theorem identities and reports all trusted dependencies. | A changed prelude invalidates replay. Exhaustion returns an explicit unknown result. |

> **Stop condition** · Resolve any accepted false endpoint before importing C. If the symbolic step needs a new kernel rule, isolate that rule, specify its computation laws and review its trust cost first.

## M1. Prove unsigned functions

**Depends on M0** · Turn two small C definitions into a theorem over every pair of 64-bit inputs. This milestone establishes the complete route from source bytes to proof replay.

### Build in order

1. **M1.1 · Import a closed fragment.** Accept named functions, typed parameters, literals, casts in the approved table, parentheses, a single return expression and the operators needed for the carry proof. Admit only pinned typedefs and macros. Keep source locations and an explicit result conversion.
2. **M1.2 · Define words.** Specify width, decoding, modular arithmetic, comparisons, conditional selection and the conversion of C truth values. Derive the result type after promotions and usual arithmetic conversions. Refuse any combination without a rule.
3. **M1.3 · Connect syntax to meaning.** Give the typed expression an evaluator and a definedness predicate. Prove the evaluation rule used to generate each obligation. Check a symbolic adder by composing bit lemmas or by a proved arithmetic normalization procedure.
4. **M1.4 · Close the loop.** Import the [carry pair](#the-carry-proof), prove both returns are canonical flags and form the function path. Save the proof, profile, source bindings and theorem. Replay them with search disabled.

### Exit evidence

- **Positive** · Prove the 64-bit theorem, including zero, exact maximum and wraparound. Independently enumerate all 65,536 input pairs for an 8-bit model with explicit narrowing before comparison.
- **Negative** · Mutate the comparison, remove required narrowing and substitute a stale source file. Require distinct diagnostics for a false claim, a semantic change and mismatched evidence.
- **Corpus** · Start with Errand's `nl_carry`, `nl_eq` and `nl_le`. Account for every dependency of an extracted helper before claiming a result about it.

> **Stop condition** · A solver verdict or an exhaustive small-width run cannot close M1. The 64-bit theorem must replay with the source connection intact.

## The carry proof

**First acceptance test** · Compare these normalized C fixtures. The first follows Errand's generated helper. The second adapts Purview's overflow guard to the same return convention. Neither fixture stands in for a proof of its surrounding compiler.

```c
#include <stdint.h>
uint64_t after(uint64_t a, uint64_t b) {
    return a + b < a ? 1u : 0u;
}
uint64_t before(uint64_t a, uint64_t b) {
    return a > UINT64_MAX - b ? 1u : 0u;
}
```

### The mathematical argument

Let M = 2⁶⁴ and let s = a + b in mathematical integers, with 0 ≤ a,b < M. C unsigned addition returns s modulo M on this profile. Subtraction from M − 1 is exact here. See [N1570, §§6.2.5 and 6.3.1.8](https://www.open-std.org/jtc1/sc22/wg14/www/docs/n1570.pdf#page=58).

- If s < M, the represented sum is at least a. Also a ≤ M − 1 − b. Both functions return zero.
- If s ≥ M, the represented sum is s − M < a because b < M. Also a > M − 1 − b. Both functions return one.

### Proposed proof statement

```text
carryLaw (a b : U64) :
  Path (Prod U64 U64)
    (pair (eval after a b) (eval before a b))
    (pair (carryBit a b) (carryBit a b))
```

Here `eval` abbreviates the total result after checking definedness. The mathematical `carryBit` returns a word. Project the path, invert the second projection, compose and abstract over a and b to recover a path between the functions.

> **Mutation** · Change `<` to `<=`. At a = 0 and b = 0, the first result becomes one and the second remains zero. Require the checker to replay this witness under the same C profile.

## M2. Add branches and calls

**Depends on M1** · Admit block-scoped locals, assignment, early returns, conditionals, short-circuit operators and acyclic calls. The central obligation is that each operation is safe on every path that can execute it.

### Build in order

1. **M2.1 · Recover control flow.** Resolve shadowing and scope, track initialization and encode each branch with its guard. Give `&&`, `||` and `?:` their short-circuit rules. Preserve returned values and early exits at joins.
2. **M2.2 · Generate obligations.** Support comparisons, subtraction, division and remainder on the admitted unsigned types. Prove nonzero divisors at evaluation sites. Check shift counts before admitting variable shifts. Preserve definedness when simplifying expressions.
3. **M2.3 · Check calls.** Require argument types and callee preconditions at each site. Prove callee specifications in dependency order. Include callee identities in proof reuse. Reject recursion and unmodeled external calls.
4. **M2.4 · Respect sequencing.** Admit effect-free arguments or prove that all permitted orders are safe and observationally equal. Reject expressions with unresolved order dependence. Never use the host compiler's chosen order as a proof rule.

### Worked gate

```c
#include <stdint.h>
uint64_t divide(uint64_t x, uint64_t d) {
    if (d == 0u) return 0u;
    return x / d;
}
```

Prove equality with Errand's guarded conditional expression. For d = 0, require zero. Otherwise require the unsigned quotient. The branch reaching division carries the proof that d is nonzero. Include x < d, where a valid quotient is also zero.

> **Refusal tests** · Moving the division above the guard must expose a zero divisor. Add a read before initialization, a reachable missing return and a call with an unsatisfied precondition. Each failure must name its source span and obligation.

## M3. Prove loops terminate

**Depends on M2** · Separate partial correctness from termination. Begin with `while`. Admit `for` only after checking how initialization, the guard and the update translate. Defer `break`, `continue` and early loop exits until each has a proof rule.

### Build in order

1. **M3.1 · Specify the loop.** Associate a source span with its invariant, permitted writes, postcondition and optional variant. Keep proof annotations in a sidecar so the same C file compiles unmodified.
2. **M3.2 · Generate four checks.** Establish the invariant on entry. Prove guard evaluation and body safety. Prove preservation after every back edge. Derive the postcondition on exit. Track any frame that must stay unchanged.
3. **M3.3 · Prove progress.** For a total claim, choose a measure in a well-founded order. Show it is nonnegative and strictly decreases on every iteration. Prove the facts that connect machine updates to the mathematical measure.
4. **M3.4 · Check the induction rule.** Define loop execution using steps or an inductive evaluation relation in the proof language. Prove the invariant rule against that definition. Keep induction evidence in the replay bundle.

### Worked gate

Sum the indices from zero through n − 1 into a 64-bit unsigned accumulator. The invariant is `0 ≤ i ≤ n` and `acc = sum(0 .. i−1) mod 2^64`. The measure is the mathematical integer n − i. At i < n, incrementing i stays representable even for n = UINT64_MAX. The accumulator may wrap by design.

> **Exit evidence** · Prove the result and termination for arbitrary n. Include a zero-iteration case. Removing the increment must leave termination unproved. Weakening the invariant must expose the missing exit fact. No finite unrolling depth can discharge this gate.

## M4. Model arrays and structs

**Depends on M3** · Extend the scalar state to fixed-size local arrays and structs passed by value. Limit indexing to a known live base. Account explicitly for the array-to-pointer conversion within indexing. Defer free-standing pointer manipulation to M5.

### Build in order

1. **M4.1 · Describe objects.** Give each object a fresh identity, declared type, size, alignment, lifetime and initialization mask. Define field offsets, array strides and padding. Tie the layout function to the profile and compile-time probes.
2. **M4.2 · Check accesses.** At each read or write, prove the object is live, the subobject exists, the access is aligned and the index is in range. Reads require initialized values. Specify how initialization changes the mask and how block exit retires locals.
3. **M4.3 · Prove the update laws.** Reading a just-written element returns its new value. Reading any disjoint element returns its previous value. Combine related observations in a single product path. Give a representation map from a concrete block to a sequence.
4. **M4.4 · Connect storage to loops.** Reuse the prefix invariant on four initialized words. Compare an indexed loop with a four-term expression and prove the block is unchanged under the chosen observer.

### Worked gate

| Case | Required result |
| --- | --- |
| Empty prefix and full prefix | The loop returns the modular sum of exactly the requested elements. |
| Guard changed from `i < n` to `i <= n` | At full capacity the checker identifies the invalid read at index four. |
| Missing initializer or wrong field offset | Report the uninitialized read or layout mismatch. |
| Structs with equal fields | Establish fieldwise equality. Do not infer equality of padding bytes. |

> **Stop condition** · Withhold access rules whose layout probes disagree with the declared model. Keep unions, bit-fields, type punning, variable-length arrays and bytewise struct comparisons outside this gate.

## M5. Prove heap safety

**Depends on M4** · Admit a restricted pointer model for sequential code. Use explicit ownership contracts to reason about one function without unfolding the caller's entire heap.

### Build in order

1. **M5.1 · Define pointer values.** Track null or a live allocation identity, subobject bounds and offset. Keep a fresh identity across address reuse. Allow one-past construction where permitted, never dereference it. Restrict pointer comparisons and arithmetic to specified cases.
2. **M5.2 · Define permissions.** Describe owned regions, shared read access, disjoint composition and a frame. Prove loads, stores and function calls preserve unrelated regions. Require exclusive write permission. Treat an unproved separation premise as an open obligation.
3. **M5.3 · Model allocation.** Introduce contracts for a typed allocation wrapper and release. Check byte-count multiplication, alignment and lifetime. Represent allocation failure as a normal branch. Specify zero-length behavior before calling the allocator. Establish how writes give fresh storage its effective type.
4. **M5.4 · Validate a client.** Prove a copying function and then a wrapper that obtains storage, handles failure, uses the copy and frees it on every completed success path. State which resources escape to the caller.

### Worked gate

For positive n, assume an initialized readable source and a disjoint writable destination, each spanning n words. Prove the destination equals the original source, the source is unchanged and the frame is preserved. For n = 0, return before forming pointers or touching storage. Replay both allocator outcomes.

> **Negative cases** · Require distinct failures for an unproved disjointness premise, a one-past load, a use after release, a second release and a missing cleanup under the leak-free contract. Keep raw integer-to-pointer casts and arbitrary aliasing outside the profile.

The [Verifiable C array example](https://softwarefoundations.cis.upenn.edu/vc-current/Verif_sumarray.html) is a useful reference for connecting a separation-logic predicate to a mathematical sequence.

## M6. Compare observable effects

**Depends on M5** · Introduce a small environment interface for reads, writes, failures and termination. A theorem about an external call is conditional on the published contract of that call.

### Build in order

1. **M6.1 · Publish the observer.** Label events with the operation, visible arguments, response and permitted memory changes. Separate internal steps from externally visible actions. Record the initial environment and a policy for comparing fresh names.
2. **M6.2 · Interpret calls.** Give each operation a response family, state transition and failure behavior. Use finite command syntax with return and bind. Prove the interpreter respects the sequencing laws, including failure propagation.
3. **M6.3 · Compare programs.** Relate executions under every allowed common environment strategy. For each implementation behavior supply a matching specification behavior. Prove the converse for equivalence. State whether timing, allocation identity or resource usage is visible.
4. **M6.4 · Account for progress.** Deliver terminating protocols first. For ongoing protocols require productive observations and a divergence-sensitive simulation or coinduction proof. If unavailable, publish only the finite or explicitly bounded theorem.

### Worked gate

Two implementations emit the same two records in the same order. One uses a helper and the other inlines it. Prove agreement on the trace, returned status and observed state for success, failure of the first write and failure of the second. Specify whether a failed attempt appears in the trace.

> **Negative cases** · Swap distinct records, duplicate one emission and continue after failure. Each mutant can preserve a return value while changing the trace. Also distinguish silent nontermination from a successful empty trace.

A quotient optimization may merge histories only with a proof that future responses and observations factor through the quotient. An observer that exposes the full event log usually rules out this compression.

## M7. Publish the checked profile

**Depends on M0 through M6** · Ship a reproducible source verifier, its supported-feature list and a regression corpus. Make each new C feature earn admission independently.

### Build in order

1. **M7.1 · Expand syntax deliberately.** Add `_Static_assert`, restricted `_Generic`, `_Alignof` and a limited signed integer fragment. Check constant expressions and type compatibility. For signed arithmetic require range proofs after the C conversions. Refuse signed overflow, division by zero and the unrepresentable minimum divided by −1.
2. **M7.2 · Add checked automation.** Normalize words, simplify branches, generate invariant candidates and propose disjointness facts. Connect solvers through a small supported certificate vocabulary. Require a local proof of every accepted goal. Retain a manual proof route.
3. **M7.3 · Freeze the release corpus.** Pin each positive, mutation, unsupported case and resource-limit case by content. Include real extracted Errand helpers and an independently written example. Publish supported, rejected and unresolved counts separately.
4. **M7.4 · Rebuild and replay.** Produce a clean package, command reference, proof examples, profile manifests, trust inventory and limitations. Run offline replay on a second clean workspace with proof search absent. Compare theorem and assumption identities.

### Exit evidence

Every advertised feature needs a source rule, a checked semantic rule and positive and negative cases. Check that an unselected generic expression is type-checked but never evaluated. Reject a false static assertion and signed overflow. Distinguish unsupported syntax, an invalid certificate and an exhausted proof budget.

> **Release label** · “Checked source claims for the documented sequential TinyCC C11 profile on AArch64 Darwin.” Publish the exact profile digest alongside that label. Exclude full ISO conformance, general concurrent C and guarantees about generated binaries.

A failed feature gate blocks that feature. Publish any reduced scope as an explicitly partial milestone. A false acceptance anywhere blocks the whole release.

## One example across five gates

**Keep one mathematical specification stable.** For a sequence of words xs and length n within its capacity, define S(xs,n) as the sum of its first n words modulo 2⁶⁴. The empty sum is zero.

```c
#include <stdint.h>
uint64_t sum_words(const uint64_t *xs, uint64_t n) {
    uint64_t i = 0u, acc = 0u;
    while (i < n) {
        acc = acc + xs[i];
        i = i + 1u;
    }
    return acc;
}
```

### Move the proof boundary one step at a time

| Gate | Version under test | Extra proof to add |
| --- | --- | --- |
| M3 | Compute values from their indices, with no reads from storage. | Prove the prefix invariant and the decreasing measure n − i. |
| M4 | Read a four-word array inside a by-value struct. | Prove each index is valid and each read agrees with the abstract sequence. |
| M5 | Check the pointer version above. | Require n initialized readable words when n > 0. Prove no writes, no access when n = 0 and no change to the frame. |
| M6 | Emit one record after each accumulated word. | Specify the trace of prefix sums and the first-error policy. Compare an inlined emitter with a helper under the same contract. |
| M7 | Select the typed helper using an admitted `_Generic` wrapper. | Prove the selected expression denotes the same call. Replay all prior versions unchanged. |

> **Useful distinction** · An empty sequence and a nonempty sequence of zeros can have the same sum. A trace of prefix sums distinguishes them. Reuse the arithmetic lemma and update the observation theorem.

## C feature ledger

**Use this table as the admission policy for the first release.** The importer reports the precise supported subset by version. New syntax does not inherit rules from similar-looking syntax.

| Feature | First gate | Condition for admission |
| --- | --- | --- |
| Preprocessing and typedefs | M1 | Frozen includes, enumerated typedefs and macros, exact token binding. Reject untracked built-ins and changing macro inputs. |
| Unsigned integer expressions | M1 | Explicit promotions, word widths, usual arithmetic conversions and return casts. Include the conditional operator for pure branches. |
| Assignments, branches, calls | M2 | Initialized reads, resolved sequencing and acyclic calls with checked contracts. |
| Division, remainder, shifts | M2 | Nonzero divisor, defined result and a shift count in range for the promoted left operand. Initially unsigned. |
| Loops | M3 | Guard, invariant, frame, safe update and exit proof. Total correctness also needs a variant. |
| Local arrays and structs | M4 | Fixed layout, lifetime, subobject and initialization evidence. No observations of padding. |
| Pointers and heap | M5 | Restricted provenance, ownership, offsets, typed allocation and release contracts. |
| External calls | M6 | Closed event vocabulary, environmental assumptions and modeled failure paths. |
| Signed integers | M7 | Selected exact widths and operators with representability proofs. Reject implementation-dependent shifts and unmodeled casts. |
| C11 constructs | M7 | Defined constant-expression subset, selected generic associations and alignment queries for known types. |

### Outside the release

Reject floating point, variadic functions, arbitrary function pointers, recursion, cross-unit linking, unrestricted unions, bit-fields, variable-length arrays, volatile access, asynchronous signals, atomics, threads, inline assembly, nonlocal jumps and unspecified extensions. Revisit each family through a separate proposal.

> **Importer rule** · Report the earliest unsupported construct with its location and profile rule. No fallback to a successful TinyCC compilation may turn that diagnostic into an accepted proof.

## Proof search and replay

**Treat proof search as replaceable.** Make the smallest dependable route work at M1, then measure which obligations justify solver integration. A project can change solvers without changing what counts as a proof.

### Select a proof route

| Obligation | Preferred first route | Evidence retained |
| --- | --- | --- |
| Closed expression | Kernel evaluation within declared limits | Checked reduction and endpoints |
| Unsigned arithmetic | Bit decomposition or modular integer lemmas | Word interpretation, width side conditions and equality chain |
| Branch or call | Guard simplification and contract application | Derivation for every reachable successor |
| Loop | Supplied invariant and variant | Base, preservation, exit and descent terms |
| Heap | Region decomposition and frame rule | Ownership splits, bounds and recombination |
| Trace | Induction or matched transitions | Response cases, simulation and progress argument |

### When an external solver helps

1. Encode a precise negated obligation. Retain widths, coercions, source spans, assumptions and the translation witness. An unbounded integer encoding needs explicit range and wrap lemmas.
2. For a satisfying assignment, reconstruct typed C inputs and replay the bad behavior in the source semantics. A spurious model reopens the obligation.
3. For an unsatisfiable result, reconstruct a proof or check every certificate rule. Refuse missing premises, unknown proof steps and evidence for a different goal. A bare verdict leaves the obligation open.
4. Replay the entire theorem offline with no solver process. Apply separate limits to search and replay. Record both so expensive search cannot disguise an impractical checker.

> **Performance gate** · Measure proof size, peak memory, checker steps and elapsed time on the pinned corpus. Set limits after the M1 baseline. Diagnose regressions by obligation class before increasing a budget.

## Evidence and result codes

**Every verdict must identify its claim.** A result that passed under one profile or observation policy cannot be reused under a different one without a checked transport argument or a new proof.

### Proposed interface

```text
cpath import carry.c --profile darwin-arm64-c11
cpath prove carry.claim --out carry.bundle
cpath replay carry.bundle --source carry.c --offline
cpath explain carry.bundle --obligation carryLaw
```

Here `cpath` is a placeholder executable name. The commands describe the intended interface. The checker must accept a user-supplied expected statement or an independently pinned statement digest during replay.

### What goes in a bundle

- **Inputs** · Relative source paths and hashes, transitive includes, flags, preprocessed stream, source map, profile, importer and semantic rule versions.
- **Claim** · Function identities, input relation, environment, observer, safety and termination requirements, exact goal, assumptions and their witnesses.
- **Derivation** · Typed tree, lowering justifications, obligations, dependency graph, proof terms or checked certificates, kernel and prelude identities.
- **Receipt** · Result, diagnostics with source spans, resources used and replay command. Keep timestamps and machine-local paths outside the canonical theorem identity.

| Result | Required interpretation |
| --- | --- |
| `PROVED` | Every obligation and the requested statement replay. Only this status gives a successful proof exit code. |
| `REFUTED` | A checked admissible witness falsifies the actual claim. A failed proof attempt is insufficient. |
| `UNSUPPORTED` | A named feature has no semantics in this profile. |
| `OPEN` | Evidence is missing, a tactic failed or a resource bound was reached. Include the reason. |
| `INVALID` | Input, manifest, evidence or statement binding is malformed or inconsistent. |
| `ERROR` | Tool failure. Preserve diagnostics and invalidate the run. |

## Regression and release gates

**Write the law first.** Run it against the current checker, record the expected failure and then implement the change. Rerun the original law and its negative controls. Preserve generality when combining observations under one outer path.

### Maintain a corpus with explicit outcomes

| Suite | Gate for every affected change |
| --- | --- |
| Kernel laws | All accepted and refused examples retain their expected dispositions and reason codes. Include dimension, face, termination and resource boundaries. |
| Source semantics | Compare the evaluator with TinyCC and Clang on defined, deterministic examples for the same target. Investigate every unexplained disagreement. Never infer C semantics from undefined executions. |
| Proof mutations | Alter one endpoint, comparison, premise, source digest, observer or certificate node at a time. Each curated non-equivalent mutant must lose its original proof for the intended reason. |
| Resource limits | Force a timeout, small conversion budget and truncated bundle. Expect `OPEN` for exhaustion or `INVALID` for damaged evidence. No successful fallback. |
| Reproduction | Rebuild from pins in a clean workspace. Replay all positive bundles offline with the declared checker and compare theorem identities. |

### Run the right gate at the right time

**Per change**, run affected laws, related negative cases and at least one earlier end-to-end proof. **At each milestone**, run the cumulative corpus and review the trust changes. **At release**, archive the complete corpus manifest, proof receipts, outstanding limitations and a clean replay transcript.

Report the denominator for each suite. Every mandatory positive must prove. Every targeted negative must receive its specified outcome. Count unsupported features and open obligations separately. Do not remove a failed case to improve the reported rate.

> **Failure policy** · Stop release on any false acceptance. Preserve a minimal reproducer, identify dependent bundles, invalidate affected results and add the reproducer as a permanent regression before resuming.

## Work packages and estimates

**Estimate the first two gates together.** The following ranges are planning judgments in focused engineer-weeks. They assume an experienced implementer reusing Purview, one target, a deliberately restricted importer and manual proofs where automation is immature. They are neither measured velocity nor calendar commitments.

| Gate | Effort | Main source of uncertainty |
| --- | ---: | --- |
| M0 | 2 to 4 | Reproducible kernel extraction and symbolic bit reasoning |
| M1 | 5 to 9 | Source binding, C conversions and the first scalable word proof |
| M2 | 4 to 7 | Joins, sequencing, initialization and checked call summaries |
| M3 | 5 to 9 | Induction rules, invariants and machine-to-integer measures |
| M4 | 6 to 10 | Object layout, subobjects and representation lemmas |
| M5 | 10 to 18 | Provenance, permissions, allocation failure and frame proofs |
| M6 | 8 to 15 | Environment contracts and terminating trace comparisons |
| M7 | 7 to 13 | Feature gaps, certificate replay and reproducible packaging |
| **Total** | **47 to 85** | Re-estimate after M1, M3 and M5. Significant research gaps can exceed the range. |

### Sequence the work

The proof dependencies run from M0 to M7. Test fixtures, source inventories and documentation can proceed alongside a gate once its interfaces stabilize. Keep a single owner for the meaning of each C operation. Ask a reviewer to try to falsify each new proof rule with a small program before promoting it.

- **First investment** · Budget 7 to 13 engineer-weeks for M0 and M1. Measure time per admitted operator, manual proof effort and replay cost.
- **At M3** · Price the storage model using actual loop-proof complexity. At M5, price the observer model using actual heap contracts.
- **Excluded** · Full foundational metatheory, arbitrary infinite protocol proofs, concurrency and verified compilation require separate estimates.

## Risks and decisions

**Retire the most consequential uncertainties early.** Preserve a written decision for every change to the meaning of a theorem. A scope reduction changes the published claim and requires a new acceptance review.

| Risk | Trigger | Response and owner |
| --- | --- | --- |
| Kernel expressiveness | The symbolic adder needs an unchecked axiom or conversion grows uncontrollably. | Kernel owner proves a smaller reflection lemma or changes the representation. Block M1 if neither works. |
| Source mismatch | The importer and TinyCC disagree on a type, expansion or layout. | Front-end owner minimizes the example, pins the exact inputs and suspends the disputed rule. |
| Vacuous success | Stronger assumptions remove all inputs, or no execution is possible. | Specification owner supplies a witness and progress argument. Reject a vacuous public example. |
| Proof search cost | A valid theorem needs excessive solver or replay resources. | Proof owner factors lemmas, narrows the certificate vocabulary and retains the manual route. Report open work. |
| Ambiguous memory rule | A proof depends on a provenance interpretation the profile never specified. | Memory owner restricts the operation, documents the choice and adds a distinguishing test. |
| Observer too weak | A caller can distinguish behaviors declared equivalent. | Semantics owner strengthens the observer or labels the restricted theorem explicitly. Recheck clients. |
| Stale proof reuse | A dependency changes while replay still accepts the old binding. | Release owner invalidates the affected closure and blocks publication until the cache test passes. |

### Decisions to record

At M0, record the kernel subset, permitted assumptions and target manifest. At M1, record the importer trust boundary and word representation. At M5, record the allocation and aliasing rules. At M6, record external events, failure conventions and progress assumptions. At M7, publish the signed-off feature inventory and unresolved exclusions.

## First work queue

**Start here in a new project workspace.** Preserve the original Purview and Errand trees. Treat the following file layout as a proposal. Each task should leave enough evidence for another person to repeat its result.

### 1. Capture the baseline

Run the checks below from the Purview checkout using its own checker. Record the executable hash, stdout, stderr and exit status for each. The final invocation is an expected rejection.

```text
tcc -v
build/langc check test/kernel/kan.lang
build/langc check test/kernel/univalence.lang
build/langc check test/kernel/words.lang
build/langc check test/kernel/bad-reverse.lang
```

Create `profiles/darwin-arm64-c11.json`, `docs/TRUST.md` and `tests/kernel/`. Preserve the observed worktree hashes. Write the first new law before implementing the representation it requires. Use a fresh build and record any unexplained difference as a blocker.

### 2. Open the first end-to-end proof

| Order | Work item | Done when |
| --- | --- | --- |
| 01 | Add the two C fixtures and the `<=` mutation under `tests/carry/`. | The expected theorem, definedness checks and zero-input witness are versioned. |
| 02 | Add `proofs/bit` and `proofs/word`. | Carry propagation composes from checked bit lemmas and covers the full width. |
| 03 | Add `import/` and `semantics/`. | Both source trees expose explicit conversions and reduce to the intended word functions. |
| 04 | Add `replay/` and `tests/bundles/`. | Offline replay accepts the original, refutes the mutation and invalidates a changed dependency. |

> **Hand off M1 only with evidence** · Deliver the profile, source files, theorem statement, proof, refusal receipts and fresh replay transcript. Use the results to revise estimates before opening M2.

## Reproduce the arithmetic check

**Scope of this experiment** · Ask whether either carry test disagrees with the high bit of a widened sum. These solver inputs check the mathematical model. They leave the import, C definedness and cubical proof obligations to M1.

### Fixed-width encoding

Save this input as `carry-bv.smt2`. Run `z3 carry-bv.smt2` or `cvc5 --bitblast=eager carry-bv.smt2`. Both returned `unsat`. Changing `bvult` to `bvule` admits a counterexample. The [SMT-LIB bit-vector theory](https://smt-lib.org/theories-FixedSizeBitVectors.shtml) specifies the operations.

```smt2
(set-logic QF_BV)
(declare-const a (_ BitVec 64))
(declare-const b (_ BitVec 64))
(define-fun errand () Bool (bvult (bvadd a b) a))
(define-fun purview () Bool (bvugt a (bvsub #xffffffffffffffff b)))
(define-fun carry () Bool
  (= ((_ extract 64 64)
       (bvadd ((_ zero_extend 1) a) ((_ zero_extend 1) b))) #b1))
(assert (not (= errand purview carry)))
(check-sat)
(exit)
```

### Independent integer encoding

Save as `carry-int.smt2`. Run `cvc5 --check-proofs carry-int.smt2`. The exact modulus and both range assumptions matter. CVC5 completed its internal proof check and Z3 agreed on `unsat`.

```smt2
(set-logic QF_LIA)
(declare-const a Int)
(declare-const b Int)
(define-fun modulus () Int 18446744073709551616)
(assert (and (<= 0 a) (< a modulus) (<= 0 b) (< b modulus)))
(define-fun sum () Int (+ a b))
(define-fun carry () Bool (>= sum modulus))
(define-fun wrapped () Int (mod sum modulus))
(define-fun after () Bool (< wrapped a))
(define-fun before () Bool (> a (- 18446744073709551615 b)))
(assert (not (= after before carry)))
(check-sat)
(exit)
```

The direct bit-vector proof-checking attempt exceeded a 15-second trial limit. A separate long run was stopped. Neither fast solver agreement nor internal proof checking substitutes for replay by the proposed verifier.

## Evidence and references

**Baseline observed on 14 December 2026 UTC.** These facts support the starting point. The proposed C verifier and its M0 through M7 gates have yet to be implemented.

### Local evidence

- **Purview** · The reviewed files were staged additions over `a3988180d451`. See `purview-lang/docs/INTERVALS.md` lines 91 to 120 and 230 to 265 for interval rules, proof gaps and pending structures. The local checker accepted `kan.lang`, `univalence.lang` and `words.lang`. It rejected `bad-reverse.lang` with `DIM_MAP`.
- **Errand** · At `6e2f63ef95ab`, see `errand-lang/src/c99.c` lines 248 to 256 for helpers and `SPEC.md` lines 228 to 235 for the scanner. Purview's guard is in `src/kernel/eval.c` lines 87 to 114. The normalized examples compile with the local TinyCC. Compilation only checks admission.
- **Arithmetic** · Z3 5.1.0 and CVC5 1.2.1 were used for the [two encodings](#reproduce-the-arithmetic-check). The SHA-256 values below identify the observed local files. M0 still needs a full manifest and clean rebuild.

```text
TinyCC executable
74781cf6819971b4bafaf27ce35e99bc8aa05e1fed4bfadb1b0826fc05738aac
Purview build/langc
1c6e247bd2f764c549a196218f0d88a08e22bd113c676cc37886e22705ab1bfd
Purview docs/INTERVALS.md
fbea6b4dfc7c6ada8fb65735b5dd2dae1c15c467433d206255147a4d9df34c59
Purview src/kernel/eval.c
bf540f4f5b862637a1b5ea440f121b45d2f5e596bdccd261afd9609a9d30b97b
Errand src/c99.c
02635d4e63307cb41b3a0151b92676d6f7868da7e756418770d02ab3cdd721d0
```

### Technical references

Use the [C11 draft](https://www.open-std.org/jtc1/sc22/wg14/www/docs/n1570.pdf) for expression, storage and library clauses. Check [TinyCC's manual](https://github.com/TinyCC/tinycc/blob/mob/tcc-doc.texi#L436-L438) and [option parser](https://raw.githubusercontent.com/TinyCC/tinycc/mob/libtcc.c) for dialect behavior. The upstream branch can change.

[Cubical Type Theory](https://arxiv.org/abs/1611.02108) gives background on computational univalence. Purview's mixed interval rules need their own justification. [Cerberus](https://www.cl.cam.ac.uk/techreports/UCAM-CL-TR-981.html) informs the C memory design, [Verifiable C](https://softwarefoundations.cis.upenn.edu/vc-current/) the separation proofs and [CompCert](https://compcert.org/man/manual001.html) the distinction between source and compiler correctness.
