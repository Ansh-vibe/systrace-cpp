#include "systrace/analyzer.hpp"

namespace systrace {

AnalysisResult analyze(std::istream& in) {
    AnalysisResult r;
    RollingAnomalyDetector detector;
    std::string line;
    while (std::getline(in, line)) {
        ++r.totalLines;
        if (!line.empty() && line.back() == '\r') line.pop_back(); // CRLF
        if (line.empty()) { ++r.malformedLines; continue; }

        LogRecord rec = parseLine(line);
        if (rec.structured) {
            ++r.structuredLines;
        } else if (rec.level != Level::Unknown || rec.latencyMs.has_value()) {
            ++r.genericLines;
        } else {
            ++r.malformedLines;
            continue;
        }

        ComponentStats& cs = r.byComponent[rec.component]; // hash-indexed, O(1) avg
        ++cs.total;
        if (rec.level == Level::Error || rec.level == Level::Fatal) ++cs.errors;
        if (rec.level == Level::Warn) ++cs.warnings;

        if (rec.latencyMs.has_value()) {
            double lat = *rec.latencyMs;
            cs.latencies.push_back(lat);
            r.allLatencies.push_back(lat);
            double meanBefore = detector.windowMean();
            if (detector.observe(lat)) {
                ++r.anomalyCount;
                if (r.anomalies.size() < AnalysisResult::kMaxStoredAnomalies) {
                    r.anomalies.push_back(AnomalyEvent{
                        r.totalLines, rec.timestamp, rec.component, lat, meanBefore});
                }
            }
        }
    }
    return r;
}

} // namespace systrace
