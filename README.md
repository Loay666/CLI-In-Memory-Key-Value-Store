# CLI In-Memory Key-Value Store

A command-line, in-memory key-value store written in C using a **hash table with
separate chaining**, paired with a **Python Tkinter** desktop interface.

The project is split across eight members. **Member 1's hash-table core,
build system, tests, diagrams, and base documentation are complete.** Members
2–8 have implemented their assigned functionality; all modules integrate into
one coherent application through the shared `hash_table.h` contract.

> **Repository:** <https://github.com/Loay666/CLI-In-Memory-Key-Value-Store>
>
> **Status:** All eight members integrated, built and tested locally.

---

## Table of contents

1. [Project overview](#project-overview)
2. [Goals](#goals)
3. [Technologies](#technologies)
4. [Repository structure](#repository-structure)
5. [Eight-member responsibilities](#eight-member-responsibilities)
6. [Shared API contract](#shared-api-contract)
7. [Function ownership](#function-ownership)
8. [Memory ownership contract](#memory-ownership-contract)
9. [Behavioural contract](#behavioural-contract)
10. [Header dependency rules](#header-dependency-rules)
11. [Build and link integration](#build-and-link-integration)
12. [Build commands](#build-commands)
13. [Testing commands](#testing-commands)
14. [Integration instructions for each member](#integration-instructions-for-each-member)
15. [Current implementation status](#current-implementation-status)
16. [Documentation](#documentation)
17. [License](#license)

---

## Project overview

The application stores string keys and string values entirely in RAM. The C core
implements the data structure and the command-line interface. A Tkinter GUI
drives the same C core through a persistent child process; it must never
reimplement the hash table in Python.

The core is deliberately layered so that each member owns one concern:

- **Member 1** — `HashTable` data structure and lifecycle.
- **Member 2** — hash function and bucket mapping.
- **Member 3** — `SET`, `GET`, `EXISTS`.
- **Member 4** — `DELETE`, `SIZE`, `CLEAR`.
- **Member 5** — CLI loop, command parsing, output.
- **Member 6** — Tkinter frontend.
- **Member 7** — GUI backend, protocol, process integration.
- **Member 8** — system tests, stress tests, benchmarks.

All C modules share exactly one header, `hash_table.h`, as the source of truth
for the `Entry` and `HashTable` structures and for every public function
signature.

---

## Goals

- Implement a correct, fixed-capacity hash table using separate chaining.
- Provide a clean, documented C API that eight people can implement in parallel
  without redefining shared types or guessing signatures.
- Keep memory ownership unambiguous and every failure path leak-free.
- Expose the store through a script-friendly CLI.
- Provide a Tkinter GUI that talks to the real C core through a persistent
  process and a structured protocol.
- Verify normal, edge, error, collision, memory, stress and performance cases.
- Produce a reproducible build and a documented report suitable for a
  university systems-programming course.

**Non-goals:** disk persistence, network access, multi-user concurrency, and
server deployment. The store is a single-process, single-threaded, in-memory
educational system.

---

## Technologies

| Layer | Technology |
|---|---|
| Core data structure | C11 (`-std=c11`) |
| Compiler | GCC (MinGW-w64 / GCC 6.3.0 verified on Windows) |
| Build | GNU Make (`make`, `mingw32-make` on Windows) |
| Memory checking | AddressSanitizer when available; deterministic fault injection in this repo |
| GUI | Python 3 + Tkinter |
| GUI ↔ C transport | Persistent child process with a line-oriented structured protocol |
| Version control | Git and GitHub |

The C code compiles cleanly with:

```text
-std=c11 -Wall -Wextra -Wpedantic -Werror
```

---

## Repository structure

```text
CLI-In-Memory-Key-Value-Store/
│
├── src/
│   ├── MEMBER_1 - HASH TABLE CORE/
│   │   ├── hash_table.h              # COMPLETE - shared API and structs (Member 1)
│   │   └── hash_table.c              # COMPLETE - ht_create / ht_destroy (Member 1)
│   │
│   ├── MEMBER_2 - HASH FUNCTION/
│   │   ├── hash.h                    # COMPLETE - FNV-1a hash + bucket index (Member 2)
│   │   └── hash.c                    # COMPLETE - FNV-1a hash + bucket index (Member 2)
│   │
│   ├── MEMBER_3 - CRUD OPERATIONS/
│   │   ├── operations.h              # COMPLETE - ht_set / ht_get / ht_exists (Member 3)
│   │   └── operations.c              # COMPLETE - CRUD operations (Member 3)
│   │
│   ├── MEMBER_4 - MEMORY MANAGEMENT/
│   │   ├── management.h              # COMPLETE - ht_delete / ht_size / ht_clear (Member 4)
│   │   └── management.c              # COMPLETE - memory management operations (Member 4)
│   │
│   └── MEMBER_5 - CLI & COMMAND PARSER/
│       ├── main.c                    # COMPLETE - CLI entry point (Member 5)
│       ├── cli.h                     # COMPLETE - CLI API (Member 5)
│       ├── cli.c                     # COMPLETE - command loop + JSON Lines mode (Member 5)
│       ├── parser.h                  # COMPLETE - command parser types (Member 5)
│       └── parser.c                  # COMPLETE - command parser (Member 5)
│
├── gui/
│   ├── MEMBER_6 - GUI FRONTEND/
│   │   ├── app.py                    # COMPLETE - Tkinter frontend entry (Member 6)
│   │   ├── ui.py                     # COMPLETE - Tkinter widgets & layout (Member 6)
│   │   ├── assets/
│   │   │   ├── .gitkeep              # zero-byte directory marker
│   │   │   └── app_icon.png          # application icon
│   │   └── test_ui_frontend.py       # COMPLETE - GUI unit tests (Member 6)
│   │
│   └── MEMBER_7 - GUI BACKEND & INTEGRATION/
│       ├── controller.py             # COMPLETE - persistent C-process controller (Member 7)
│       ├── protocol.py               # COMPLETE - JSON Lines protocol (Member 7)
│       ├── requirements.txt          # COMPLETE - Python dependencies (Member 7)
│       └── test_gui_integration.py   # COMPLETE - GUI integration tests (Member 7)
│
├── tests/
│   ├── MEMBER_1 - HASH TABLE CORE/
│   │   └── test_hash_table.c         # COMPLETE - Member 1 lifecycle harness
│   │
│   ├── MEMBER_2 - HASH TESTS/
│   │   └── test_hash.c               # COMPLETE - Member 2 hash tests
│   │
│   ├── MEMBER_3 - OPERATIONS TESTS/
│   │   └── test_operations.c         # COMPLETE - Member 3 CRUD tests
│   │
│   ├── MEMBER_4 - MEMORY TESTS/
│   │   └── test_memory.c             # COMPLETE - Member 4 memory tests
│   │
│   ├── MEMBER_5 - CLI TESTS/
│   │   └── test_cli.c                # COMPLETE - Member 5 CLI tests
│   │
│   ├── MEMBER_7 - GUI INTEGRATION TESTS/
│   │   └── test_gui_integration.py   # COMPLETE - Member 7 GUI integration tests
│   │
│   └── MEMBER_8 - SYSTEM TESTING & PERFORMANCE/
│       ├── test_main.c               # COMPLETE - Member 8 core API tests
│       ├── test_integration.c        # COMPLETE - Member 8 CLI↔core integration tests
│       ├── test_stress.c             # COMPLETE - Member 8 stress tests
│       ├── benchmark.c               # COMPLETE - Member 8 CPU-time benchmark
│       ├── test_cli.py               # COMPLETE - Member 8 process-level CLI tests
│       ├── performance_test.py       # COMPLETE - Member 8 performance benchmark
│       └── benchmark_cli.c           # Member 8 reference C benchmark
│
├── docs/
│   ├── MEMBER_1 - ARCHITECTURE/
│   │   ├── architecture.png          # COMPLETE - valid PNG (Member 1)
│   │   └── flowchart.png             # COMPLETE - valid PNG (Member 1)
│   │
│   ├── MEMBER_2 - HASHING REPORT/
│   │   └── hashing.md                # COMPLETE - FNV-1a justification (Member 2)
│   │
│   ├── MEMBER_3 - OPERATIONS REPORT/
│   │   └── operations.md             # COMPLETE - CRUD behaviour (Member 3)
│   │
│   ├── MEMBER_4 - MEMORY REPORT/
│   │   └── memory_management.md      # COMPLETE - delete/size/clear (Member 4)
│   │
│   ├── MEMBER_5 - CLI REPORT/
│   │   └── cli.md                    # COMPLETE - CLI commands & modes (Member 5)
│   │
│   ├── MEMBER_6 - GUI REPORT/
│   │   └── gui_design.md             # COMPLETE - GUI design (Member 6)
│   │
│   ├── MEMBER_7 - INTEGRATION REPORT/
│   │   └── gui_integration.md        # COMPLETE - controller/protocol (Member 7)
│   │
│   ├── MEMBER_8 - TESTING REPORT/
│   │   ├── testing.md                # COMPLETE - test coverage & results (Member 8)
│   │   ├── test_cases.md             # Member 8 manual test cases
│   │   ├── performance_report_template.md  # Member 8 performance report template
│   │   └── member8_readme.md         # Member 8 testing package overview
│   │
│   ├── screenshots/
│   │   └── .gitkeep                  # zero-byte directory marker
│   │
│   └── report/
│       ├── architecture.md           # COMPLETE - Member 1 integration spec
│       ├── introduction.md           # COMPLETE - Member 1
│       ├── conclusion.md             # COMPLETE - Member 1
│       └── references.md             # COMPLETE - Member 1
│
├── Makefile                          # COMPLETE - Member 1
├── README.md                         # COMPLETE - Member 1 (integration status updated)
├── .gitignore                        # COMPLETE - Member 1
└── LICENSE                           # COMPLETE - Member 1
```

The only paths beyond the required tree are the Member 1 test harness
(`tests/MEMBER_1 - HASH TABLE CORE/test_hash_table.c`), the Member 6 GUI test
(`gui/MEMBER_6 - GUI FRONTEND/test_ui_frontend.py`), Member 8's process-level
and performance Python tests, and two zero-byte `.gitkeep` markers, which keep
the intentionally empty `assets/` and `screenshots/` directories present in Git.
All files assigned to Members 2–8 are now implemented.

---

## Eight-member responsibilities

| Member | Area | Owned production files | Status |
|---|---|---|---|
| 1 | Hash table core, build, docs | `hash_table.h`, `hash_table.c`, `Makefile`, `README.md`, `.gitignore`, `LICENSE`, report base, diagrams | **Complete** |
| 2 | Hash function | `hash.h`, `hash.c`, `hashing.md`, `test_hash.c` | **Complete** |
| 3 | CRUD operations | `operations.h`, `operations.c`, `operations.md`, `test_operations.c` | **Complete** |
| 4 | Memory management | `management.h`, `management.c`, `memory_management.md`, `test_memory.c` | **Complete** |
| 5 | CLI and parser | `main.c`, `cli.h`, `cli.c`, `parser.h`, `parser.c`, `cli.md`, `test_cli.c` | **Complete** |
| 6 | GUI frontend | `app.py`, `ui.py`, `assets/`, `gui_design.md`, `test_ui_frontend.py` | **Complete** |
| 7 | GUI backend and integration | `controller.py`, `protocol.py`, `requirements.txt`, `gui_integration.md`, `test_gui_integration.py` | **Complete** |
| 8 | System testing and performance | `test_main.c`, `test_integration.c`, `test_stress.c`, `benchmark.c`, `testing.md`, `test_cli.py`, `performance_test.py`, `benchmark_cli.c` | **Complete** |

Each member's tests and report file are also assigned as shown in the tree.

---

## Shared API contract

`src/MEMBER_1 - HASH TABLE CORE/hash_table.h` is the **single source of truth**.
No other header may redefine `Entry` or `HashTable`.

```c
#ifndef HASH_TABLE_H
#define HASH_TABLE_H

#include <stddef.h>

#define HT_DEFAULT_CAPACITY ((size_t)16)

typedef struct Entry {
    char *key;
    char *value;
    struct Entry *next;
} Entry;

typedef struct HashTable {
    Entry **buckets;
    size_t capacity;
    size_t size;
} HashTable;

/* Core lifecycle -- Member 1 */
HashTable *ht_create(size_t capacity);
void ht_destroy(HashTable *ht);

/* CRUD -- Member 3 */
int ht_set(HashTable *ht, const char *key, const char *value);
const char *ht_get(const HashTable *ht, const char *key);
int ht_exists(const HashTable *ht, const char *key);

/* Management -- Member 4 */
int ht_delete(HashTable *ht, const char *key);
size_t ht_size(const HashTable *ht);
void ht_clear(HashTable *ht);

/* Hashing -- Member 2 */
unsigned long ht_hash(const char *key);
size_t ht_bucket_index(const HashTable *ht, const char *key);

#endif /* HASH_TABLE_H */
```

The full documented contract, including ownership and edge cases, lives in the
header itself.

---

## Function ownership

| Function | Owner | Implementation file |
|---|---|---|
| `ht_create()` | Member 1 | `src/MEMBER_1 - HASH TABLE CORE/hash_table.c` |
| `ht_destroy()` | Member 1 | `src/MEMBER_1 - HASH TABLE CORE/hash_table.c` |
| `ht_hash()` | Member 2 | `src/MEMBER_2 - HASH FUNCTION/hash.c` |
| `ht_bucket_index()` | Member 2 | `src/MEMBER_2 - HASH FUNCTION/hash.c` |
| `ht_set()` | Member 3 | `src/MEMBER_3 - CRUD OPERATIONS/operations.c` |
| `ht_get()` | Member 3 | `src/MEMBER_3 - CRUD OPERATIONS/operations.c` |
| `ht_exists()` | Member 3 | `src/MEMBER_3 - CRUD OPERATIONS/operations.c` |
| `ht_delete()` | Member 4 | `src/MEMBER_4 - MEMORY MANAGEMENT/management.c` |
| `ht_size()` | Member 4 | `src/MEMBER_4 - MEMORY MANAGEMENT/management.c` |
| `ht_clear()` | Member 4 | `src/MEMBER_4 - MEMORY MANAGEMENT/management.c` |

Member 1 intentionally does **not** ship stubs for the other functions. A stub
could silently satisfy the linker and hide an unimplemented module; the missing
symbols are meant to fail loudly until their owners finish.

---

## Memory ownership contract

These rules are binding for every C module:

1. The `HashTable` owns every stored key and value.
2. `ht_set()` must store its own copies of the input strings.
3. The caller must not free stored keys or values.
4. `ht_get()` returns a **borrowed** pointer owned by the `HashTable`.
5. The caller must never call `free()` on the pointer returned by `ht_get()`.
6. A returned pointer becomes invalid when its entry is updated, deleted,
   cleared, or when the table is destroyed.
7. `ht_destroy()` releases all remaining table allocations.
8. `ht_clear()` removes all entries but keeps the `HashTable` and its bucket
   array allocated.
9. Every allocation failure must be handled without leaving the table in a
   corrupted state. A failed `ht_set()` must not change the table.

Ownership summary:

| Pointer | Owner | Caller may free? |
|---|---|---|
| `HashTable *` from `ht_create()` | Caller | Yes, exactly once, with `ht_destroy()` |
| `Entry::key`, `Entry::value` | HashTable | No |
| `Entry` nodes | HashTable | No |
| `Entry **buckets` | HashTable | No |
| `const char *` from `ht_get()` | HashTable (borrowed) | No |

---

## Behavioural contract

| Situation | Required behaviour |
|---|---|
| `ht_create(0)` | Use `HT_DEFAULT_CAPACITY` (`16`) |
| `ht_create(n)`, `n > 0` | Use exactly `n` buckets |
| Impossible capacity | Return `NULL` (larger than `SIZE_MAX / sizeof(Entry *)`) |
| `ht_create()` allocation failure | Return `NULL`, leak nothing |
| `ht_destroy(NULL)` | Safe no-op |
| `ht_set(NULL, ...)`, `ht_set(ht, NULL, ...)`, `ht_set(ht, key, NULL)` | Return `0`, no change |
| `ht_get(NULL, ...)`, `ht_get(ht, NULL)` | Return `NULL` |
| `ht_exists(NULL, ...)`, `ht_exists(ht, NULL)` | Return `0` |
| `ht_delete(NULL, ...)`, `ht_delete(ht, NULL)` | Return `0` |
| `ht_size(NULL)` | Return `0` |
| `ht_clear(NULL)` | Safe no-op |
| Empty key `""` | **Invalid** — rejected by set/get/exists/delete |
| Empty value `""` | **Valid** — stored and returned normally |
| Duplicate key with `ht_set()` | Update the existing entry, do not duplicate it |
| Missing key with `ht_get()` | Return `NULL` |
| `ht_exists()` found / not found | Return `1` / `0` |
| `ht_delete()` removed / not found | Return `1` / `0` |
| Failed `ht_set()` | Return `0`; table unchanged |
| `ht_clear()` | Keep table and bucket array; all buckets `NULL`; `size == 0` |
| `ht_hash(NULL)` | Return `0` (defensive fallback) |
| `ht_bucket_index()` invalid input | Return `0` (defensive fallback) |
| `ht_bucket_index()` valid input | Always in `[0, ht->capacity)` |

The empty-key decision is deliberate: it prevents ambiguous CLI/GUI input and
guarantees every stored entry is addressable. Empty values remain fully
supported because they are useful and carry no ambiguity.

---

## Header dependency rules

```text
hash_table.h   owns Entry, HashTable, HT_DEFAULT_CAPACITY and all signatures
hash.h         -> #include "hash_table.h"
operations.h   -> #include "hash_table.h"
management.h   -> #include "hash_table.h"
cli.h          -> includes the module headers it needs
main.c         -> #include "cli.h"
```

Rules:

- Every header uses an include guard.
- `hash.h`, `operations.h`, `management.h` and `cli.h` must include
  `hash_table.h` (directly or through another module header); none may
  redeclare `Entry`, `HashTable` or any shared function.
- No circular header dependencies.
- No `.c` file may `#include` another `.c` file.
- Link separate translation units normally; do not compile by textual
  inclusion.

---

## Build and link integration

The `Makefile` already contains compile and link rules for every source file in
the final layout, including the paths that contain spaces and `&`. Object files
are emitted under `build/obj/`, so generated paths never contain spaces.
Dependency files are generated with `-MMD -MP` and included automatically.

### Current build behaviour

- `make member1-test` works (Member 1 core in isolation).
- `make build` compiles and links the full application (`kvstore.exe`) once
  Members 2–5 provide their implementations, which they now do. The preflight
  still guards against empty required files.
- `make test` runs the Member 1 suite and then the Member 2–8 C suites.

Once Members 2–5 provide their implementations, no Makefile edit is required:
the same `make build` links the complete application.

---

## Build commands

### Requirements

- GCC with C11 support
- GNU Make (`make` on Linux/macOS, `mingw32-make` on Windows)
- Python 3 with Tkinter for the GUI (Members 6–7)

### Commands

```bash
# Full application (available after Members 2-5 are implemented)
make build

# Build and run the CLI
make run

# Member 1 only: compile the real core and run both test binaries
make member1-test

# Full test suite (available after Members 2-8 are implemented)
make test

# Rebuild Member 1 tests with -O0 -g3 -DDEBUG
make debug

# Remove build/
make clean

# List targets
make help
```

Windows:

```powershell
mingw32-make member1-test
mingw32-make build
mingw32-make test
mingw32-make clean
```

Verified compiler invocation:

```text
gcc -std=c11 -Wall -Wextra -Wpedantic -Werror -O2 ...
```

---

## Testing commands

Member 1's verification is available immediately:

```bash
make member1-test
```

This produces and runs:

| Binary | Purpose |
|---|---|
| `build/bin/member1_test.exe` | Lifecycle, default capacity, bucket initialisation, empty and populated destruction, NULL handling, impossible capacity |
| `build/bin/member1_fault_test.exe` | Deterministic allocation-failure tests and allocation/free accounting using a fault-injected copy of the real `hash_table.c` |

Expected output ends with:

```text
RESULT: PASS
Member 1 tests: PASS
```

AddressSanitizer is used by the project when the toolchain provides it. The
MinGW GCC 6.3.0 toolchain used for this verification does **not** ship
`libasan` (`-lasan` is unavailable), and `libubsan` is unavailable as well, so
the repository includes the fault injection harness as a deterministic
alternative. On a toolchain with ASan:

```bash
gcc -std=c11 -Wall -Wextra -Wpedantic -Werror -g \
    -fsanitize=address,undefined \
    -I"src/MEMBER_1 - HASH TABLE CORE" \
    "src/MEMBER_1 - HASH TABLE CORE/hash_table.c" \
    "tests/MEMBER_1 - HASH TABLE CORE/test_hash_table.c" \
    -o build/bin/member1_asan_test
./build/bin/member1_asan_test
```

Member 2–8 tests are wired into `make test` and pass on the integrated build.

---

## Integration instructions for each member

### Member 2 — Hash function

- Create `hash.h` with an include guard and `#include "hash_table.h"`.
- Create `hash.c` with `#include "hash.h"`.
- Implement `ht_hash(const char *key)` and
  `ht_bucket_index(const HashTable *ht, const char *key)`.
- Do **not** redefine `Entry` or `HashTable`.
- Return `ht_hash(key) % ht->capacity` (or an equivalent mapping) and guarantee
  the result is `< ht->capacity`.
- Handle `key == NULL` by returning `0`; handle invalid table/capacity
  defensively as documented.
- Suggested algorithms: FNV-1a or djb2. The choice and justification belong in
  `docs/MEMBER_2 - HASHING REPORT/hashing.md`.
- Put tests in `tests/MEMBER_2 - HASH TESTS/test_hash.c`; link against
  `hash_table.o` and `hash.o` (already configured in the Makefile).

### Member 3 — CRUD operations

- Create `operations.h` with an include guard and `#include "hash_table.h"`.
- Implement `ht_set()`, `ht_get()` and `ht_exists()` in `operations.c`.
- Use `ht_bucket_index()` to select a bucket.
- On `ht_set()`:
  - reject `NULL` table, `NULL` key, `NULL` value and the empty key;
  - accept the empty value;
  - if the key exists, allocate the new value first, then replace and free the
    old value;
  - if the key is new, allocate the key copy, value copy and node before
    linking; free partial allocations on failure;
  - increment `size` only when a new node is linked;
  - return `1` on success and `0` on invalid arguments or allocation failure;
  - leave the table unchanged on failure.
- `ht_get()` returns a borrowed pointer or `NULL`; never allocate.
- `ht_exists()` returns `1`/`0`.
- Follow the memory ownership contract exactly.

### Member 4 — Memory management

- Create `management.h` with an include guard and `#include "hash_table.h"`.
- Implement `ht_delete()`, `ht_size()` and `ht_clear()` in `management.c`.
- `ht_delete()` must unlink the matching node, free its key, value and node,
  decrement `size`, and return `1`; return `0` when missing or invalid.
- `ht_size()` returns `ht->size` (or `0` for `NULL`).
- `ht_clear()` must free every chain, set every bucket to `NULL`, set
  `size = 0`, and keep both the `HashTable` and its bucket array allocated.
- Do **not** implement `ht_destroy()`; Member 1 owns it.
- Handle `NULL` arguments safely.

### Member 5 — CLI and command parser

- Include `hash_table.h` and the operation headers you use; do not redefine
  shared types.
- Create exactly **one** `HashTable` per CLI process with `ht_create()` and
  destroy it on exit.
- Implement parsing and command dispatch in `parser.c`/`cli.c`; `main.c` should
  only start the loop.
- Do not implement a second data store or duplicate hash logic.
- Coordinate the exact command names, error text and exit codes with Member 7
  so the GUI protocol and the interactive CLI agree.
- Suggested command set: `SET key value`, `GET key`, `DELETE key`,
  `EXISTS key`, `SIZE`, `CLEAR`, `HELP`, `EXIT`.
- Preserve the documented empty-key/empty-value behaviour and report
  `ht_set()`/`ht_delete()` failures accurately.

### Member 6 — GUI frontend

- Build the Tkinter interface in `app.py` and `ui.py`.
- Mock data is allowed **only** during frontend development.
- The final GUI must send commands to the real C core through Member 7's
  controller; it must not keep an independent Python key-value store.
- Do not modify Member 1's core or API.

### Member 7 — GUI backend and integration

- Agree with Member 5 on a line-oriented, structured request/response protocol.
- Start one persistent C CLI process (for example with
  `subprocess.Popen`) and keep it alive for the GUI session.
- Send commands and parse responses without implementing a Python hash table.
- Handle process exit, malformed responses, timeouts and C-level errors.
- Add Python dependencies to `requirements.txt` (Tkinter is part of the standard
  library and is not a pip dependency).
- Put integration tests in
  `tests/MEMBER_7 - GUI INTEGRATION TESTS/test_gui_integration.py`.

### Member 8 — System testing and performance

- Write tests against the public API in `hash_table.h`; do not modify production
  APIs without team agreement.
- Cover normal, boundary, error and collision cases, plus memory cleanup and
  stress conditions.
- Use `tests/MEMBER_8 - SYSTEM TESTING & PERFORMANCE/` for
  `test_main.c`, `test_integration.c`, `test_stress.c` and `benchmark.c`.
- The Makefile links these against the full core and CLI modules; each file must
  provide its own `main()`.
- Record measured results and the test environment in
  `docs/MEMBER_8 - TESTING REPORT/testing.md`.

---

## Current implementation status

| Item | Status | Evidence |
|---|---|---|
| Shared structures and API | Complete | `hash_table.h` |
| `ht_create()` / `ht_destroy()` | Complete | `hash_table.c` |
| Default capacity decision | Complete | `HT_DEFAULT_CAPACITY == 16` |
| Allocation overflow guard | Complete | `SIZE_MAX / sizeof(Entry *)` check |
| Partial-allocation cleanup | Complete and tested | Fault-injection tests |
| NULL and edge-case handling | Complete and tested | `member1_test` |
| Member 1 test harness | Complete and passing | `make member1-test` |
| Makefile for all 8 members | Complete | Targets and per-file rules |
| Architecture and flow diagrams | Complete | Valid PNG files |
| README and base report | Complete | This file and `docs/report/` |
| Members 2–8 implementations | Complete | All assigned modules implemented and integrated |

Verified on **2026-12-14** with **GCC 6.3.0 (MinGW, i686)** and **GNU Make
3.82.90** on Windows:

```text
make build                 -> kvstore.exe (clean, -Werror)
make test                  -> All C tests: PASS
  Member 1 lifecycle       ... RESULT: PASS
  Member 1 fault-injection ... RESULT: PASS
  Member 2 hash tests      ... PASS
  Member 3 operations tests... RESULT: PASS
  Member 4 memory tests    ... RESULT: PASS
  Member 5 CLI tests       ... PASS
  Member 8 main/integration/stress ... RESULT: PASS
  Member 8 benchmark       ... runs
Member 8 test_cli.py       -> 9/9 OK against build/bin/kvstore.exe
Member 6 test_ui_frontend  -> 11/11 OK
Member 7 test_gui_integration -> 6/6 OK
GUI -> Member 7 -> C CLI (--json) end-to-end ... OK
```

The full project builds and the full test suite passes with all eight members
integrated.

---

## Documentation

- [Introduction](docs/report/introduction.md)
- [Architecture and integration specification](docs/report/architecture.md)
- [Conclusion and current status](docs/report/conclusion.md)
- [References](docs/report/references.md)
- Architecture diagram: `docs/MEMBER_1 - ARCHITECTURE/architecture.png`
- Command flowchart: `docs/MEMBER_1 - ARCHITECTURE/flowchart.png`

---

## License

MIT License. See [LICENSE](LICENSE).

Copyright (c) 2026 Loay666.
