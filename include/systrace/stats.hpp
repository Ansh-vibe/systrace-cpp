#pragma once
#include <vector>
#include <cstddef>

namespace systrace {

// Nearest-rank percentile. `sorted` must be sorted ascending and non-empty.
// p in (0, 100]. Returns sorted[ceil(p/100 * n) - 1].
double percentile(const std::vector<double>& sorted, double p);

struct LatencySummary {
    std::size_t count = 0;
    double min = 0, max = 0, mean = 0;
    double p50 = 0, p95 = 0, p99 = 0;
};

// Sorts a copy of `values` (O(n log n)) and computes the summary.
// Empty input returns a zeroed summary with count == 0.
LatencySummary summarize(std::vector<double> values);

} // namespace systrace
