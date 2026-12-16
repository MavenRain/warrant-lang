# The S10 STARK

Read [the execution contract](EXECUTION.md) first. A statement describes
one execution. This document specifies the first argument for that
relation, including its byte format. The [security review](SECURITY.md)
gives the assumptions, bounds and unfinished work. There is no trusted
setup. No lattice assumption is used.

## Parameters

| Symbol | Meaning |
|---|---|
| p | 2^251 + 17 * 2^192 + 1 |
| F | Integers modulo p |
| n | Public row count, a power of two from 1,024 through 32,768 |
| D | Strict degree bound 2n |
| m | Evaluation length 16n, at most 524,288 |
| q | 512 independent queries with replacement |
| w | 3^((p-1)/m), of order m |
| g | w^16, of order n |
| H | Row points g^i for 0 <= i < n |
| L | Evaluation points 3 w^i for 0 <= i < m |
| Z | X^n - 1 |
| H512 | SHA-512, 64 bytes, with distinct input tags |
| h | log2(D), from 11 to 16 |

All polynomial bounds are strict. Compute 3^((p-1)/2) modulo p. The
result is -1. This is also a short primality certificate. For any prime
factor r of p the order of 3 modulo r divides p-1 and does not divide
(p-1)/2. Thus 2^192 divides r-1. Two such factors, including a repeated
factor, would exceed p. The [field implementation](../src/stark/field.c)
checks the power on startup by starting at order 2^19 and squaring
down. Its result can be checked independently by modular exponentiation.
The order of 3 has 2-part 2^192. Hence 3 is outside the subgroup of
order m and Z never vanishes on L.

Write a field element as its least nonnegative representative in 32
little-endian bytes. Reject any integer >= p. The internal eight limbs
hold x times 2^256 modulo p. Multiplication uses unsigned 32 by 32 bit
products and a 64 bit carry. One product, one limb and one carry fit
in 64 bits. The eight reductions cancel the low limbs in order. The
unreduced integer is below p^2 + 2^256 p. After division by 2^256 it
is below 2p. Inversion uses exponent p-2 only for nonzero operands.
Transforms take and return natural order. The inverse transform
includes division by the length. To evaluate on L, multiply coefficient
i by 3^i before the length m transform.

## From rows to polynomials

[The form](../src/run/form.c) has three columns A, B and C. Each row
requires A B = C. The other requirements are an ordered list of sparse
linear equations E_j = 0, starting at j = 0. The receiver knows their
constant terms, wire indices and coefficients. Missing or extra rows
are impossible in the receiver's construction.

1. Interpolate each column on H. Add Z R with a fresh independent
   polynomial R of degree below n/2 for each column. Reuse A, B and C
   for the masked polynomials. Sample an independent uniform polynomial
   U of degree below D. Commit to W = (A,B,C,U) on L.
2. Draw beta. Combine the linear equations with weights beta^j. For
   each row and column sum the resulting coefficients at that wire.
   Assign the weighted constant of E_j to row j modulo n. Interpolate
   these four public columns on H to obtain L_A, L_B, L_C, L_0 of
   degree below n. Set Y = L_A A + L_B B + L_C C + L_0. Its sum on H
   equals the weighted sum of the E_j.
3. Set S(1) = 0 for the honest prover. Add Y at each row to get S at
   the next row. The condition for returning to the initial value is
   exactly that the sum vanish. The starting value can be arbitrary
   in this argument. Interpolate S and add Z times an independent
   random polynomial of degree below n. Commit to S on L.
4. Draw nine independent field challenges c[0] through c[8]. Form the
   following evaluations pointwise on L. Division here means multiplication
   by the field inverse.

```text
Q_mul = (A B - C) / Z
Q_sum = (S(gX) - S(X) - Y) / Z

F_0 = U
    + c[0] A + c[1] B + c[2] C
    + X^(n/2) (c[3] A + c[4] B + c[5] C)
    + c[6] S + c[7] Q_mul + c[8] Q_sum
```

For a valid trace both numerators vanish on H. Their degrees are below
3n, so both quotients have degree below D. The two tests of each
witness column enforce its tighter bound of 3n/2. S and U each have
degree below D. The [batch code](../src/stark/batch.c) uses the same
expression on both sides. A shift by g is an index increment of 16,
with wrap. The denominator has period 16 on L. The degree adjustment
has period 32.

## FRI

Use the binary fold from [Fast Reed-Solomon Interactive Oracle Proofs
of Proximity](https://eccc.weizmann.ac.il/report/2017/134/).
For j from 0 through h-1, commit to F_j on the domain obtained by
squaring L j times. Only then draw alpha_j. For each pair x and -x
in that domain form

```text
F_(j+1)(x^2) = (F_j(x) + F_j(-x))/2
             + alpha_j (F_j(x) - F_j(-x))/(2x).
```

This takes the even coefficients plus alpha_j times the odd
coefficients in the squared variable. It halves the strict degree
bound at every step. At length 8 the bound is one. Commit to a
single scalar used for all eight positions before deriving queries.

For a query i, open W(i), S(i) and S(i+16 modulo m). Recompute the
batch value there. At each FRI layer of length d, open indices i and
i xor (d/2). Check the current value against the expected value.
Compute the fold at the current point, square the point and reduce i
modulo d/2. Require the final fold to equal the committed constant.
The receiver checks all 512 paths, including repetitions.

The Warrant laws [friPair and maskRows](../proofs/s10/fri-law.lang)
state the algebra used for recovery and vanishing masks. The
[cyclicSum law](../proofs/s10/sum-law.lang) derives a zero sum from
local edges including wrap. Their hypotheses are explicit. The C
field operations and the reduction from source to equations remain
in the implementation trust inventory.

## Bytes and commitments

The [prover](../src/stark/prove.c) and [verifier](../src/stark/verify.c)
use the byte order below. Concatenation is written with a space.
Every quoted tag is exactly eight ASCII bytes without a terminator.
All integers below are unsigned little-endian 32 bit words. Digest
and salt fields have width 64. All field values have width 32.

| Part | Encoding in order |
|---|---|
| Prefix | `"W10FRI01" n 512 H512(statement)` |
| Roots | W, S, then F_0 through F_(h-1) |
| Terminal | constant, salt, final transcript state |
| Openings | One multiproof per root in the same order |

The prefix is 80 bytes. The full header is 80 + 64(h+2) + 160
bytes. The receiver computes h from the local n. Role numbers start
at zero with W. S has role 1. F_j has role 2+j. The terminal has
role 2+h. For each tree with d leaves, heap indices start at one.
Leaf positions start at zero. Use

```text
leaf(i)   = H512("W10-LEAF" role d i salt values)
branch(k) = H512("W10-NODE" role d k left right)
```

Values in a W leaf are A, B, C, U in that order. Each other leaf
holds one field element. The root of the terminal tree is its only
leaf at position zero. It is computed from the terminal data.

The [channel](../src/stark/channel.c) uses the pinned Darwin
`CCRandomGenerateBytes` interface for each proof. Use 64 fresh bytes
per leaf including the terminal. For each uniform field coefficient
take 32 fresh bytes, clear the high four bits and reject candidates
at least p. Abort on an RNG error or 512 consecutive rejections.
There is no seed option. Treat generator independence and secrecy
as assumptions about the host.

## Challenges

Set ctx = H512(prefix). Start with state = 64 zero bytes. For each
role j, and block number b starting at zero, use

```text
block(j,b) = H512("W10-COIN" ctx j b state)
message(j) = block(j,0) ... block(j,count-1)
state      = H512("W10-LINK" ctx j message(j) root(j))
```

Form the complete message before absorbing the corresponding root.
The first message is unused except in the chain. Message 1 supplies
beta. Message 2 uses nine blocks for the nine c coefficients. Message
3+j supplies alpha_j after F_j has been committed. The last alpha
precedes the terminal commitment. Except for message 2, each of
these messages has one block. For a field coin reduce the whole
little-endian 512 bit block modulo p. The largest point probability
for a random block is ceil(2^512 / p) / 2^512.

Compare the last state with the one in the header. Generate 32
further blocks at role 3+h using this state. Read each as sixteen
32 bit words and take the low log2(m) bits of each word. No modulo
bias occurs for these powers of two. There is no grinding step.

## Opening order

For each tree reconstruct the positions described in the FRI query
procedure. Sort and deduplicate them. Encode each opening as field
values followed by salt. Starting at heap positions d+i, scan
positions in increasing order. For an adjacent sibling pair use
both values. For a single child send only the missing sibling
digest, using the parity of the heap index to order children.
Repeat at the next higher level until reaching the root. Do not
encode any counts, widths, positions, branch choices or offsets.
The [Merkle implementation](../src/stark/merkle.c) rejects any
root mismatch. The reader rejects a short field, a noncanonical
representative, any missing byte and all trailing data.

At most 512 W leaves and 1,024 leaves in each of at most 17 other
trees are sent. Each uses at most 192 bytes and 19 sibling hashes.
Even this overestimate plus the header is below the 32 MiB cap.
The actual byte count varies with the query overlap. It is derived
from the public transcript. Verification never samples entropy.
The verifier recomputes the public coefficient transforms. Its work
includes linear-size input processing and FFTs, even for a short
opening list.
