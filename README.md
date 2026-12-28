# Erdős #582 — no circulant Folkman graph on at most 80 vertices

Finite partial result on Erdős problem #582 (Graham's $100 question on the
edge Folkman number). **This is not a complete solution and is not
prize-eligible.** The existence question in #582 was settled by Folkman
(1970): there is a $K_4$-free graph in which every red–blue edge colouring
contains a monochromatic triangle. The quantitative question — the least
order $F_e(3,3;4)$ of such a graph, and Graham's $100 offer to prove or
disprove $F_e(3,3;4)\le 100$ — remains open. Published bounds are
$21\le F_e(3,3;4)\le 786$ (Bikov–Nenov 2020; Lange–Radziszowski–Xu 2014);
unrefereed December 2026 preprints announce $23$ from below (Yoder–Mackey,
21 December) and $255$ from above (Wang, 12 December, Zenodo
10.5281/zenodo.25117211), with intermediate upper bounds $483$ (Dhir),
$652$ (Uyar, Lean-checked) and $754$ (Mattioni). None of those complete or
record claims is duplicated here.

## Result

**There is no circulant $K_4$-free graph on at most 80 vertices in which
every red–blue edge colouring contains a monochromatic triangle.**
Equivalently, the least order of a circulant edge-Folkman graph for
triangles exceeds 80; in particular a circulant witness cannot settle
Graham's $F_e(3,3;4)\le 100$ question at order $\le$ 80. No lower bound
on the unrestricted $F_e(3,3;4)$ beyond the literature is claimed.

A circulant graph $\mathrm{Circ}(n,S)$ has vertex set $\mathbb Z_n$ and
edges $\{x,y\}$ with circular distance
$\min(|x-y|,n-|x-y|)\in S\subseteq\{1,\dots,\lfloor n/2\rfloor\}$.

## Method

1. **Reduction to maximal masks.** Adding edges preserves the arrowing
   property (a colouring of the larger graph restricts to the smaller).
   Hence if some $K_4$-free circulant on $n$ vertices arrows, so does a
   maximal $K_4$-free distance mask $S'\supseteq S$ (maximal by inclusion).
   It suffices to refute arrowing for every maximal mask.
2. **Forbidden distance sets.** $S$ gives a $K_4$ iff it contains the set
   of six circular distances of some 4-subset of $\mathbb Z_n$; translating,
   the 4-subset may be taken to contain $0$. `census.c` enumerates the
   inclusion-minimal such distance sets $\mathcal F$; then $S$ is $K_4$-free
   iff no $F\in\mathcal F$ has $F\subseteq S$, and $S$ is maximal iff in
   addition every $d\notin S$ is *blocked*: some $F\ni d$ has
   $F\setminus\{d\}\subseteq S$.
3. **Enumeration.** Branch-and-propagate over distances with three sound
   rules: (i) if $F\setminus S=\{u\}$ then $u$ is forced out; (ii) an
   excluded distance $d$ that is not yet blocked needs a *viable blocker*
   $F\ni d$ with $(F\setminus\{d\})$ disjoint from the excluded set — if
   there is none the branch is dead, and if there is exactly one its
   remaining distances are forced in; (iii) if some $F\subseteq S$ the
   branch is dead. Otherwise branch on one undecided distance, in/out.
   This enumerates each maximal mask exactly once: 9,730,399 masks over
   orders $4$–80 (orders $<4$ cannot arrow, having no triangle at all
   forced; the census starts at $4$). Per-order counts, method split and
   FNV-1a hashes of the sorted mask list and of the colouring witnesses are
   in `results/results.json`; the full run log is `results/census.log`.
4. **Avoiding colouring for every maximal mask.** Two witness types, in
   order: (a) a *distance colouring*, colour depending only on the circular
   distance, found by exact backtracking over the not-all-equal constraints
   from all triangle distance-types (every triangle translates to one
   through $0$, so the types through $0$ cover all triangles);
   (b) failing that, a general edge colouring found by a deterministic
   seeded min-conflicts search, accepted only when its monochromatic
   triangle count is exactly $0$. Every maximal mask received a witness of
   one of the two types; unresolved count is $0$ at every order. The
   heuristic in (b) is only a witness finder: a found colouring is checked
   by its zero count, and failure would have been reported as unresolved,
   not as arrowing.

## Verification

- `./run.sh` runs `verify.py`, an independent second implementation:
  plain include/exclude re-enumeration of maximal masks (forbidden sets
  from *all* quadruples, no propagation) matching counts and mask hashes
  for $n=4$–$42$; independent Python min-conflicts avoiding colourings,
  checked directly against the definition, for every maximal mask with
  $n=4$–$32$; and negative controls ($K_6$ arrows, checked exactly; a
  $K_4$-containing mask, a non-maximal mask, a monochromatic-triangle
  colouring and a tampered census are all rejected). It then recompiles
  `census.c` and re-runs orders $4$–$45$, comparing every count and hash
  with `results/results.json`.
- Full recomputation: `cc -O3 -o census census.c && ./census 4 80`
  reproduces `results/census.log` (counts and hashes; timings vary).
  The original run used `nice -n 10` with a one-hour stop condition and
  finished with unresolved $=0$ at every order.
- An earlier version of the enumerator had a propagation bug (a forced-in
  step could create a forbidden set without the branch dying); it was
  caught by brute-force counts for $n\le30$ and by direct graph checks for
  $n\le22$, fixed, and the fixed counts agree with both. A shift-by-64 bug
  in the triangle generator at $n=64$ was likewise caught (crash), fixed,
  and the final run is from the fixed code in this repository.

## Novelty check (2026-12-28)

Searched before computing and again before publishing: OEIS (no sequence
for $F_e(3,3;4)$ or circulant Folkman orders located, hence no b-file or
Links to check), Zenodo and DataCite (edge-Folkman deposits located are the
upper-bound preprints above and structural work; no circulant minimum or
exclusion census), Erdős Problem a Day #582 pages and December 2026
submissions, teorth/erdosproblems material, and web search for circulant
edge-Folkman minima. Related but different: Uyar (29 November 2026,
Zenodo 10.5281/zenodo.24765067) determined computationally that $61$ is the
least order of a $K_4$-free circulant *vertex*-arrowing $(3,3,3)^v$, via
maximal-mask enumeration at orders $4$–$60$; the present result is the
edge-arrowing $(3,3)^e$ analogue for #582. A negative search is not a
priority proof.

## Disclosure

Signed: David Balsa <davidbp87@gmail.com>. Consent to publish: yes.
Produced with Muse (Meta), model Muse Spark 1.3, including adversarial
self-review. David authorised the work and publication and did not
personally check the mathematics. Not human peer reviewed.
