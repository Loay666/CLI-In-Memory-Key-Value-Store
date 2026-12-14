# Member 8 — Performance Test Report

## Environment

- Operating system:
- CPU:
- RAM:
- Compiler and version:
- Compiler flags:
- Executable build/version:
- Date:

## Method

The benchmark runs each workload against the command-line executable using the documented CLI command format. It measures wall-clock elapsed time with Python's `time.perf_counter()`. Each size is tested in a fresh process. The script records operation count, elapsed seconds, and operations per second.

This is an end-to-end CLI benchmark: the result includes command parsing, hash-table work, process startup, and standard input/output overhead. It is not a pure hash-table microbenchmark.

## Results

Run `performance_test.py` to create `performance_results.csv`, then paste the measured results here.

| Keys | SET time (s) | GET time (s) | EXISTS time (s) | DELETE time (s) |
|---:|---:|---:|---:|---:|
| 100 | — | — | — | — |
| 1,000 | — | — | — | — |
| 10,000 | — | — | — | — |
| 50,000 | — | — | — | — |

## Analysis

- Compare execution time as the number of keys increases.
- Compare operations per second across the tested sizes.
- Investigate unexpectedly slow results, failures, or timeouts.
- Run a separate memory/leak check with an available tool such as Valgrind (Linux) or an appropriate Windows memory diagnostic.
- Do not claim a complexity result from timing alone. Expected average hash-table operations are typically O(1), while collisions can make operations slower; confirm the actual implementation and collision strategy.

## Conclusion

(To be completed after running the benchmark on the integrated project.)
