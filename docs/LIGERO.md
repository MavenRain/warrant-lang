# Ligero over W10-FORM

**W11LIG01** is the second execution argument. To prove and verify the
same run with both protocols, use [the execution guide](EXECUTION.md).
Use independent, locally constructed statements. Never derive an
expected answer, relation or goal from a proof.

This is a Ligero variant in the MPC-in-the-head family. See Ames,
Hazay, Ishai and Venkitasubramaniam, [Ligero, section 4 and appendices
B.4 and B.5](https://eprint.iacr.org/2022/1608). The prover plays all
virtual parties. It commits to their packed shares before learning
the verifier's weights. Each party can contribute to a degree test,
a linear check and a multiplication check using just its column and
public data. The second verifier message selects which parties must
show their views. There is no network or trusted setup.

The packing, affine masks, power compression of sparse equations,
full polynomial replies and hash encoding below define this version.
It has its own analysis. No interoperability with another Ligero
implementation is implied. No lattice assumption is used. The
[STARK](STARK.md) has a [separate security review](SECURITY.md).
Both arguments are conditional research results.

## Instance and field

Use the same [execution relation](EXECUTION.md#w10-form) and exact
statement bytes as W10FRI01. Reconstruct the public schedule and
sparse equations locally. The only witness is the ordered list of
triples (a, b, c) in the Run. Row i requires a*b=c. The linear
equations include the public constants. They require the same
initial state, transfers, memory and response consistency, arithmetic,
result, halt and padding. No gate is removed or reordered.

Use the STARK field p = 2^251 + 17*2^192 + 1, generator of the
two-power roots as in [field.c](../src/stark/field.c), and the same
canonical 32-byte little-endian encoding in [0,p). Montgomery
residues never go on the wire. For a power of two d used below let
w(d) = 3^((p-1)/d). The order is d, as checked by the root chain
and the field certificate discussed in [STARK.md](STARK.md).

| Symbol | Value | Meaning |
|---|---:|---|
| n | 1,024 to 32,768 | Padded trace rows, powers of two only |
| k | 1,024 | Slots per message |
| m | n/k | Blocks, 1 to 32 |
| t | 768 | Independent hiding coefficients per shared row |
| N | 8,192 | Parties, one per evaluation point |
| q | 768 | Query draws with replacement |
| d | 1,792 | Strict share and degree reply bound, k+t |
| l | 2,815 | Strict linear reply bound, d+k-1 |
| f | 3,583 | Strict multiplication reply bound, 2d-1 |

The message domain H consists of w(k)^i for i=0,...,k-1. Put
Z=X^k-1. The code domain L consists of x_j=3*w(N)^j in increasing
index order, j=0,...,N-1. It is disjoint from H, since 3 has order
divisible by 2^19 and H lies in the N-th roots. These are ordinary
Reed-Solomon evaluations. A bound b means degree strictly below b.

## Share, project, open

Number blocks b and slots i from zero. For each block form three
polynomials by interpolating a, b-lane and c at the message points
from rows k*b+i. Call these message polynomials U_h with lane index
h=3*b+s for s=0,1,2. They have degree below k.

1. For each h independently sample M_h of degree below t. Set
   W_h=U_h+Z*M_h. Independently sample three more rows.
   R is uniform below d. S is uniform below l subject to summing
   to zero over H. Choose coefficients 1 through l-1 and set
   S[0]=-S[k]-S[2k]. T=Z*V with V uniform below f-k.
   Commit to all N columns. Column j has the 3m values W_h(x_j)
   in order followed by R, S and T at x_j.
2. The first verifier message gives beta, 3m weights r_h and m
   weights u_b. Give linear equation e the weight beta^(e+1),
   starting at e=0. Combine the constants into c0. Add each
   weighted coefficient for wire 3*(k*b+i)+s to slot i of row
   h=3*b+s. Add every occurrence, including duplicates.
   Interpolate each such public row as B_h of degree below k.
3. Send all coefficients of the following three polynomials in
   increasing order, including zeros. The counts are d, l and f.

```text
D = R + sum_h r_h W_h
A = S + sum_h B_h W_h
P = T + sum_b u_b (W_(3b) W_(3b+1) - W_(3b+2))
```

4. Require k*(A[0]+A[k]+A[2k])+c0=0 and P mod Z=0.
   For the latter test sum the coefficients in each residue class
   modulo k. All k sums must vanish. Coefficient counts enforce
   the degree bounds. Draw the second verifier message only after
   binding all three replies. It determines q column indices.
5. Open every distinct selected column once. Authenticate it.
   Evaluate D, A and P at its point and require all three local
   formulas using the opened values and the receiver's B_h.
   Every required opening must be present. No extra bytes are legal.

[The public map](../src/ligero/code.c) reads constants and wire
references. Only [the sender](../src/ligero/prove.c) reads assigned
values. [The receiver](../src/ligero/verify.c) does not require a
private tuple. The command checks the assignment before proving and
verifies the exact resulting bytes before publication.

### Correspondence and completeness

On H the shares equal the original gates. Their products have
degree at most 2d-2. A weighted product of a public row and a share
has degree at most k+d-2. Thus all three degree bounds hold. The
sum of X^i on H is k for a multiple of k and zero otherwise.
Consequently the linear test computes the weighted sum of the
original equations, including c0 once. On a satisfying trace every
product residual vanishes at every message slot. Divisibility by Z
follows since its roots are distinct. The coset has more points
than any degree bound, so interpolation there recovers the replies
exactly. In the other direction, evaluating decoded low-degree
shares on H yields a candidate assignment in the original order.
The argument below bounds acceptance if it fails any equation.

The relation's [scalar](EXECUTION.md#scalar-correspondence) and
[public checker](EXECUTION.md#public-checker-correspondence)
correspondences still apply. The receiver independently validates
the module and the public specialization. A checker response of
`OPEN` proves no C theorem. A `REFUTED` replay retains its witness
identity. Replay against the independently pinned goal remains
necessary for a theorem or counterexample.

## Exact wire protocol

Use SHA-512, written H512, for all hashes below. Concatenation has
no separators or terminators. Tags and magic are eight ASCII bytes.
Integers use four bytes, little endian. Digest bytes have their
ordinary SHA-512 order. A field challenge interprets all 64 hash
bytes as a little-endian integer reduced modulo p.

| Byte offset | Contents |
|---:|---|
| 0 | `W11LIG01` |
| 8, 12 | n, q |
| 16 | H512 of the complete local statement |
| 80, 84, 88, 92 | k, t, N, 3m+3 |
| 96 | 64-byte W10-FORM digest of the public Run |
| 160 | Merkle root |
| 224 | D, A, P in that order, 262,080 bytes total |
| 262304 | Openings in increasing column index order |

The receiver compares all 160 prefix bytes with its own encoding.
Let ctx=H512(prefix). The complete binary tree has root index 1
and leaves N through 2N-1. Use fresh independent 64-byte salts.

```text
leaf j    = H512("W11-LEAF" || ctx || j || column j || salt j)
node i    = H512("W11-NODE" || ctx || i || node 2i || node (2i+1))
coin i    = H512("W11-COIN" || ctx || root || i)
link      = H512("W11-LINK" || ctx || root || coins || replies)
draw i    = H512("W11-DRAW" || link || i)
```

Coins 0 through 4m yield beta, the r vector and the u vector
in that order. The link includes the raw, unreduced coin blocks
in order and all reply bytes. Use draws 0 through 47. Each has
sixteen successive little-endian 32-bit values. Take the low
13 bits of each value. Repeated indices are checked once.

Each opening has 3m+3 canonical fields, the salt and 13 sibling
hashes from leaf level to root. Left and right follow the heap
index. There are no prover-supplied indices, counts or lengths.
With a distinct openings the exact size is
262304 + a*(32*(3m+3)+14*64) bytes. The maximum is 3,383,456.
Use the common bounded regular-file reader, then enforce this
protocol's own size, header, field and end checks. A STARK proof,
a truncated path and trailing bytes all fail. The command selects
the verifier. There is no probing or fallback.

### Randomness and failures

The [shared sampler](../src/run/proof.c) reads the pinned host's
CommonCrypto random source. For each field take 252 low bits and
reject values at least p. Use 128-candidate pools and fail on the
512th consecutive rejection for any value. A proof needs
3m*768 + 1792 + 2814 + 2559 accepted fields, then 8192*64 salt
bytes. Never reuse the draws. The verifier needs no private
randomness. With independent uniform bytes, success leaves the
accepted values uniform. Since each rejection has probability
below 1/2, the probability of this sampler cutoff is below the
number of fields times 2^-512. A failed source, invalid assignment,
unsuccessful allocation or failed self-check gives no published proof.

## Soundness in the public-coin game

First use a fixed public instance, an immutable table of N columns
and independent verifier randomness. Allow arbitrary table values,
including arbitrary mask rows. Do not assume a malicious prover used
a polynomial encoder. Complete any missing entries arbitrarily and
reject a query to a missing entry. The point probability of a
reduced challenge is at most mu=ceil(2^512/p)/2^512. The q indices
are independent uniform samples.

Call a table close to a code if a codeword agrees at all but at
most e=1536 columns. For vectors, agreement means all components
at the same column. In any intersection of three such agreement
sets there are at least N-3e=3584 columns. This is more than the
largest degree 3582. Equality on such an intersection proves a
polynomial identity. In particular each close decoding is unique.

### Why a single affine projection suffices

Consider a vector-valued table X+yY for a field challenge y. Suppose
it is close to vectors of polynomials of degree below d at more
than N different y. Choose two of those y and fit the two decoded
vectors to a pencil of polynomials A+yB by linear interpolation
in y. Every other successful decoding equals A+yB. Indeed, on the
triple intersection it equals this pencil, and that intersection
determines every polynomial. At any column where the pair (X,Y)
differs from (A,B), agreement of the pencil at that column rules
out all but one y. Among more than N successes one y avoids every
such cancellation. Its agreement set gives simultaneous closeness
of X and Y.

Apply this implication successively to the affine projection
R + sum r_h W_h of the committed values. Condition on all weights
but one. Unless the separated table is close, the conditional
success probability is at most N*mu. The separated table contains
the remaining affine projection and the row just separated.
Repeat with that vector, using zero slopes for already separated
components. Averaging over the remaining weights at each step gives
a total escape bound 3m*N*mu. Thus either there is a fixed common
decoding of all share rows and R on at least N-e columns, or the
chance of even a close D reply is at most this bound. The decoded
candidate, when it exists, depends only on the table.

### Checking that candidate

If the candidate violates a linear equation, let E(beta) be the sum
of the actual residuals times beta^(e'+1), where e' is the equation
index. E is nonconstant, of degree at most 131072. Consider any two
beta values for which some close A reply passes its sum test. On
the intersection of the two agreement sets and the decoded rows,
the difference of the replies equals the difference of the two
weighted inner products. The arbitrary S row cancels. Both sides
have degree below l, so the equality holds everywhere. Sum on H
and include the two public constants. E must take the same value
at both challenges. Thus all such beta lie in one level set with
probability at most 131072*mu. Starting the powers at one is
essential. An unweighted first violation could be hidden by S.

If a product fails, fix a message slot with a nonzero vector of
block residuals. For two weight vectors admitting close P replies
that vanish on H, subtract the replies. The committed T cancels
on the triple intersection. The degree bound f again forces an
identity. At the chosen slot the dot product of the residual vector
and the weight difference is zero. Successful weights lie in one
affine hyperplane, of probability at most mu by fixing all but one
coordinate with a nonzero coefficient. No division by a possibly
zero sampled weight is needed.

### Round bounds

For a false instance, either the table lacks a common decoding
or that unique candidate has a failed equation or product. Before
the first coins the case is fixed. The probability that each
component admits a close reply passing its global checks is at most
max(3m*N,131072,1)*mu. This statement allows the replies to depend
on all the first coins. Otherwise every choice of replies fails a
global check or disagrees at more than e columns for some component.
After the replies are fixed, the chance that the second message
misses all these columns is at most (13/16)^768. Deduplication does
not change this event.

These are failure states for round-by-round soundness. Prover moves
cannot escape them. The maximum single verifier move error epsilon
is below 2^-230. The sum over the two moves is below 2^-229.
This argument gives soundness for existence of a witness. It gives
no efficient extraction procedure.

## Quantum hash assumptions

Use a quantum random oracle model (QROM). Include superposition
queries, prior preprocessing queries and classical verification.
The claim and the submitted proof are classical. The target
reduction is the BCS transform in Chiesa, Manohar and Spooner,
[Succinct Arguments in the Quantum Random Oracle Model, section 8,
Theorem 8.6](https://eprint.iacr.org/2019/834). Its soundness loss
has form O(T^2 epsilon + T^3 / 2^lambda), with T including adversary
queries and verification costs such as query paths. Here is the
intended specialization.

* The first oracle is the salted column table. Salts can be extra
  ignored symbols of the interactive table. The root binds it to
  the prefix. Heap addresses and typed tags separate nodes, leaves,
  coins, link and draws. Distinct openings of one position under
  one root must agree unless an ordered hash input collides.
  The reduction must also charge guessing an unbound node in a
  quantum query. A classical collision argument alone is insufficient.
* Treat the full reply as one public prover message read in full,
  equivalently a singleton oracle at a fixed address. Its typed
  commitment is the link including the complete preceding transcript.
  Recompute it on the supplied coefficients. No prover may select
  an opening after seeing the last draws by sending only part of a
  reply. In the fixed-instance idealization, the prefix and the
  complete earlier messages determine the addresses for both
  verifier moves.
* The two random vectors have at most 129 and exactly 48 blocks
  respectively. Distinct block addresses give independent random
  blocks. A quantum query to one block can be answered by querying
  a uniform vector oracle, copying out the selected block by xor and
  uncomputing with a second query. The analysis above already charges
  the bias of reduction to the field and the repeated positions.

**The transfer is conditional.** The cited theorem uses its own
encoding. Applying it with lambda=512 here requires the corresponding
compressed-oracle argument for typed, variable-width messages, the
context hash, a full public reply bound by the link, and separate
heap addresses. An independent proof of that specialization, adaptive
instance handling and a concrete query budget are outstanding. One
cannot treat adaptively chosen commitments as fresh verifier draws
or quote the interactive exponents as post-quantum security bits.
Substituting SHA-512 for an ideal oracle is an assumption. The
underlying release and goal identities also depend on SHA-256.

## What a verifier can see

For a true statement first fix both public-coin messages. Even
conditional on all W_h, D is uniform below d, A is uniform below l
with sum -c0 on H, and P is uniform below f among multiples of Z.
The translations by the bare responses preserve these spaces or
cosets, by completeness. The three independent blinders make the
joint distribution independent of W_h. Revealing all reply
coefficients is accounted for here.

At any a distinct queried points, a<=t, the opened values of each
W_h are uniform and independent. Evaluation of its mask uses a
Vandermonde matrix whose first a columns are invertible, scaled by
the nonzero Z(x_j). Each shared row uses new coefficients. A
simulator therefore samples the three replies in the spaces above,
chooses independent uniform opened shares, and subtracts the three
local bare contributions to recover the opened R, S and T. These
are all the mask values revealed. Reuse answers for repeated indices.
This is the joint honest-verifier view, even with zero weights or
overlapping queries. There is no assumption that secret input words
are high entropy.

### One classical proof in the programmable QROM

For the hash transform use the following single-proof hybrid with an
honest sender and independent private randomness.

1. Replace the B=8192 leaf hashes by independent random labels
   programmed at their typed inputs. Each input contains an independent
   fresh salt, so its point probability before programming is at most
   2^-512 even given the values. For Q queries including prior and
   sender queries, the reprogramming term in the range of
   [Grilo, Hoevelmanns, Huelsing and Majenz, Proposition 2](https://arxiv.org/pdf/2010.15103)
   is at most (3B/2)*sqrt(Q/2^512).
2. Compute the root, coins, link and indices from these labels and
   the actual other oracle domains. The labels are independent of the
   shares. The link depends on the replies, so sample those before
   deriving the indices. Conditional on the first coins the replies
   are independent of the shares. The indices can therefore depend
   on the replies without biasing the opened shares. No challenge
   programming is needed.
3. Drop the programs at unopened addresses. In the game without
   those programs each hidden salt remains independent of the view,
   even given the opened salts, all labels and the chosen indices.
   For each oracle query the expected squared amplitude at hidden
   addresses is at most B/2^512. Changing an xor oracle on that set
   changes state norm by at most twice the square root of its query
   mass. A telescoping comparison from the unprogrammed game over Q
   calls gives at most 2Q*sqrt(B/2^512) in norm.
4. Now the simulator can use the joint sampling procedure above,
   program the opened leaves with their labels and fresh salts, and
   supply the actual sibling paths. Labels for unopened leaves remain
   random. The final proof and the programmed oracle have the required
   joint distribution in this hybrid.

This reasoning assumes access to a programmable oracle. Independent
review of the hybrids, adaptive composition across statements or proofs,
and concrete bounds for a shared oracle are open. It makes no claim
about simulation soundness, nonmalleability, knowledge extraction,
or a quantum proof interface.

### Public information and review boundary

Only marked launch fields and their internal witness values are meant
to be hidden. The public statement discloses the program, schema,
bounds, live schedule, visible inputs, result, events and verdict.
The outputs can determine the private inputs. Proof length tells how
many distinct columns were opened. Replay evidence, goals, auxiliary
files and responses are public. File names, command arguments, timing,
paging, memory remnants, faults and compromised hosts are outside
the argument. Arithmetic is variable time. Protect tuples and logs.

The trusted boundary includes the public reconstruction and Wasm
correspondence, replay checker, pinned host and libraries, field and
hash implementations, sampler and receiver. The receiver does not
trust the sender's self-check. [The Warrant laws](../proofs/s11)
prove conditional algebraic facts about sharing, products,
projections, sums and opened values. They do not verify the C
implementation, the field certificate, the sampler or the reductions.
The deterministic test sender is public test code only. Tests establish
neither soundness nor zero knowledge.
