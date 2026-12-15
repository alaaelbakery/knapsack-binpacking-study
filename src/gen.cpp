// Instance generators. Knapsack types follow Pisinger (2005) numbering.
//   gen ks TYPE N R H h SEED OUT      capacity = h/(H+1) * sum(w)
//   gen bp uniform N C LO HI SEED OUT   sizes uniform in [LO,HI]
//   gen bp weibull N C SHAPE SCALE SEED OUT
//   gen bp triplet M C SEED OUT        3M items, every triple sums to C (optimum = M)
#include "common.hpp"
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <random>
using namespace std;
static i64 U(mt19937_64& g, i64 a, i64 b) { if (b < a) b = a; return uniform_int_distribution<i64>(a, b)(g); }

int main(int argc, char** argv) {
    if (argc < 3) { fprintf(stderr, "usage: see header\n"); return 1; }
    string kind = argv[1];
    if (kind == "ks") {
        if (argc != 9) { fprintf(stderr, "gen ks TYPE N R H h SEED OUT\n"); return 1; }
        int T = atoi(argv[2]); size_t n = atoll(argv[3]); i64 R = atoll(argv[4]); i64 H = atoll(argv[5]), h = atoll(argv[6]);
        mt19937_64 g(atoll(argv[7])); vector<i64> p(n), w(n);
        for (size_t i = 0; i < n; i++) {
            i64 wi = U(g, 1, R), pi;
            switch (T) {
                case 1: pi = U(g, 1, R); break;                                  // uncorrelated
                case 2: pi = max<i64>(1, U(g, wi - R / 10, wi + R / 10)); break;   // weakly correlated
                case 3: pi = wi + R / 10; break;                                  // strongly correlated
                case 4: pi = U(g, 1, R); wi = pi + R / 10; break;                 // inverse strongly correlated
                case 5: pi = U(g, wi + R / 10 - R / 500, wi + R / 10 + R / 500); break;  // almost strongly corr.
                case 6: pi = wi; break;                                           // subset sum
                case 7: wi = U(g, 100000, 100100); pi = U(g, 1, 1000); break;     // uncorrelated, similar weights
                case 10: pi = 3 * ((wi + 2) / 3); break;                          // profit ceiling
                case 11: { double d = (double)(wi - 2 * R); pi = (i64)ceil((2.0 / 3.0) * sqrt(max(0.0, 4.0 * R * R - d * d))); if (pi < 1) pi = 1; break; } // circle
                default: fprintf(stderr, "unknown type\n"); return 1;
            }
            w[i] = wi; p[i] = pi;
        }
        i64 sw = 0, mw = 0; for (i64 x : w) { sw += x; mw = max(mw, x); }
        i64 C = max(mw, (i64)((i128)h * sw / (H + 1)));
        FILE* f = fopen(argv[8], "w"); fprintf(f, "%zu %lld\n", n, C);
        for (size_t i = 0; i < n; i++) fprintf(f, "%lld %lld\n", p[i], w[i]); fclose(f); return 0;
    }
    if (kind == "bp") {
        string t = argv[2]; vector<i64> w; i64 C; const char* out;
        if (t == "uniform") {
            if (argc != 9) return 1; size_t n = atoll(argv[3]); C = atoll(argv[4]); i64 lo = atoll(argv[5]), hi = atoll(argv[6]);
            mt19937_64 g(atoll(argv[7])); out = argv[8]; for (size_t i = 0; i < n; i++) w.push_back(U(g, lo, hi));
        } else if (t == "weibull") {
            if (argc != 9) return 1; size_t n = atoll(argv[3]); C = atoll(argv[4]); double k = atof(argv[5]), lam = atof(argv[6]);
            mt19937_64 g(atoll(argv[7])); out = argv[8]; weibull_distribution<double> d(k, lam);
            for (size_t i = 0; i < n; i++) w.push_back(min<i64>(C, max<i64>(1, (i64)llround(d(g)))));
        } else if (t == "triplet") {
            if (argc != 7) return 1; size_t m = atoll(argv[3]); C = atoll(argv[4]); mt19937_64 g(atoll(argv[5])); out = argv[6];
            for (size_t b = 0; b < m; b++) { while (true) {
                i64 x = U(g, C / 4 + 1, (C - 1) / 2), y = U(g, C / 4 + 1, (C - 1) / 2), z = C - x - y;
                if (z > C / 4 && 2 * z < C) { w.push_back(x); w.push_back(y); w.push_back(z); break; }
            } }
            shuffle(w.begin(), w.end(), g);
        } else { fprintf(stderr, "unknown bp type\n"); return 1; }
        FILE* f = fopen(out, "w"); fprintf(f, "%zu %lld\n", w.size(), C); for (i64 x : w) fprintf(f, "%lld\n", x); fclose(f); return 0;
    }
    return 1;
}
