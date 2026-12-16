# Checked definitions

Work at the repository root with `make build` and `make check-pins`.
Use `build/langc --db FILE` for every store operation. Use a new path
in a local directory you control. A database belongs to one release.
The [trust inventory](TRUST.md#checked-transactions) explains the
assumptions. The [process tests](VALIDATION.md#s3-2026-12-14) run
with `make check-store`.

## Try an edit

Replace each capitalized argument below with the indicated 64-digit
hexadecimal value. The first command creates a database with only
the fixed prelude. Use the hash after `root` as EMPTY.

```text
build/langc --db build/work.db init
build/langc --db build/work.db add EMPTY test/store/base.lang --test bumpTest --spec limitSpec
```

Call the second root BASE. The [input](../test/store/base.lang) defines
`n`, two indirect uses, an independent constant, a test, a specification
and a path comparing two observations together. Save this state before
editing it.

```text
build/langc --db build/work.db query BASE callers n
build/langc --db build/work.db query BASE dependents n
build/langc --db build/work.db query BASE signature Nat
build/langc --db build/work.db export BASE build/frozen.db
build/langc --db build/work.db update BASE test/store/one.lang
```

Call the new root NEXT. The checker reports `typed=1 reused=5 rehashed=5`.
The independent constant stays untouched. The test and specification
still reduce to `b1`. The path holds after the substitution. Use the
first query below to get OLD, the original object hash of `n`. The
second query returns its old bytes at the new root. The rename changes
one binding and none of the callers' hashes.

```text
build/langc --db build/work.db query BASE name n
build/langc --db build/work.db query NEXT hash OLD
build/langc --db build/work.db rename NEXT n count
```

Open the exported database at BASE. Give `staysZero` a proof by
reflexivity. Use the returned root as FIXED. Inspect the recorded
unfolding of `n`, then try the same change.

```text
build/langc --db build/frozen.db add BASE test/store/zero-law.lang
build/langc --db build/frozen.db query FIXED evidence staysZero
build/langc --db build/frozen.db update FIXED test/store/one.lang
```

Expect exit 1 and `TYPE_REFL` at `staysZero`. Copy KEY from `detail=`.
The proof still belongs to the old source. Its declaration occupies
`1:1-1:37`. The failing `refl` starts at `1:33`. The diagnostic records
both source digests and the failed comparison of one with zero.

```text
build/langc --db build/frozen.db query FIXED obligation KEY
build/langc --db build/frozen.db root
build/langc --db build/frozen.db query FIXED name n
```

Expect FIXED and OLD. The rejected edit has no root. These queries
work after deleting the submission files. Leave the release inputs
in place.

## Command reference

Supply a full lowercase SHA-256 value for each root and key.
A successful edit prints the new root and work counters. `root`
verifies the current view and prints its hash alone. A read can name
any retained root. An edit and an export require the current one.
On `STALE_ROOT`, read the intervening changes before resubmitting.
On `BUSY`, another process holds the writer slot.

| After `--db FILE` | Effect |
|---|---|
| `init` | Create an unused file with the 16 read-only prelude objects. |
| `add ROOT SOURCE` | Append one or more fresh definitions from an M0 source file. |
| `update ROOT SOURCE` | Replace existing definitions together. Roles follow their bindings. |
| `rename ROOT OLD NEW` | Give one user binding a free identifier. Existing references follow the binding. |
| `query ROOT FORM` | Read one checked view. Choose a form below. |
| `export ROOT DEST` | Write one standalone file to an unused path. |

Each submission is in declaration order. Earlier checked definitions
are in scope. Reject duplicates, forward references within the file,
cycles, axioms, recursive definitions and unchecked data. Identifiers
for stored definitions have a 63-byte limit. Keep prelude names and
kernel operations reserved.

An add may end in any number of `--test NAME` and `--spec NAME`
pairs, one role per new binding. A test is a closed Bit that must
reduce to `b1`. A specification may use the same convention or give
an explicit Path or PathP type, including function binders and named
type aliases. Its proof must check. Every definition must check even
without a role. A proof can block an edit without a flag. An explicit
edit to a specification can change the statement. Review that change.
Use an [independent expected goal](REPLAY.md) for a fixed claim.

Use `--entries` alone on an add to designate all definitions in that
file as scalar exports. The [scalar gate](SAFETY.md#stored-entries)
checks the whole export set at every add or update. The store never
runs submitted code or writes a module. For C claims use the
[source commands](#source-claims).

| FORM | Result |
|---|---|
| `name NAME` | Current object hash at this root. |
| `hash ID` | Canonical syntax, resolved type and elaborated body of an object born by this root, even if superseded. |
| `type NAME` | Complete resolved core type, including inferred results. |
| `refs NAME` | Direct names used in submitted type and value syntax. |
| `callers NAME` | Direct users of that binding. |
| `dependents NAME` | Transitive users, including inferred references and unfolding dependencies. |
| `signature TYPE` | Names and hashes with exactly that resolved type. Quote a type with spaces, such as `'Nat -> Bit'`. |
| `evidence NAME` | Source digest and span, role, dependencies and saved checks. Prelude rows identify the release instead. |
| `obligation KEY` | One diagnostic for a refused edit at this root. |
| `dump` | Root, release and every user binding with its type and evidence in slot order. |

A signature is a single M0 type expression. It is checked against
the decoded environment. Matching uses canonical bytes, including
reference hashes and binder distances. It performs no search for
equivalent types. The `type` and `hash` answers use the core encoding
below. A `#` followed by 64 hex digits is another queryable object.
Locations use one-based lines and byte columns with an exclusive end.
A failed edit prints the code, definition and failing site. When no
declaration exists, the span can be a point. After rollback the writer
can save a diagnostic in a separate table keyed by the base root and
the digest of the detail. It prints the key only after reading back
identical bytes. Conflicts, damaged databases and I/O failures can
prevent a diagnostic write. Exit 0 means success, 1 refusal and 2 a
usage or host error. If output or a process fails, reopen and inspect
the root before retrying.

## Source claims

Build the checker and run `make check-profile` first. Use the base
root printed by the preceding transaction. The three forms below
use the same database and root rules as ordinary commands.

```text
build/langc --db FILE c-add ROOT SOURCE --expect GOAL
build/langc --db FILE c-update ROOT SOURCE --expect GOAL [--repair WARRANT]
build/langc --db FILE query ROOT c-record NAME
```

M1 publishes one closed submission per database. For the carry
example use `profiles/carry.c`, `kernel/goals/m1/carryLaw.goal`
and the name `carryLaw`. The checker binds the source and P, H, E
and O, checks every declaration and verifies the independent goal.
The `c-root` edition contains the complete [offline record](REPLAY.md#m1-records).
Every `c-member` and the root share its digest as their source
identity. The query emits that record verbatim. Replay it against
the original file and independently supplied goal. A refutation
cannot be added as a theorem.

Ordinary callers may use the checked definitions. No member may
depend on an ordinary caller. Replace the whole group with `c-update`
and retain the same named obligation. A replacement may add nodes.
It may not silently remove a published member. Recheck the proof
in its original declaration order and internal names. Preserve public
names across renames. Check any `--repair` file using the current
public names. The usual reuse and repair checks apply to callers.
An edit to an input type requires explicit repair of its old dependent
closure, including indirect callers. A failure rolls back all changes.
Old records remain available under their historical roots.

### Branches, calls and loops

The [flow commands](FLOW.md) use the same closed group, transaction
and query rules. Use `--spec` immediately after the C filename if
the submission has a sidecar. Here it identifies the annotation file.

```text
build/langc --db FILE flow-add ROOT FILE.c [--spec SIDECAR] --expect GOAL
build/langc --db FILE flow-update ROOT FILE.c [--spec SIDECAR] --expect GOAL [--repair SOURCE]
build/langc --db FILE query ROOT c-record NAME
```

For [the callers](../test/m2/calls.c) use `test/m2/calls.spec` and
`kernel/goals/m2/callLaw.goal`. At the returned root query
`callers post0` and `dependents value0`. The arguments, premise
proof, callee postcondition and safety point into the checked
group. A change to the callee can preserve its type and still
invalidate the old source goal. The [edited example](../test/m2/updated.c)
has its own `updated.goal`. A bad contract must leave the old
root and record available.

For [the loop](../test/m3/sum.c) use `test/m3/sum.spec` and
`kernel/goals/m3/sumLaw.goal`. Inspect `refs complete0` for the
exit construction. An update with a missing descent or exit proof
fails atomically. A successful two-edge replacement has a different
record. Export either record by its root. Use [offline flow replay](REPLAY.md#flow-records)
with the matching source, sidecar and independent goal.

### Arrays, structs and regions

[Memory claims](MEMORY.md) use the same closed group. Use a fresh
database for each example. The local array grammar has no sidecar.
For the other productions supply the corresponding exact sidecar.

```text
build/langc --db FILE mem-add ROOT FILE.c [--spec SIDECAR] --expect GOAL
build/langc --db FILE mem-update ROOT FILE.c [--spec SIDECAR] --expect GOAL [--repair SOURCE]
build/langc --db FILE query ROOT c-record NAME
```

For [the locals](../test/m4/local.c) choose `localLaw.goal` under
`kernel/goals/m4/`. Replace the unit with `test/m4/alternate.c`
and the independently supplied `alternate.goal`. The same name
has a new binding. Query `c-record localLaw` under both roots to see
the difference. A missing initializer or stale pin leaves the prior
root intact.

For [the allocating client](../test/m5/client.c) use `test/m5/client.spec`
and `kernel/goals/m5/clientSuccess.goal`. Query `c-record clientSuccess`.
An update that loses cleanup or the alignment guarantee fails. Query
the reported obligation key at the unchanged root. A record binds
the layout, program, external assumptions and source. The database
contains no actual pointer or live allocation. Check exported records
by [offline memory replay](REPLAY.md#memory-records).

### Finite effects and selected C11

Use a fresh database for each example and the current root for
each edit. The same closed-group, repair and rollback rules apply.

```text
build/langc --db FILE trace-add ROOT FILE.c [--spec SIDECAR] --expect GOAL
build/langc --db FILE trace-update ROOT FILE.c [--spec SIDECAR] --expect GOAL [--repair SOURCE]
build/langc --db FILE c11-add ROOT FILE.c [--spec SIDECAR | --cert CERT] --expect GOAL
build/langc --db FILE c11-update ROOT FILE.c [--spec SIDECAR | --cert CERT] --expect GOAL [--repair SOURCE]
```

For the [two writes](TRACE.md), add `test/m6/prefix.c` with
`test/m6/prefix.spec` and `kernel/goals/m6/emitEquivalent.goal`.
Query `c-record emitEquivalent`. An edit to the continuation after
failure leaves the old root and an inspectable obligation.

For the [scan](C11.md), add `test/m7/scan.c` with
`kernel/goals/m7/scan.goal`. Update with the same files and
`--cert test/m7/scan.cert`. The proof dependencies change. Both
roots expose the same statement. Replacing that certified claim back
with the manual route is refused (`REPAIR_REQUIRED`) because the
store retains all existing live bindings and the four certificate
steps are absent from the manual submission. A false proposal leaves the
previous root usable. After a rename, query `c-record` by the new
name. Replay the returned record using the original source and goal
and the proof input from that revision. No service is executed.

## Identity and history

The [codec](../src/store/codec.c) hashes the following byte sequence
with SHA-256. The first line ends in one LF. Replace each length by
the decimal byte count of its field. Use no leading zeros. The last
field has no trailing newline.

```text
warrant-object-1 syntax-1 core-1 db0-1 sha256-1
LENGTH:SYNTAXLENGTH:TYPELENGTH:BODY
```

- Syntax contains the annotation or `_`, a space and the parsed value.
  The tree uses prefix application, lambda, Pi and Sigma nodes with
  tags 2 to 5 in [AST order](../src/front/ast.h). Numerals use `N`
  and universe levels use `U`. Primitive tokens start with a quote.
  Table codes in the last position of `dtable` are literals.
- Both trees use de Bruijn distances. `$0;` is the innermost binder.
  A global occurrence uses its target hash. Losing a name or changing
  whitespace, comments or binder spelling cannot alter the object.
  An explicit annotation is part of the submitted syntax.
- TYPE and BODY are the checked core. The codec preserves the tag,
  external classifier, numeric payload and arity. Binders include the
  variable sort, domain and scoped body. A leading `!` marks an
  external reference. Nat and Bit have short encodings. The type is
  complete even when the input omitted it. On a hash hit compare all
  three fields byte for byte. Refuse any disagreement.

A binding keeps its slot when renamed. A new edition stores the
object key, source digest, span, roles, dependencies, relocatable
trees and check evidence. Private trees use `@slot;` before expansion
to target hashes. A reference inherited from a type has a provider
slot and occurrence number as well. This distinction matters when
two bindings share one object, a function switches between them,
then one changes. Only users of that binding should follow the edit.

The [history](../src/store/history.c) commits to the previous root,
sequence number, release inventory digest and ordered binding changes.
Each change gives a slot, name, edition and seal. The seal binds the
edition contents and edge kinds. Prior records remain queryable.
The live table accelerates name lookup. A rename uses indexed lookups
of the two names and their last bindings. It writes one binding, one
history row and the new root. It visits zero callers. Database index
cost still depends on table size. Full reads and edits check the
history and selected records. They can cost more than a rename.

## Reuse and repair

1. Check the release. Begin a write transaction, then compare the
   base. Resolve the submission against the current names. Mark the
   entire old reverse closure and order the candidate by dependencies.
   Edges account for source types and bodies, inferred terms and
   actual unfolding. Tests, specifications and proofs use this graph.
2. Check each submitted declaration once. If an input's resolved type
   stays byte-identical, rebase an affected dependent's saved result.
   Substitute the new targets and compute its new object hash. Check
   every changed interface again, including a dependent's inferred
   result. A type such as `Fin n` contains the object hash of `n`.
3. A change of interface requires explicit replacements for the entire
   affected set, even if an intermediate declaration hides the change.
   [This example](../test/store/inferred.lang) infers a Nat result.
   The [partial repair](../test/store/partial.lang) changes it to Bit
   and fails at `last`. The [complete repair](../test/store/repair.lang)
   checks all four definitions including the updated statement.
4. For reuse, restore saved computational premises in their original
   scopes and faces. Replay those with dirty reads or moved operands.
   Replay all saved conversions for affected path and Sigma proofs.
   A changed reduction that invalidates the stored elaboration gives
   `REUSE_SHAPE`. Resubmit that dependent. Missing or damaged evidence
   cannot authorize reuse. Run affected tests and specifications and
   check all entries before publication.
5. Publish records, indexes, bindings and root together. A stale base
   or a failed check leaves the old checked view intact. Readers keep
   a single snapshot. A later read can still select the earlier root.

In a success report, `bindings` counts changed bindings. `typed`
counts submitted declarations. `reused` and `rehashed` count affected
dependents processed without a new type check. `replayed` counts
computational premises. `tests`, `specs` and `proofs` count affected
obligations. A Path specification counts in both specs and proofs.
The proof counter recognizes terminal Path and Sigma types through
function binders and named aliases. Every term is checked independently
of that classification. `entries` counts the full scalar set checked.
Work steps, conversions and checker arena bytes include prelude work.

Evidence starts with `checks-1` and a count. Each line gives the kind
(0 conversion, 1 head, 2 Glue presentation, 3 word bound, 4 index),
diagnostic code, site, face masks, index, local sorts, read set and
three scoped core fields. They encode the comparison type, input and
second operand or recorded head. A missing operand uses `_`. Use
`unfold` lines for the union of the recorded reads.

## Limits and portability

Use the [M0 limits](REPLAY.md#limits-and-verdicts). They include
4,096 declarations with the prelude, a 1 MiB submission and a 256 MiB
checker arena. Text fields must fit in 4 MiB including the terminator.
The SQLite value and row limit is 32 MiB. The history sequence limit
is 1,000,000. Work or memory can run out earlier. The history grows
with edits. This version has no pruning or release migration.

SQLite uses one connection per command, with a second destination
connection during backup. Keep calls single-threaded. Use separate
processes for concurrency. Writers use WAL, full synchronization and
an immediate transaction. Temporary log and shared memory files may
exist. Copying a live main file can silently miss committed work.

Use `export` at a current root. It copies a pinned read transaction
with the SQLite backup API, changes the destination to DELETE journal
mode, checks integrity, foreign keys and the root, then closes it
and links it into place without replacement. The destination needs a
local filesystem that supports hard links. Reopen just that file with
the same release. A subsequent edit can create sidecars again.
