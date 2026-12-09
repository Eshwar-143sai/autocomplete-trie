// benchmark.hpp - measures the running time of the core operations for
// n = 1,000 / 10,000 / 1,00,000 random contact names and compares trie
// autocomplete against a naive "scan every name" approach.
#pragma once
#include <algorithm>
#include <chrono>
#include <cstdio>
#include <iostream>
#include <random>
#include <string>
#include <unordered_set>
#include <vector>

#include "trie.hpp"

namespace bench {

using Clock = std::chrono::steady_clock;

inline double microseconds(Clock::time_point a, Clock::time_point b) {
    return std::chrono::duration<double, std::micro>(b - a).count();
}

inline double median(std::vector<double> v) {
    std::sort(v.begin(), v.end());
    return v[v.size() / 2];
}

// n unique names like "kxqm wpdz" (3-7 letters, space, 3-7 letters).
inline std::vector<std::string> generateNames(size_t n, unsigned seed) {
    std::mt19937 rng(seed);
    auto word = [&](int lo, int hi) {
        int len = lo + static_cast<int>(rng() % (hi - lo + 1));
        std::string s;
        for (int i = 0; i < len; i++) s += static_cast<char>('a' + rng() % 26);
        return s;
    };
    std::unordered_set<std::string> seen;
    std::vector<std::string> v;
    v.reserve(n);
    while (v.size() < n) {
        std::string s = word(3, 7) + " " + word(3, 7);
        if (seen.insert(s).second) v.push_back(s);
    }
    return v;
}

inline void run(std::ostream& os) {
    const size_t sizes[] = {1000, 10000, 100000};
    const int RUNS = 5;      // each measurement is the median of 5 runs
    const int QUERIES = 300;  // prefix queries per run
    const size_t TOPK = 5;    // suggestions shown, like a real search box
    volatile size_t sink = 0;  // stops the compiler from deleting the work

    os << "Timing (median of " << RUNS << " runs). Autocomplete = 3-letter prefix, top " << TOPK
       << " suggestions.\n\n";
    char line[256];
    snprintf(line, sizeof line, "%9s | %12s | %10s | %10s | %12s | %12s | %8s | %9s | %9s\n", "n", "insert all",
             "insert/op", "search/op", "autocomplete", "naive scan", "speed-up", "insert", "trie");
    os << line;
    snprintf(line, sizeof line, "%9s | %12s | %10s | %10s | %12s | %12s | %8s | %9s | %9s\n", "", "(ms)", "(us)",
             "(us)", "trie (us)", "(us)", "(x)", "growth", "nodes");
    os << line << std::string(122, '-') << '\n';

    double prevInsert = 0;
    for (size_t n : sizes) {
        std::vector<std::string> names = generateNames(n, 42);
        std::mt19937 rng(99);
        std::vector<std::string> prefixes;
        for (int i = 0; i < QUERIES; i++) prefixes.push_back(names[rng() % n].substr(0, 3));

        std::vector<double> tIns, tSearch, tAuto, tNaive;
        size_t nodes = 0;
        for (int run = 0; run < RUNS; run++) {
            Trie t;
            auto a = Clock::now();
            for (const auto& s : names) t.add(s, "");
            auto b = Clock::now();
            tIns.push_back(microseconds(a, b));
            nodes = t.nodeCount();

            a = Clock::now();
            size_t found = 0;
            for (const auto& s : names) found += t.find(s) ? 1 : 0;
            b = Clock::now();
            sink = sink + found;
            tSearch.push_back(microseconds(a, b) / n);

            a = Clock::now();
            for (const auto& p : prefixes) sink = sink + t.autocomplete(p, TOPK).size();
            b = Clock::now();
            tAuto.push_back(microseconds(a, b) / QUERIES);

            a = Clock::now();
            for (const auto& p : prefixes) {
                std::vector<std::string> hits;
                for (const auto& s : names)
                    if (s.compare(0, p.size(), p) == 0) hits.push_back(s);
                std::sort(hits.begin(), hits.end());
                if (hits.size() > TOPK) hits.resize(TOPK);
                sink = sink + hits.size();
            }
            b = Clock::now();
            tNaive.push_back(microseconds(a, b) / QUERIES);
        }
        double ins = median(tIns), srch = median(tSearch), au = median(tAuto), nv = median(tNaive);
        char growth[16] = "-";
        if (prevInsert > 0) snprintf(growth, sizeof growth, "%.1fx", ins / prevInsert);
        prevInsert = ins;
        snprintf(line, sizeof line, "%9zu | %12.2f | %10.3f | %10.3f | %12.3f | %12.2f | %8.0f | %9s | %9zu\n", n,
                 ins / 1000.0, ins / n, srch, au, nv, nv / au, growth, nodes);
        os << line;
    }
    os << "\n'insert growth' = insert-all time divided by the previous row (n grows 10x each row).\n"
          "A value near 10x means total insert time is linear in n, i.e. O(L) per insert.\n";
}

}  // namespace bench
