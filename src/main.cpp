#include "systrace/analyzer.hpp"
#include "systrace/report.hpp"
#include <fstream>
#include <iostream>
#include <string>

static void usage(const char* prog) {
    std::cerr << "Usage: " << prog << " <logfile|-> [--json <out.json>] [--top N]\n"
              << "  Parses system/application logs, indexes errors/warnings by\n"
              << "  component, computes latency p50/p95/p99 and flags rolling-\n"
              << "  window latency anomalies. '-' reads from stdin.\n";
}

int main(int argc, char** argv) {
    if (argc < 2) { usage(argv[0]); return 2; }
    std::string path = argv[1];
    std::string jsonPath;
    std::size_t topN = 10;
    for (int i = 2; i < argc; ++i) {
        std::string a = argv[i];
        if (a == "--json" && i + 1 < argc) jsonPath = argv[++i];
        else if (a == "--top" && i + 1 < argc) topN = std::stoul(argv[++i]);
        else { usage(argv[0]); return 2; }
    }

    systrace::AnalysisResult result;
    if (path == "-") {
        result = systrace::analyze(std::cin);
    } else {
        std::ifstream in(path);
        if (!in) {
            std::cerr << "error: cannot open " << path << "\n";
            return 1;
        }
        result = systrace::analyze(in);
    }

    systrace::writeTextReport(result, std::cout, topN);
    if (!jsonPath.empty()) {
        std::ofstream out(jsonPath);
        if (!out) {
            std::cerr << "error: cannot write " << jsonPath << "\n";
            return 1;
        }
        out << systrace::toJson(result, topN);
    }
    return 0;
}
