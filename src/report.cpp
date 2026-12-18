#include "systrace/report.hpp"
#include <algorithm>
#include <iomanip>
#include <sstream>

namespace systrace {

std::string jsonEscape(const std::string& s) {
    std::string out;
    for (char c : s) {
        switch (c) {
            case '"': out += "\\\""; break;
            case '\\': out += "\\\\"; break;
            case '\n': out += "\\n"; break;
            case '\r': out += "\\r"; break;
            case '\t': out += "\\t"; break;
            default:
                if (static_cast<unsigned char>(c) < 0x20) {
                    std::ostringstream oss;
                    oss << "\\u" << std::hex << std::setw(4) << std::setfill('0')
                        << static_cast<int>(static_cast<unsigned char>(c));
                    out += oss.str();
                } else out += c;
        }
    }
    return out;
}

struct Row {
    std::string name;
    const ComponentStats* cs;
    LatencySummary lat;
};

static std::vector<Row> sortedRows(const AnalysisResult& r, std::size_t topN) {
    std::vector<Row> rows;
    rows.reserve(r.byComponent.size());
    for (const auto& [name, cs] : r.byComponent)
        rows.push_back(Row{name, &cs, summarize(cs.latencies)});
    std::sort(rows.begin(), rows.end(), [](const Row& a, const Row& b) {
        if (a.cs->errors != b.cs->errors) return a.cs->errors > b.cs->errors;
        return a.name < b.name;
    });
    if (rows.size() > topN) rows.resize(topN);
    return rows;
}

void writeTextReport(const AnalysisResult& r, std::ostream& out, std::size_t topN) {
    LatencySummary all = summarize(r.allLatencies);
    out << "SysTrace — System Log & Telemetry Analyzer\n";
    out << "==========================================\n";
    out << "Total lines:      " << r.totalLines << "\n";
    out << "Structured lines: " << r.structuredLines << "\n";
    out << "Generic lines:    " << r.genericLines << "\n";
    out << "Malformed lines:  " << r.malformedLines << "\n";
    out << "Components:       " << r.byComponent.size() << "\n";
    out << "Latency anomalies (rolling window): " << r.anomalyCount << "\n\n";

    out << std::fixed << std::setprecision(2);
    out << "Overall latency (ms): count=" << all.count
        << " min=" << all.min << " mean=" << all.mean
        << " p50=" << all.p50 << " p95=" << all.p95
        << " p99=" << all.p99 << " max=" << all.max << "\n\n";

    out << "Top components by errors:\n";
    out << std::left << std::setw(20) << "component"
        << std::right << std::setw(10) << "total"
        << std::setw(9) << "errors" << std::setw(10) << "warnings"
        << std::setw(10) << "p50_ms" << std::setw(10) << "p95_ms"
        << std::setw(10) << "p99_ms" << "\n";
    for (const Row& row : sortedRows(r, topN)) {
        out << std::left << std::setw(20) << row.name
            << std::right << std::setw(10) << row.cs->total
            << std::setw(9) << row.cs->errors
            << std::setw(10) << row.cs->warnings
            << std::setw(10) << row.lat.p50
            << std::setw(10) << row.lat.p95
            << std::setw(10) << row.lat.p99 << "\n";
    }

    if (!r.anomalies.empty()) {
        out << "\nFirst latency anomalies (line, component, latency_ms vs window mean):\n";
        std::size_t shown = std::min<std::size_t>(r.anomalies.size(), 10);
        for (std::size_t i = 0; i < shown; ++i) {
            const auto& a = r.anomalies[i];
            out << "  line " << a.lineNumber << "  " << a.component
                << "  " << a.latencyMs << " ms (window mean "
                << a.windowMeanMs << " ms)  " << a.timestamp << "\n";
        }
    }
}

std::string toJson(const AnalysisResult& r, std::size_t topN) {
    LatencySummary all = summarize(r.allLatencies);
    std::ostringstream o;
    o << std::fixed << std::setprecision(3);
    o << "{\n";
    o << "  \"total_lines\": " << r.totalLines << ",\n";
    o << "  \"structured_lines\": " << r.structuredLines << ",\n";
    o << "  \"generic_lines\": " << r.genericLines << ",\n";
    o << "  \"malformed_lines\": " << r.malformedLines << ",\n";
    o << "  \"anomaly_count\": " << r.anomalyCount << ",\n";
    o << "  \"overall_latency_ms\": {\"count\": " << all.count
      << ", \"min\": " << all.min << ", \"mean\": " << all.mean
      << ", \"p50\": " << all.p50 << ", \"p95\": " << all.p95
      << ", \"p99\": " << all.p99 << ", \"max\": " << all.max << "},\n";
    o << "  \"components\": [";
    bool first = true;
    for (const Row& row : sortedRows(r, topN)) {
        o << (first ? "\n" : ",\n"); first = false;
        o << "    {\"name\": \"" << jsonEscape(row.name) << "\""
          << ", \"total\": " << row.cs->total
          << ", \"errors\": " << row.cs->errors
          << ", \"warnings\": " << row.cs->warnings
          << ", \"latency_ms\": {\"count\": " << row.lat.count
          << ", \"p50\": " << row.lat.p50 << ", \"p95\": " << row.lat.p95
          << ", \"p99\": " << row.lat.p99 << ", \"max\": " << row.lat.max << "}}";
    }
    o << (first ? "],\n" : "\n  ],\n");
    o << "  \"anomalies\": [";
    first = true;
    for (const auto& a : r.anomalies) {
        o << (first ? "\n" : ",\n"); first = false;
        o << "    {\"line\": " << a.lineNumber
          << ", \"timestamp\": \"" << jsonEscape(a.timestamp) << "\""
          << ", \"component\": \"" << jsonEscape(a.component) << "\""
          << ", \"latency_ms\": " << a.latencyMs
          << ", \"window_mean_ms\": " << a.windowMeanMs << "}";
    }
    o << (first ? "]\n" : "\n  ]\n");
    o << "}\n";
    return o.str();
}

} // namespace systrace
