#!/usr/bin/env python3
"""Tune FPTAS epsilon on the TRAIN split only. Rule (edit RULE below to match your own protocol):
choose the largest eps whose mean quality ratio (value/best_known) on train is >= TARGET, i.e. the fastest setting that is still accurate.
Writes config/tuned.json and results/tuning_train.csv. Held-out (test) instances are never touched here."""
import csv, json, subprocess, os, statistics as st
TARGET = 0.9999; GRID = [0.5, 0.3, 0.2, 0.1, 0.05, 0.02]; MAXN = 200       # small n keeps tuning cheap (FPTAS is O(n^3/eps))
os.makedirs("results", exist_ok=True); os.makedirs("config", exist_ok=True)
man = [r for r in csv.DictReader(open("data/manifest.csv")) if r["kind"] == "ks" and r["split"] == "train" and r["n"] and int(r["n"]) <= MAXN]
def run(path, eps, algos):
    out = subprocess.run(["build/bench", "ks", path, "1", "20", str(eps)] + algos, capture_output=True, text=True).stdout
    return {l.split(",")[2]: (float(l.split(",")[4]), int(l.split(",")[5]), l.split(",")[7]) for l in out.strip().splitlines()}
rows = []; REF = {}                                   # exact reference = DP (cheap for these sizes), computed once per instance
for r in man: REF[r["path"]] = run(r["path"], 0.1, ["dp"])["dp"]
for eps in GRID:
    ratios, times = [], []
    for r in man:
        ref = REF[r["path"]]; res = run(r["path"], eps, ["fptas"])
        if ref[2] != "ok" or res["fptas"][2] != "ok": continue
        ratios.append(res["fptas"][1] / max(1, ref[1])); times.append(res["fptas"][0])
    rows.append((eps, st.mean(ratios), st.median(times), len(ratios)))
with open("results/tuning_train.csv", "w") as f:
    f.write("eps,mean_ratio,median_time_ns,n_instances\n"); [f.write(",".join(map(str, r)) + "\n") for r in rows]
ok = [r for r in rows if r[1] >= TARGET]; best = max(ok, key=lambda r: r[0]) if ok else min(rows, key=lambda r: r[0])
json.dump({"eps": best[0], "rule": f"largest eps with mean train ratio >= {TARGET}"}, open("config/tuned.json", "w"), indent=2)
print("tuned eps =", best[0])
