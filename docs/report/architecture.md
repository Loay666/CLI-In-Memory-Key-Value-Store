# Architecture and Integration Specification

> **Implementation status:** Member 1 owns this document and has completed the
> hash-table core, build system, tests, diagrams and base report. Members 2–8
> have their exact files in place but **empty**; this document specifies the
> contracts they must implement against. It is not a claim that their modules
> are finished.

## 1. Purpose

This document is the technical reference for the C core and for every
integration boundary in the project. It answers four questions:

1. What data structure is used and why?
2. Who owns every pointer and allocation?
3. Which member implements which function, in which file?
4. How do the CLI, GUI and tests connect to the core without redefining it?

The shared header
`src/MEMBER_1 - HASH TABLE CORE/hash_table.h` is the normative source of truth.
If this document and the header ever disagree, the header wins and this
document must be corrected.

## 2. System architecture

The system is organized into five layers. Each layer depends only on the layer
below it.

```text
┌──────────────────────────────────────────────────────────────────────┐
│ Member 6 — Tkinter frontend (app.py, ui.py, assets/)                 │
│ Widgets, layout, user input, result display                          │
└───────────────────────────────┬──────────────────────────────────────┘
                                │ Python method calls
┌───────────────────────────────▼──────────────────────────────────────┐
│ Member 7 — GUI backend (controller.py, protocol.py)                  │
│ Persistent C process, structured request/response protocol           │
└───────────────────────────────┬──────────────────────────────────────┘
                                │ stdin / stdout lines
┌───────────────────────────────▼──────────────────────────────────────┐
│ Member 5 — CLI and parser (main.c, cli.c, parser.c)                  │
│ One HashTable instance, command dispatch, user-facing output         │
└───────────────────────────────┬──────────────────────────────────────┘
                                │ ht_*() function calls
┌───────────────────────────────▼──────────────────────────────────────┐
│ Shared C core                                                        │
│   Member 1: HashTable lifecycle        (hash_table.c)                │
│   Member 2: ht_hash / ht_bucket_index  (hash.c)                      │
│   Member 3: ht_set / ht_get / exists   (operations.c)                │
│   Member 4: ht_delete / size / clear   (management.c)                │
└───────────────────────────────┬──────────────────────────────────────┘
                                │ public API only
┌───────────────────────────────▼──────────────────────────────────────┐
│ Member 8 — System tests and benchmarks                               │
│ Normal, edge, error, collision, memory, stress and performance       │
└──────────────────────────────────────────────────────────────────────┘
```

The architecture diagram is available as a PNG:

[![Layered architecture](<../MEMBER_1 - ARCHITECTURE/architecture.png>)](<../MEMBER_1 - ARCHITECTURE/architecture.png>)

The command execution flow is shown separately:

[![Command flowchart](<../MEMBER_1 - ARCHITECTURE/flowchart.png>)](<../MEMBER_1 - ARCHITECTURE/flowchart.png>)

### Layer rules

- The GUI never calls C functions directly. It talks to a persistent CLI
  process owned by Member 7.
- The CLI never reaches into `Entry` internals to implement storage logic; it
  calls the public API.
- The core never includes CLI or GUI code.
- Tests call the same public API as production code.
- There is exactly one hash-table implementation, in C. Member 7 must not build
  a Python substitute.

## 3. Data structure design

### 3.1 Shared structures

```c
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
```

- `buckets` is a heap-allocated array of `capacity` bucket heads.
- `capacity` is the number of buckets and is always at least 1 for a valid
  table.
- `size` is the total number of entries across all buckets.
- `Entry` is a node in a singly linked collision chain.
- `key` and `value` are heap-allocated, NUL-terminated copies owned by the
  table.

### 3.2 Separate chaining

Every bucket is either `NULL` or the head of a singly linked list:

```text
buckets
  [0] -> ("apple", "red") -> ("banana", "yellow") -> NULL
  [1] -> NULL
  [2] -> ("cherry", "dark red") -> NULL
  ...
  [capacity-1] -> NULL
```

A key is mapped to a bucket by Member 2:

```text
index = ht_hash(key) % ht->capacity
```

Entries that map to the same index form a chain. Lookup walks the chain and
compares keys with `strcmp`.

Recommended insertion order is at the head of the chain, which is O(1) once the
bucket is known. Duplicate keys must be detected by walking the chain and
updating the existing node, never by appending a second node with the same key.

### 3.3 Complexity

Let `n = ht->size` and `c = ht->capacity`. The load factor is `α = n / c`.

| Operation | Average | Worst case |
|---|---|---|
| `ht_set` | O(1 + α) | O(n) |
| `ht_get` | O(1 + α) | O(n) |
| `ht_exists` | O(1 + α) | O(n) |
| `ht_delete` | O(1 + α) | O(n) |
| `ht_size` | O(1) | O(1) |
| `ht_clear` | O(c + n) | O(c + n) |
| `ht_destroy` | O(c + n) | O(c + n) |

The worst case occurs when every key collides. Member 2's hash quality and the
initial capacity determine how often that happens in practice.

### 3.4 Capacity policy

- `ht_create(0)` selects `HT_DEFAULT_CAPACITY`, which is **16**.
- `ht_create(n)` for `n > 0` uses exactly `n` buckets.
- A capacity larger than `SIZE_MAX / sizeof(Entry *)` is rejected with `NULL`
  so that the bucket-array multiplication cannot overflow.
- The table does not resize automatically. `capacity` is fixed for the lifetime
  of a `HashTable`. Resizing would require rehashing every entry and is outside
  the agreed Member 1 contract.

### 3.5 Invariants

A valid table satisfies all of the following:

1. `ht != NULL`, `ht->buckets != NULL`, `ht->capacity >= 1`.
2. `ht->size` equals the number of reachable `Entry` nodes.
3. Every `buckets[i]` is `NULL` or the head of a finite singly linked list.
4. Every entry has a non-`NULL`, non-empty `key`.
5. Every entry has a non-`NULL` `value`; the empty string is allowed.
6. No two entries in the table have equal keys (enforced by Member 3).
7. Every key, value and node is owned by exactly one table.
8. `entry->next` is either `NULL` or another node in the same bucket.

Members 3 and 4 must preserve invariants 2, 6 and 8. Member 1 preserves 1 and
7 during creation and destruction.

## 4. Lifecycle and state transitions

```text
          ht_create(capacity)
                  │
                  ▼
          ┌───────────────┐
          │ Valid, empty  │  size = 0, all buckets NULL
          └───────┬───────┘
                  │ ht_set (Member 3)
                  ▼
          ┌───────────────┐
          │ Valid, filled │  size > 0
          └───┬───────┬───┘
   ht_delete  │       │  ht_clear (Member 4)
   (Member 4) │       └──────────────┐
              ▼                      ▼
      ┌───────────────┐      ┌───────────────┐
      │ Valid, filled │      │ Valid, empty  │
      └───────┬───────┘      └───────┬───────┘
              │                      │
              └──────────┬───────────┘
                         │ ht_destroy (Member 1)
                         ▼
                    ┌─────────┐
                    │ Freed   │  pointer must not be used
                    └─────────┘
```

- `ht_create()` performs two allocations: the `HashTable` and the bucket array.
  If the second fails, the first is freed before returning `NULL`.
- `ht_destroy()` walks every bucket, frees each entry's key, value and node,
  frees the bucket array, then frees the table itself.
- `ht_clear()` is Member 4's operation. It must leave the table and bucket
  array allocated and set `size` to 0.
- The lifecycle functions do not call `ht_hash()` or any CRUD function, so
  Member 1's code is linkable and testable before Members 2–4 are implemented.

Flowchart of a CLI command:

[![Command flowchart](<../MEMBER_1 - ARCHITECTURE/flowchart.png>)](<../MEMBER_1 - ARCHITECTURE/flowchart.png>)

## 5. Memory ownership

Ownership is the most important integration rule. The table owns its data; the
caller owns only the `HashTable *` handle returned by `ht_create()`.

```text
Caller                     HashTable                  Heap blocks
  │                            │                          │
  ├── ht_create() ────────────►│                          │
  │◄──────── HashTable * ──────┤                          │
  │                            ├── buckets ──────────────►│ Entry *[capacity]
  │                            ├── entry key ────────────►│ char[]
  │                            ├── entry value ──────────►│ char[]
  │                            └── entry node ───────────►│ Entry
  │                                                       │
  ├── ht_get() ───────────────►│                          │
  │◄──── borrowed const char* ─┤  (do not free)           │
  │                                                       │
  └── ht_destroy() ───────────►│──── frees everything ───►│
```

Binding rules:

1. The table owns every stored key and value.
2. `ht_set()` copies the caller's strings; it never retains caller pointers.
3. The caller must not free stored keys or values.
4. `ht_get()` returns a borrowed pointer.
5. Never call `free()` on the result of `ht_get()`.
6. The borrowed pointer is invalidated by update, delete, clear or destroy.
7. `ht_destroy()` releases all remaining allocations.
8. `ht_clear()` frees entries but keeps the table and bucket array.
9. Allocation failures must leave the table valid and unchanged.

Members 3 and 4 must implement their operations so that every successful
allocation has exactly one eventual free, and every failed allocation is
cleaned up before returning.

## 6. Module boundaries and function ownership

| Function | Owner | File |
|---|---|---|
| `ht_create` | Member 1 | `src/MEMBER_1 - HASH TABLE CORE/hash_table.c` |
| `ht_destroy` | Member 1 | `src/MEMBER_1 - HASH TABLE CORE/hash_table.c` |
| `ht_hash` | Member 2 | `src/MEMBER_2 - HASH FUNCTION/hash.c` |
| `ht_bucket_index` | Member 2 | `src/MEMBER_2 - HASH FUNCTION/hash.c` |
| `ht_set` | Member 3 | `src/MEMBER_3 - CRUD OPERATIONS/operations.c` |
| `ht_get` | Member 3 | `src/MEMBER_3 - CRUD OPERATIONS/operations.c` |
| `ht_exists` | Member 3 | `src/MEMBER_3 - CRUD OPERATIONS/operations.c` |
| `ht_delete` | Member 4 | `src/MEMBER_4 - MEMORY MANAGEMENT/management.c` |
| `ht_size` | Member 4 | `src/MEMBER_4 - MEMORY MANAGEMENT/management.c` |
| `ht_clear` | Member 4 | `src/MEMBER_4 - MEMORY MANAGEMENT/management.c` |

Rules:

- Member 1 does not ship stubs for functions owned by others. A non-empty
  implementation that still omits a required symbol fails at link time, which
  is preferable to hiding unfinished work.
- A member may add `static` helpers inside their own `.c` file.
- No member may redefine `Entry`, `HashTable` or any public function.
- No `.c` file may include another `.c` file.
- Production signatures may not be changed without team agreement and a
  coordinated update to `hash_table.h`, this document, the Makefile and all
  tests.

## 7. Shared API

The complete contract is in `hash_table.h`. The essential signatures are:

```c
HashTable *ht_create(size_t capacity);
void ht_destroy(HashTable *ht);

int ht_set(HashTable *ht, const char *key, const char *value);
const char *ht_get(const HashTable *ht, const char *key);
int ht_exists(const HashTable *ht, const char *key);

int ht_delete(HashTable *ht, const char *key);
size_t ht_size(const HashTable *ht);
void ht_clear(HashTable *ht);

unsigned long ht_hash(const char *key);
size_t ht_bucket_index(const HashTable *ht, const char *key);
```

### Behaviour summary

| Input / situation | Result |
|---|---|
| `ht_create(0)` | Empty table with `HT_DEFAULT_CAPACITY` (16) |
| `ht_create(SIZE_MAX)` | `NULL` (impossible capacity) |
| Allocation failure in `ht_create` | `NULL`, no leak |
| `ht_destroy(NULL)` | No-op |
| `NULL` table to any operation | Safe failure (`0`, `NULL` or no-op) |
| `NULL` key / value | Rejected |
| Empty key `""` | Rejected |
| Empty value `""` | Accepted |
| Duplicate key | Existing entry updated |
| Missing key | `ht_get` → `NULL`, `ht_exists` → `0`, `ht_delete` → `0` |
| Successful delete | `1` |
| Failed `ht_set` | `0`, table unchanged |
| `ht_clear` | Valid empty table; bucket array retained |
| `ht_bucket_index` | Always `< capacity` for valid input |

## 8. Header dependency rules

```text
hash_table.h  ── owns Entry, HashTable, HT_DEFAULT_CAPACITY, API
     ▲   ▲   ▲
     │   │   └──────────── hash.h
     │   └──────────────── operations.h
     └──────────────────── management.h

cli.h ── includes the module headers it uses
main.c ── includes cli.h
```

- `hash_table.h` includes only `<stddef.h>` and defines the shared types.
- `hash.h`, `operations.h` and `management.h` include `hash_table.h` and
  declare only their owner's functions.
- `cli.h` may include `hash_table.h`, `operations.h`, `management.h` and
  `parser.h` as needed.
- Every header uses an include guard.
- No circular includes.
- No `.c` includes another `.c`.

## 9. Build and link integration

The Makefile compiles each translation unit to its own object under
`build/obj/` and links the application from:

```text
main.o + cli.o + parser.o + hash_table.o + hash.o + operations.o + management.o
```

Because directory names contain spaces and `&`, the Makefile:

- escapes spaces in prerequisite lists;
- quotes source paths in recipes;
- keeps generated object and binary paths under `build/`, where no path
  contains a space;
- uses `-MMD -MP` and includes generated `.d` files for header dependency
  tracking.

Member 1's `member1-test` target links only:

```text
test_hash_table.o + hash_table.o
test_hash_table_fault.o + hash_table_fault.o
```

The fault build compiles the real `hash_table.c` with `malloc`, `calloc` and
`free` redirected to tracking wrappers. No production file is modified.

A full `make build` is not allowed to succeed while Members 2–5 are empty. A
preflight checks every required source and reports the first empty file, for
example:

```text
PENDING - file is empty: "src/MEMBER_2 - HASH FUNCTION/hash.h"
```

The target then exits non-zero. Once the files are non-empty, the same target
compiles and links the application. There is no
`-Wl,--unresolved-symbols=ignore-all`, no placeholder implementation and no
silent skip of missing sources.

## 10. Integration instructions for each member

### Member 2 — hash function

**Files:** `src/MEMBER_2 - HASH FUNCTION/hash.h`, `hash.c`,
`tests/MEMBER_2 - HASH TESTS/test_hash.c`,
`docs/MEMBER_2 - HASHING REPORT/hashing.md`.

Requirements:

1. `hash.h` includes `hash_table.h` and declares only `ht_hash` and
   `ht_bucket_index`.
2. `hash.c` includes `hash.h` and implements both functions.
3. Do not redefine `Entry` or `HashTable`.
4. `ht_hash(NULL)` returns `0`.
5. `ht_bucket_index(ht, key)` returns `ht_hash(key) % ht->capacity`; for
   invalid `ht`, `key` or `capacity == 0`, return `0` defensively.
6. Guarantee the result is always in `[0, capacity)`.
7. Justify the algorithm (for example FNV-1a or djb2) and test distribution in
   the Member 2 report.

The Makefile already compiles `hash.c` with the shared include paths and links
it into the application and the test binaries.

### Member 3 — CRUD operations

**Files:** `src/MEMBER_3 - CRUD OPERATIONS/operations.h`, `operations.c`,
`tests/MEMBER_3 - OPERATIONS TESTS/test_operations.c`,
`docs/MEMBER_3 - OPERATIONS REPORT/operations.md`.

Requirements:

1. `operations.h` includes `hash_table.h` and declares `ht_set`, `ht_get` and
   `ht_exists`.
2. Use `ht_bucket_index()` to choose the bucket.
3. `ht_set` rejects `NULL` table/key/value and the empty key; accepts the empty
   value.
4. On update, allocate the replacement value before freeing the old one.
5. On insert, allocate key copy, value copy and node; clean up all partial
   allocations on failure; only then link and increment `size`.
6. Return `1` on success and `0` on invalid arguments or allocation failure.
   The table must be unchanged after a failure.
7. `ht_get` returns a borrowed pointer and never allocates.
8. `ht_exists` returns `1`/`0`.
9. Maintain the `size` invariant and the no-duplicate-keys invariant.

### Member 4 — memory management

**Files:** `src/MEMBER_4 - MEMORY MANAGEMENT/management.h`, `management.c`,
`tests/MEMBER_4 - MEMORY TESTS/test_memory.c`,
`docs/MEMBER_4 - MEMORY REPORT/memory_management.md`.

Requirements:

1. `management.h` includes `hash_table.h` and declares `ht_delete`, `ht_size`
   and `ht_clear`.
2. `ht_delete` unlinks the matching node, frees its key, value and node,
   decrements `size`, and returns `1`.
3. Return `0` for missing keys and invalid arguments.
4. `ht_size` returns `ht->size` or `0` for `NULL`.
5. `ht_clear` frees every chain, sets every bucket to `NULL`, sets `size = 0`,
   and retains the `HashTable` and bucket array.
6. Do not implement `ht_destroy`; Member 1 owns it.
7. Handle `NULL` table/key safely.

### Member 5 — CLI and command parser

**Files:** `src/MEMBER_5 - CLI & COMMAND PARSER/main.c`, `cli.h`, `cli.c`,
`parser.h`, `parser.c`,
`tests/MEMBER_5 - CLI TESTS/test_cli.c`,
`docs/MEMBER_5 - CLI REPORT/cli.md`.

Requirements:

1. Include `hash_table.h` and the operation headers; do not redefine shared
   types.
2. Create exactly one `HashTable` per process with `ht_create`; destroy it with
   `ht_destroy` on exit.
3. Keep parsing in `parser.c` and the command loop/output in `cli.c`; `main.c`
   only starts the program.
4. Do not create a second data store and do not duplicate hash or storage
   logic.
5. Coordinate command names, response formats, error messages and exit codes
   with Member 7's protocol.
6. Use the documented empty-key/empty-value behaviour and report set/delete
   results accurately.
7. Suggested commands: `SET key value`, `GET key`, `DELETE key`, `EXISTS key`,
   `SIZE`, `CLEAR`, `HELP`, `EXIT`.

### Member 6 — GUI frontend

**Files:** `gui/MEMBER_6 - GUI FRONTEND/app.py`, `ui.py`, `assets/`,
`docs/MEMBER_6 - GUI REPORT/gui_design.md`.

Requirements:

1. Build the Tkinter interface independently.
2. Mock data is allowed only during frontend development.
3. Final data access goes through Member 7's controller and the real C process.
4. Do not keep an independent Python key-value store in the final design.
5. Do not modify the C API or Member 1's files.

### Member 7 — GUI backend and integration

**Files:** `gui/MEMBER_7 - GUI BACKEND & INTEGRATION/controller.py`,
`protocol.py`, `requirements.txt`,
`tests/MEMBER_7 - GUI INTEGRATION TESTS/test_gui_integration.py`,
`docs/MEMBER_7 - INTEGRATION REPORT/gui_integration.md`.

Requirements:

1. Agree on a line-oriented, structured request/response protocol with
   Member 5.
2. Start one persistent C CLI process (for example `subprocess.Popen`) and keep
   it alive for the GUI session.
3. Send commands and parse structured responses.
4. Never implement a second hash table in Python.
5. Handle process exit, malformed responses, timeouts and C-level errors.
6. Record any third-party dependencies in `requirements.txt`; Tkinter is part
   of the Python standard library.

### Member 8 — system testing and performance

**Files:** `tests/MEMBER_8 - SYSTEM TESTING & PERFORMANCE/test_main.c`,
`test_integration.c`, `test_stress.c`, `benchmark.c`,
`docs/MEMBER_8 - TESTING REPORT/testing.md`.

Requirements:

1. Test only through the public API in `hash_table.h`.
2. Cover normal, boundary, error and collision cases, plus memory cleanup and
   stress conditions.
3. Do not modify production APIs without team agreement.
4. Each `.c` file provides its own `main()`; the Makefile links it against the
   core and CLI objects.
5. Record measured results and the test environment in the report.

## 11. Error handling and edge cases

| Case | Owner | Contract |
|---|---|---|
| `ht_create(0)` | Member 1 | Default capacity 16 |
| Capacity multiplication overflow | Member 1 | Return `NULL` |
| First or second allocation fails | Member 1 | Return `NULL`, free partial work |
| `ht_destroy(NULL)` | Member 1 | No-op |
| `ht_set` invalid arguments | Member 3 | Return `0`, no change |
| `ht_set` allocation failure | Member 3 | Return `0`, no change, no leak |
| Duplicate key | Member 3 | Update existing value |
| Empty key | Members 3/4 | Reject |
| Empty value | Member 3 | Accept |
| `ht_get` missing key | Member 3 | `NULL` |
| `ht_delete` missing key | Member 4 | `0` |
| `ht_clear(NULL)` | Member 4 | No-op |
| Hash of `NULL` | Member 2 | `0` |
| Invalid bucket mapping | Member 2 | Defensive `0`, always `< capacity` for valid input |
| CLI malformed command | Member 5 | Report an error, keep running |
| GUI/C process failure | Member 7 | Surface a clear error, recover or restart |
| Test failure | Member 8 | Non-zero exit status |

## 12. Testing strategy

Member 1's current tests cover:

- creation with the default capacity and explicit capacities;
- initialisation of every bucket to `NULL`;
- destruction of an empty table;
- destruction of a table containing manually prepared collision chains;
- `NULL` handling for `ht_destroy`;
- impossible-capacity rejection;
- forced failure of the first and second allocations, with leak accounting;
- allocation/free balance when destroying populated chains.

The fault-injection build is deterministic and does not require ASan. On
toolchains that provide AddressSanitizer, the same harness can be compiled with
`-fsanitize=address,undefined` as described in the README.

Members 2–8 add unit, integration, stress and benchmark coverage. `make test`
is wired to run every suite in sequence once those implementations exist.

## 13. Actual status

| Component | Status |
|---|---|
| `hash_table.h` contract | Complete |
| `ht_create` / `ht_destroy` | Complete |
| Member 1 normal tests | Complete, passing |
| Member 1 fault-injection tests | Complete, passing |
| Makefile for all modules | Complete |
| Architecture and flowchart PNGs | Complete |
| README and report base | Complete |
| Member 2 hashing | Complete |
| Member 3 CRUD | Complete |
| Member 4 management | Complete |
| Member 5 CLI | Complete |
| Member 6 GUI frontend | Complete |
| Member 7 GUI backend | Complete |
| Member 8 system tests | Complete |
| Full-project build (`make build`) | Complete |
| Full test suite (`make test`) | Complete |

## 14. Open integration decisions

These items are intentionally left to the owning members and must be agreed
before integration:

1. The exact CLI command grammar and help text (Member 5, coordinated with
   Member 7).
2. The exact request/response encoding between the GUI and the CLI process
   (Member 7 with Member 5). A line-oriented protocol with escaped values is
   recommended because keys and values are strings.
3. Whether the GUI uses one long-lived process or restarts it after a crash
   (Member 7).
4. The hash algorithm and its justification (Member 2).
5. Whether a future version adds automatic resizing; it is explicitly out of
   scope for the current fixed-capacity contract.
6. The content and format of benchmark results (Member 8).

None of these decisions requires changing the `hash_table.h` structures or the
Member 1 lifecycle functions.
