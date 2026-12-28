Subject: Erdős #582 — no circulant Folkman graph on at most 80 vertices (finite partial)

I submit a finite partial result on Erdős problem #582 (Graham's $100
question on the edge Folkman number $F_e(3,3;4)$). This is not a complete
solution and is not prize-eligible: existence was settled by Folkman
(1970), the value of $F_e(3,3;4)$ and whether it is at most $100$ remain
open (published $21\le F_e(3,3;4)\le786$; unrefereed December 2026
preprints announce $23$ from below and $255$ from above), and no complete
or record claim by others is duplicated.

Result: there is no circulant $K_4$-free graph on at most 80 vertices
in which every red–blue edge colouring contains a monochromatic triangle.
Equivalently the least order of a circulant edge-Folkman graph for
triangles exceeds 80, so a circulant witness of order at most 80
cannot settle Graham's question. No new bound on the unrestricted
$F_e(3,3;4)$ is claimed.

Method: adding edges preserves arrowing, so it suffices to refute every
maximal $K_4$-free circulant distance mask. All 9,730,399 maximal masks at
orders $4$–80 were enumerated by branch-and-propagate over the minimal
forbidden distance sets (distance sets of 4-subsets through $0$), and each
mask was given an explicit avoiding edge 2-colouring: a distance-only
colouring found by exact not-all-equal backtracking over triangle
distance-types where one exists, otherwise a general edge colouring from
a deterministic seeded min-conflicts search accepted only at exactly zero
monochromatic triangles. Unresolved masks: $0$ at every order. Per-order
counts and FNV-1a hashes of the sorted mask lists and witnesses are in
the repository. Novelty checks on 2026-12-28 (OEIS — no sequence for this
quantity located, hence no b-file/Links; Zenodo/DataCite; Erdős Problem a
Day #582 and December 2026 submissions; teorth/erdosproblems; web)
located no circulant edge-Folkman exclusion census; the related
computational circulant minimum of Uyar (2026) is for vertex-arrowing
$(3,3,3)^v$, not edge-arrowing. A negative search is not a priority proof.

Repository: https://github.com/davidbp87-droid/erdos-582-circulant-folkman-80
Verification: ./run.sh (independent Python re-enumeration matching counts
and mask hashes for orders $4$–$42$, independent avoiding colourings for
all maximal masks of order at most $32$, negative controls including an
exact check that $K_6$ arrows, and a recompiled census rerun at orders
$4$–$45$ matching counts and hashes); full recomputation instructions in
README.

Signed: David Balsa <davidbp87@gmail.com>
Consent to publish: yes.
Disclosure: produced with Muse (Meta), model Muse Spark 1.3, including
adversarial self-review. David authorised the work and publication and
did not personally check the mathematics. Not human peer reviewed.

