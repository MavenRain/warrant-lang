# Security review of W10FRI01

This review concerns [one execution relation](EXECUTION.md) and
[one protocol](STARK.md). It separates the algebraic argument, the
hash transform and the implementation. There is no production security
rating. No test establishes soundness or zero knowledge.

## Public coin soundness

Consider a false instance of the arithmetic relation. First model
commitments as immutable oracles and verifier coins as fresh public
randomness. Give the prover unlimited computation between messages.
The following conservative argument uses the whole query path.
It does not multiply guessed independent error rates at different
FRI levels.

Put t = 91/128, delta = 1 - t, rho = 1/8. An evaluation matches if
all components under discussion match. Give a point at layer j the
weight of the original positions that have survived all previous
checks and lead there, divided by m. Total mass is at most one.
Each point has weight at most 1/d for current domain size d since
it has at most m/d ancestors. Call a vector of evaluations close
when polynomials of degree below d/8 agree on weight at least t.
There is at most one such vector of polynomials. Two agreements
overlap on weight at least 2t-1 > rho. This gives more points than
the degree bound permits for unequal polynomials.

### Affine projection

Fix any weights as above. Suppose the evaluations depend affinely
on a field challenge a, as V + a W. If three distinct challenges
give close evaluations, the corresponding polynomials lie on an
affine line in a. Indeed all three agree with their targets on
weight at least 3t-2 = 17/128 > rho. Interpolate the first two
polynomials in a. The third must coincide there and hence
everywhere. This argument includes vector-valued evaluations.

Consequently all close challenges share one polynomial line, once
there are three. At a point where the two coefficient vectors
disagree with that line, at most one challenge matches. With more
than d close challenges, one has no such exceptional point. The
two coefficient vectors then have simultaneous polynomial agreement
of weight at least t. Equivalently, without simultaneous agreement,
at most d challenges give a close projection. Apply the same argument
one coordinate at a time to independent coefficients, keeping the
already separated components as additional constant coordinates.
The union bound for k coordinates is k d times the largest point
probability of any coin.

### Why the batch must be far

Apply this lemma on L to the nine coefficients in F_0. Simultaneous
agreement would give polynomials of degree below 2n for all ten
components, including U. Consider A and its shifted column
X^(n/2) A. The polynomial for the latter equals the first times
X^(n/2) on at least tm points. This exceeds their maximum degree.
They agree identically. Thus A has degree below 3n/2. Likewise B
and C. The polynomial S has degree below 2n.

On the agreeing points multiply the multiplication quotient by Z.
Both sides have degree below 3n. They agree identically. For the
sum quotient also need S(gX). The permutation X to gX preserves
L, leaving at least (2t-1)m simultaneous points. This too exceeds
3n. The identity holds, including on H. Evaluation on H therefore
gives an assignment satisfying each multiplication and the cyclic
sum of the compressed linear equations.

The A, B and C polynomials just extracted must be the unique close
ones from W, fixed before beta. If any is absent, or their row
assignment fails multiplication, simultaneous agreement is impossible.
Otherwise at least one linear equation fails on this fixed assignment,
since the instance is false. For e equations, the compressed sum is
a nonzero polynomial in beta of degree at most e-1. Thus the bad
beta mass is at most (e-1) mu where mu = ceil(2^512/p) / 2^512.
Outside that event, for every S the bad mixing mass is at most
9m mu. These are bounds on individual verifier moves.

### Carrying distance through all folds

Before committing F_0 the required batch evaluations are far outside
the preceding bad events. Count only starting positions where F_0
matches the batch. If a low-degree polynomial matched F_0 on weight
t with these weights, it would match the batch on weight t.

Now suppose F_j is far for its surviving weights. Pair each x with
-x and transfer the two weights to x^2 by addition. Before asking
for the next oracle, test closeness of the required fold on these
weights. For more than d/2 close challenges the affine lemma gives
simultaneous agreement for the even and odd parts on weight t.
If their matching polynomials are E and O, then

```text
E(X^2) + X O(X^2)
```

has degree below d/8 and agrees at both signs of each matching
pair. That contradicts distance at the preceding layer. Thus each
fold costs at most (d/2) mu. After the next commitment discard all
ancestors with a failed link. Any closeness after discarding would
have implied closeness of the required fold before committing.
This also covers the final constant, which would itself be a
matching polynomial if weight t survived.

The surviving mass is now below t. Conditional on all these fixed
oracles the final query acceptance probability is at most t^512.
Sampling with replacement matters. Multiproof deduplication leaves
the acceptance predicate unchanged. Missing oracle values may be
completed arbitrarily and queries requiring absent entries rejected.

This defines a round-by-round failure state. A prover move cannot
escape the far state. The maximum escape probability for a verifier
move is bounded by

```text
epsilon = max((e-1) mu, 9m mu, (m/2) mu, (91/128)^512).
```

Here e <= 131072 and m <= 524288, giving epsilon below 2^-228.
In the interactive game one may add the bounds over the moves.
The argument concerns existence of a satisfying witness. It supplies
no efficient knowledge extractor.

## Challenge transform and quantum queries

Use the quantum random oracle model (QROM) for the hash argument.
Adversaries may query a function on superpositions. They supply a
classical proof and statement. A proof in this model would still
require an assumption when substituting a particular hash function.

The target result is the BCS construction in Chiesa, Manohar and
Spooner, [Succinct Arguments in the Quantum Random Oracle Model,
section 8 and Theorem 8.6](https://opencryptology.org/2019/834.pdf).
Their soundness loss has form O(T^2 epsilon + T^3 / 2^lambda), with
T counting adversary queries plus verification and path processing.
It needs round-by-round soundness. Applying a single-round
Fiat-Shamir heuristic to a complete FRI conversation would give no
such justification.

Here is the correspondence and its limits.

* Treat each typed hash input as a separate oracle domain. The
  prefix fixes the statement and parameters. Every coin binds that
  context, its phase and the incoming chain state. Each link hashes
  the complete verifier message together with the new root. This
  order is important even for the dummy initial coin. Verification
  compares the final state and derives positions only after that
  comparison. An alternative order needs its own review.
* A query to a block of a message can be simulated with two queries
  to a uniform vector oracle on the message address. Compute its
  vector, xor the selected block into the answer register and
  uncompute. Conversely distinct block tags define independent
  random blocks. The largest vector has 32 blocks. Thus partial
  access to the blocks gives no more power than access to the
  entire ideal message, up to query accounting.
* At each heap address a valid opening reconstructs the same
  ordered hash input as a full authentication path. Expand a
  multiproof by reusing its reconstructed nodes. Salt is independent
  leaf data. A digest with two incompatible expansions requires
  a collision. Full messages, states and node digests have at least
  512 random bits in the ideal model. Guessing a missing link or
  adapting a previously unbound path must also be charged in a
  quantum argument. Classical binding alone does not handle such
  queries.
* The cited presentation uses a fixed input and output width.
  Applying its compressed-oracle argument here requires the typed
  version with 512 bit nodes, variable verifier message width,
  instance separation, terminal singleton and expanded paths. The
  proposed accounting uses lambda = 512 for the shortest random
  output and the maximum per-move error above. **The transfer to
  this exact encoding is conditional.** An independent check of
  that reduction, adaptive choice of instances and concrete constants
  is outstanding. In particular the algebraic exponent is not a
  post-quantum bit rating.

## What the openings disclose

First use ideal uniform private randomness. For a fixed verifier
message vector, including all query coins, consider the joint
distribution of all queried answers on a true statement.

1. At most 512 distinct points of each of A, B, C are opened.
   Their n/2 independent mask coefficients give uniform values.
   Evaluation at distinct points is a full-row-rank Vandermonde
   map. Scaling by Z is invertible there. The same argument gives
   uniform S at all its at most 1,024 points, even after conditioning
   on the witness and the first masks. S has n independent mask
   coefficients. The evaluator needs S at the next point too.
2. The unmasked part of the batch, meaning everything except U,
   has degree below D on a valid trace. Adding U with coefficient
   one makes the entire batch a uniform polynomial of degree below
   D, independent of these columns. This covers both signs, every
   later FRI layer, and the terminal scalar. Hiding individual trace
   openings alone would leave these linear observations unaccounted
   for.
3. A simulator samples one such batch polynomial, computes the real
   folds, and samples the distinct opened A, B, C and S values.
   It solves the batch formula for U at each opened W position.
   No other U values are opened. It reuses all duplicated values.
   This gives exactly the joint honest-verifier view in the public
   coin game. It needs the public instance but no witness.

### Salted openings in the QROM

For a single classical proof the following hybrid explains why a
programmable oracle and fresh salt matter. Charge all prior queries
and all verifier queries, including quantum ones.

* Replace each honest leaf digest by an independent random label
  programmed at its typed input. The salt in that input is fresh,
  even after conditioning on earlier messages and leaf values.
  For B such locations and Q queries use the adaptive reprogramming
  bound in Grilo, Hoevelmanns, Huelsing and Majenz,
  [Tight adaptive reprogramming in the QROM, Proposition 2](https://arxiv.org/pdf/2010.15103).
  The maximum point probability for a salt is 2^-512. In the
  proposition's range the distinguishing term is bounded by
  (3B/2) sqrt(Q / 2^512). Include the prover's oracle reads in Q.
* Compute internal nodes, roots, states, challenges and positions
  from the labels using the actual ideal oracle. These computations
  have separate domains and never read a hidden leaf input. Thus
  positions and coins in this hybrid are independent of witness
  values and polynomial masks. For unopened leaves drop the programs
  at their secret salted addresses. In the unprogrammed game their
  salts are independent of the adversary's entire view. For each
  query the expected squared amplitude on those addresses is at
  most B / 2^512 by the union bound. Replacing one xor oracle call
  changes state norm by at most twice that amplitude's square root.
  Telescope from the unprogrammed game over Q calls and use
  Cauchy-Schwarz to get a term at most 2Q sqrt(B / 2^512) in norm.
* Only opened addresses now need programs. Use the preceding joint
  simulator to supply their values, choose salts and install their
  preselected labels. This includes the terminal leaf. Within a
  proof distinct positions have disjoint tags. Multiproof bytes
  are a deterministic function of these labels, salts and answers.
  This argument uses no programming of the verifier challenges.

This is a single-proof simulation argument under the stated oracle
and randomness assumptions. It does not certify the platform RNG,
SHA-512 as a QRO, multi-proof composition with adaptive auxiliary
inputs, or long-lived oracle query accounting. Review those issues
before relying on it. The inherited SHA-256 release, statement and
profile identities have separate collision and preimage assumptions.

## Leakage and remaining obligations

An observer learns the complete public statement and outputs. The
outputs can identify private inputs, especially on small domains.
Proof size reveals query overlap. Length, entry name, schema,
capacities, status, disclosure choices, and visible effects are
public. All replay inputs, including the proof term and evidence,
are public. Only marked launch words and the resulting internal
values are intended to be hidden. There is no claim about timing,
memory access, faults, process arguments, file remnants or compromise
of the prover. The host arithmetic is variable time. Use a private
working directory for the input tuple and any producer logs.

Review the C implementation, entropy path, field certificate,
specialization of public transitions, and correspondence to the
validated module independently. The Warrant laws do not verify
the C implementation or a cryptographic theorem. There is no claim
of simulation soundness, nonmalleability, proof of knowledge,
recursive verification or independent cryptographic audit.
