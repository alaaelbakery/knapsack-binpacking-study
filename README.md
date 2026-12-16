# Knapsack and Bin Packing: An Experimental Study

**Project 13 — Faculty of Artificial Intelligence, Kafrelsheikh University**

## Overview

This project experimentally studies two classical optimization problems:

- **0/1 Knapsack:** selecting items to maximize total profit without exceeding a capacity.
- **One-dimensional Bin Packing:** assigning items to the fewest fixed-capacity bins.

The study compares exact, approximation, and heuristic algorithms and investigates how their performance changes across different instance families.

## Main Findings

- 567 held-out synthetic Knapsack instances from nine Pisinger-style families.
- 268 Bin Packing instances: 108 held-out synthetic instances and 160 Falkenauer benchmark instances.
- On the 345 held-out Knapsack instances where both DP and B&B completed, the geometric mean of the per-instance DP-to-B&B runtime ratio was approximately 35.2. This result is family-dependent and does not mean B&B is always faster.
- DP and B&B agreed with OR-Tools CP-SAT on all comparable proven-optimal cases: 451 DP comparisons and 353 B&B comparisons.
- On the Bin Packing triplet family, FFD and BFD used an average of 12.72% more bins than the known optimum.
- The segment-tree First Fit implementation scaled substantially better than the naive scan on large instances.

These are experimental findings for the evaluated collection, not universal guarantees.

## Algorithms

### Knapsack
- Dynamic Programming (DP)
- Branch and Bound (B&B)
- Greedy 1/2-approximation
- Greedy-fill heuristic
- Fully Polynomial-Time Approximation Scheme (FPTAS)

### Bin Packing
- Next Fit (NF)
- First Fit (FF), including naive and segment-tree implementations
- Best Fit (BF)
- First Fit Decreasing (FFD)
- Best Fit Decreasing (BFD)
- Lower bounds L1 and L2

## Repository Structure

| Path | Description |
|---|---|
| `src/` | C++ algorithm implementations |
| `tests/` | Correctness and approximation tests |
| `scripts/` | Instance generation, tuning, experiments, and analysis |
| `results/` | Recorded measurements and environment metadata |
| `paper/main.tex` | Full LaTeX manuscript |
| `paper/refs.bib` | Bibliography |
| `paper/generated/` | Generated research tables |
| `paper/figures/` | Generated PDF figures |
| `Makefile` | Build and experiment commands |

## Requirements

- C++17 compiler
- Python 3.10+
- Python packages: `numpy`, `pandas`, `scipy`, `matplotlib`
- OR-Tools is optional for the independent CP-SAT baseline.

## Build and Test

```bash
make
make test
```

The tests validate exact Knapsack methods against exhaustive enumeration and check Bin Packing feasibility, lower bounds, and heuristic properties.

## Existing Experiment Results

The repository contains recorded experiment outputs, generated tables, and figures. The full experiment pipeline is available through:

```bash
make reproduce
```

This command rebuilds, tests, generates instances, tunes parameters, runs experiments, and regenerates the analysis outputs. It can take substantial time and rewrites generated files. Do not run it merely to inspect the existing results.

## Reproducibility Notes

- Environment: WSL2, 11th Gen Intel Core i7-11850H @ 2.50 GHz.
- Python 3.14.4 and g++ 15.2.0.
- Compiler flags: `-O3 -march=native -std=c++17 -DNDEBUG`.
- Five repetitions and a five-second per-run limit.
- FPTAS parameter: epsilon = 0.2.
- The exact OR-Tools package version was not recorded and remains a reproducibility limitation.
- The full generated instance manifest and external Falkenauer input files should be retained if complete reproduction is required.
- Knapsack evaluation uses synthetic instances only.

## Paper

The manuscript source is `paper/main.tex`. It uses the LIPIcs class file `lipics-v2021.cls`, which must be available in the Overleaf project.

## Team

- Alaa Salah Bakr
- Rana Hany Ali
- Thuraya Samy
- Zeinab Talaat Samaha
- Shahd Atef Hendy

Department of Artificial Intelligence, Faculty of Artificial Intelligence, Kafrelsheikh University, Egypt.

## Limitations

- Knapsack evaluation uses synthetic instances only.
- Non-triplet Bin Packing excess is measured relative to a lower bound, not necessarily the true optimum.
- Timing measurements come from one machine and compiler configuration.
- Completion rates depend on timeout and memory limits.
- The OR-Tools version was not recorded.

## Academic Integrity and AI Use

Generative AI assisted with manuscript drafting, language editing, and inspection or explanation of project artifacts. The authors are responsible for verifying all results and approving the final submission. No new experimental results are attributed to generative AI.
