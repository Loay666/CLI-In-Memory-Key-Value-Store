# Member 08 — Testing & Performance

**Languages:** C + Python  
**Role:** System tests, stress tests, benchmarks, process-level testing

## Responsibility

Member 8 owns testing and performance measurement: tests against the public API
in `hash_table.h`, process-level tests against the compiled CLI, and performance
benchmarks. Tests cover normal, boundary, error, collision, memory, and stress
cases.

## Files Included

| File | Description | Origin |
|------|-------------|--------|
| `test_main.c` | Core API tests: set/get/exists/delete/size/clear, edge cases, collisions, capacity | Newly written |
| `test_integration.c` | Cross-module test: CLI (`cli_execute`) driving the Member 1–4 core | Newly written |
| `test_stress.c` | Stress tests: many keys on small capacity, insert/delete cycles, duplicates | Newly written |
| `benchmark.c` | CPU-time benchmark of SET/GET/EXISTS/DELETE via CLI command handler | Newly written |
| `test_cli.py` | Process-level black-box tests against `kvstore.exe` (`--no-prompt`) | Recovered verbatim |
| `performance_test.py` | End-to-end performance benchmark writing CSV results | Recovered verbatim |
| `benchmark_cli.c` | Member 8's original in-process C benchmark reference | Recovered verbatim |
| `testing.md` | Member 8 report: test coverage, build/run instructions, results | Newly written |
| `test_cases.md` | Member 8 manual test cases (TC01–TC22) | Recovered verbatim |
| `performance_report_template.md` | Report template for measured benchmark results | Recovered verbatim |
| `member8_readme.md` | Member 8 testing package overview | Recovered verbatim |

## Important: Original Folder Contents

The original Member 8 extraction folder contained:
- `test_cli.py`, `performance_test.py`, `benchmark_cli.c`, `test_cases.md`,
  `performance_report_template.md`, `README.md` — **recovered verbatim**

The Makefile-assigned C test files (`test_main.c`, `test_integration.c`,
`test_stress.c`, `benchmark.c`) were **not present** in the original folder.
These were **newly written** as part of integration to complete Member 8's
assigned test surface, all exercising the public `hash_table.h` API.

## How the Component Works

- C tests (`test_main.c`, `test_integration.c`, `test_stress.c`, `benchmark.c`)
  are compiled and linked by `Integration/Makefile` against the full core + CLI
  objects. Each provides its own `main()`.
- `test_cli.py` launches `kvstore.exe --no-prompt` and sends command batches,
  checking output line-by-line.
- `performance_test.py` benchmarks SET/GET/EXISTS/DELETE across increasing data
  sizes and writes `performance_results.csv`.

## Connection to the Integrated Project

Member 8's tests verify all other members' work through the public API and the
compiled executable. They are the integration verification layer.

## Tests

C tests (from `Integration/`):
```
mingw32-make test   # runs all Member 1–8 C suites
```

Process-level tests:
```
python Member_08/test_cli.py Integration/build/bin/kvstore.exe
```

Performance benchmark:
```
python Member_08/performance_test.py Integration/build/bin/kvstore.exe
```

Results: All C suites PASS; `test_cli.py` 11/11 OK.
