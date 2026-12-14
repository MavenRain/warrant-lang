# TinyCC Wasm host probe

2026-12-14, S1. The arithmetic kit checks more programs than it can
lower. Some programs that it lowers still trap. The checker has no
cubical paths, C importer or proof replay.

## How to repeat the measurements

The host was the local build of seed
`e7ca2e3f2fd7f4744bd765928a30cee8bf174c94` on AArch64 Darwin.
`make build` found its targets current. `make -B build` rebuilt both
tools with the [pinned TinyCC](../PIN) in C99 mode. The SHA-256 of
`build/langc` was
`a630381a81461d1c191a09b3599d438d4fa425b3d22e277b6139241c8ee84417`.
The tests left the compiler, embedded domain and [guard](guard.py)
unchanged.

Use a fresh temporary directory. In these examples `kit` points to the
checkout and `scratch` is an empty output directory. Run each command
through the guard, including Node. For example, to repeat one check use

```text
python3 -I kit/probe/guard.py --rss-mb 512 --timeout 30 -- kit/build/langc check kit/examples/entries.lang
```

The S1 evidence archive is unpublished and kept outside this public
repository. It holds the Errand driver, case files, command lists,
stdout, stderr and measurements. A reader with only this checkout can
repeat the tracked-file and inline checks directly with `kit/probe/guard.py`
and `kit/build/langc`. Unlinked `cases/*.lang` names below refer to
temporary fixtures in that unpublished archive, not repository files.
With a fresh copy of that archive under `evidence`, the archived full
and host-only batch runs used these commands in separate directories:

```text
env PYTHONSAFEPATH=1 langc run evidence/probe.lang main < evidence/all.txt
env PYTHONSAFEPATH=1 langc run evidence/probe.lang main < evidence/host.txt
```

Here only the outer `langc` is Errand. Every kit call uses
`kit/build/langc`. The driver passes arguments directly and caps each
stream at 512 KiB. Each row gives an ID, expected exit, diagnostic or
output fragment if specified, and command. The first two digits of a
kit ID refer to the sections below. Prefixes `p-` and `s-` identify
profile and storage checks.

The repeat matched 183 of 183 rows, including refusals. All guards
reported `exit`. In that run the highest child high water was 43.1 MiB
(`06run1000b`) and the highest peak polled resident memory was 50.6 MiB
(`s-syntax`). Three initial predictions changed after observation. A
missing entry argument gave exit 2. Addition and multiplication
overflow both gave exit 0. Keep the diagnostics and output with each
exit code.

The guard samples the child and descendants about every 20 ms, enforces
`--rss-mb` against that polled sum and reports elapsed seconds, peak
polled resident memory and child high water in MiB. A short run can
evade a poll. A limit can overshoot between polls. The separate stress
test in section 4 reached 768.9 MiB. Build and full gate limits are in
[validation](../docs/VALIDATION.md).

## 1. Commands

Use `build/langc` from the checkout. The table omits the guard prefix.

| Job | Command or arguments | Observed result |
|---|---|---|
| Check | `check examples/entries.lang` | Exit 0, `ok`. Refusals use 1. Usage errors use 2. |
| Evaluate an entry | `eval examples/entries.lang addPrice 19 23` | Exit 0, `42`. |
| Print a normal form | `eval examples/algebra.lang down` | Exit 0, `cons 5 (cons 4 (cons 3 nil))`. |
| Inspect | `abi examples/entries.lang`, `ir examples/entries.lang` | Exit 0, ten export names and ten function bodies respectively. |
| Build | `build examples/entries.lang -o scratch/entries.wasm` | Exit 0, empty stdout, module written. See [measured numbers](../docs/host/CAPABILITY.md#measured-numbers) for the 1,366-byte seed size. |
| Validate and inspect | `wasm-validate scratch/entries.wasm`, `wasm-objdump -x scratch/entries.wasm` | Both exit 0. Ten exports, i64 arguments and results. |
| Run | `node test/run-wasm.mjs scratch/entries.wasm addPrice 19 23` | Exit 0, `42`. |

A non-entry function of type `Unit -> Nat -> Nat` printed
`fun u => fun y => natAdd y 1` without arguments.
`eval examples/functions.lang id` needs one argument. It returned
`EVAL_ARGS` and exit 2. Supplying 7 returned 7. The commands `nf`
and `check --json` returned usage and exit 2. The latter is planned.

## 2. Several files

`cases/base.lang` defines `def baseValue : Nat := 19`. The file
`cases/use.lang` defines `def answer : Nat := natAdd baseValue 23`.

| Input to the kit | Result |
|---|---|
| `check cases/base.lang cases/use.lang` | 2, `USAGE`, too many arguments |
| `import base` before the use | 1, `PARSE_EXPECT` at line 1, column 1 |
| Use alone | 1, `NAME_UNKNOWN` |
| Join base then use with a newline | Check 0. Evaluating `answer` gave 42. |
| Join use then base | 1, `REFUSE_REC` |

The driver must put dependencies first. Record the order and keep a
map back to the original spans. The kit embeds its domain at build time.

## 3. Recursion and totality

The kit accepted `fold` on Nat, List and domain families. Three copies
of 2 folded to 6. The sample stack had depth 2. A closed tree folded
to 2. In [algebra.lang](../examples/algebra.lang) the unfold limit of
3 stopped at three elements. A step returning `none` gave `nil`.

Each of the following diagnostics came with exit 1. The first three
use [the kit refusals](../test/check/). The last uses a guarded
recursive call on `natSub n 1` in `cases/structural.lang`.

```text
langc: REFUSE_REC: loop: def rec is refused (rule R3); use fold or unfold
langc: REFUSE_REC: loop: loop is this definition or a later one; a definition can use only earlier ones (rule R3)
langc: REFUSE_REC: early: late is this definition or a later one; a definition can use only earlier ones (rule R3)
langc: REFUSE_REC: down: def rec is refused (rule R3); use fold or unfold
```

Both [tree](../test/ir/tree.lang) and [closure](../test/ir/closure.lang)
checked. Evaluating `tips 2` gave 4. Building the dynamic branching tree
failed with `REFUSE_RUNTIME_TREE`. Lowering the function value failed
with `REFUSE_RUNTIME_CLOSURE`. Both exited 1. A dynamic list spine
built, validated and returned 6. These are the F6 and F9 limits of the
[first-order target](../formers/tcc-wasm.md). Bounded unfolding (F7)
does not establish the cost of its steps.

## 4. Nat

`Nat` is a bounded unsigned word. The largest accepted literal and
observed output was 18446744073709551615. The next literal produced
`LEX_NAT_RANGE` (1). The next decimal argument gave `EVAL_ARGS` (2).

| Operation | Observation |
|---|---|
| `natAdd`, `natMul` | 19 + 23 and 7 * 6 agree. Maximum plus one and 4294967296 squared both printed `trap`, with `EVAL_OVERFLOW` on stderr and exit 0. |
| `natSub` | 4 minus 9 gave 0 on both paths. |
| `natEq`, `natLe` | Equal expressions gave 1. Testing 1 <= 0 gave 0. |
| `fold step z n` | Apply step n times. Increment from 0 gave 0 and 9 for 0 and 9. This is iteration, with no arbitrary recursive call. |
| `natDiv` | `NAME_UNKNOWN`, exit 1. |

The unselected overflowing branch of `flagIf flagYes 42 ...` did
not trap. A checked program can still trap on a demanded result.

**Resource control.** Run `eval examples/entries.lang square 4294967296`
through the guard with these separate limits. It uses a fold. The
constant-time multiplication probe above uses `scale`.

| MiB | Seconds allowed | Guard, exit | Wall seconds | Child peak MiB |
|---|---|---|---|---|
| 512 | 0.10 | timeout, 137 | 0.146 | 227.4 |
| 512 | 10 | rss-limit, 137 | 0.402 | 529.4 |
| 1152 | 10 | exit, 1, `EVAL_FUEL` | 0.714 | 768.9 |

The first two are external stops. The last reached the kit's 20,000,000
step limit. None establish a type error or missing language feature.
The [host limits](../docs/host/CAPABILITY.md#limits) also include a
1 MiB source cap, a 1 GiB arena and depth checks.

## 5. How a result leaves the host

The evaluator prints text to stdout. A string literal in the input
received `LEX_CHAR`. The kit can print a normal form without exposing
a Text type. The compiler instead writes a binary module. The
[Node runner](../test/run-wasm.mjs) passes integer arguments to a
named export and prints the result as unsigned decimal or `trap`.

Maximum plus zero returned the maximum word. Maximum plus one printed
`trap` on both paths. For invalid inputs the paths differ. The runner
passed 2^64 as zero to `addPrice` with second argument zero. Flag 2 in
`pick 2 10 20` printed `trap`. Both runner calls exited 0. The evaluator
rejected both inputs with exit 2. These cases are outside the admitted
input range. A checked launcher must validate before conversion.

In [proof-trap.lang](../test/ir/proof-trap.lang), `proofMove 0`
returned 7 in Wasm. Passing the maximum word printed `trap` in both
the evaluator and Wasm. The kit erases proof contents while preserving
trap flags. M0 needs safety even for terms used only in proofs.

## 6. Cost

N counts independent top-level definitions. For each i from 1 through
N substitute its decimal digits for both occurrences of I here.

```text
def costI : Nat -> Nat := fun (x : Nat) => natAdd x I
```

Each line ends in LF. The two inputs had 5,584 and 57,786 bytes.
Check the whole file. Build a fresh module with all exports. Run
`cost100 1` or `cost1000 1` with Node, including startup. Validate
each size separately. Both the evaluator and Wasm gave 101 and 1001
respectively. At each size all three modules matched by SHA-256.

The first cost series ran serially in the order 100, 1000, 1000, 100,
100, 1000. Each cell gives median wall seconds, range and highest
child MiB for three runs. Every command exited 0. Other work was
active. One-minute load averages were 17.23 and 16.33 before and
after. Treat elapsed times as upper bounds with polling and startup.

| Step | N = 100 | N = 1000 |
|---|---|---|
| Check | 0.027 (0.026 to 0.027), 2.5 MiB | 0.027 (0.024 to 0.043), 9.2 MiB |
| Build | 0.026 (0.025 to 0.027), 2.9 MiB | 0.048 (0.047 to 0.049), 13.6 MiB |
| Run Wasm | 0.052 (0.050 to 0.052), 42.5 MiB | 0.051 (0.046 to 0.234), 43.3 MiB |
| Module bytes | 6,364 | 66,617 |

One separate evaluator call per size took 0.024 s and 2.4 MiB, then
0.028 s and 9.2 MiB. The repeat reproduced module hashes. These small
flat programs give no bound for deep terms, C proofs or replay.

## 7. Parametric families

In `cases/box.lang` a type function `Box A = Option A` checked and
`inject Nat 7` normalized to `some 7`. The built-in Option constructor
can occur in a term. The [embedded domain](../domain/domain.lang)
declares `Lot` with a Nat index. The term `makeLot 3 250 : Lot 3`
checked. Projecting its price returned 250 in the evaluator and Wasm.
Expecting `Lot 4` gave `TYPE_MISMATCH`.

A fresh declaration `family Box (A : Type 0) := box (value : A)`
gave `REFUSE_DATA`. This tests the program boundary. It leaves a
general domain family with index-dependent fields untested. F15
stays partial. F4 lists and polymorphic use of existing constructors
give no evidence for a new user family.

## 8. Sigma projection and eta

In the unpublished probe fixture `cases/sigma.lang` (distinct from
tracked [examples/sigma.lang](../examples/sigma.lang)), use
`S = Sigma (n : Nat) (Eq Nat n 7)`.
Both `witness` and `payload` checked on `pack 7 refl : S` and
evaluated to 7 and `refl`. Wasm returned the witness 7. Packing
6 with `refl` produced `TYPE_REFL`. The closed rebuild checked.

The open law in `cases/eta.lang` also checked with a variable argument.

```text
def S : Type 0 := Sigma (n : Nat) (Eq Nat n 7)
def eta : (s : S) -> Eq S (pack (witness s) (payload s)) s := fun (s : S) => refl
```

The reverse orientation checked for a payload of type `Lot n` in
`cases/eta-lot.lang`. A projection gave 250. The attempted binder
`fun (pack a b) => a` failed with `PARSE_EXPECT`. F11 supports
projection and eta. Use projections for this kit.

## 9. Equality

Use `Eq A x y`, `refl`, `symm p`, `trans p q`, `transport P p u`
and `cong f p`. The [kit example](../examples/equality.lang) and
`cases/eq.lang` checked. One generic reflexivity function over `A : Type 0`
worked with a Flag. Nat equalities computed and `Eq (Type 0) Nat Nat`
also checked. No separate Eq declaration per index type was needed.
In `src/front/check.c`, `rule_eq` discards the universe level of `A` and
places `Eq A x y` in `Type 0`, so `Eq (Type 0) Nat Nat` checks at
`Type 0` and fails at `Type 1`.

A typed equality of `natAdd 1 2` and 3 transported a lot through
`fun (n : Nat) => Lot n`. The price was 250 on both paths. Congruence
under increment evaluated to `refl`. A bare proof without an expected
type produced `TYPE_INFER`. An annotated proof of 3 = 3 followed by
an expected `Lot 4` gave `TYPE_MISMATCH`. Unequal Nat and Flag
endpoints gave `TYPE_REFL`.

Each of `Path`, `PathP`, `Glue`, `hcomp` and `transp` separately
gave `NAME_UNKNOWN`. F12 and F13 cover kit equality. They do not
supply dimensions, face checks or computation for cubical paths.

## 10. Axiom detection

`check examples/equality.lang` printed `ok` (0). Checking
[test/check/axiom.lang](../test/check/axiom.lang) gave exit 1.

```text
langc: REFUSE_AXIOM: magic: an axiom has no proof (rule R2)
```

Checking and building a file with `axiom magic : Eq Nat 0 1` and a
dependent proof failed at the axiom. No module appeared. The command
`axioms` returned usage (2) for both clean and axiom inputs. So did
`check --axioms` on the clean file. There is no axiom listing in the
[command table](../src/main.c). R2 in this diagnostic is a kit rule.
Refusing syntax says nothing about transitive trusted dependencies.

## TinyCC C11 profile

This is a target observation for the [proposed C profile](../design/DESIGN.md#c-dialect-and-target).
The host build remains C99. TinyCC reported 0.9.28rc, 2026-09-04,
mob@0fb54300, AArch64 Darwin. The machine reported arm64, macOS 26.4.
The linked test executables were Mach-O arm64. The intermediate object
from `-c` was ELF AArch64. Keep the compiler mode and artifact kind
with each result.

Take lines 216 to 222 of the [carry fixture](../design/DESIGN.md#the-carry-proof)
as `carry.c`, including the single `stdint.h` include. A public checkout
can run the `tcc` search, preprocess and object commands on that file
directly. The archived run placed it at `evidence/profile/carry.c` and
also compiled two unpublished C smoke tests (`evidence/profile/words.c`
and `evidence/profile/boundaries.c`) for the layout, promotion and
eight-pair checks below. In the fresh directory use the same guard as
above with these arguments.

```text
tcc -print-search-dirs
tcc -std=c11 -vvv -E evidence/profile/carry.c
tcc -std=c11 -dM -E evidence/profile/carry.c
tcc -std=c11 -E evidence/profile/carry.c
tcc -std=c11 -MD -MF evidence/profile/carry.d -c evidence/profile/carry.c -o scratch/carry.o
tcc -std=c11 evidence/profile/words.c -o scratch/words
./scratch/words
tcc -std=c11 evidence/profile/boundaries.c -o scratch/boundaries
./scratch/boundaries
```

All exited 0. The compiler searched its private include directory
before the SDK. The SDK supplied `stdint.h`. The dependency file
listed 20 headers. All 20 hashes verified. The macro dump, search
trace, dependencies and exact output bytes are in the unpublished S1
evidence archive.
The two preprocessed streams matched byte for byte. Their line markers
include paths. Use these digests to compare runs on this host.

| Input or output | SHA-256 |
|---|---|
| TinyCC executable | `74781cf6819971b4bafaf27ce35e99bc8aa05e1fed4bfadb1b0826fc05738aac` |
| Fixture | `4f6005ad56436171bc175dbb8a1ad69bcbafb628033300b9b148e2132f54c666` |
| Preprocessed fixture | `05b8a0f08506c4b5030c9c5c8d0b782b1ef2bf5674a00bcccd46acb9d1f71a7f` |
| Header hash list in dependency order | `98418574c16fa49f0ff9e1bd7297852cc9ce1be1cb25922f8dbf01ec30668ecc` |

- `__STDC_VERSION__` was `199901L` by default and `201112L` with
  `-std=c11`. In C11 mode `__STDC__`, `__APPLE__`, `__aarch64__`
  and `__arm64__` were 1. `__TINYC__` was 928. `__MACH__` remained
  unexpanded. `__BYTE_ORDER__` selected little endian. The byte test
  agreed. Plain char was signed. `CHAR_BIT` was 8.
- Each row below gives the measured size and alignment in bytes.
  `_Static_assert` checked C11 mode, byte, word and pointer widths,
  maximum, unsigned conversion and wrap. `_Generic` tested types.

| Type | Size | Alignment | Observed unsigned typedef |
|---|---|---|---|
| char | 1 | 1 | uint8_t is unsigned char |
| short | 2 | 2 | uint16_t is unsigned short |
| int | 4 | 4 | uint32_t is unsigned int |
| long | 8 | 8 | size_t is unsigned long |
| long long | 8 | 8 | uint64_t is unsigned long long |
| void pointer | 8 | 8 | No integer conversion assumed |

Two uint8_t or two uint16_t operands added as int. Unsigned int
plus long gave long. Unsigned long plus long long gave unsigned
long long. Equal width alone cannot decide rank.
`UINT64_C(1)` expanded to `(1ULL)` and `UINT64_MAX` to
`18446744073709551615ULL`. The carry sum and difference both had
type unsigned long long. Comparison gave int. The conditional gave
unsigned int before conversion to uint64_t on return.

With `m = UINT64_MAX`, both functions gave zero on (0,0), (19,23),
(m,0), (0,m) and (m-1,1). Both gave one on (m,1), (1,m) and (m,m).
These are eight smoke tests of a compiled fixture. Source binding,
definedness and the all-input proof are still due at M1.

## SQLite under TinyCC

Ruling 5A allows live WAL and shared memory. The transferable unit
must be a single portable file. The test used the upstream SQLite
3.54.1 amalgamation and header (source ID
`2026-10-16 14:45:20 555e07ef33f69a0957d24d8e555b702464a131d6f1607f4c3c1e4551e8e6ca76`)
as read-only inputs and verified these SHA-256 hashes.

| File | SHA-256 |
|---|---|
| sqlite3.c | `0c657666d819f261cc4007526ad57e1669de9949df7a8ea847aa284a2bf0ee52` |
| sqlite3.h | `d6c84557261893439b341d2e6c35187ae3ea24fbfd843ad94616f72d89242b8c` |

Compile with `tcc -std=c11` and the five SQLite flags below. The
archived run linked the object before its unpublished C driver
`evidence/storage/snapshot.c` with the matching header. The test
checked the library version, source ID and threading mode. Only the
system runtime appeared in the dynamic library list. Serialize use of
the connections inside the process with this build.

```text
-DSQLITE_THREADSAFE=0 -DSQLITE_OMIT_LOAD_EXTENSION -DSQLITE_DQS=0
-DSQLITE_DEFAULT_MEMSTATUS=0 -DSQLITE_DISABLE_INTRINSIC
```

The fixture joins a root, name, definition, type, value and caller.
Labels stand for hashes. It sets WAL, synchronous FULL and no automatic
checkpoint. It checkpoints the initial state and checks a zero-length
WAL. The linked C test and every reopen exited 0.

| Control | Observation |
|---|---|
| Initial state | The query gave `r0/d0/Nat/41/c0`. |
| Uncommitted candidate | The writer saw `rx/dx/Nat/99/cx`. Another connection saw r0. A competing immediate writer got BUSY (5). |
| Failed statement | A duplicate key gave CONSTRAINT (19). The transaction was still active. Explicit rollback restored r0 with no candidate rows. |
| Commit | A reader pinned before the update kept r0. A fresh read and the renewed reader saw `r1/d1/Nat/42/c1`. A write conditional on r0 then affected zero rows. |
| Live copy control | Main, WAL and shared memory were 40,960, 37,112 and 32,768 bytes. A copy of just the idle main file reopened at r0. |
| Snapshot | With the log live, `sqlite3_backup` copied the r1 read view. The destination switched to DELETE journal mode and closed with no sidecars. |
| Portable reopen | A new process opened just the 40,960 byte file read-only in a new directory. The root and query gave r1. Integrity passed. No extra file appeared. The live database also reopened at r1. |

The transferred copy matched the export byte for byte. A second run
reproduced the export. Its SHA-256 was
`3d6eefbdac360490dd54eeb36061bf9778f942ec0d05026aa63546d3a279da36`.
An integrity check also passed on the stale main copy. Check root
identity and query results as well as integrity. Never export by
discarding a live WAL. This exercise covers one target, one filesystem
and serialized API calls. Typed updates, real proof invalidation,
interrupted writes and cross-platform transfer remain open.

## Consequences for M0

1. Pin the local binary and embedded domain. Preserve ordered input
   identities and diagnostics (sections 1 and 2).
2. Check totality and costs separately. Reject possible overflow,
   unsafe lowering and missing bounds. Keep tool failure, budget
   exhaustion and unsupported forms distinct (sections 3 to 6).
3. Supply a checked two-case bit eliminator and modular words.
   Neither trapping Nat operations nor a new guest family supplies
   the carry semantics (sections 4 and 7).
4. Recheck dependent computation. Add the two dimension sorts, face
   checks, Path, PathP, composition, transport, Glue and univalence.
   Test endpoints together and reject wrong endpoints, invalid faces
   and reversed steps (sections 8 and 9).
5. Inventory assumptions and trusted rules. Reject stale dependencies
   and require independent offline replay (section 10).
6. Pin the C11 choices and closure before import. Keep the live store
   and export rules distinct at S3. Check argument ranges before
   calling any later Wasm executable (section 5).
