#!/usr/bin/env python3
"""Turn raw results into every table (paper/generated/*.tex) and plot (paper/figures/*.pdf) used in the paper.
Usage: analyze.py [--suffix _smoke]
Statistics: paired Wilcoxon signed-rank across instances, Holm-corrected. Scaling: log-log fits. Performance profiles: Dolan & More."""
import argparse, json, os, itertools
import numpy as np, pandas as pd
import matplotlib; matplotlib.use("Agg")
import matplotlib.pyplot as plt
from scipy import stats

ap = argparse.ArgumentParser(); ap.add_argument("--suffix", default=""); ap.add_argument("--split", default="test"); a = ap.parse_args()
TAB, FIG = "paper/generated", "paper/figures"; os.makedirs(TAB, exist_ok=True); os.makedirs(FIG, exist_ok=True)
man = pd.read_csv("data/manifest.csv"); man = man[man.split == a.split].rename(columns={"path": "instance"})
tex = lambda s: str(s).replace("_", r"\_")

def load(kind):
    p = f"results/raw_{kind}{a.suffix}.csv"
    if not os.path.exists(p): return None
    d = pd.read_csv(p); po = f"results/raw_{kind}_ortools{a.suffix}.csv"
    if os.path.exists(po): d = pd.concat([d, pd.read_csv(po)], ignore_index=True)     # library baseline (scripts/ortools_baseline.py)
    d = d.merge(man[["instance", "family", "n", "param", "known_opt"]], on="instance", how="inner")
    g = d.groupby(["instance", "family", "n", "param", "known_opt", "algo"], dropna=False)
    def agg(x):
        ok = x[x.status == "ok"]
        return pd.Series(dict(time_ms=ok.time_ns.median() / 1e6 if len(ok) else np.nan,
                              q1=ok.time_ns.quantile(.25) / 1e6 if len(ok) else np.nan, q3=ok.time_ns.quantile(.75) / 1e6 if len(ok) else np.nan,
                              value=ok.value.iloc[-1] if len(ok) else np.nan, ops=ok.ops.median() if len(ok) else np.nan,
                              solved=float((x.status == "ok").all()), proved=float(ok.proved.max()) if len(ok) else 0.0, reps=len(ok)))
    return g.apply(agg).reset_index()

def write_table(df, name, caption, best=None, fmt="{:.3g}", colfmt=None):
    """best: 'min' or 'max' -> bold the best value in each ROW (ignoring NaN)."""
    cols = list(df.columns); lines = []
    for idx, row in df.iterrows():
        vals = row.values.astype(float) if best else None
        b = (np.nanmin(vals) if best == "min" else np.nanmax(vals)) if best and not np.all(np.isnan(vals)) else None
        cells = [tex(idx)]
        for c in cols:
            v = row[c]
            s = "--" if pd.isna(v) else fmt.format(v)
            if b is not None and not pd.isna(v) and v == b: s = r"\textbf{" + s + "}"
            cells.append(s)
        lines.append(" & ".join(cells) + r" \\")
    t = ("\\begin{table}[t]\\centering\\small\n\\caption{" + caption + "}\\label{tab:" + name + "}\n\\begin{tabular}{l" + "r" * len(cols) + "}\\toprule\n"
         + " & ".join([""] + [tex(c) for c in cols]) + " \\\\\\midrule\n" + "\n".join(lines) + "\n\\bottomrule\\end{tabular}\\end{table}\n")
    open(f"{TAB}/{name}.tex", "w").write(t)

def holm(ps):
    order = np.argsort(ps); m = len(ps); adj = np.empty(m); run = 0
    for rank, i in enumerate(order): run = max(run, (m - rank) * ps[i]); adj[i] = min(1, run)
    return adj

def wilcoxon_table(piv_by_metric, pairs, name, caption):
    rows = []
    for metric, piv in piv_by_metric.items():
        for x, y in pairs.get(metric, []):
            if x not in piv or y not in piv: continue
            d = piv[[x, y]].dropna()
            if len(d) < 6: continue
            diff = d[x] - d[y]
            p = 1.0 if np.allclose(diff, 0) else stats.wilcoxon(d[x], d[y], zero_method="wilcox").pvalue
            rows.append(dict(metric=metric, A=x, B=y, n=len(d), med_A=d[x].median(), med_B=d[y].median(), p=p))
    if not rows: return
    r = pd.DataFrame(rows); r["p_holm"] = holm(r.p.values)
    lines = [" & ".join([tex(x.metric), tex(x.A), tex(x.B), str(x.n), f"{x.med_A:.3g}", f"{x.med_B:.3g}", f"{x.p:.2g}", f"{x.p_holm:.2g}" + (r"$^{*}$" if x.p_holm < .05 else "")]) + r" \\" for x in r.itertuples()]
    open(f"{TAB}/{name}.tex", "w").write("\\begin{table}[t]\\centering\\small\n\\caption{" + caption + "}\\label{tab:" + name + "}\n\\begin{tabular}{lllrrrrr}\\toprule\n"
        "metric & A & B & $n$ & med.\\ A & med.\\ B & $p$ & $p_{\\mathrm{Holm}}$ \\\\\\midrule\n" + "\n".join(lines) + "\n\\bottomrule\\end{tabular}\\end{table}\n")
    r.to_csv(f"results/wilcoxon_{name}{a.suffix}.csv", index=False)

def perf_profile(piv, algos, fname, title, xlabel, maxtau=100):
    piv = piv[algos].dropna(how="all"); best = piv.min(axis=1)
    taus = np.logspace(0, np.log10(maxtau), 200); plt.figure(figsize=(5, 3.4))
    for al in algos:
        ratio = piv[al] / best; plt.step(taus, [(ratio <= t).mean() for t in taus], where="post", label=al.replace("_", " "))
    plt.xscale("log"); plt.xlabel(xlabel); plt.ylabel(r"fraction of instances $\rho(\tau)$"); plt.title(title, fontsize=9); plt.legend(fontsize=7); plt.grid(alpha=.3)
    plt.tight_layout(); plt.savefig(f"{FIG}/{fname}.pdf"); plt.close()

def scaling(df, algos, theory, fname, title, ycol="time_ms"):
    fams = sorted(df.family.unique()); cols = min(3, len(fams)); rows_ = int(np.ceil(len(fams) / cols))
    fig, axs = plt.subplots(rows_, cols, figsize=(3.2 * cols, 2.6 * rows_), squeeze=False); fits = []
    for ax, fam in zip(axs.flat, fams):
        for al in algos:
            s = df[(df.family == fam) & (df.algo == al)].dropna(subset=[ycol]).groupby("n")[ycol].median()
            if len(s) < 2: continue
            ax.loglog(s.index, s.values, "o-", ms=3, label=al.replace("_", " "))
            if len(s) >= 3: fits.append(dict(family=fam, algo=al, slope=np.polyfit(np.log(s.index.values.astype(float)), np.log(s.values), 1)[0], points=len(s)))
        ax.set_title(fam.replace("_", " "), fontsize=8); ax.grid(alpha=.3, which="both"); ax.set_xlabel("n"); ax.set_ylabel("median time (ms)")
    for ax in list(axs.flat)[len(fams):]: ax.axis("off")
    axs.flat[0].legend(fontsize=6); fig.suptitle(title, fontsize=9); fig.tight_layout(); fig.savefig(f"{FIG}/{fname}.pdf"); plt.close(fig)
    if fits:
        f = pd.DataFrame(fits); f["theory"] = f.algo.map(theory); f.to_csv(f"results/scaling_{fname}{a.suffix}.csv", index=False)
        piv = f.pivot_table(index="family", columns="algo", values="slope"); write_table(piv, f"slopes_{fname}", f"Fitted log--log slope of median time vs.\\ $n$ ({title}). Theory: " + ", ".join(f"{tex(k)}: {v}" for k, v in theory.items()) + ".", fmt="{:.2f}")

headline = {}
# =========================== KNAPSACK ===========================
ks = load("ks")
if ks is not None and len(ks):
    ref = ks[(ks.proved == 1) & (ks.solved == 1)].groupby("instance").value.max().rename("ref")
    ks = ks.merge(ref, on="instance", how="left"); ks["ratio"] = ks.value / ks.ref
    ks.loc[ks.solved == 0, ["time_ms", "ratio"]] = np.nan
    ks.to_csv(f"results/summary_ks{a.suffix}.csv", index=False)
    main = ["dp", "bb", "greedy_half", "greedy_fill", "fptas"] + (["ortools_cpsat"] if (ks.algo == "ortools_cpsat").any() else [])
    # correctness cross-check against the trusted library: exact solvers must agree wherever both proved optimality
    pv_ = ks[(ks.proved == 1) & (ks.solved == 1)].pivot_table(index="instance", columns="algo", values="value")
    if "ortools_cpsat" in pv_:
        bad = [(x, int((lambda q: (q[x] != q["ortools_cpsat"]).sum())(pv_[[x, "ortools_cpsat"]].dropna())), int(pv_[[x, "ortools_cpsat"]].dropna().shape[0])) for x in ("dp", "bb") if x in pv_]
        pd.DataFrame(bad, columns=["algo", "mismatches", "compared"]).to_csv(f"results/crosscheck_ks{a.suffix}.csv", index=False); print("crosscheck vs OR-Tools:", bad)
    t = ks[ks.algo.isin(main)].pivot_table(index="family", columns="algo", values="time_ms", aggfunc="median")[main]
    write_table(t, "ks_time", "Knapsack: median over test instances of the median running time (ms; 5 repetitions each; failures excluded). Best per row in bold.", best="min")
    s = ks[ks.algo.isin(main)].pivot_table(index="family", columns="algo", values="solved", aggfunc="mean")[main] * 100
    write_table(s, "ks_solved", "Knapsack: percentage of test instances solved within the time/memory limit.", best="max", fmt="{:.0f}")
    q = ks[ks.algo.isin(["greedy_half", "greedy_fill", "fptas"])].pivot_table(index="family", columns="algo", values="ratio", aggfunc="mean")
    write_table(q, "ks_quality", "Knapsack: mean solution value divided by the proven optimum (1 is optimal).", best="max", fmt="{:.4f}")
    ab = {}
    for base, var in (("dp", "dp_fullrange"), ("bb", "bb_noinit"), ("bb", "bb_trivialbound")):
        p_ = ks.pivot_table(index="instance", columns="algo", values="time_ms")
        if base in p_ and var in p_:
            r = (p_[var] / p_[base]); fam = ks.drop_duplicates("instance").set_index("instance").family
            ab[f"{var}/{base}"] = r.groupby(fam).median()
    if ab: write_table(pd.DataFrame(ab), "ks_ablation", "Ablation: median slowdown (ablated / full) per instance family; values $>1$ mean the removed component helps.", fmt="{:.2f}")
    piv_t = ks.pivot_table(index="instance", columns="algo", values="time_ms"); piv_q = ks.pivot_table(index="instance", columns="algo", values="ratio")
    wilcoxon_table({"time_ms": piv_t, "ratio": piv_q}, {"time_ms": [("bb", "dp"), ("bb", "bb_noinit"), ("bb", "bb_trivialbound"), ("dp", "dp_fullrange")],
                    "ratio": [("greedy_fill", "greedy_half"), ("fptas", "greedy_fill")]}, "ks_wilcoxon", "Paired Wilcoxon signed-rank tests over test instances (A vs.\\ B). $^{*}$: significant at 0.05 after Holm correction.")
    ex = [x for x in ["dp", "bb", "bb_noinit", "bb_trivialbound"] if x in piv_t]
    if len(ex) >= 2: perf_profile(piv_t, ex, "ks_profile", "Knapsack exact solvers: time profile", r"time within factor $\tau$ of best")
    scaling(ks[ks.param == "h=5"], ["dp", "bb", "greedy_fill", "fptas"], {"dp": "n^2 (C~n)", "bb": "exp. worst case", "greedy_fill": "n log n", "fptas": "n^3/eps"}, "ks_scaling", "Knapsack scaling (capacity ratio h=5)")
    if "dp" in piv_t and "bb" in piv_t:
        both = piv_t[["dp", "bb"]].dropna(); headline["ks_bb_over_dp_geomean_speedup"] = float(np.exp(np.log(both.dp / both.bb).mean())) if len(both) else float("nan")
# =========================== BIN PACKING ===========================
bp = load("bp")
if bp is not None and len(bp):
    lb = bp[bp.algo.isin(["lb1", "lb2"])].pivot_table(index="instance", columns="algo", values="value")
    bound = lb.max(axis=1).rename("lb"); bp = bp.merge(bound, on="instance", how="left")
    kn = pd.to_numeric(bp.known_opt, errors="coerce"); bp["ref"] = kn.fillna(bp.lb); bp["excess"] = (bp.value - bp.ref) / bp.ref * 100
    bp.to_csv(f"results/summary_bp{a.suffix}.csv", index=False)
    if (bp.algo == "ortools_cpsat").any():
        o = bp[(bp.algo == "ortools_cpsat") & (bp.proved == 1)]; chk = o.merge(bp[bp.algo == "lb2"][["instance", "value"]], on="instance", suffixes=("", "_lb"))
        print("OR-Tools bins < lower bound (must be 0):", int((chk.value < chk.value_lb).sum()))
    heur = ["nf", "ff", "bf", "ffd", "bfd"]; h = bp[bp.algo.isin(heur)]
    write_table(h.pivot_table(index="family", columns="algo", values="excess", aggfunc="mean")[heur], "bp_excess", "Bin packing: mean percentage of bins above the reference (known optimum for triplets, otherwise $\\max(L_1,L_2)$ lower bound). Best per row in bold.", best="min", fmt="{:.2f}")
    hit = h.assign(hit=(h.value == h.ref).astype(float)).pivot_table(index="family", columns="algo", values="hit", aggfunc="mean")[heur] * 100
    write_table(hit, "bp_hit", "Bin packing: percentage of instances on which the heuristic reaches the reference value (provably optimal).", best="max", fmt="{:.0f}")
    tm = bp[bp.algo.isin(["ff", "ff_naive", "bf", "ffd", "bfd"])].pivot_table(index="family", columns="algo", values="time_ms", aggfunc="median")
    write_table(tm, "bp_time", "Bin packing: median running time (ms) including sorting for FFD/BFD.", best="min")
    l2 = bp[bp.algo == "lb2"].merge(bp[bp.algo == "lb1"][["instance", "value"]], on="instance", suffixes=("", "_l1"))
    if len(l2): write_table(l2.assign(gain=(l2.value - l2.value_l1)).pivot_table(index="family", values="gain", aggfunc="mean"), "bp_l2gain", "Mean number of extra bins certified by $L_2$ over $L_1$.", fmt="{:.2f}")
    pv = bp.pivot_table(index="instance", columns="algo", values="value"); pt = bp.pivot_table(index="instance", columns="algo", values="time_ms")
    wilcoxon_table({"bins": pv, "time_ms": pt}, {"bins": [("ffd", "bfd"), ("ff", "bf"), ("ffd", "ff"), ("bfd", "bf")], "time_ms": [("ff", "ff_naive"), ("ffd", "ff")]}, "bp_wilcoxon", "Bin packing: paired Wilcoxon signed-rank tests across test instances. $^{*}$: significant at 0.05 after Holm correction.")
    ratio = pv[heur].div(bound.reindex(pv.index), axis=0); perf_profile(ratio.rename(columns=str), heur, "bp_profile", "Bin packing: solution-quality profile", r"bins within factor $\tau$ of best", maxtau=1.5)
    scaling(bp, ["ff", "ff_naive", "bf", "ffd", "bfd"], {"ff": "n log n", "ff_naive": "n*bins", "bf": "n log n", "ffd": "n log n", "bfd": "n log n"}, "bp_scaling", "Bin packing scaling")
    for al in ("ffd", "bfd"): 
        x = bp[(bp.algo == al) & (bp.family == "triplet")]
        if len(x): headline[f"bp_{al}_triplet_excess_pct"] = float(x.excess.mean())
json.dump(headline, open(f"results/headline{a.suffix}.json", "w"), indent=2)
with open(f"{TAB}/headline.tex", "w") as f:
    for k, v in headline.items(): f.write("\\newcommand{\\hl" + "".join(w.capitalize() for w in k.split("_")) + "}{" + f"{v:.3g}" + "}\n")
print("tables:", sorted(os.listdir(TAB))); print("figures:", sorted(os.listdir(FIG)))
