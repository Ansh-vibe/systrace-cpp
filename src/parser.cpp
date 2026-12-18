#include "systrace/parser.hpp"
#include <sstream>
#include <algorithm>
#include <cctype>

namespace systrace {

std::string levelName(Level l) {
    switch (l) {
        case Level::Trace: return "TRACE";
        case Level::Debug: return "DEBUG";
        case Level::Info:  return "INFO";
        case Level::Warn:  return "WARN";
        case Level::Error: return "ERROR";
        case Level::Fatal: return "FATAL";
        default:           return "UNKNOWN";
    }
}

static std::string upper(std::string s) {
    std::transform(s.begin(), s.end(), s.begin(),
                   [](unsigned char c) { return std::toupper(c); });
    return s;
}

Level parseLevel(const std::string& token) {
    std::string t = upper(token);
    // Strip common decorations: [ERROR], ERROR:, (warn)
    t.erase(std::remove_if(t.begin(), t.end(),
            [](char c) { return c=='['||c==']'||c=='('||c==')'||c==':'||c==','; }), t.end());
    if (t == "TRACE") return Level::Trace;
    if (t == "DEBUG") return Level::Debug;
    if (t == "INFO")  return Level::Info;
    if (t == "WARN" || t == "WARNING") return Level::Warn;
    if (t == "ERROR" || t == "ERR") return Level::Error;
    if (t == "FATAL" || t == "CRITICAL" || t == "CRIT") return Level::Fatal;
    return Level::Unknown;
}

static bool looksLikeTimestamp(const std::string& t) {
    // 2026-12-18T10:15:30(.123)?(Z|+05:30)?  -- cheap structural check
    if (t.size() < 19) return false;
    auto digit = [](char c) { return c >= '0' && c <= '9'; };
    return digit(t[0]) && digit(t[1]) && digit(t[2]) && digit(t[3]) && t[4] == '-' &&
           digit(t[5]) && digit(t[6]) && t[7] == '-' && digit(t[8]) && digit(t[9]) &&
           (t[10] == 'T' || t[10] == ' ') && digit(t[11]) && digit(t[12]) && t[13] == ':';
}

static bool parseDouble(const std::string& t, double& out) {
    if (t.empty()) return false;
    try {
        std::size_t used = 0;
        out = std::stod(t, &used);
        return used == t.size();
    } catch (...) { return false; }
}

// Finds latency_ms=<n>, latency=<n>ms, latency=<n> in free text.
static std::optional<double> findLatencyToken(const std::string& line) {
    std::string low = line;
    std::transform(low.begin(), low.end(), low.begin(),
                   [](unsigned char c) { return std::tolower(c); });
    for (const char* key : {"latency_ms=", "latency_ms:", "latency=", "latency:"}) {
        std::size_t pos = low.find(key);
        if (pos == std::string::npos) continue;
        std::size_t start = pos + std::string(key).size();
        while (start < low.size() && low[start] == ' ') ++start;
        std::size_t end = start;
        while (end < low.size() && (std::isdigit((unsigned char)low[end]) || low[end] == '.')) ++end;
        double v;
        if (end > start && parseDouble(low.substr(start, end - start), v)) return v;
    }
    return std::nullopt;
}

LogRecord parseLine(const std::string& line) {
    LogRecord rec;
    std::istringstream iss(line);
    std::string ts, lvl, comp, lat;
    if (iss >> ts >> lvl >> comp >> lat) {
        Level level = parseLevel(lvl);
        double v;
        bool latOk = (lat == "-") || parseDouble(lat, v);
        if (looksLikeTimestamp(ts) && level != Level::Unknown && latOk) {
            rec.timestamp = ts;
            rec.level = level;
            rec.component = comp;
            if (lat != "-") rec.latencyMs = v;
            std::string rest;
            std::getline(iss, rest);
            std::size_t b = rest.find_first_not_of(" \t");
            rec.message = (b == std::string::npos) ? "" : rest.substr(b);
            rec.structured = true;
            return rec;
        }
    }
    // Generic fallback.
    rec.component = "unknown";
    rec.message = line;
    rec.latencyMs = findLatencyToken(line);
    std::istringstream words(line);
    std::string w;
    while (words >> w) {
        Level l = parseLevel(w);
        if (l != Level::Unknown) { rec.level = l; break; }
    }
    return rec;
}

} // namespace systrace
