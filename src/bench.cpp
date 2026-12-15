// Benchmark driver.  Usage:
//   bench ks FILE REPS TIMEOUT_S EPS ALGO...
//   bench bp FILE REPS TIMEOUT_S EPS ALGO...
// Parsing is done once, outside the timed region. For every algorithm one untimed warm-up run is done
// (if it took >= 1 s it is kept as a measurement instead). Each measurement is one CSV row:
//   kind,instance,algo,rep,time_ns,value,ops,status,proved
// status: ok | fail (timeout or memory/time guard); proved=1 if value is a proven optimum (exact algs) or equals a bound.
#include "binpack.hpp"
#include "knapsack.hpp"
#include <cstdio>
#include <cstdlib>
#include <functional>
using namespace std;

struct Row { double ns; i64 value; i64 ops; bool fail; bool proved; };

static void emit(const char* kind, const string& inst, const string& algo, int rep, const Row& r) {
    printf("%s,%s,%s,%d,%.0f,%lld,%lld,%s,%d\n", kind, inst.c_str(), algo.c_str(), rep, r.ns, r.value, r.ops, r.fail ? "fail" : "ok", r.proved ? 1 : 0);
    fflush(stdout);
}

static void run_algo(const char* kind, const string& inst, const string& algo, int reps, function<Row()> f) {
    Row warm = f();
    int rep = 0;
    if (warm.ns >= 1e9 || warm.fail) {                 // slow/failed: keep as measurement, no warm-up repeat
        emit(kind, inst, algo, rep++, warm);
        if (warm.fail) return;
    }
    for (; rep < reps; rep++) {
        Row r = f(); emit(kind, inst, algo, rep, r);
        if (r.fail) return;
    }
}

int main(int argc, char** argv) {
    if (argc < 7) { fprintf(stderr, "usage: bench ks|bp FILE REPS TIMEOUT EPS ALGO...\n"); return 1; }
    string kind = argv[1], file = argv[2]; int reps = atoi(argv[3]); double tmo = atof(argv[4]);
    KsOpts o; o.eps = atof(argv[5]);
    if (kind == "ks") {
        KnapInst k = read_knap(file);
        for (int a = 6; a < argc; a++) {
            string alg = argv[a]; KsOpts oo = o; function<KsResult(const Deadline&)> fn;
            if (alg == "dp") fn = [&](const Deadline& d) { return ks_dp(k, oo, d); };
            else if (alg == "dp_fullrange") { oo.dp_tight_range = false; fn = [&](const Deadline& d) { return ks_dp(k, oo, d); }; }
            else if (alg == "bb") fn = [&](const Deadline& d) { return ks_bb(k, oo, d); };
            else if (alg == "bb_noinit") { oo.bb_greedy_init = false; fn = [&](const Deadline& d) { return ks_bb(k, oo, d); }; }
            else if (alg == "bb_trivialbound") { oo.bb_dantzig = false; fn = [&](const Deadline& d) { return ks_bb(k, oo, d); }; }
            else if (alg == "greedy_half") fn = [&](const Deadline&) { return ks_greedy_half(k); };
            else if (alg == "greedy_fill") fn = [&](const Deadline&) { return ks_greedy_fill(k); };
            else if (alg == "fptas") fn = [&](const Deadline& d) { return ks_fptas(k, oo, d); };
            else { fprintf(stderr, "unknown ks algo %s\n", alg.c_str()); return 1; }
            run_algo("ks", file, alg, reps, [&]() {
                Deadline d(tmo); Timer t; KsResult r = fn(d); double ns = t.ns();
                return Row{ns, r.value, r.ops, r.failed, r.optimal};
            });
        }
    } else if (kind == "bp") {
        BinInst b = read_bin(file);
        for (int a = 6; a < argc; a++) {
            string alg = argv[a]; function<BpResult()> fn; bool bound = false;
            if (alg == "nf") fn = [&]() { return bp_nf(b); };
            else if (alg == "ff") fn = [&]() { return bp_ff(b); };
            else if (alg == "ff_naive") fn = [&]() { return bp_ff_naive(b); };
            else if (alg == "bf") fn = [&]() { return bp_bf(b); };
            else if (alg == "ffd") fn = [&]() { return bp_ffd(b); };
            else if (alg == "bfd") fn = [&]() { return bp_bfd(b); };
            else if (alg == "lb1") { bound = true; fn = [&]() { BpResult r; r.bins = (int)bp_L1(b); return r; }; }
            else if (alg == "lb2") { bound = true; fn = [&]() { BpResult r; r.bins = (int)bp_L2(b); return r; }; }
            else { fprintf(stderr, "unknown bp algo %s\n", alg.c_str()); return 1; }
            run_algo("bp", file, alg, reps, [&]() {
                Timer t; BpResult r = fn(); double ns = t.ns();
                return Row{ns, (i64)r.bins, r.ops, false, bound};
            });
        }
    } else return 1;
    return 0;
}
