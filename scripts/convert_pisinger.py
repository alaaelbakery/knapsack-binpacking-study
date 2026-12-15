#!/usr/bin/env python3
"""Convert a generic knapsack file 'n \\n then n lines "id profit weight" \\n capacity' (common public format, e.g. Pisinger / Kellerer-Pferschy-Pisinger
test sets) to this repo's format ('n C' then 'profit weight'). Adapt the parser if your source uses a different layout."""
import sys, os
src = sys.argv[1]; out = "data/real/ks"; os.makedirs(out, exist_ok=True)
t = open(src).read().split(); n = int(t[0]); items = [(int(t[1 + 3 * i + 1]), int(t[1 + 3 * i + 2])) for i in range(n)]; C = int(t[1 + 3 * n])
open(f"{out}/{os.path.basename(src).rsplit('.', 1)[0]}.txt", "w").write(f"{n} {C}\n" + "\n".join(f"{p} {w}" for p, w in items) + "\n")
