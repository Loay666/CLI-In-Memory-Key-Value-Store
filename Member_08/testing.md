# Member 8 — Testing Report

## Scope

Member 8 owns system testing, stress testing and performance measurement for the
CLI In-Memory Key-Value Store. Tests exercise the public API in `hash_table.h`
and the compiled CLI executable; no production API was modified.

## Test files

| File | Purpose |
|------|---------|
| `tests/MEMBER_8 - SYSTEM TESTING & PERFORMANCE/test_main.c` | Core API: set/get/exists/delete/size/clear, edge and error cases, collisions, capacity |
| `test_integration.c` | Cross-module: Member 5 CLI driving the Member 1-4 core via `cli_execute` |
| `test_stress.c` | Stress: many keys on a small capacity (collisions), insert/delete cycles, duplicate keys |
| `benchmark.c` | CPU-time benchmark of SET/GET/EXISTS/DELETE through the CLI command handler |
| `test_cli.py` | Process-level black-box tests against the compiled `kvstore.exe` (`--no-prompt`) |
| `performance_test.py` | End-to-end performance benchmark writing `performance_results.csv` |
| `benchmark_cli.c` | Member 8's original in-process C benchmark reference |

## Coverage

- Normal operation: SET, GET, EXISTS, DELETE, SIZE, CLEAR
- Empty value (`""`) stored and returned normally; empty key (`""`) rejected
- Duplicate key updates the existing entry; size does not grow
- Missing key: GET → NULL / NOT_FOUND, EXISTS → 0, DELETE → 0
- NULL arguments handled safely by every operation
- Single small capacity forces collisions; every key stays retrievable
- Insert/delete cycles leave the table consistent
- Process exit after a populated table is clean
- Long workloads (1000 keys) round-trip correctly

## Build and run

The C suites are built and run by the project Makefile:

```
mingw32-make test
```

This compiles and runs Member 1's lifecycle/fault-injection suites plus the
Member 2-8 C suites under `-std=c11 -Wall -Wextra -Wpedantic -Werror`.

The process-level Python suite runs against the compiled executable:

```
python tests/MEMBER_8 - SYSTEM TESTING & PERFORMANCE/test_cli.py build/bin/kvstore.exe
```

The performance benchmark:

```
python tests/MEMBER_8 - SYSTEM TESTING & PERFORMANCE/performance_test.py build/bin/kvstore.exe
```

## Results

All C suites and the process-level CLI suite pass on the integrated build.
Measured performance results are recorded in `performance_results.csv` (see
`performance_report_template.md`) after running `performance_test.py` on the
target environment.

## Known limitations

- The table has fixed capacity (no automatic resizing), per the Member 1
  contract; very large datasets on a small capacity degrade to O(n) per op on
  collision chains.
- The GUI (Members 6-7) requires the C CLI to be built with `--json` support,
  which Member 5 provides; the GUI drives the real C process through Member 7's
  controller.
