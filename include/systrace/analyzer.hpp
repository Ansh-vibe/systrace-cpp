#pragma once
#include "systrace/parser.hpp"
#include "systrace/stats.hpp"
#include "systrace/anomaly.hpp"
#include <istream>
#include <string>
#include <unordered_map>
#include <vector>
#include <cstdint>

namespace systrace {

struct ComponentStats {
    std::uint64_t total = 0;
    std::uint64_t errors = 0;   // ERROR + FATAL
    std::uint64_t warnings = 0;
    std::vector<double> latencies;
};

struct AnomalyEvent {
    std::uint64_t lineNumber = 0;
    std::string timestamp;
    std::string component;
    double latencyMs = 0;
    double windowMeanMs = 0;
};

struct AnalysisResult {
    std::uint64_t totalLines = 0;
    std::uint64_t structuredLines = 0;
    std::uint64_t genericLines = 0;
    std::uint64_t malformedLines = 0;
    std::unordered_map<std::string, ComponentStats> byComponent;
    std::vector<double> allLatencies;
    std::vector<AnomalyEvent> anomalies; // capped at kMaxStoredAnomalies
    std::uint64_t anomalyCount = 0;      // true total, even past the cap
    static constexpr std::size_t kMaxStoredAnomalies = 1000;
};

// Streams the input line by line (the file itself is never loaded whole).
// Latency samples are retained (8 bytes each) so exact percentiles can be
// computed; see README "Limitations" for the memory trade-off.
AnalysisResult analyze(std::istream& in);

} // namespace systrace
