// Self-contained unit tests (no external framework).
#include "systrace/parser.hpp"
#include "systrace/stats.hpp"
#include "systrace/anomaly.hpp"
#include "systrace/analyzer.hpp"
#include "systrace/report.hpp"
#include <cmath>
#include <iostream>
#include <sstream>
#include <string>

static int g_pass = 0, g_fail = 0;
#define CHECK(cond) do { \
    if (cond) { ++g_pass; } \
    else { ++g_fail; std::cout << "FAIL " << __FILE__ << ":" << __LINE__ \
                               << "  " #cond "\n"; } \
} while (0)
#define CHECK_NEAR(a, b) CHECK(std::fabs((a) - (b)) < 1e-9)

using namespace systrace;

static void testParser() {
    auto r = parseLine("2026-12-18T10:15:30.123Z ERROR storage 842.5 disk write timed out");
    CHECK(r.structured);
    CHECK(r.level == Level::Error);
    CHECK(r.component == "storage");
    CHECK(r.latencyMs.has_value());
    CHECK_NEAR(*r.latencyMs, 842.5);
    CHECK(r.message == "disk write timed out");

    auto r2 = parseLine("2026-12-18T10:15:31Z INFO auth - user login ok");
    CHECK(r2.structured && !r2.latencyMs.has_value());

    // Generic fallback: level keyword + latency token
    auto g = parseLine("something WARN happened latency_ms=123.5 retrying");
    CHECK(!g.structured);
    CHECK(g.level == Level::Warn);
    CHECK(g.latencyMs.has_value());
    CHECK_NEAR(*g.latencyMs, 123.5);

    auto g2 = parseLine("[ERROR] connection failed latency=45ms");
    CHECK(g2.level == Level::Error);
    CHECK(g2.latencyMs.has_value() && *g2.latencyMs == 45.0);

    // Malformed / garbage
    auto m = parseLine("!!! ### not a log line at all");
    CHECK(!m.structured && m.level == Level::Unknown && !m.latencyMs.has_value());

    // Bad timestamp / bad latency must not be treated as structured
    auto b = parseLine("not-a-date ERROR storage 10 msg");
    CHECK(!b.structured);
    auto b2 = parseLine("2026-12-18T10:15:30Z ERROR storage abc msg");
    CHECK(!b2.structured);
}

static void testStats() {
    std::vector<double> v = {10, 20, 30, 40, 50, 60, 70, 80, 90, 100};
    CHECK_NEAR(percentile(v, 50), 50);   // nearest-rank: ceil(.5*10)=5th
    CHECK_NEAR(percentile(v, 95), 100);  // ceil(.95*10)=10th
    CHECK_NEAR(percentile(v, 99), 100);
    CHECK_NEAR(percentile(v, 100), 100);
    CHECK_NEAR(percentile(v, 1), 10);

    auto s = summarize({100, 10, 50});   // unsorted input
    CHECK(s.count == 3);
    CHECK_NEAR(s.min, 10); CHECK_NEAR(s.max, 100);
    CHECK_NEAR(s.mean, 160.0 / 3.0);
    CHECK_NEAR(s.p50, 50);

    auto e = summarize({});
    CHECK(e.count == 0 && e.p50 == 0 && e.mean == 0);

    auto one = summarize({42.0});
    CHECK(one.count == 1 && one.p50 == 42.0 && one.p99 == 42.0);
}

static void testAnomaly() {
    RollingAnomalyDetector d(100, 3.0, 20, 50.0);
    bool anyEarly = false;
    for (int i = 0; i < 19; ++i) anyEarly = d.observe(10.0) || anyEarly;
    CHECK(!anyEarly);                    // below minSamples: never flags
    CHECK(!d.observe(10.0));             // 20th sample, steady state
    CHECK(d.observe(500.0));             // huge spike vs flat window
    // Normal jitter should not flag
    RollingAnomalyDetector d2(100, 3.0, 20, 50.0);
    bool flagged = false;
    for (int i = 0; i < 60; ++i) flagged = d2.observe(10.0 + (i % 5)) || flagged;
    CHECK(!flagged);
    CHECK(d2.windowSize() == 60);
}

static void testAnalyzer() {
    std::istringstream in(
        "2026-12-18T10:00:00Z INFO auth 10 login ok\n"
        "2026-12-18T10:00:01Z ERROR auth 200 login failed\n"
        "2026-12-18T10:00:02Z WARN storage 50 slow write\n"
        "2026-12-18T10:00:03Z FATAL storage 900 disk gone\n"
        "generic ERROR line latency_ms=70\n"
        "total garbage here\n"
        "\n");
    auto r = analyze(in);
    CHECK(r.totalLines == 7);
    CHECK(r.structuredLines == 4);
    CHECK(r.genericLines == 1);
    CHECK(r.malformedLines == 2);        // garbage + empty line
    CHECK(r.byComponent.at("auth").total == 2);
    CHECK(r.byComponent.at("auth").errors == 1);
    CHECK(r.byComponent.at("storage").errors == 1);   // FATAL counts
    CHECK(r.byComponent.at("storage").warnings == 1);
    CHECK(r.allLatencies.size() == 5);

    std::istringstream empty("");
    auto e = analyze(empty);
    CHECK(e.totalLines == 0 && e.byComponent.empty() && e.anomalyCount == 0);

    // Anomaly integration: steady stream then a spike
    std::ostringstream gen;
    for (int i = 0; i < 40; ++i)
        gen << "2026-12-18T10:00:00Z INFO api 10 ok\n";
    gen << "2026-12-18T10:01:00Z ERROR api 2000 timeout\n";
    std::istringstream in2(gen.str());
    auto r2 = analyze(in2);
    CHECK(r2.anomalyCount >= 1);
    CHECK(!r2.anomalies.empty() && r2.anomalies[0].component == "api");
}

static void testReport() {
    std::istringstream in("2026-12-18T10:00:00Z ERROR a\"b 10 x\n");
    auto r = analyze(in);
    std::string json = toJson(r);
    CHECK(json.find("\\\"") != std::string::npos); // quote escaped
    CHECK(json.find("\"total_lines\": 1") != std::string::npos);
    std::ostringstream text;
    writeTextReport(r, text);
    CHECK(text.str().find("SysTrace") != std::string::npos);
    CHECK(jsonEscape("a\\b") == "a\\\\b");
}

int main() {
    testParser();
    testStats();
    testAnomaly();
    testAnalyzer();
    testReport();
    std::cout << (g_fail == 0 ? "ALL TESTS PASSED" : "TESTS FAILED")
              << ": " << g_pass << " passed, " << g_fail << " failed\n";
    return g_fail == 0 ? 0 : 1;
}
