#!/usr/bin/env python3
"""Run the main experiment on the held-out TEST split. Writes results/raw_ks.csv and results/raw_bp.csv.
Usage: run_experiments.py [--reps 5] [--timeout 10] [--split test] [--limit-n N] [--parallel 1]"""
import argparse, csv, json, os, subprocess, sys, platform
ap = argparse.ArgumentParser(); ap.add_argument("--reps", type=int, default=5); ap.add_argument("--timeout", type=float, default=10)
ap.add_argument("--split", default="test"); ap.add_argument("--limit-n", type=int, default=10**9)
ap.add_argument("--out-suffix", default=""); a = ap.parse_args()
tuned = json.load(open("config/tuned.json")) if os.path.exists("config/tuned.json") else {"eps": 0.1}
KS_ALGOS = ["dp", "dp_fullrange", "bb", "bb_noinit", "bb_trivialbound", "greedy_half", "greedy_fill", "fptas"]
BP_ALGOS = ["nf", "ff", "ff_naive", "bf", "ffd", "bfd", "lb1", "lb2"]
os.makedirs("results", exist_ok=True)
man = list(csv.DictReader(open("data/manifest.csv")))
hdr = "kind,instance,algo,rep,time_ns,value,ops,status,proved\n"
outs = {k: open(f"results/raw_{k}{a.out_suffix}.csv", "w") for k in ("ks", "bp")}
for f in outs.values(): f.write(hdr)
for r in man:
    if r["split"] != a.split: continue
    if r["n"] and int(r["n"]) > a.limit_n: continue
    algos = KS_ALGOS if r["kind"] == "ks" else BP_ALGOS
    if r["kind"] == "bp" and r["family"] != "triplet" and False: pass
    cmd = ["build/bench", r["kind"], r["path"], str(a.reps), str(a.timeout), str(tuned["eps"])] + algos
    res = subprocess.run(cmd, capture_output=True, text=True)
    if res.returncode != 0: print("FAILED", cmd, res.stderr, file=sys.stderr); continue
    outs[r["kind"]].write(res.stdout); outs[r["kind"]].flush()
    print("done", r["path"], flush=True)
# environment record for the paper (hardware, OS, compiler, flags)
env = dict(platform=platform.platform(), machine=platform.machine(), python=platform.python_version(),
           compiler=subprocess.run(["g++", "--version"], capture_output=True, text=True).stdout.splitlines()[0],
           flags="-O3 -march=native -std=c++17 -DNDEBUG", reps=a.reps, timeout_s=a.timeout, eps=tuned["eps"])
try: env["cpu"] = [l.split(":")[1].strip() for l in open("/proc/cpuinfo") if l.startswith("model name")][0]
except Exception: env["cpu"] = "unknown"
json.dump(env, open("results/environment.json", "w"), indent=2)
