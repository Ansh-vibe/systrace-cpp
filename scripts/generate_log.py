#!/usr/bin/env python3
"""Generate a SYNTHETIC log file in SysTrace's documented format.

The data is simulated (seeded RNG, invented components/latencies with
injected error bursts and latency spikes). It is NOT real production or
Windows telemetry; it exists to exercise and benchmark the analyzer.

Usage: python3 scripts/generate_log.py --lines 1000000 --out big.log [--seed 42]
"""
import argparse
import random
from datetime import datetime, timedelta, timezone

COMPONENTS = ["auth", "storage", "network", "api", "scheduler", "cache", "db", "ui"]
BASE_LATENCY = {"auth": 12, "storage": 25, "network": 8, "api": 18,
                "scheduler": 5, "cache": 3, "db": 20, "ui": 15}
MESSAGES = {
    "INFO": "request completed", "DEBUG": "cache lookup",
    "WARN": "slow operation, retrying", "ERROR": "operation failed",
    "FATAL": "unrecoverable failure",
}


def main() -> None:
    ap = argparse.ArgumentParser()
    ap.add_argument("--lines", type=int, default=100_000)
    ap.add_argument("--out", required=True)
    ap.add_argument("--seed", type=int, default=42)
    args = ap.parse_args()

    rng = random.Random(args.seed)
    t = datetime(2026, 12, 18, tzinfo=timezone.utc)
    with open(args.out, "w") as f:
        for i in range(args.lines):
            t += timedelta(milliseconds=rng.randint(1, 50))
            comp = rng.choice(COMPONENTS)
            roll = rng.random()
            # Inject an error burst + latency spike every ~50k lines.
            in_burst = (i % 50_000) > 49_700
            if in_burst and rng.random() < 0.5:
                level = "ERROR"
                latency = rng.uniform(500, 2000)
            elif roll < 0.02:
                level = "ERROR"
                latency = rng.uniform(100, 900)
            elif roll < 0.07:
                level = "WARN"
                latency = rng.uniform(50, 300)
            elif roll < 0.12:
                level = "DEBUG"
                latency = rng.uniform(1, 20)
            else:
                level = "INFO"
                latency = max(0.1, rng.gauss(BASE_LATENCY[comp], BASE_LATENCY[comp] * 0.4))
            ts = t.strftime("%Y-%m-%dT%H:%M:%S.") + f"{t.microsecond // 1000:03d}Z"
            f.write(f"{ts} {level} {comp} {latency:.2f} {MESSAGES[level]}\n")
    print(f"wrote {args.lines} synthetic lines to {args.out}")


if __name__ == "__main__":
    main()
