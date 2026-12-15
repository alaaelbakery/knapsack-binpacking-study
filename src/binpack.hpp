// 1D bin packing: Next/First/Best Fit (online), FFD/BFD (offline), lower bounds L1, L2 (Martello-Toth).
#pragma once
#include "common.hpp"
#include <set>

struct BpResult { int bins = 0; i64 ops = 0; };

inline BpResult bp_nf(const BinInst& b, std::vector<int>* asg = nullptr) {
    BpResult r; i64 rem = 0; if (asg) asg->assign(b.w.size(), -1);
    for (size_t i = 0; i < b.w.size(); i++) {
        if (r.bins == 0 || b.w[i] > rem) { r.bins++; rem = b.C; }
        rem -= b.w[i]; if (asg) (*asg)[i] = r.bins - 1; r.ops++;
    }
    return r;
}

// First Fit, naive O(n * bins) scan (kept for the engineering ablation).
inline BpResult bp_ff_naive(const BinInst& b, std::vector<int>* asg = nullptr) {
    BpResult r; std::vector<i64> rem; if (asg) asg->assign(b.w.size(), -1);
    for (size_t i = 0; i < b.w.size(); i++) {
        size_t j = 0; while (j < rem.size() && rem[j] < b.w[i]) { j++; r.ops++; }
        if (j == rem.size()) rem.push_back(b.C);
        rem[j] -= b.w[i]; if (asg) (*asg)[i] = (int)j; r.ops++;
    }
    r.bins = (int)rem.size(); return r;
}

// First Fit with a max-segment-tree over residual capacities: O(n log n). Unopened bins hold residual C.
inline BpResult bp_ff_order(const std::vector<i64>& w, i64 C, const std::vector<size_t>* order, std::vector<int>* asg) {
    BpResult r; size_t n = w.size(); if (n == 0) return r;
    size_t N = 1; while (N < n) N <<= 1;
    std::vector<i64> t(2 * N, C); if (asg) asg->assign(n, -1);
    int used = 0;
    for (size_t q = 0; q < n; q++) {
        size_t i = order ? (*order)[q] : q; i64 x = w[i];
        size_t v = 1; while (v < N) { v = (t[2 * v] >= x) ? 2 * v : 2 * v + 1; r.ops++; }
        t[v] -= x; for (size_t u = v >> 1; u >= 1; u >>= 1) t[u] = std::max(t[2 * u], t[2 * u + 1]);
        int idx = (int)(v - N); used = std::max(used, idx + 1); if (asg) (*asg)[i] = idx;
    }
    r.bins = used; return r;
}
inline BpResult bp_ff(const BinInst& b, std::vector<int>* asg = nullptr) { return bp_ff_order(b.w, b.C, nullptr, asg); }

inline std::vector<size_t> order_desc(const std::vector<i64>& w) {
    std::vector<size_t> o(w.size()); std::iota(o.begin(), o.end(), 0);
    std::stable_sort(o.begin(), o.end(), [&](size_t a, size_t c) { return w[a] > w[c]; }); return o;
}
inline BpResult bp_ffd(const BinInst& b, std::vector<int>* asg = nullptr) {
    auto o = order_desc(b.w); return bp_ff_order(b.w, b.C, &o, asg);
}

// Best Fit: tightest bin that still fits. multiset of (residual, bin id).
inline BpResult bp_bf_order(const std::vector<i64>& w, i64 C, const std::vector<size_t>* order, std::vector<int>* asg) {
    BpResult r; std::multiset<std::pair<i64, int>> s; if (asg) asg->assign(w.size(), -1);
    for (size_t q = 0; q < w.size(); q++) {
        size_t i = order ? (*order)[q] : q; i64 x = w[i];
        auto it = s.lower_bound({x, -1}); r.ops++;
        int id; i64 rem;
        if (it == s.end()) { id = r.bins++; rem = C; } else { id = it->second; rem = it->first; s.erase(it); }
        rem -= x; if (rem > 0) s.insert({rem, id}); if (asg) (*asg)[i] = id;
    }
    return r;
}
inline BpResult bp_bf(const BinInst& b, std::vector<int>* asg = nullptr) { return bp_bf_order(b.w, b.C, nullptr, asg); }
inline BpResult bp_bfd(const BinInst& b, std::vector<int>* asg = nullptr) {
    auto o = order_desc(b.w); return bp_bf_order(b.w, b.C, &o, asg);
}

// ---- lower bounds ----
inline i64 bp_L1(const BinInst& b) {
    i64 s = 0; for (i64 x : b.w) s += x; return (s + b.C - 1) / b.C;
}
// Martello-Toth L2. Evaluates alpha in {0} U {distinct weights <= C/2}, using sorted weights + prefix sums.
inline i64 bp_L2(const BinInst& b) {
    std::vector<i64> w = b.w; std::sort(w.begin(), w.end()); size_t n = w.size();
    std::vector<i64> ps(n + 1, 0); for (size_t i = 0; i < n; i++) ps[i + 1] = ps[i] + w[i];
    const i64 C = b.C, half = C / 2;
    auto ub = [&](i64 v) { return (size_t)(std::upper_bound(w.begin(), w.end(), v) - w.begin()); };
    auto lb = [&](i64 v) { return (size_t)(std::lower_bound(w.begin(), w.end(), v) - w.begin()); };
    i64 best = bp_L1(b); size_t aboveHalf = ub(half);
    std::vector<i64> alphas{0}; for (i64 x : w) if (x <= half && x != alphas.back()) alphas.push_back(x);
    for (i64 a : alphas) {
        size_t e1 = ub(C - a);                         // items <= C-a
        i64 j1 = (i64)(n - e1);                        // items > C-a
        i64 j2 = (i64)(e1 - aboveHalf);                // items in (C/2, C-a]
        i64 sj2 = ps[e1] - ps[aboveHalf];
        size_t s3 = lb(a);                             // items in [a, C/2]
        i64 sj3 = (s3 < aboveHalf) ? ps[aboveHalf] - ps[s3] : 0;
        i64 extra = sj3 - (j2 * C - sj2); i64 add = extra > 0 ? (extra + C - 1) / C : 0;
        best = std::max(best, j1 + j2 + add);
    }
    return best;
}
