#pragma once
#include <string>
#include <optional>

namespace systrace {

enum class Level { Trace, Debug, Info, Warn, Error, Fatal, Unknown };

std::string levelName(Level l);
Level parseLevel(const std::string& token);

struct LogRecord {
    std::string timestamp;   // ISO-8601 text as written in the log
    Level level = Level::Unknown;
    std::string component;   // e.g. "auth", "storage", "network"
    std::optional<double> latencyMs;
    std::string message;
    bool structured = false; // true if it matched the documented format
};

// Documented structured format (one record per line):
//   <ISO8601-timestamp> <LEVEL> <component> <latency_ms|-> <message...>
//   2026-12-18T10:15:30.123Z ERROR storage 842.5 disk write timed out
//   2026-12-18T10:15:31Z     INFO  auth    -     user login ok
//
// Generic fallback: any other line is scanned for a level keyword
// (ERROR/WARN/INFO/...) and a "latency_ms=<number>" or "latency=<number>ms"
// token. Component is reported as "unknown". Lines with neither a level
// keyword nor a latency token are counted as malformed by the analyzer.
LogRecord parseLine(const std::string& line);

} // namespace systrace
