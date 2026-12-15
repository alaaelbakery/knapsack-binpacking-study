#!/usr/bin/env python3
"""Convert an OR-Library bin-packing file (binpack1..4.txt: first line P = number of problems; per problem: a name line,
a line 'C n best_known', then n weights) into one file per problem in this repo's format (n C / weights) under data/real/bp/.
Check the layout of the file you downloaded against this assumption before using it; also: cite the OR-Library and the original authors."""
import sys, os
src = sys.argv[1]; out = "data/real/bp"; os.makedirs(out, exist_ok=True)
tok = open(src).read().split(); pos = 0; P = int(tok[pos]); pos += 1
for _ in range(P):
    name = tok[pos]; pos += 1; C, n, best = int(tok[pos]), int(tok[pos + 1]), int(tok[pos + 2]); pos += 3
    w = tok[pos:pos + n]; pos += n
    with open(f"{out}/{os.path.basename(src).split('.')[0]}_{name}.txt", "w") as f: f.write(f"{n} {C}\n" + "\n".join(w) + "\n")
    with open(f"{out}/{os.path.basename(src).split('.')[0]}_{name}.best", "w") as f: f.write(str(best))
print("converted", P, "instances to", out)
