#pragma once
#include "systrace/analyzer.hpp"
#include <string>
#include <ostream>

namespace systrace {

// Human-readable summary. Components sorted by error count, then name.
void writeTextReport(const AnalysisResult& r, std::ostream& out, std::size_t topN = 10);

// Machine-readable summary (same data). Hand-rolled JSON with proper
// string escaping; no external dependency.
std::string toJson(const AnalysisResult& r, std::size_t topN = 10);

std::string jsonEscape(const std::string& s);

} // namespace systrace
