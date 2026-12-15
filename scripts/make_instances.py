#!/usr/bin/env python3
"""Generate every synthetic instance + manifest.csv (fixed seeds). Adds real BPPLIB/OR-Library files if present in data/real/."""
import csv, os, subprocess, glob, sys
GEN = "build/gen"; OUT = "data/generated"; os.makedirs(OUT, exist_ok=True)
rows = []
def run(args): subprocess.run([GEN] + [str(a) for a in args], check=True)

# ---- knapsack: Pisinger families x sizes x capacity ratios x seeds ----
KS_TYPES = {1: "uncorrelated", 2: "weakly", 3: "strongly", 4: "inverse_strongly", 5: "almost_strongly",
            6: "subset_sum", 7: "similar_weights", 10: "profit_ceiling", 11: "circle"}
SIZES = [50, 100, 200, 500, 1000, 2000, 5000]
R = 1000; H = 10
for t, name in KS_TYPES.items():
    for n in SIZES:
        for h in (2, 5, 8):                      # capacity = h/(H+1) * sum of weights
            for seed in range(1, 6):
                path = f"{OUT}/ks_{name}_n{n}_h{h}_s{seed}.txt"
                run(["ks", t, n, R, H, h, 1000 * t + 100 * h + seed + n, path])
                # split by seed: seeds 1-2 train (tuning), 3-5 test (held out); disjoint instances
                rows.append(dict(kind="ks", path=path, family=name, n=n, param=f"h={h}", seed=seed,
                                 split="train" if seed <= 2 else "test", known_opt=""))

# ---- bin packing: uniform, weibull, triplets (known optimum) ----
C = 1000
BP_SIZES = [100, 500, 1000, 5000, 20000, 100000]
for n in BP_SIZES:
    for seed in range(1, 6):
        split = "train" if seed <= 2 else "test"
        for lo, hi in ((100, 400), (200, 700), (20, 100)):
            p = f"{OUT}/bp_uniform_{lo}_{hi}_n{n}_s{seed}.txt"
            run(["bp", "uniform", n, C, lo, hi, seed + n, p])
            rows.append(dict(kind="bp", path=p, family=f"uniform_{lo}_{hi}", n=n, param="", seed=seed, split=split, known_opt=""))
        for shape, scale in ((3.0, 450.0), (1.5, 250.0)):
            p = f"{OUT}/bp_weibull_{shape}_{int(scale)}_n{n}_s{seed}.txt"
            run(["bp", "weibull", n, C, shape, scale, seed + n, p])
            rows.append(dict(kind="bp", path=p, family=f"weibull_k{shape}", n=n, param=f"scale={int(scale)}", seed=seed, split=split, known_opt=""))
        if n % 3 == 0 or True:
            m = n // 3; p = f"{OUT}/bp_triplet_n{3*m}_s{seed}.txt"
            run(["bp", "triplet", m, C, seed + n, p])
            rows.append(dict(kind="bp", path=p, family="triplet", n=3 * m, param="", seed=seed, split=split, known_opt=m))

# ---- real instances: put BPPLIB / OR-Library files (n, C, weights) in data/real/bp/ ; Pisinger/other knapsack in data/real/ks/ ----
for f in sorted(glob.glob("data/real/bp/*.txt")):
    rows.append(dict(kind="bp", path=f, family="real_bpplib", n="", param="", seed=0, split="test", known_opt=""))
for f in sorted(glob.glob("data/real/ks/*.txt")):
    rows.append(dict(kind="ks", path=f, family="real_ks", n="", param="", seed=0, split="test", known_opt=""))

with open("data/manifest.csv", "w", newline="") as fh:
    w = csv.DictWriter(fh, fieldnames=["kind", "path", "family", "n", "param", "seed", "split", "known_opt"]); w.writeheader(); w.writerows(rows)
print(f"{len(rows)} instances -> data/manifest.csv")
