// 0/1 knapsack algorithms: DP, Horowitz-Sahni branch-and-bound, greedy, FPTAS.
#pragma once
#include "common.hpp"
#include <limits>

struct KsResult {
    i64 value = 0;
    bool optimal = false;   // proven optimal
    bool failed = false;    // timeout / memory cap -> value is not meaningful as optimum
    i64 ops = 0;            // algorithm-specific operation count (DP cells, B&B nodes, ...)
};

struct KsOpts {
    double eps = 0.1;            // FPTAS accuracy
    i64 dp_cell_cap = 4000000000LL;  // refuse DP if n*C larger (time guard)
    i64 dp_mem_cap = 400000000LL;    // refuse if table entries larger (memory guard)
    bool bb_greedy_init = true;      // ablation: start with greedy lower bound
    bool bb_dantzig = true;          // ablation: Dantzig bound vs trivial "all remaining profit" bound
    bool dp_tight_range = true;      // ablation: only scan capacities up to sum of weights so far
};

// ---------- helpers ----------
struct Sorted { std::vector<i64> p, w; };
inline Sorted sort_by_density(const KnapInst& k) {
    size_t n = k.p.size(); std::vector<size_t> idx; idx.reserve(n);
    for (size_t i = 0; i < n; i++) if (k.w[i] <= k.C) idx.push_back(i);   // drop items that never fit
    std::sort(idx.begin(), idx.end(), [&](size_t a, size_t b) {
        return (i128)k.p[a] * k.w[b] > (i128)k.p[b] * k.w[a]; });
    Sorted s; for (size_t i : idx) { s.p.push_back(k.p[i]); s.w.push_back(k.w[i]); }
    return s;
}

// ---------- exact: DP over capacity, O(nC) time, O(C) memory ----------
inline KsResult ks_dp(const KnapInst& k, const KsOpts& o, const Deadline& dl) {
    KsResult r; size_t n = k.p.size();
    if (k.C + 1 > o.dp_mem_cap || (i128)n * k.C > o.dp_cell_cap) { r.failed = true; return r; }
    std::vector<i64> dp(k.C + 1, 0); i64 sumw = 0, prev = 0;   // dp[c] = best profit with weight <= c
    for (size_t i = 0; i < n; i++) {
        i64 w = k.w[i], p = k.p[i]; if (w > k.C) continue;
        sumw += w;
        i64 top = o.dp_tight_range ? std::min(k.C, sumw) : k.C;
        for (i64 c = prev + 1; c <= top; c++) dp[c] = dp[prev];   // newly reachable range inherits the old maximum
        prev = std::max(prev, top);
        for (i64 c = top; c >= w; c--) { i64 v = dp[c - w] + p; if (v > dp[c]) dp[c] = v; }
        r.ops += std::max<i64>(0, top - w + 1);
        if ((i & 63) == 0 && dl.expired()) { r.failed = true; return r; }
    }
    r.value = dp[prev]; r.optimal = true; return r;
}

// ---------- greedy ----------
// greedy_half: max(prefix by density, best single item) -> classic 1/2-approximation.
inline KsResult ks_greedy_half(const KnapInst& k) {
    KsResult r; Sorted s = sort_by_density(k); i64 rc = k.C, v = 0; size_t i = 0;
    while (i < s.p.size() && s.w[i] <= rc) { rc -= s.w[i]; v += s.p[i]; i++; }
    i64 best1 = 0; for (size_t j = 0; j < s.p.size(); j++) best1 = std::max(best1, s.p[j]);
    r.value = std::max(v, best1); r.ops = (i64)s.p.size(); return r;
}
// greedy_fill: density order, skip items that do not fit but keep scanning (no worst-case guarantee).
inline KsResult ks_greedy_fill(const KnapInst& k) {
    KsResult r; Sorted s = sort_by_density(k); i64 rc = k.C, v = 0;
    for (size_t i = 0; i < s.p.size(); i++) if (s.w[i] <= rc) { rc -= s.w[i]; v += s.p[i]; }
    r.value = v; r.ops = (i64)s.p.size(); return r;
}

// ---------- exact: Horowitz-Sahni branch and bound (iterative, Dantzig bound via prefix sums) ----------
inline KsResult ks_bb(const KnapInst& k, const KsOpts& o, const Deadline& dl) {
    KsResult r; Sorted s = sort_by_density(k); const size_t n = s.p.size();
    std::vector<i64> pw(n + 1, 0), pp(n + 1, 0);
    for (size_t i = 0; i < n; i++) { pw[i + 1] = pw[i] + s.w[i]; pp[i + 1] = pp[i] + s.p[i]; }
    auto bound = [&](size_t i, i64 rc) -> i64 {
        if (!o.bb_dantzig) return pp[n] - pp[i];
        size_t j = std::upper_bound(pw.begin(), pw.end(), pw[i] + rc) - pw.begin() - 1;  // items i..j-1 fit
        i64 u = pp[j] - pp[i];
        if (j < n) u += (i64)(((i128)(rc - (pw[j] - pw[i])) * s.p[j]) / s.w[j]);
        return u;
    };
    i64 best = o.bb_greedy_init ? ks_greedy_fill(k).value : 0;
    std::vector<size_t> taken; size_t i = 0; i64 rc = k.C, cp = 0; i64 iter = 0;
    while (true) {
        if (((++iter) & 16383) == 0 && dl.expired()) { r.failed = true; r.ops = iter; r.value = best; return r; }
        if (cp + bound(i, rc) > best) {
            while (i < n && s.w[i] <= rc) { taken.push_back(i); rc -= s.w[i]; cp += s.p[i]; i++; }
            if (cp > best) best = cp;
            if (i < n) { i++; continue; }   // item i does not fit: exclude it
        }
        if (taken.empty()) break;
        size_t t = taken.back(); taken.pop_back(); rc += s.w[t]; cp -= s.p[t]; i = t + 1;
    }
    r.value = best; r.optimal = true; r.ops = iter; return r;
}

// ---------- FPTAS (Ibarra-Kim): DP over scaled profits, O(n^2/eps * n) = O(n^3/eps) worst case here ----------
// We track the real profit of the set attaining each scaled profit, so the returned value is a real feasible profit.
inline KsResult ks_fptas(const KnapInst& k, const KsOpts& o, const Deadline& dl) {
    KsResult r; Sorted s = sort_by_density(k); const size_t n = s.p.size(); if (n == 0) { r.optimal = false; return r; }
    i64 pmax = *std::max_element(s.p.begin(), s.p.end());
    double K = o.eps * (double)pmax / (double)n; if (K < 1.0) K = 1.0;       // K=1 means exact profits
    std::vector<i64> sp(n); i64 P = 0; for (size_t i = 0; i < n; i++) { sp[i] = (i64)((double)s.p[i] / K); P += sp[i]; }
    if (P + 1 > o.dp_mem_cap || (i128)n * P > o.dp_cell_cap) { r.failed = true; return r; }
    const i64 INF = std::numeric_limits<i64>::max() / 4;
    std::vector<i64> mw(P + 1, INF), rp(P + 1, 0); mw[0] = 0; i64 cur = 0;
    for (size_t i = 0; i < n; i++) {
        cur += sp[i];
        for (i64 q = cur; q >= sp[i]; q--) {
            i64 cand = mw[q - sp[i]] + s.w[i];
            if (cand <= k.C && cand < mw[q]) { mw[q] = cand; rp[q] = rp[q - sp[i]] + s.p[i]; }
        }
        r.ops += std::max<i64>(0, cur - sp[i] + 1);
        if ((i & 15) == 0 && dl.expired()) { r.failed = true; return r; }
    }
    for (i64 q = 0; q <= P; q++) if (mw[q] <= k.C) r.value = std::max(r.value, rp[q]);
    r.optimal = (K <= 1.0 && sp.size() > 0);   // with K==1 the scaled DP is exact
    return r;
}
