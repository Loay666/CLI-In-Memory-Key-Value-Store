# CLI In-Memory Key-Value Store

A command-line, in-memory key-value store written in C using a **hash table with
separate chaining**, paired with a **Python Tkinter** desktop interface.

The project is organized by member contribution. Each member's implementation
lives in its own folder (`Member_01` through `Member_08`), and the integrated
application is built from `Integration/`.

## Members & Responsibilities

| Member | Responsibility | Language | Folder |
|--------|----------------|----------|--------|
| Member 01 | Hash Table Core & Data Structure Lifecycle | C | Member_01 |
| Member 02 | Hash Function & Collision Resolution | C | Member_02 |
| Member 03 | CRUD Operations | C | Member_03 |
| Member 04 | Delete & Memory Management | C | Member_04 |
| Member 05 | CLI & Command Parser | C | Member_05 |
| Member 06 | GUI Frontend | Python | Member_06 |
| Member 07 | GUI Backend & Integration | Python + C | Member_07 |
| Member 08 | Testing & Performance | C + Python | Member_08 |

## Project Overview

The application stores string keys and string values entirely in RAM. The C core
implements the data structure and the command-line interface. A Tkinter GUI
drives the same C core through a persistent child process; it must never
reimplement the hash table in Python.

The core is deliberately layered so that each member owns one concern:

- **Member 01** — `HashTable` data structure and lifecycle.
- **Member 02** — hash function (FNV-1a) and bucket mapping.
- **Member 03** — `SET`, `GET`, `EXISTS`, `KEYS`, `DUMP` CRUD operations.
- **Member 04** — `DELETE`, `SIZE`, `CLEAR` memory management.
- **Member 05** — CLI loop, command parsing, output (plus `--json` mode for GUI).
- **Member 06** — Tkinter frontend.
- **Member 07** — GUI backend, JSON Lines protocol, C process integration.
- **Member 08** — System tests, stress tests, benchmarks.

All C modules share exactly one header, `Member_01/hash_table.h`, as the source
of truth for the `Entry` and `HashTable` structures and for every public
function signature.

## Architecture

```
Member 06 — Tkinter GUI (Python)
   ↓ Python method calls
Member 07 — Controller + JSON Lines protocol (Python)
   ↓ stdin/stdout lines
Member 05 — CLI process (C)
   ↓ ht_*() function calls
Members 01–04 — Shared C hash-table core
   ↓ public API only
Member 08 — Tests and benchmarks (C + Python)
```

## How Members' Components Work Together

1. **Member 01** defines `Entry` and `HashTable` in `hash_table.h` and implements
   `ht_create()` / `ht_destroy()`. This header is the single source of truth.
2. **Member 02** implements `ht_hash()` (FNV-1a) and `ht_bucket_index()` in
   `hash.c`/`hash.h`, included via `hash_table.h`.
3. **Member 03** implements `ht_set()`, `ht_get()`, `ht_exists()` in
   `operations.c`/`operations.h`, using `ht_bucket_index()` for bucket selection
   and separate chaining for collisions.
4. **Member 04** implements `ht_delete()`, `ht_size()`, `ht_clear()` in
   `management.c`/`management.h`. `ht_destroy()` remains with Member 01.
5. **Member 05** implements the CLI (`main.c`, `cli.c`, `parser.c`) with one
   `HashTable` per process. A `--json` mode emits JSON Lines responses for the
   GUI.
6. **Member 06** builds the Tkinter GUI (`app.py`, `ui.py`). It loads Member 07's
   controller at runtime (falls back to a dev-only mock).
7. **Member 07** starts one persistent C CLI process, sends JSON Lines requests
   over stdin, parses responses from stdout (`controller.py`, `protocol.py`).
8. **Member 08** writes C unit/integration/stress/benchmark tests and Python
   process-level tests against the compiled executable.

## Build Instructions

**Requirements:** GCC with C11 support, GNU Make (`mingw32-make` on Windows).

```powershell
# From the repository root:
mingw32-make -f Integration/Makefile build

# Produces: Integration/build/bin/kvstore.exe
```

The build uses `-std=c11 -Wall -Wextra -Wpedantic -Werror` and compiles cleanly
with zero warnings.

## Run Instructions

```powershell
# Run the CLI interactively
mingw32-make -f Integration/Makefile run

# Or run directly
Integration/build/bin/kvstore.exe

# JSON Lines mode (GUI protocol)
Integration/build/bin/kvstore.exe --json
```

**Example session:**
```
SET name Loay        → OK
GET name             → VALUE Loay
EXISTS name          → 1
SET name Ahmed       → OK
GET name             → VALUE Ahmed
KEYS                 → name
DUMP                 → name : Ahmed
DEL name             → DELETED
SIZE                 → 0
DUMP                 → (empty)
EXIT                 → BYE
```

`KEYS` prints every stored key, one per line, in hash-table traversal order
(bucket order, then chain order within each bucket); it prints nothing when
the table is empty. `DUMP` prints every key/value pair, one per line, with the
same ordering; it prints "The table is empty." when the table is empty.
`DEL` is an alias of `DELETE`.

## Testing Instructions

```powershell
# Full C test suite (Members 1–8)
mingw32-make -f Integration/Makefile test

# Member 1 only (lifecycle + fault injection)
mingw32-make -f Integration/Makefile member1-test

# Process-level CLI tests (Python)
python Member_08/test_cli.py Integration/build/bin/kvstore.exe

# GUI frontend tests (Python, mock backend)
python Member_06/test_ui_frontend.py

# GUI integration tests (Python, fake C process)
python Member_07/test_gui_integration.py

# Bonus: DUMP Command

The `DUMP` command is a bonus feature that displays all key-value pairs from the
hash table. See `BONUS/README.md` and `BONUS/DUMP_FEATURE.md` for details.

```powershell
# Bonus DUMP tests
python BONUS/tests/test_dump.py Integration/build/bin/kvstore.exe

# Performance benchmark (writes performance_results.csv)
python Member_08/performance_test.py Integration/build/bin/kvstore.exe
```

## GUI Instructions

Requires Python 3.10+ with Tkinter (included in standard desktop Python
installations; no pip packages needed).

```powershell
# Build the C backend first (see Build Instructions), then:
python Member_06/app.py

# Options:
python Member_06/app.py --live   # require the real C-process backend
python Member_06/app.py --mock   # force the development-only mock backend
```

The GUI launches Member 7's controller, which starts
`Integration/build/bin/kvstore.exe --json` as a persistent child process.
All data lives in the C hash table; Python never stores key-value pairs. The
GUI provides SET/GET/EXISTS/DELETE/KEYS/DUMP/SIZE/CLEAR buttons, a quick-command
bar, a latest-response panel and a session activity log.

## Limitations

- **Fixed capacity:** the hash table does not resize automatically. The
  default capacity is 16 buckets (`HT_DEFAULT_CAPACITY`); `ht_create(n)`
  accepts a custom capacity. Large datasets on a small capacity produce long
  collision chains and degrade toward O(n) per operation.
- The GUI needs a desktop display (Tkinter) and a prior `make build`.
- AddressSanitizer/Valgrind are unavailable on the MinGW toolchain; memory
  correctness is covered by deterministic fault-injection tests instead.

## Documentation

- `Member_NN/README.md` — Per-member responsibility, files, and connection notes
- `Integration/README.md` — Integrated application build/run/test instructions
- `docs/report/architecture.md` — Architecture and integration specification
- `docs/report/introduction.md` — Project introduction
- `docs/report/conclusion.md` — Conclusion and status
- `docs/report/references.md` — References
- `docs/PROJECT_REPORT.md` — Complete academic project report
- `docs/screenshots/` — Screenshots directory marker

## Repository Structure

```
Member_01/   Hash Table Core (C)
Member_02/   Hash Function (C)
Member_03/   CRUD Operations (C)
Member_04/   Delete & Memory Management (C)
Member_05/   CLI & Command Parser (C)
Member_06/   GUI Frontend (Python)
Member_07/   GUI Backend & Integration (Python + C)
Member_08/   Testing & Performance (C + Python)
Integration/ Integrated application build (Makefile)
BONUS/       Bonus DUMP command feature
docs/        Shared documentation (reports, diagrams)
```

## License

MIT License. See [LICENSE](LICENSE).

Copyright (c) 2026 Loay666.
