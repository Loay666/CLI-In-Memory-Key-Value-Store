"""End-to-end performance benchmark for the supplied Member 5 CLI."""
from __future__ import annotations

import argparse
import csv
import subprocess
import sys
import time
from pathlib import Path

SIZES = (100, 1_000, 10_000, 50_000)
TIMEOUT_SECONDS = 120


def run_workload(executable: str, commands: list[str], timeout: int = TIMEOUT_SECONDS):
    payload = "\n".join(commands + ["EXIT"]) + "\n"
    start = time.perf_counter()
    result = subprocess.run(
        [executable, "--no-prompt"],
        input=payload,
        text=True,
        stdout=subprocess.DEVNULL,
        stderr=subprocess.PIPE,
        timeout=timeout,
        check=False,
    )
    elapsed = time.perf_counter() - start
    if result.returncode != 0:
        raise RuntimeError(
            f"CLI failed with exit code {result.returncode}: {result.stderr}"
        )
    return elapsed


def benchmark_size(executable: str, size: int):
    set_commands = [f"SET key{i} value{i}" for i in range(size)]
    get_commands = [f"GET key{i}" for i in range(size)]
    exists_commands = [f"EXISTS key{i}" for i in range(size)]
    delete_commands = [f"DELETE key{i}" for i in range(size)]

    # Each phase uses a fresh process; GET/EXISTS/DELETE first populate its own table.
    set_time = run_workload(executable, set_commands)
    get_time = run_workload(executable, set_commands + get_commands)
    exists_time = run_workload(executable, set_commands + exists_commands)
    delete_time = run_workload(executable, set_commands + delete_commands)

    return {
        "keys": size,
        "set_seconds": round(set_time, 6),
        "get_workload_seconds": round(get_time, 6),
        "exists_workload_seconds": round(exists_time, 6),
        "delete_workload_seconds": round(delete_time, 6),
        "set_ops_per_second": round(size / set_time, 2) if set_time else 0,
        "get_ops_per_second": round(size / get_time, 2) if get_time else 0,
        "exists_ops_per_second": round(size / exists_time, 2) if exists_time else 0,
        "delete_ops_per_second": round(size / delete_time, 2) if delete_time else 0,
    }


def main():
    parser = argparse.ArgumentParser(description="Benchmark the in-memory KV CLI.")
    parser.add_argument("executable", help="Path to kvstore or kvstore.exe")
    parser.add_argument("--sizes", nargs="+", type=int, default=list(SIZES))
    parser.add_argument("--output", default="performance_results.csv")
    args = parser.parse_args()

    executable = str(Path(args.executable).resolve())
    if not Path(executable).is_file():
        parser.error(f"Executable not found: {executable}")
    if any(size <= 0 for size in args.sizes):
        parser.error("All benchmark sizes must be positive integers.")

    rows = []
    print("Member 8 — CLI performance benchmark")
    for size in args.sizes:
        print(f"Testing {size:,} keys ...", flush=True)
        row = benchmark_size(executable, size)
        rows.append(row)
        print(
            f"  SET {row['set_seconds']}s | GET workload "
            f"{row['get_workload_seconds']}s | EXISTS workload "
            f"{row['exists_workload_seconds']}s | DELETE workload "
            f"{row['delete_workload_seconds']}s"
        )

    output = Path(args.output).resolve()
    with output.open("w", newline="", encoding="utf-8") as csv_file:
        writer = csv.DictWriter(csv_file, fieldnames=list(rows[0].keys()))
        writer.writeheader()
        writer.writerows(rows)
    print(f"\nSaved measured results to: {output}")


if __name__ == "__main__":
    main()
