// Correctness tests for bin packing: validity of packings, bounds vs. exact optimum (bitmask DP, n <= 14), FFD guarantee.
#include "../src/binpack.hpp"
#include <cassert>
#include <cstdio>
#include <random>
using namespace std;

static int exact_opt(const BinInst& b) {            // dp[mask] = (bins, fill of last bin), lexicographically minimal
    size_t n = b.w.size(); vector<pair<int, i64>> dp(1u << n, {1000, 0}); dp[0] = {1, 0};
    for (unsigned m = 0; m < (1u << n); m++) {
        if (dp[m].first >= 1000) continue;
        for (size_t i = 0; i < n; i++) if (!(m >> i & 1)) {
            pair<int, i64> nx = dp[m]; if (nx.second + b.w[i] <= b.C) nx.second += b.w[i]; else { nx.first++; nx.second = b.w[i]; }
            unsigned nm = m | (1u << i); if (nx < dp[nm]) dp[nm] = nx;
        }
    }
    return dp[(1u << n) - 1].first;
}
static void check_valid(const BinInst& b, const vector<int>& a, int bins) {
    vector<i64> load(bins, 0);
    for (size_t i = 0; i < b.w.size(); i++) { assert(a[i] >= 0 && a[i] < bins); load[a[i]] += b.w[i]; }
    for (i64 l : load) assert(l <= b.C);
}
int main() {
    mt19937_64 g(777);
    for (int it = 0; it < 3000; it++) {
        BinInst b; size_t n = 1 + g() % 12; b.C = 10 + g() % 90; for (size_t i = 0; i < n; i++) b.w.push_back(1 + g() % b.C);
        int opt = exact_opt(b); vector<int> a;
        BpResult r;
        r = bp_nf(b, &a);        check_valid(b, a, r.bins); assert(r.bins >= opt);
        r = bp_ff(b, &a);        check_valid(b, a, r.bins); assert(r.bins >= opt); int ff = r.bins;
        r = bp_ff_naive(b, &a);  check_valid(b, a, r.bins); assert(r.bins == ff);          // tree == naive scan
        r = bp_bf(b, &a);        check_valid(b, a, r.bins); assert(r.bins >= opt);
        r = bp_ffd(b, &a);       check_valid(b, a, r.bins); assert(r.bins >= opt);
        assert(9 * r.bins <= 11 * opt + 6);                                                 // FFD <= 11/9 OPT + 6/9
        r = bp_bfd(b, &a);       check_valid(b, a, r.bins); assert(r.bins >= opt);
        assert(bp_L1(b) <= opt && bp_L2(b) <= opt && bp_L2(b) >= bp_L1(b));                 // valid lower bounds
        assert(ff <= (17 * opt + 9) / 10 + 1);                                              // FF <= 17/10 OPT (+ slack for ceil)
    }
    // triplet-style instance with known optimum: hand-made, OPT = 2
    BinInst t; t.C = 100; t.w = {30, 30, 40, 26, 34, 40};
    assert(exact_opt(t) == 2 && bp_L1(t) == 2);
    printf("test_bp: all checks passed\n"); return 0;
}
