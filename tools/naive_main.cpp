// Deliberately naive baseline for benchmarking ONLY (not the product):
// loads the whole file into memory, then rescans every line once per
// distinct component to count errors/warnings and collect latencies.
// O(components x lines) rescans + full-file storage, vs. SysTrace's single
// streaming pass with hash indexing. Same parser, so the comparison isolates
// the indexing/streaming design, not parsing.
#include "systrace/parser.hpp"
#include "systrace/stats.hpp"
#include <cstdint>
#include <fstream>
#include <iostream>
#include <set>
#include <vector>
#include <string>

int main(int argc, char** argv) {
    if (argc < 2) { std::cerr << "usage: systrace_naive <logfile>\n"; return 2; }
    std::ifstream in(argv[1]);
    if (!in) { std::cerr << "cannot open " << argv[1] << "\n"; return 1; }
    std::vector<std::string> lines;
    std::string line;
    while (std::getline(in, line)) lines.push_back(line);

    std::set<std::string> components;
    for (const auto& l : lines) {
        auto rec = systrace::parseLine(l);
        if (rec.structured) components.insert(rec.component);
    }
    std::uint64_t totalErrors = 0;
    for (const auto& comp : components) {
        std::uint64_t errors = 0, warnings = 0;
        std::vector<double> lat;
        for (const auto& l : lines) {           // full rescan per component
            auto rec = systrace::parseLine(l);
            if (!rec.structured || rec.component != comp) continue;
            if (rec.level == systrace::Level::Error ||
                rec.level == systrace::Level::Fatal) ++errors;
            if (rec.level == systrace::Level::Warn) ++warnings;
            if (rec.latencyMs) lat.push_back(*rec.latencyMs);
        }
        auto s = systrace::summarize(lat);
        totalErrors += errors;
        std::cout << comp << " errors=" << errors << " warnings=" << warnings
                  << " p95=" << s.p95 << "\n";
    }
    std::cout << "total_errors=" << totalErrors << " lines=" << lines.size() << "\n";
    return 0;
}
