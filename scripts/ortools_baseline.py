#!/usr/bin/env python3
"""State-of-the-art library baseline: Google OR-Tools (pin the version in the paper: `pip install ortools==<ver>`).
Knapsack: CP-SAT (exact). Bin packing: CP-SAT assignment model (exact, time-limited).
Timing = solver-internal wall time reported by CP-SAT (response.wall_time), so Python overhead and model building are excluded;
state this in the paper. Output rows use the same CSV schema as build/bench, algo = ortools_cpsat.
Usage: ortools_baseline.py [--split test] [--timeout 10] [--reps 5] [--limit-n N]"""
import argparse, csv, os, statistics, sys
from ortools.sat.python import cp_model
ap = argparse.ArgumentParser(); ap.add_argument("--split", default="test"); ap.add_argument("--timeout", type=float, default=10)
ap.add_argument("--reps", type=int, default=5); ap.add_argument("--limit-n", type=int, default=10**9); ap.add_argument("--suffix", default=""); a = ap.parse_args()

def solve_ks(path):
    t = open(path).read().split(); n, C = int(t[0]), int(t[1]); p = list(map(int, t[2::2][:n])); w = list(map(int, t[3::2][:n]))
    m = cp_model.CpModel(); x = [m.NewBoolVar(f"x{i}") for i in range(n)]
    m.Add(sum(w[i] * x[i] for i in range(n)) <= C); m.Maximize(sum(p[i] * x[i] for i in range(n)))
    s = cp_model.CpSolver(); s.parameters.max_time_in_seconds = a.timeout; s.parameters.num_workers = 1; s.parameters.random_seed = 1
    st = s.Solve(m); return (s.wall_time, int(s.ObjectiveValue()) if st in (cp_model.OPTIMAL, cp_model.FEASIBLE) else 0, st == cp_model.OPTIMAL)

def solve_bp(path):
    t = open(path).read().split(); n, C = int(t[0]), int(t[1]); w = list(map(int, t[2:2 + n]))
    ub = n; m = cp_model.CpModel()
    if n > 2000: return (0.0, 0, False)             # assignment model is O(n^2): skip large n (report as fail)
    from math import ceil
    ub = min(n, int(ceil(sum(w) / C * 1.3)) + 2)     # generous bin limit; raise if infeasible
    x = {(i, j): m.NewBoolVar(f"x{i}_{j}") for i in range(n) for j in range(ub)}; y = [m.NewBoolVar(f"y{j}") for j in range(ub)]
    for i in range(n): m.AddExactlyOne(x[i, j] for j in range(ub))
    for j in range(ub): m.Add(sum(w[i] * x[i, j] for i in range(n)) <= C * y[j])
    for j in range(ub - 1): m.Add(y[j] >= y[j + 1])
    m.Minimize(sum(y)); s = cp_model.CpSolver(); s.parameters.max_time_in_seconds = a.timeout; s.parameters.num_workers = 1; s.parameters.random_seed = 1
    st = s.Solve(m); return (s.wall_time, int(s.ObjectiveValue()) if st in (cp_model.OPTIMAL, cp_model.FEASIBLE) else 0, st == cp_model.OPTIMAL)

man = [r for r in csv.DictReader(open("data/manifest.csv")) if r["split"] == a.split and (not r["n"] or int(r["n"]) <= a.limit_n)]
out = {k: open(f"results/raw_{k}_ortools{a.suffix}.csv", "w") for k in ("ks", "bp")}
for f in out.values(): f.write("kind,instance,algo,rep,time_ns,value,ops,status,proved\n")
for r in man:
    fn = solve_ks if r["kind"] == "ks" else solve_bp
    for rep in range(a.reps):
        sec, val, opt = fn(r["path"]); ok = val > 0
        out[r["kind"]].write(f'{r["kind"]},{r["path"]},ortools_cpsat,{rep},{sec * 1e9:.0f},{val},0,{"ok" if ok else "fail"},{int(opt)}\n')
        if not ok: break
    print("done", r["path"], flush=True)
