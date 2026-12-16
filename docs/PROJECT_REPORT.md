# Project Report — Project 51

## CLI In-Memory Key-Value Store

| Field | Value |
|---|---|
| Project number | 51 |
| Project title | CLI In-Memory Key-Value Store |
| Course | System Programming |
| Institution | _[to be completed by the team]_ |
| Term | _[to be completed by the team]_ |
| Repository | https://github.com/Loay666/CLI-In-Memory-Key-Value-Store |
| Primary branch | `refactor/organize-by-members` |

### Team members

Names and student IDs must be filled in by the team before submission; they
are intentionally not invented in this document. Verified repository
contributor: **Loay666** (GitHub).

| Member | Responsibility | Language | Name / Student ID |
|---|---|---|---|
| Member_01 | Hash Table Core & Data Structure Lifecycle | C | _[to be completed]_ |
| Member_02 | Hash Function & Collision Resolution | C | _[to be completed]_ |
| Member_03 | CRUD Operations (SET/GET/EXISTS/KEYS) | C | _[to be completed]_ |
| Member_04 | Delete & Memory Management | C | _[to be completed]_ |
| Member_05 | CLI & Command Parser | C | _[to be completed]_ |
| Member_06 | GUI Frontend | Python | _[to be completed]_ |
| Member_07 | GUI Backend & Integration | Python + C | _[to be completed]_ |
| Member_08 | Testing & Performance | C + Python | _[to be completed]_ |

---

## 1. Project overview

The project is a command-line, in-memory key-value store. String keys are
mapped to string values by a hash table with separate chaining, implemented
in C. The same C core is driven by two front ends:

1. an interactive **C CLI** (plain-text and JSON Lines modes); and
2. a **Python Tkinter GUI** that controls the real C process through a
   persistent child process speaking JSON Lines — Python never stores
   key-value data itself.

The work was divided across eight members along strict module boundaries so
that the data structure, hashing, CRUD operations, memory management, CLI,
GUI frontend, GUI backend and testing could be developed in parallel against
a single shared header contract.

## 2. Problem statement

Building a key-value store as a team raises concrete engineering problems:

- **Interface drift** — if each member defined their own `Entry` or
  `HashTable`, translation units would disagree and the project would not
  link or would corrupt memory at runtime.
- **Unclear ownership** — strings copied into the table, borrowed pointers
  returned to callers, and nodes unlinked from collision chains need exactly
  one owner; ambiguity produces leaks, double frees and dangling pointers.
- **Collision handling** — keys that share a bucket must all remain
  retrievable, including under heavy collision (verified with 500 keys in a
  single bucket).
- **GUI integration without duplication** — the GUI must drive the *real* C
  data store; reimplementing the hash table in Python would create a second,
  divergent storage layer.
- **Verifiability** — every layer needs automated tests proving normal,
  boundary, error, collision, memory and process-level behaviour.

## 3. Functional requirements

| ID | Requirement | Status |
|---|---|---|
| FR-1 | Store string key → string value pairs in memory | Implemented (`ht_set`) |
| FR-2 | Retrieve a value by key; distinguish "missing" from "empty value" | Implemented (`ht_get`) |
| FR-3 | Update an existing key without duplicating the entry | Implemented |
| FR-4 | Delete a key and reclaim its memory | Implemented (`ht_delete`) |
| FR-5 | List every stored key (`KEYS`) | Implemented end-to-end |
| FR-6 | Report the number of entries (`SIZE`) | Implemented |
| FR-7 | Remove all entries while keeping the table valid (`CLEAR`) | Implemented |
| FR-8 | Test key presence (`EXISTS`) | Implemented |
| FR-9 | Case-insensitive CLI commands; `DEL` alias for `DELETE` | Implemented |
| FR-10 | Interactive CLI with help and clean exit | Implemented |
| FR-11 | JSON Lines protocol so a GUI can drive the C process | Implemented (`--json`) |
| FR-12 | Tkinter GUI with controls for every operation incl. `KEYS` | Implemented |
| FR-13 | Python controller owning one persistent C process | Implemented |
| FR-14 | Automated C and Python test suites | Implemented |

## 4. Non-functional requirements

- **Correctness:** strict compiler flags `-std=c11 -Wall -Wextra -Wpedantic
  -Werror`; build produces zero warnings.
- **Memory safety:** every allocation failure leaves the table valid and
  unchanged; all owned memory is released on delete/clear/destroy.
- **No hidden storage:** Python contains no key-value dictionary in
  production; all data lives in the C hash table.
- **Portability:** builds with GCC/Mingw32 on Windows; Python 3.10+ stdlib
  only (no pip dependencies).
- **Reproducibility:** one Makefile builds and tests everything from a clean
  clone.

## 5. Use cases

1. **Interactive CLI session** — a user types `SET name Loay`, `GET name`,
   `KEYS`, `DELETE name`, `EXIT` and receives immediate textual feedback.
2. **Scripted CLI use** — `kvstore.exe --no-prompt` reads commands from
   stdin, enabling process-level tests and shell pipelines.
3. **GUI operation** — the user clicks SET/GET/DELETE/KEYS/SIZE/CLEAR in the
   Tkinter window; each click becomes one JSON Lines request to the C
   process and the response is displayed.
4. **Automated verification** — Member 8's suites drive the compiled
   executable and the C API to prove correctness, collisions and cleanup.

## 6. System architecture

```text
Python GUI (Member_06: app.py, ui.py)
    │  StoreController calls (Python method per operation)
    ▼
Python Controller (Member_07: controller.py, protocol.py)
    │  JSON Lines over stdin/stdout of one persistent child process
    ▼
C CLI (Member_05: main.c, cli.c, parser.c)   [--json mode for the GUI]
    │  ht_*() public API calls
    ▼
C Operations (Member_03: operations.c — SET/GET/EXISTS/KEYS)
C Management (Member_04: management.c — DELETE/SIZE/CLEAR)
    │
    ▼
Hash Table (Member_01: hash_table.c — create/destroy)
Hashing   (Member_02: hash.c — FNV-1a, bucket index)
    │
    ▼
In-memory key-value storage (Entry chains in HashTable.buckets)

Member_08 — C unit/integration/stress/benchmark tests + Python process tests
Integration/Makefile — builds build/bin/kvstore.exe and all test binaries
```

Rules enforced by the design: C owns storage; Python owns only the GUI and
transport; there is no database, no network server and no second storage
layer; every C module shares the single header `Member_01/hash_table.h`.

## 7. Hash table design

- `HashTable` holds `Entry **buckets`, `size_t capacity`, `size_t size`.
- Each bucket is the head of a **singly linked list** of `Entry` nodes.
- Each `Entry` owns heap-allocated copies of `key` and `value` plus `next`.
- Capacity is fixed for the table's lifetime: `ht_create(0)` uses
  `HT_DEFAULT_CAPACITY` (16); a positive capacity is used as requested.
  Impossible capacities (`> SIZE_MAX / sizeof(Entry *)`) are rejected.
- `ht_create()` returns NULL on allocation failure; `ht_destroy(NULL)` is a
  safe no-op; `ht_destroy()` frees every chain, the bucket array and the
  struct iteratively (no recursion, safe for long chains).

## 8. Hash function

Member 2 implements **FNV-1a (32-bit)** in `Member_02/hash.c`:

- offset basis `2166136261`, prime `16777619`, arithmetic masked to 32 bits;
- `ht_hash(NULL)` returns 0 defensively;
- `ht_bucket_index(ht, key)` returns `ht_hash(key) % ht->capacity`, always in
  `[0, capacity)`, and returns 0 for invalid input as a defensive fallback.

FNV-1a was chosen for its simplicity, good avalanche behaviour on short
strings and zero dependencies.

## 9. Collision resolution

**Separate chaining.** All operations compute the bucket with
`ht_bucket_index()` and walk the whole chain with `strcmp()` — never only
the bucket head (an earlier head-only version was a real defect caught by
Member 8's single-bucket stress test and fixed). New entries are inserted at
the head of the chain (O(1)); lookup/delete walk the chain. Verified with
500 keys forced into a single bucket: every key remained retrievable.

## 10. CRUD operations and KEYS

All in `Member_03/operations.c` (management ops in `Member_04/management.c`):

- `ht_set` — rejects NULL table/key/value and the empty key; accepts the
  empty value. Duplicate keys update in place (replacement value allocated
  before the old one is freed). Insert allocates key copy, value copy and
  node before linking; any failure frees partial allocations and leaves the
  table unchanged. `size` increments only after a successful link.
- `ht_get` — returns a **borrowed** pointer to the stored value or NULL.
- `ht_exists` — 1/0 presence test.
- `ht_keys` — counts entries, allocates a `(count+1)` array of freshly
  copied key strings in bucket-then-chain order, NULL-terminated. Returns
  the count; returns a valid one-element empty array for an empty table;
  frees all partial allocations on failure. The caller owns and frees the
  array and each string.
- `ht_delete` — unlinks the node inside the chain, frees key/value/node,
  decrements `size`; returns 1 only when an entry was actually removed.
- `ht_size`, `ht_clear` — count; remove all entries while keeping the
  bucket array allocated.

CLI mapping: `SET`, `GET`, `DELETE`/`DEL`, `KEYS`, `EXISTS`, `SIZE`,
`CLEAR`, `HELP`, `EXIT` — all case-insensitive. `KEYS` prints one key per
line (nothing when empty); in JSON mode it returns `"keys": [...]`.

## 11. Memory ownership and management

The binding contract lives in `Member_01/hash_table.h`:

- The table owns every stored key and value; `ht_set` stores copies, never
  caller pointers.
- `ht_get` returns a borrowed pointer that callers must never free; it is
  invalidated by update/delete/clear/destroy.
- `ht_keys` is the only API returning owned copies — the caller frees the
  array and each string (the CLI does this immediately after printing or
  serializing).
- Every allocation failure leaves the table valid and unchanged.
- Member 1's fault-injection harness (`hash_table_fault.o`) verifies
  allocation-failure paths and alloc/free balance deterministically.

## 12. C implementation

| File | Owner | Contents |
|---|---|---|
| `Member_01/hash_table.h/.c` | M1 | `Entry`, `HashTable`, contract, `ht_create`, `ht_destroy` |
| `Member_02/hash.h/.c` | M2 | FNV-1a `ht_hash`, `ht_bucket_index` |
| `Member_03/operations.h/.c` | M3 | `ht_set`, `ht_get`, `ht_exists`, `ht_keys` |
| `Member_04/management.h/.c` | M4 | `ht_delete`, `ht_size`, `ht_clear` |
| `Member_05/main.c, cli.h/.c, parser.h/.c` | M5 | CLI loop, parser, plain-text + `--json` modes |
| `Member_08/*.c` | M8 | `test_main`, `test_integration`, `test_stress`, `benchmark` |

## 13. Python GUI and controller

- `Member_06/ui.py` — Tkinter UI (`clam` theme): key/value fields, buttons
  for every operation including **KEYS**, quick-command bar, latest-response
  panel with copy button, session activity log, confirmation for CLEAR,
  backend-disconnect badge. `parse_cli_command()` validates quick commands.
- `Member_06/app.py` — entry point; loads Member 7's controller at runtime
  (`--live` requires it, `--mock` forces `DevMockController`).
- `Member_07/controller.py` — `KVStoreController` (aliases
  `StoreController`/`Controller`/`KVController`) owns one persistent C child
  process (`kvstore.exe --json`), serializes requests under a lock, reads
  responses on a reader thread with timeout, and exposes `set/get/delete/
  exists/size/clear/keys/help`.
- `Member_07/protocol.py` — `encode_request`/`decode_response` for the
  JSON Lines contract (version 1).

## 14. JSON Lines integration

Transport: one JSON object per line, UTF-8, `\n`-terminated, on the C
process's stdin/stdout. Requests carry `version`, `command`, and `key`/
`value` where required. Responses carry `version`, `ok`, `command`, and
optional `message`, `value`, `exists`, `deleted`, `size`, `keys`, `error`.
The C side (`cli_execute_json`) parses requests tolerantly, escapes all
strings on output, and `EXIT` replies then terminates. `DEL` is accepted as
an alias of `DELETE`; `KEYS` returns `"keys": []` for an empty store.

## 15. Testing methodology

- **C unit tests** per member (`test_hash_table`, `test_hash`,
  `test_operations`, `test_memory`) plus Member 8's `test_main` (API-level
  incl. `ht_keys`), `test_integration` (CLI driving the core),
  `test_stress` (small capacity, insert/delete cycles, duplicates).
- **Fault injection** — Member 1 compiles the real `hash_table.c` with
  redirected allocators to prove failure paths.
- **Process-level Python tests** — `Member_08/test_cli.py` runs the compiled
  `kvstore.exe --no-prompt` through real subprocess pipes.
- **GUI tests** — `Member_06/test_ui_frontend.py` (mock backend) and
  `Member_07/test_gui_integration.py` (protocol-compatible fake child).
- **Manual protocol checks** — JSON Lines sessions verified by hand for
  SET/GET/DELETE/DEL/KEYS/SIZE/CLEAR/EXIT, escaping and empty-store cases.

## 16. Test cases and results

All results below were actually executed on this machine
(GCC 6.3.0 MinGW i686, GNU Make 3.82.90, Python 3.11.2, Windows).

| Suite | Command | Result |
|---|---|---|
| Clean build | `mingw32-make -f Integration/Makefile build` | PASS — zero warnings under `-Werror` |
| C tests | `mingw32-make -f Integration/Makefile test` | PASS — member1_test, member1_fault_test, test_hash, test_operations (incl. `test_keys`), test_memory, test_cli, test_main (incl. `test_keys`), test_integration, test_stress, benchmark |
| CLI process tests | `python Member_08/test_cli.py Integration/build/bin/kvstore.exe` | 11/11 OK (incl. `test_keys`, `test_del_alias`, 1000-key round-trip) |
| GUI frontend tests | `python Member_06/test_ui_frontend.py` | 12/12 OK (incl. `test_keys_ui`) |
| GUI integration tests | `python Member_07/test_gui_integration.py` | 7/7 OK (incl. `test_keys`) |
| Live GUI smoke test | Tk UI + real `KVStoreController` → `kvstore.exe --json` | PASS — `KEYS` displayed `name, age` after two SETs |
| Manual CLI session | `KEYS/SET/DEL/CLEAR/KEYS/EXIT` | PASS — keys listed in traversal order, deleted keys absent, empty after CLEAR |
| Manual JSON session | SET with quoted key/value, KEYS, DEL, KEYS | PASS — `"keys":["a b","name"]` correctly escaped |

Notable covered cases: empty table, one/many keys, multiple buckets, 500-key
single-bucket collision, update-without-duplicate, delete missing key,
special characters, empty value `""`, empty key rejected, invalid/unknown
commands, extra arguments, case-insensitivity, EOF, EXIT, allocation
failure (fault harness), memory cleanup.

## 17. Defects discovered and corrected

1. **Collision-chain bug (integration phase):** an early `find_link`
   inspected only the bucket head; Member 8's single-bucket stress test
   exposed it. Fixed to walk the whole chain.
2. **Missing `KEYS` (this phase):** the required command was absent.
   Implemented `ht_keys()` in the C core, `CMD_KEYS` in the parser/CLI,
   `KEYS` in the JSON protocol, `controller.keys()`, the GUI KEYS button and
   quick command, plus tests at every layer.
3. **Missing `DEL` alias:** the specification requires `DEL`; added as an
   alias of `DELETE` in the parser, JSON dispatch, protocol encoder and
   tests.
4. **Stale `benchmark_cli.c` include:** pointed at a removed recovery
   folder; repointed to `Member_05/cli.h`.
5. **Outdated documentation:** member folders described as "empty/pending",
   old `src/`/`tests/`/`gui/` paths, missing KEYS in command lists, and a
   stale "Member 7 unimplemented" note — all corrected.
6. **Repository cleanup:** removed seven duplicate recovery folders
   (`M3/`, `M4/`, `M7 (2)/`, `MEMBER_5 - CLI & COMMAND PARSER/`,
   `Member2_Hash_Function_Files/`, `System_Project_with_Member8 (1)/`,
   `member6/`), the superseded `FINAL_INTEGRATION_REPORT.md`,
   `FINAL_SUBMISSION_AUDIT.md`, stray `.exe` artifacts and `__pycache__`
   directories.

## 18. GUI screenshots

The GUI was verified programmatically (live controller smoke test above).
The following screenshots must be captured manually on a Windows desktop
before submission — they are **not** included in this repository:

1. Main window on launch (empty store, `Entries: 0`).
2. After `SET name Loay` and `SET age 20` — response panel and log.
3. After clicking **KEYS** — response panel showing the key list.
4. `KEYS` on an empty store — "The table is empty." message.
5. Quick-command bar executing `KEYS`.
6. Backend-disconnected state (e.g. rename `kvstore.exe` and click an
   operation) — optional but recommended.

Capture with `Win+Shift+S` and save into `docs/screenshots/`.

## 19. Build and execution instructions

```powershell
# Requirements: GCC (C11), GNU Make (mingw32-make on Windows), Python 3.10+
mingw32-make -f Integration/Makefile build   # → Integration/build/bin/kvstore.exe
mingw32-make -f Integration/Makefile run     # interactive CLI
Integration/build/bin/kvstore.exe --json     # JSON Lines mode (GUI)
python Member_06/app.py                      # GUI (real backend)
python Member_06/app.py --mock               # GUI (dev mock)
mingw32-make -f Integration/Makefile test    # all C tests
```

## 20. Limitations

- **Fixed capacity:** no automatic resizing; default 16 buckets. Large
  datasets degrade toward O(n) on collision chains (mitigated by choosing a
  larger initial capacity).
- GUI requires a desktop display and a prior build.
- No persistence: the store is in-memory only by design.
- Single-threaded; one process owns one table.
- AddressSanitizer/Valgrind unavailable on MinGW 6.3.0; fault-injection
  tests cover allocation failures instead.
- JSON parser is intentionally minimal (requests come from our own encoder).

## 21. Conclusion

The project delivers a complete, tested, submission-ready system: a C
hash-table key-value store with separate chaining and FNV-1a hashing, a full
CLI including the required `KEYS` command and `DEL` alias, a JSON Lines
protocol, a Python Tkinter GUI driving the real C backend, and an automated
test suite that passes at every layer. All eight members' responsibilities
are represented, memory ownership is explicit and verified, and the
repository contains only files with a clear purpose.

## 22. Future improvements

- Dynamic resizing/rehashing when `size` exceeds a load-factor threshold.
- Configurable capacity from the CLI (`--capacity N`).
- Persisted snapshots or an optional on-disk backend.
- CI workflow running `make build`, `make test` and the Python suites.
- GUI: sortable keys view, search/filter, dark theme.
- Wider test matrix on Linux/macOS toolchains.

## 23. References

- `docs/report/references.md` — C11, GCC, hash tables, separate chaining,
  FNV-1a, Python, Tkinter sources.
- `Member_02/hashing.md` — hash function analysis.
- `Member_05/cli.md`, `Member_06/gui_design.md`, `Member_07/gui_integration.md`,
  `Member_08/testing.md` — per-member reports.
- `docs/report/architecture.md` — shared API contract and module boundaries.

## 24. Appendices

### A. Protocol example — KEYS

Request:  `{"version":1,"command":"KEYS"}`
Response: `{"version":1,"ok":true,"command":"KEYS","size":2,"keys":["a b","name"]}`
Empty:    `{"version":1,"ok":true,"command":"KEYS","size":0,"keys":[]}`

### B. Repository layout

```text
Member_01/  Hash table core (C)
Member_02/  Hash function (C)
Member_03/  CRUD operations (C)
Member_04/  Delete & memory management (C)
Member_05/  CLI & command parser (C)
Member_06/  GUI frontend (Python/Tkinter)
Member_07/  GUI backend & JSON Lines integration (Python)
Member_08/  Testing & performance (C + Python)
Integration/ Makefile + build output (gitignored)
docs/       report/, screenshots/
README.md   build/run/test/GUI instructions
LICENSE     MIT
```

### C. Contribution provenance

- Member 01: original core implementation preserved unchanged.
- Member 02: original hash implementation recovered.
- Member 03: original standalone `kvstore.c` was superseded by the integrated
  `operations.c` implementing the assigned `ht_*` contract.
- Member 04: original contribution was only a `.slnx` pointer;
  `management.c` was newly implemented from the contract.
- Member 05: original CLI recovered; `--json` mode and `KEYS`/`DEL` added as
  integration work.
- Member 06: original GUI frontend recovered; `KEYS` control added.
- Member 07: original backend recovered; `keys()` and `DEL` added.
- Member 08: original Python tests recovered; C test suites newly authored.
