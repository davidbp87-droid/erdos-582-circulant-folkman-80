#!/bin/sh
set -e
cd "$(dirname "$0")"
python3 verify.py
cc -O3 -o census census.c
./census 4 45 > /tmp/census-rerun.log
python3 - <<'PY'
import json, re
rows = {r["n"]: r for r in json.load(open("results/results.json"))["rows"]}
seen = 0
for line in open("/tmp/census-rerun.log"):
    m = re.match(r"(\d+) masks (\d+) distok (\d+) edgeok (\d+) unresolved (\d+) maxsteps (\d+) nodes (\d+) forbidden (\d+) maskhash ([0-9a-f]+) witnesshash ([0-9a-f]+)", line)
    if not m:
        continue
    n = int(m.group(1)); r = rows[n]; seen += 1
    assert int(m.group(2)) == r["masks"] and int(m.group(3)) == r["distok"]
    assert int(m.group(4)) == r["edgeok"] and int(m.group(5)) == 0
    assert m.group(9) == r["maskhash"] and m.group(10) == r["witnesshash"], n
assert seen == 42, seen
print("census.c rerun orders 4..45 matches results.json (counts and hashes)")
PY
echo "ALL CHECKS PASS"
