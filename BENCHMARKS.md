# SysTrace Benchmarks

Measured 18 Dec 2026. All numbers below are real measurements from the runs
shown; the input data is **synthetic** (generated, seeded) — see method.

## Method
- Machine: Linux x86_64 VM, AMD EPYC 9D25 (4 vCPUs visible), g++ 13.3.0
- Build: CMake Release (`-O2`), C++17
- Input: `python3 scripts/generate_log.py --lines 1000000 --seed 42`
  → 1,000,000 lines, 57 MB, 8 components, injected error bursts/latency spikes
- Timing: Python `time.perf_counter()` around the full process (includes
  process start, file I/O, parsing, statistics, report + JSON write).
  3 runs each; peak RSS from `getrusage(RUSAGE_CHILDREN)`.

## Results (1M lines)
| Implementation | Run 1 | Run 2 | Run 3 | Median | Throughput | Peak RSS |
|---|---|---|---|---|---|---|
| **SysTrace** (streaming + hash index) | 1.186 s | 1.218 s | 1.181 s | **1.186 s** | **~843k lines/s** | **29.1 MB** |
| Naive baseline (load-all + rescan per component) | 5.564 s | 5.940 s | 5.643 s | 5.643 s | ~177k lines/s | 111.4 MB |

**SysTrace is ~4.8× faster and uses ~3.8× less memory** than the naive
baseline on this input. The naive baseline (`tools/naive_main.cpp`) uses the
same parser, so the difference isolates the design: one streaming pass with
`unordered_map` component indexing vs. storing every line and rescanning the
whole file once per component (8 rescans here; the gap grows with component
count).

## Correctness cross-check
Both implementations agree exactly on per-component error/warning counts for
the 1M-line file (e.g. scheduler 2,948 errors / 6,210 warnings; total
23,063 errors), and overall latency p50/p95/p99 = 12.43 / 157.72 / 613.81 ms
on the synthetic distribution. 27,576 rolling-window anomalies were flagged
(the generator injects frequent spikes by design — that count reflects the
synthetic data, not a real-world anomaly rate).

## Caveats
- Single-threaded; numbers are for this VM, not a laptop/desktop claim.
- Latency samples are retained in memory for exact percentiles
  (8 bytes/sample ≈ 8 MB at 1M lines, counted in the 29.1 MB RSS).
- Reproduce: generate the file as above, then time
  `./build/systrace big.log --json out.json` and `./build/systrace_naive big.log`.
