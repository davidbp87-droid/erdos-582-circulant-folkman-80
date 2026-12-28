#!/usr/bin/env python3
"""Independent verification for the circulant Folkman census (Erdos #582).

Second implementation, written differently from census.c:
 * maximal K4-free distance masks are re-enumerated by plain include/exclude
   recursion over distances (no propagation), using forbidden distance sets
   derived from ALL quadruples of vertices (census.c uses quadruples through 0
   and minimal sets only);
 * counts and the FNV-1a mask hash are compared with results.json for n<=42;
 * for n<=32 every maximal mask is given an avoiding edge 2-colouring by an
   independent Python min-conflicts search, and the colouring is checked
   directly against the definition (every triangle not monochromatic);
 * negative controls: K6 arrows (exact backtracking finds no avoiding
   colouring), a K4-containing mask is rejected, a non-maximal mask is
   rejected, and a deliberately monochromatic triangle is rejected.
"""
import itertools
import json
import os
import random
import sys

HERE = os.path.dirname(os.path.abspath(__file__))


def fnv(data_bytes, h=1469598103934665603):
    for b in data_bytes:
        h ^= b
        h = (h * 1099511628211) & ((1 << 64) - 1)
    return h


def mask_hash(n, masks):
    h = fnv([n])
    for s in sorted(masks):
        h = fnv(s.to_bytes(8, "little"), h)
    return "%016x" % h


def forbidden_sets(n):
    """Distance sets of all K4s (all quadruples, not only those through 0)."""
    def dist(a, b):
        d = abs(a - b) % n
        return min(d, n - d)
    out = set()
    for q in itertools.combinations(range(n), 4):
        s = 0
        for a, b in itertools.combinations(q, 2):
            s |= 1 << (dist(a, b) - 1)
        out.add(s)
    return list(out)


def maximal_masks(n):
    m = n // 2
    # inclusion-minimal forbidden sets only (a superset is redundant)
    forb = []
    for f in sorted(forbidden_sets(n), key=lambda x: bin(x).count("1")):
        if not any(g & f == g for g in forb):
            forb.append(f)
    by = {d: [f for f in forb if (f >> (d - 1)) & 1] for d in range(1, m + 1)}
    res = []

    def rec(d, S):
        if d > m:
            # maximal: every missing distance is blocked by some forbidden set
            for e in range(1, m + 1):
                if not (S >> (e - 1)) & 1:
                    if not any(f & ~S == 1 << (e - 1) for f in by[e]):
                        return
            res.append(S)
            return
        rec(d + 1, S)  # exclude d
        S2 = S | (1 << (d - 1))
        # S was K4-free, so only forbidden sets containing d can become contained
        if not any(f & S2 == f for f in by[d]):
            rec(d + 1, S2)  # include d, if still K4-free

    rec(1, 0)
    return res


def graph(n, S):
    adj = [[False] * n for _ in range(n)]
    for i in range(n):
        for d in range(1, n // 2 + 1):
            if (S >> (d - 1)) & 1:
                adj[i][(i + d) % n] = adj[i][(i - d) % n] = True
    return adj


def triangles(n, adj):
    return [(i, j, k) for i, j, k in itertools.combinations(range(n), 3)
            if adj[i][j] and adj[i][k] and adj[j][k]]


def has_k4(n, adj):
    return any(all(adj[a][b] for a, b in itertools.combinations(q, 2))
               for q in itertools.combinations(range(n), 4))


def colouring_ok(n, adj, col):
    """col: dict (i,j)->0/1 for edges i<j. True iff no monochromatic triangle."""
    for i, j, k in triangles(n, adj):
        if col[(i, j)] == col[(i, k)] == col[(j, k)]:
            return False
    return True


def find_avoiding(n, S, seed=12345):
    """Independent min-conflicts search for an avoiding edge colouring."""
    adj = graph(n, S)
    edges = [(i, j) for i in range(n) for j in range(i + 1, n) if adj[i][j]]
    ei = {e: t for t, e in enumerate(edges)}
    tri = [[ei[(i, j)], ei[(i, k)], ei[(j, k)]] for i, j, k in triangles(n, adj)]
    if not tri:
        return {e: 0 for e in edges}
    inc = [[] for _ in edges]
    for t, tr in enumerate(tri):
        for e in tr:
            inc[e].append(t)
    rng = random.Random(seed + n * 1000003 + S)
    for _restart in range(50):
        col = [rng.randrange(2) for _ in edges]
        mono = [col[a] == col[b] == col[c] for a, b, c in tri]
        nbad = sum(mono)
        for _step in range(100000):
            if nbad == 0:
                return {edges[e]: col[e] for e in range(len(edges))}
            bad = [t for t in range(len(tri)) if mono[t]]
            t = rng.choice(bad)
            # flip the edge of t minimising the resulting number of mono triangles
            best, best_delta = None, None
            for e in tri[t]:
                delta = 0
                for tt in inc[e]:
                    a, b, c = (col[x] ^ (x == e) for x in tri[tt])
                    delta += (a == b == c) - mono[tt]
                if best_delta is None or delta < best_delta:
                    best, best_delta = e, delta
            e = best if rng.random() > 0.1 else rng.choice(tri[t])
            col[e] ^= 1
            for tt in inc[e]:
                nm = col[tri[tt][0]] == col[tri[tt][1]] == col[tri[tt][2]]
                nbad += nm - mono[tt]
                mono[tt] = nm
    return None


def exact_avoiding_exists(n, S):
    """Exact backtracking (for small controls only)."""
    adj = graph(n, S)
    edges = [(i, j) for i in range(n) for j in range(i + 1, n) if adj[i][j]]
    ei = {e: t for t, e in enumerate(edges)}
    tri = [[ei[(i, j)], ei[(i, k)], ei[(j, k)]] for i, j, k in triangles(n, adj)]
    col = [-1] * len(edges)

    def rec(pos):
        if pos == len(edges):
            return True
        for c in (0, 1):
            col[pos] = c
            ok = True
            for a, b, d in tri:
                if col[a] >= 0 and col[a] == col[b] == col[d]:
                    ok = False
                    break
            if ok and rec(pos + 1):
                return True
            col[pos] = -1
        return False

    return rec(0)


def main():
    with open(os.path.join(HERE, "results", "results.json")) as f:
        results = json.load(f)
    rows = {r["n"]: r for r in results["rows"]}
    assert results["unresolved_total"] == 0
    for r in results["rows"]:
        assert r["distok"] + r["edgeok"] == r["masks"], r
        assert r["unresolved"] == 0, r
    print("results.json internally consistent; orders %d..%d, %d maximal masks total"
          % (min(rows), max(rows), sum(r["masks"] for r in rows.values())))

    # Independent re-enumeration, n <= 42
    for n in range(4, 43):
        masks = maximal_masks(n)
        assert len(masks) == rows[n]["masks"], (n, len(masks), rows[n])
        assert mask_hash(n, masks) == rows[n]["maskhash"], n
    print("independent enumeration matches counts and mask hashes for n=4..42")

    # Independent avoiding colourings, n <= 32
    checked = 0
    for n in range(4, 33):
        for S in maximal_masks(n):
            adj = graph(n, S)
            assert not has_k4(n, adj)
            col = find_avoiding(n, S)
            assert col is not None, (n, S)
            assert colouring_ok(n, adj, col), (n, S)
            checked += 1
    print("independent avoiding colourings verified for all %d maximal masks, n=4..32" % checked)

    # Negative controls
    # 1. K6 arrows: no avoiding colouring (exact), and it contains K4.
    assert has_k4(6, graph(6, 0b111))
    assert not exact_avoiding_exists(6, 0b111)
    # 2. A mask containing a K4 is not K4-free: n=20, S={1,2,3} contains {0,1,2,3}? distances 1,2,3 yes.
    assert has_k4(20, graph(20, 0b111))
    # 3. Non-maximal mask is rejected by the maximality test: n=20, S={1}.
    assert 0b1 not in maximal_masks(20)
    # 4. A colouring with a monochromatic triangle is rejected.
    n, S = 20, maximal_masks(20)[0]
    adj = graph(n, S)
    col = find_avoiding(n, S)
    assert col is not None and colouring_ok(n, adj, col)
    tri = triangles(n, adj)
    if tri:
        i, j, k = tri[0]
        col[(i, j)] = col[(i, k)] = col[(j, k)] = 0
        assert not colouring_ok(n, adj, col)
    # 5. Tampered count would break the hash/count comparison.
    assert mask_hash(20, maximal_masks(20)[:-1]) != rows[20]["maskhash"]
    print("negative controls passed (K6 arrows exactly; K4 mask, non-maximal mask,")
    print("monochromatic-triangle colouring and tampered census all rejected)")
    print("ALL CHECKS PASS")
    return 0


if __name__ == "__main__":
    sys.exit(main())
