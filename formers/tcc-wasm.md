# TinyCC Wasm realization

The [catalogue](FORMERS.md) names the kit formers. DONE covers
checking, evaluation and lowering when the remaining run-time value
fits the first-order target. Types and universes erase. Proof contents
erase but their trap flags remain. These labels give no R3 admission
or safety guarantee. See the [S1 observations](../probe/CAPABILITY.md)
and [R3 obligations](../SPEC.md#3-type-formers).

The source names below refer to the [checker](../src/front/check.c),
[evaluator](../src/front/eval.c) and [lowering](../src/front/lower.c).
The checker lists primitive names in `BUILTINS`. The files in the
last column are relative to the repository root.

| ID | Former | Kit status | Source names | Evidence |
|---|---|---|---|---|
| F1 | Product | DONE | `rule_part`, `field_of` | `examples/formers.lang`, `examples/laws.lang` |
| F2 | Coproduct | DONE | `either`, `two_cases` | `examples/formers.lang`, `examples/laws.lang` |
| F3 | Option | DONE | `option`, `two_cases` | `examples/formers.lang` |
| F4 | List | DONE | `cons`, `fold_list` | `examples/formers.lang`, `examples/inventory.lang`, `test/ir/spine.lang` |
| F5 | Monad pure/map/bind | DONE over Option, Sum E and List | `carrier_map`, `carrier_bind`, `list_map`, `list_bind` | `examples/monad.lang`, `examples/laws.lang`, `test/ir/spine.lang` |
| F6 | Algebra fold | DONE over Nat, List and domain families. HOST-LIMIT for a run-time branching tree. | `rule_fold`, `fold_nat`, `fold_list`, `family_fold` | `examples/algebra.lang`, `test/ir/spine.lang`, `test/ir/tree.lang` |
| F7 | Algebra unfold | DONE into List with a Nat step limit | `rule_unfold`, `unfold` | `examples/algebra.lang`, `test/ir/spine.lang` |
| F8 | Filter | DONE over Option and List | `carrier_filter`, `list_filter` | `examples/monad.lang`, `test/ir/spine.lang` |
| F9 | Non-dependent Pi | DONE. HOST-LIMIT for a run-time function value. | `VAL_PI`, `lower_value`, `closure` | `examples/functions.lang`, `examples/laws.lang`, `test/ir/closure.lang` |
| F10 | Dependent Pi | DONE over Type 0 and Nat | `VAL_PI`, `closure_apply` | `examples/functions.lang`, `examples/equality.lang` |
| F11 | Sigma | DONE for pack, projections and eta | `rule_sigma_part`, `conv_pair`, `field_of` | `examples/sigma.lang`, [probe 8](../probe/CAPABILITY.md#8-sigma-projection-and-eta) |
| F12 | Eq refl/symm/trans | DONE | `refl`, `proof_op` | `examples/equality.lang`, `test/check/bad-refl.lang` |
| F13 | Eq transport/cong | DONE | `transport`, `proof_op` | `examples/equality.lang`, `test/ir/proof-trap.lang`, [probe 9](../probe/CAPABILITY.md#9-equality) |
| F14 | Universes | DONE for Type 0 and Type 1, without cumulativity | `TYPE_UNIVERSE`, `VAL_UNIV` | `examples/universes.lang`, `test/check/universe.lang`, `test/check/universe-range.lang` |
| F15 | Generic indexed family | PARTIAL. Only the embedded domain declares families; parameters are uniform across constructors (no constructor-refined indices) and parameterized families cannot have recursive fields (`DOMAIN_FAMILY`). | `check_family`, `check_field`, `ctor_app`, `domain/domain.lang` | `examples/inventory.lang`, `examples/laws.lang`, `test/fronttool.c`, [probe 7](../probe/CAPABILITY.md#7-parametric-families) |

A fold over a family with one recursive field, such as Stack, lowers
to a loop over the spine. A closed tree can normalize at compile time.
A branching tree needed at run time gives `REFUSE_RUNTIME_TREE`.
A function may be applied during lowering. If it must remain as a
value at run time the compiler gives `REFUSE_RUNTIME_CLOSURE`. Both
programs can pass `check`. See the [host limits](../docs/host/CAPABILITY.md#host-limit-reasons).

The kit differs from the catalogue on four forms. `bind m f` takes the
carrier first and the function second, unlike `bind f t` in the
catalogue. `filter p m` takes `p : A -> Flag`, where `flagYes` keeps,
rather than `Option Unit`. `refl` takes no argument and requires an
expected `Eq A x y` type. `rule_eq` accepts `A` at `Type 0` or `Type 1`
and places `Eq A x y` in `Type 0` regardless of `A`'s level.

The checker accepts Sigma eta on an open pair. The tested pack pattern
failed to parse. Use `witness` and `payload`. The kit's Eq computes
with reflexivity and transport. It supplies no cubical Path or PathP.

The domain declares `family Lot (size : Nat)`. Every constructor of a
parameterized domain family takes all family parameters first, as in
`makeLot 3 250 : Lot 3`, with no syntax or typing to fix or refine an
index per constructor (`src/front/parser.c`, `ctor_app`). The checker
keeps `Lot 3` and `Lot 4` apart, and the index erases on Wasm. A
parameterized domain family cannot declare a recursive field
(`DOMAIN_FAMILY` in `check_field`). A type function can use Option at a
parameter. The checker regression `test/fronttool.c` checks a
non-recursive type-parameterized domain family (`Box`) whose field
refers to its parameter, without evaluation or lowering. No S1 probe
established support for a new domain family whose field type refers to a
value index through evaluation and Wasm lowering.

The [kit refusal cases](../test/check/expect.txt) include R1
`data.lang`, R2 `axiom.lang`, R3 `rec.lang` and R4 `core-name.lang`.
These rule numbers are local to the kit.
