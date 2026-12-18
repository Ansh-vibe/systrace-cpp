# SysTrace

**Live demo:** https://ansh-vibe.github.io/systrace-cpp/ — interactive browser version of the analysis logic (sample log, percentiles, anomaly detection). The C++ CLI below is the real tool; benchmark numbers are from the C++ build.
 — System Log & Telemetry Analyzer (C++17)

A command-line tool that streams large system/application log files, indexes
errors and warnings by component, computes latency percentiles (p50/p95/p99),
detects latency anomaly spikes with a rolling window, and emits a text +
JSON summary report.

Built as a systems-programming project: single-pass streaming I/O, hash-map
indexing, exact percentile statistics, and measured performance against a
naive baseline (see [BENCHMARKS.md](BENCHMARKS.md)).

## Log format

Structured lines (one record per line):

```
<ISO8601-timestamp> <LEVEL> <component> <latency_ms|-> <message...>
2026-12-18T10:15:30.123Z ERROR storage 842.5 disk write timed out
2026-12-18T10:15:31Z     INFO  auth    -     user login ok
```

Generic lines are also handled: any line containing a level keyword
(`ERROR`, `[WARN]`, `FATAL`, …) and/or a `latency_ms=<n>` / `latency=<n>ms`
token is counted under component `unknown`. Lines with neither are counted
as malformed (never silently dropped — the report shows the count).

## Build

```bash
# CMake (preferred)
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build -j

# or plain Makefile fallback (g++ -O2 -std=c++17 -Wall -Wextra)
make
```

## Run

```bash
./build/systrace examples/sample.log
./build/systrace examples/sample.log --json report.json --top 5
cat app.log | ./build/systrace -          # stdin
```

Sample input/output: `examples/sample.log`, `examples/sample_output.txt`,
`examples/sample_report.json`.

## Test

```bash
./build/systrace_tests     # or: make test   (49 checks, no external framework)
```

Covers the parser (structured, generic, malformed, bad timestamp/latency),
nearest-rank percentiles (incl. empty/single-element), the rolling anomaly
detector (warm-up, spike, jitter), the analyzer (counts, empty file,
anomaly integration), and JSON escaping/report output.

## Benchmark

```bash
python3 scripts/generate_log.py --lines 1000000 --out big.log --seed 42
time ./build/systrace big.log --json big_report.json
time ./build/systrace_naive big.log   # naive load-all + rescan baseline
```

Measured on the dev VM: **1M lines in ~1.19 s (~843k lines/s), 29 MB RSS**,
~4.8× faster and ~3.8× less memory than the naive baseline. Full method and
caveats in [BENCHMARKS.md](BENCHMARKS.md).

## Architecture

```
include/systrace/   parser.hpp  stats.hpp  anomaly.hpp  analyzer.hpp  report.hpp
src/                parser.cpp  stats.cpp  anomaly.cpp  analyzer.cpp  report.cpp  main.cpp
tests/              test_main.cpp        (self-contained test harness)
tools/              naive_main.cpp       (benchmark baseline only)
scripts/            generate_log.py      (synthetic data generator)
examples/           sample.log + sample outputs
```

- **Parser** — strict structured parse with cheap structural timestamp
  validation; generic fallback extraction; no regex (avoids its cost and
  complexity for a fixed format).
- **Analyzer** — one streaming pass (`std::getline`), components indexed in
  `unordered_map<string, ComponentStats>` (O(1) average per line). The file
  is never loaded whole.
- **Stats** — exact nearest-rank percentiles via one sort per component at
  report time, O(n log n).
- **Anomaly detection** — rolling window (last 100 latencies) with running
  sum/sum-of-squares for O(1) mean/variance updates; flags samples above
  mean + 3σ (and >50 ms above the mean) after a 20-sample warm-up. Stored
  anomaly events are capped at 1,000; the true count is always reported.
- **Report** — components ranked by error count; hand-rolled JSON with
  proper string escaping (no external dependency).

## Design decisions

- **Exact percentiles over sketches:** latency samples are retained
  (8 bytes each) so p50/p95/p99 are exact and verifiable, at a known memory
  cost. A t-digest/HDR-histogram would bound memory for unbounded streams —
  noted as future work, not claimed.
- **Single-threaded by design:** parsing is the bottleneck and the format is
  line-oriented; measured throughput (~843k lines/s) did not justify thread
  complexity and its correctness risks for this scope.
- **Honest counts:** malformed/generic lines are reported, not hidden;
  FATAL counts as an error.

## Limitations (honest)

- **Synthetic data only.** The generator invents components, latencies,
  error bursts and spikes. Nothing here is real production telemetry.
- **Not Windows ETW / Event Log.** This analyzes text logs in the format
  above; it does not read ETW traces, Windows Event Log, or perf counters.
  The concepts (telemetry triage, percentile latency, anomaly spikes) are
  the transferable part.
- Anomaly detection is a simple rolling mean/σ rule — sensitive to window
  size and distribution shape; it flags spikes for investigation, it does
  not prove root cause.
- Timestamps are kept as text (no timezone arithmetic); ordering is file
  order. Multi-line records (stack traces) are treated as separate lines.
- Memory grows with the number of latency samples (see above) and with
  distinct component names.
