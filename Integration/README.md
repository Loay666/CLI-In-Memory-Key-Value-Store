# Integration — Integrated Application

This folder contains the **integrated application**: the Makefile that builds
all eight members' contributions into one coherent, runnable program
(`build/bin/kvstore.exe`).

## Structure

```
Integration/
  Makefile          # Builds kvstore.exe from Member_01..Member_05 sources
  build/            # Generated objects and binaries (gitignored)
    obj/            # Object files (*.o)
    bin/            # Executables (kvstore.exe, test_*.exe)
```

## Build Instructions

From the repository root, run:

```powershell
# Full application (builds kvstore.exe)
mingw32-make -f Integration/Makefile build

# Or, from inside Integration/:
cd Integration
mingw32-make build
```

The build uses `-std=c11 -Wall -Wextra -Wpedantic -Werror` and produces
`build/bin/kvstore.exe`.

## Run Instructions

```powershell
# Run the CLI interactively
mingw32-make -f Integration/Makefile run

# Or run the executable directly
Integration/build/bin/kvstore.exe

# JSON Lines mode (for GUI integration)
Integration/build/bin/kvstore.exe --json
```

## Testing Instructions

```powershell
# Full C test suite (Members 1–8)
mingw32-make -f Integration/Makefile test

# Member 1 only (lifecycle + fault injection)
mingw32-make -f Integration/Makefile member1-test

# Process-level CLI tests (Python)
python Member_08/test_cli.py Integration/build/bin/kvstore.exe

# GUI frontend tests (Python)
python Member_06/test_ui_frontend.py

# GUI integration tests (Python)
python Member_07/test_gui_integration.py
```

## Component Relationships

| Component | Location | Role |
|-----------|----------|------|
| Member 01 | `Member_01/` | Hash table core (`hash_table.h`, `hash_table.c`) |
| Member 02 | `Member_02/` | Hash function (`hash.c`, `hash.h`) |
| Member 03 | `Member_03/` | CRUD operations (`operations.c`, `operations.h`) |
| Member 04 | `Member_04/` | Memory management (`management.c`, `management.h`) |
| Member 05 | `Member_05/` | CLI & parser (`main.c`, `cli.c`, `parser.c`, etc.) |
| Member 06 | `Member_06/` | GUI frontend (`app.py`, `ui.py`) |
| Member 07 | `Member_07/` | GUI backend & controller (`controller.py`, `protocol.py`) |
| Member 08 | `Member_08/` | Tests & performance (`test_*.c`, `test_cli.py`, etc.) |
| Integration | `Integration/` | Makefile + built executable |

## Shared Components

- `docs/report/` — Shared architecture, introduction, conclusion, references (Member 1 base report)
- `docs/screenshots/` — Screenshots directory marker
- `LICENSE` — MIT License
- `.gitignore` — Build artifacts, Python cache, OS metadata

## Build Artifacts

All generated files (`.o`, `.exe`, `.d`) are written to `Integration/build/`
and are **gitignored**. They are not committed to the repository.
