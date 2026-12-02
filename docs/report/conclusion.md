# Conclusion

## Summary of the project goals

The project set out to build an in-memory string key-value store in C using a
hash table with separate chaining, expose it through a CLI, and drive the same
C core from a Python Tkinter GUI. The work was divided among eight members, with
Member 1 responsible for the shared data structure, lifecycle, build system,
tests, diagrams and integration documentation.

The central design goal was not merely to make a hash table work in isolation,
but to make it a stable foundation that the other seven members could build on
without redefining structures, guessing signatures or changing the core.

## Actual implementation status

Member 1's scope is complete:

- `src/MEMBER_1 - HASH TABLE CORE/hash_table.h` defines `Entry`, `HashTable`,
  `HT_DEFAULT_CAPACITY` and every public function signature. It also documents
  ownership, NULL handling, empty-key/empty-value policy, duplicate-key
  behaviour, return values and capacity rules.
- `src/MEMBER_1 - HASH TABLE CORE/hash_table.c` implements `ht_create()` and
  `ht_destroy()`, including overflow rejection, partial-allocation cleanup and
  complete destruction of collision chains.
- `tests/MEMBER_1 - HASH TABLE CORE/test_hash_table.c` verifies creation,
  default and explicit capacities, bucket initialisation, empty and populated
  destruction, NULL handling, impossible capacity, allocation-failure cleanup
  and allocation/free balance.
- `Makefile` supports the complete eight-member layout, handles paths with
  spaces and `&`, uses object files and dependency tracking, and provides
  `all`, `build`, `run`, `test`, `clean`, `debug` and `member1-test`.
- `README.md` and `docs/report/` document the architecture, contracts, build
  instructions, testing instructions and per-member integration requirements.
- `docs/MEMBER_1 - ARCHITECTURE/architecture.png` and `flowchart.png` are valid
  PNG files that illustrate the layered architecture and command flow.

The implemented core compiled and tested successfully on **2026-12-02** with
**GCC 6.3.0 (MinGW, i686)** and **GNU Make 3.82.90** on Windows:

```text
Member 1 lifecycle tests        RESULT: PASS
Member 1 fault-injection tests  RESULT: PASS
Member 1 tests: PASS
```

The full project build is **not** claimed to pass. Members 2–5 are deliberately
empty, so `make build` first runs a preflight that reports
`PENDING - file is empty: ...` and exits non-zero. This is the intended
behaviour: the build must never silently ignore an unimplemented module.
`make test` likewise runs the Member 1 suite and then reports the first empty
Member 2–8 test file.

Members 2–8 have their exact directories and files, but every file assigned to
them is **0 bytes**. No stub, comment, template or placeholder was inserted into
their files.

## What the hand-off provides

Members 2–8 can begin immediately because:

1. The shared structures and function signatures are fixed and documented.
2. Function ownership is explicit; no two members implement the same symbol.
3. The memory ownership contract states who allocates and who frees.
4. The edge-case contract removes ambiguity about NULL, empty keys, empty
   values, duplicate keys, failures and return codes.
5. The Makefile already contains rules for every source and test file, including
   paths with spaces and `&`.
6. The header dependency rules prevent circular includes and duplicate type
   definitions.
7. The Member 1 tests demonstrate the expected level of verification.

## Remaining work

The remaining work belongs to the other members:

- **Member 2:** implement and justify `ht_hash()` and `ht_bucket_index()`.
- **Member 3:** implement `ht_set()`, `ht_get()` and `ht_exists()` with correct
  allocation and update semantics.
- **Member 4:** implement `ht_delete()`, `ht_size()` and `ht_clear()` with
  correct unlinking and freeing.
- **Member 5:** implement the CLI loop, parser and command output, using one
  `HashTable` instance and the public API.
- **Member 6:** build the Tkinter interface.
- **Member 7:** implement the persistent-process controller and structured
  protocol, without a Python hash table.
- **Member 8:** implement system, integration, stress and benchmark tests and
  record the results.

Once Members 2–5 are implemented, `make build` should link the full application
without any Makefile changes. Once Members 2–8 add their tests, `make test`
should run the complete suite.

## Integration decisions still open

The following decisions are intentionally left to the owning members and do not
require changes to Member 1's structures or lifecycle functions:

- the exact CLI command grammar and error text (Member 5, with Member 7);
- the request/response encoding between the GUI and the CLI process
  (Member 7, with Member 5);
- the hash algorithm and its justification (Member 2);
- whether the GUI restarts a crashed C process (Member 7);
- the benchmark methodology and reporting format (Member 8);
- whether a future revision adds automatic resizing (out of scope now).

## Final assessment

Member 1 has delivered a working, tested, documented and integration-ready C
core foundation. The core is independently compilable and testable, its
ownership and behaviour contracts are explicit, and the build system is prepared
for the full eight-member layout. The project is ready for Members 2–8 to
implement their modules against a stable interface.
