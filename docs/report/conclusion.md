# Conclusion

## Summary of the project goals

The project set out to build an in-memory string key-value store in C using a
hash table with separate chaining, expose it through a CLI, and drive the same
C core from a Python Tkinter GUI. The work was divided among eight members,
with Member 1 responsible for the shared data structure, lifecycle, build
system, tests, diagrams and integration documentation.

The central design goal was not merely to make a hash table work in isolation,
but to make it a stable foundation that the other seven members could build on
without redefining structures, guessing signatures or changing the core.

## Actual implementation status

All eight members' scopes are complete and integrated:

- `Member_01/hash_table.h` defines `Entry`, `HashTable`,
  `HT_DEFAULT_CAPACITY` and every public function signature, including the
  ownership, NULL-handling, empty-key/empty-value and duplicate-key contracts.
- `Member_01/hash_table.c` implements `ht_create()` and `ht_destroy()`.
- `Member_02/hash.c` implements the FNV-1a hash (`ht_hash()`) and
  `ht_bucket_index()`.
- `Member_03/operations.c` implements `ht_set()`, `ht_get()`, `ht_exists()`
  and `ht_keys()` with correct allocation and update semantics.
- `Member_04/management.c` implements `ht_delete()`, `ht_size()` and
  `ht_clear()`.
- `Member_05/` implements the CLI (`main.c`, `cli.c`, `parser.c`) with plain
  text and `--json` JSON Lines modes, supporting `SET`, `GET`, `DELETE`/`DEL`,
  `KEYS`, `EXISTS`, `SIZE`, `CLEAR`, `HELP` and `EXIT`.
- `Member_06/` implements the Tkinter GUI (`app.py`, `ui.py`).
- `Member_07/` implements the persistent-process controller and the JSON
  Lines protocol (`controller.py`, `protocol.py`) with no Python key-value
  store.
- `Member_08/` provides the system, integration, stress and benchmark tests
  plus process-level Python tests.
- `Integration/Makefile` builds `build/bin/kvstore.exe` from all member
  sources and runs the complete C test suite with
  `-std=c11 -Wall -Wextra -Wpedantic -Werror`.

The full project builds cleanly and `make test` passes all Member 1–8 C
suites; the Python suites (`Member_06/test_ui_frontend.py`,
`Member_07/test_gui_integration.py`, `Member_08/test_cli.py`) also pass. See
`docs/PROJECT_REPORT.md` for the complete academic report and measured
results.

## What the shared contract provided

The fixed-up-front contracts made parallel development possible:

1. The shared structures and function signatures were fixed and documented.
2. Function ownership was explicit; no two members implemented the same
   symbol.
3. The memory ownership contract stated who allocates and who frees.
4. The edge-case contract removed ambiguity about NULL, empty keys, empty
   values, duplicate keys, failures and return codes.
5. The Makefile contained rules for every source and test file from the
   start.
6. The header dependency rules prevented circular includes and duplicate
   type definitions.

## Remaining limitations

- The table has **fixed capacity**; there is no automatic resizing/rehashing.
  Very large datasets on the default capacity of 16 buckets degrade toward
  O(n) per operation on long collision chains.
- The GUI requires a desktop display (Tkinter) and a prior `make build` so
  that `build/bin/kvstore.exe` exists.
- AddressSanitizer/Valgrind are unavailable on the MinGW toolchain; memory
  correctness is covered by deterministic fault-injection tests instead.

## Final assessment

The project delivered a working, tested, documented in-memory key-value
store: a C hash-table core with separate chaining, a full CLI (plain text and
JSON Lines), a Python Tkinter GUI driving the real C process through Member
7's controller, and a complete automated test suite across all eight members.
