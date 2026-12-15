// Common types, instance I/O, timing.
#pragma once
#include <algorithm>
#include <chrono>
#include <cstdint>
#include <fstream>
#include <numeric>
#include <stdexcept>
#include <string>
#include <vector>

using i64 = long long;
using i128 = __int128;

struct KnapInst { std::vector<i64> p, w; i64 C = 0; std::string name; };
struct BinInst  { std::vector<i64> w; i64 C = 0; std::string name; };

// File formats (whitespace separated):
//   knapsack: n C then n pairs "profit weight"
//   binpack : n C then n weights
inline KnapInst read_knap(const std::string& path) {
    std::ifstream f(path); if (!f) throw std::runtime_error("cannot open " + path);
    KnapInst k; size_t n; f >> n >> k.C; k.p.resize(n); k.w.resize(n);
    for (size_t i = 0; i < n; i++) f >> k.p[i] >> k.w[i];
    if (!f) throw std::runtime_error("bad knapsack file " + path);
    k.name = path; return k;
}
inline BinInst read_bin(const std::string& path) {
    std::ifstream f(path); if (!f) throw std::runtime_error("cannot open " + path);
    BinInst b; size_t n; f >> n >> b.C; b.w.resize(n);
    for (size_t i = 0; i < n; i++) f >> b.w[i];
    if (!f) throw std::runtime_error("bad binpack file " + path);
    b.name = path; return b;
}

using Clock = std::chrono::steady_clock;
struct Timer {
    Clock::time_point t0 = Clock::now();
    double ns() const { return (double)std::chrono::duration_cast<std::chrono::nanoseconds>(Clock::now() - t0).count(); }
};
// Wall-clock budget for one run. expired() is cheap enough to call every few thousand steps.
struct Deadline {
    Clock::time_point end;
    explicit Deadline(double seconds) : end(Clock::now() + std::chrono::nanoseconds((i64)(seconds * 1e9))) {}
    bool expired() const { return Clock::now() >= end; }
};
