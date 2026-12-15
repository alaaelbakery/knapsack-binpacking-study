# Project 13 -- Knapsack and Bin Packing (experimental algorithmics)

One command reproduces every table and plot of the paper:

```bash
make reproduce        # build -> tests -> instances -> tune (train split) -> run (test split) -> analyze
```

Requirements: g++ >= 9 (C++17), Python 3.10+ with `numpy pandas scipy matplotlib`; optional `pip install ortools==<pin a version>`.
Everything is seeded; instance generation is deterministic.

## Layout
| Path | Content |
|---|---|
| `src/knapsack.hpp` | DP (capacity), Horowitz-Sahni B&B, greedy (1/2-approx) and greedy-fill, FPTAS |
| `src/binpack.hpp` | NF, FF (naive and segment tree), BF, FFD, BFD, lower bounds L1 and Martello-Toth L2 |
| `src/gen.cpp` | Pisinger knapsack generators (types 1-7, 10, 11); bin packing uniform / Weibull / triplet |
| `src/bench.cpp` | timing driver (warm-up, repetitions, timeouts, CSV rows) |
| `tests/` | correctness tests: brute force, exact bin packing optimum (bitmask DP), approximation guarantees |
| `scripts/` | `make_instances.py`, `tune.py`, `run_experiments.py`, `analyze.py`, `ortools_baseline.py`, data converters |
| `paper/` | `proposal.tex`, `main.tex` (LIPIcs skeleton), `refs.bib`; `generated/` and `figures/` are produced by `make analyze` |

## Step by step
1. `make` then `make test` -- all tests must pass before any timing.
2. `make instances` -- writes `data/generated/*` and `data/manifest.csv` (seeds 1-2 = train, 3-5 = test).
3. Real instances: put public sets in `data/real/bp/` (BPPLIB / OR-Library; see `scripts/convert_orlib_binpack.py`) and `data/real/ks/` (see `scripts/convert_pisinger.py`), then rerun `make instances`. Cite each set and check that the file layout matches the converter.
4. `make tune` -- tunes FPTAS epsilon on the train split only (rule in `scripts/tune.py`; change it to your own protocol and describe it in the paper).
5. `python3 scripts/ortools_baseline.py` -- library baseline (needs `ortools`); optional but needed for the "state-of-the-art library" requirement. `analyze.py` picks it up automatically and cross-checks your exact solvers against it.
6. `make run` then `make analyze` -- raw CSVs in `results/`, tables in `paper/generated/`, figures in `paper/figures/`, machine description in `results/environment.json`.

Run on a quiet machine, same machine for all algorithms, note CPU governor. For cache misses and branch mispredictions use `perf stat -e cache-misses,branch-misses build/bench ks FILE 5 10 0.1 dp bb`.

## Checklist against the course requirements
1. Research question: in `paper/proposal.tex`; copy to the paper introduction and answer it in the conclusion.
2. Baselines: own textbook versions + OR-Tools CP-SAT. Consider adding Pisinger's minknap/combo for knapsack (author's public code) because CP-SAT is not a specialised knapsack solver.
3. Real instances: BPPLIB, OR-Library, public knapsack sets (you must download them); Pisinger-type generators are the standard synthetic benchmark.
4. Methodology: warm-up (one untimed run; runs >= 1 s count as measurements), 5 repetitions, median + IQR, compiled C++ -O3, parsing outside the timed region, two+ measures (time, quality, operation counts).
5. Correctness: `make test` + OR-Tools cross-check in `analyze.py` (`results/crosscheck_ks.csv`).
6. Tuning on train only: `scripts/tune.py`.
7. Significance: Wilcoxon + Holm in `paper/generated/*_wilcoxon.tex`.
8. Scaling: log-log plots and fitted slopes vs. theory (`slopes_*.tex`).
9. Ablation: `*_ablation` tables (B&B init/bound, DP range, FF tree vs naive).
10. Instance analysis: per-family tables; you must write the explanation of at least three concrete cases.
11. Reproducibility: seeds fixed, `make reproduce`; pin compiler and library versions in the paper.

## Academic integrity
The numbers in the paper must come from your own run of `make reproduce`. Nothing in this repository contains results. Add the AI-usage statement to the paper; every member must be able to explain all code.
## Updated manuscript
The current manuscript is in `paper/main.tex`, with bibliography in `paper/refs.bib` and its generated tables/figures in `paper/generated/` and `paper/figures/`. The Overleaf LIPIcs class file (`lipics-v2021.cls`) is a template dependency and is not included in this repository; obtain it from the official LIPIcs template and keep it in the Overleaf project.
