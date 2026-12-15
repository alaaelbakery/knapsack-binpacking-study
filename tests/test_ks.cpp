// Correctness tests for knapsack algorithms against brute force (n <= 18) and each other.
#include "../src/knapsack.hpp"
#include <cassert>
#include <cstdio>
#include <random>
using namespace std;

static i64 brute(const KnapInst& k) {
    size_t n = k.p.size(); i64 best = 0;
    for (unsigned m = 0; m < (1u << n); m++) {
        i64 w = 0, p = 0; for (size_t i = 0; i < n; i++) if (m >> i & 1) { w += k.w[i]; p += k.p[i]; }
        if (w <= k.C) best = max(best, p);
    }
    return best;
}
int main() {
    mt19937_64 g(12345); KsOpts o; int checked = 0;
    for (int it = 0; it < 3000; it++) {
        KnapInst k; size_t n = 1 + g() % 16; i64 R = 1 + g() % 60; k.p.resize(n); k.w.resize(n); i64 sw = 0;
        int type = it % 3;
        for (size_t i = 0; i < n; i++) { k.w[i] = 1 + g() % R; k.p[i] = type == 0 ? 1 + g() % R : type == 1 ? k.w[i] + R / 10 : k.w[i]; sw += k.w[i]; }
        k.C = max<i64>(1, (i64)(g() % (sw + 1)));
        i64 opt = brute(k); Deadline dl(60);
        KsResult dp = ks_dp(k, o, dl), bb = ks_bb(k, o, dl), hf = ks_greedy_half(k), gf = ks_greedy_fill(k);
        KsOpts o2 = o; o2.dp_tight_range = false; KsResult dp2 = ks_dp(k, o2, dl);
        KsOpts o3 = o; o3.bb_greedy_init = false; KsResult bb2 = ks_bb(k, o3, dl);
        KsOpts o4 = o; o4.bb_dantzig = false; KsResult bb3 = ks_bb(k, o4, dl);
        assert(dp.value == opt && dp2.value == opt);
        assert(bb.value == opt && bb2.value == opt && bb3.value == opt);
        assert(2 * hf.value >= opt);                 // 1/2-approximation guarantee
        assert(gf.value <= opt && hf.value <= opt);  // feasibility (never above optimum)
        for (double eps : {0.5, 0.1, 0.01}) {
            KsOpts of = o; of.eps = eps; KsResult fp = ks_fptas(k, of, dl);
            assert(fp.value <= opt);
            assert((double)fp.value >= (1.0 - eps) * (double)opt - 1e-9);   // (1-eps) guarantee
        }
        checked++;
    }
    // Larger cross-check: DP == B&B on mid-size correlated instances (brute force infeasible).
    for (int it = 0; it < 200; it++) {
        KnapInst k; size_t n = 30 + g() % 60; i64 R = 1000; k.p.resize(n); k.w.resize(n); i64 sw = 0;
        for (size_t i = 0; i < n; i++) { k.w[i] = 1 + g() % R; k.p[i] = k.w[i] + R / 10 + g() % 3; sw += k.w[i]; }
        k.C = max<i64>(1, sw / 2); Deadline dl(60);
        assert(ks_dp(k, o, dl).value == ks_bb(k, o, dl).value);
    }
    printf("test_ks: all %d small + 200 mid-size checks passed\n", checked); return 0;
}
