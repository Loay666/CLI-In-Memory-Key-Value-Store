# Member 8 — Testing & Performance

> **Note:** This is Member 8's original testing-package README, kept as
> delivered. The project is now fully integrated — see `README.md` (root),
> `Member_08/README.md` and `Member_08/testing.md` for the current build,
> test and benchmark instructions.

This package is prepared for the supplied **CLI In-Memory Key-Value Store**.

## What was matched to the supplied project

The C CLI in `Member_05` uses these commands:

- `SET key value`
- `GET key`
- `DELETE key` (alias `DEL key`)
- `KEYS`
- `EXISTS key`
- `SIZE`
- `CLEAR`
- `HELP`
- `EXIT`

The CLI prints `OK`, `VALUE <value>`, `DELETED`, `NOT_FOUND`, `1`/`0`, or a size number as appropriate. Values may contain spaces; use `SET key ""` for an empty value.

## Files

- `test_cli.py` — automated black-box functional tests against the compiled C CLI.
- `benchmark_cli.c` — in-process C benchmark for SET/GET/EXISTS/DELETE through the CLI command handler.
- `performance_test.py` — benchmarks SET, GET, EXISTS, DELETE, and CLEAR with increasing data sizes; writes CSV results.
- `test_cases.md` — manual test cases and expected results.
- `performance_report_template.md` — report template for measured results.

## Integration issues noticed in the supplied ZIP

1. The Member 7 Python controller launches the C executable with `--json` and expects JSON Lines responses. The supplied Member 5 `main.c` only recognizes `--no-prompt`, and its `cli.c` emits plain-text responses. The GUI-to-C integration therefore needs a matching JSON mode/protocol implementation before GUI integration tests can pass.
2. A separate root-level `kvstore.c` is also present. It implements an older command vocabulary (`create/read/update/delete`) and is not the same CLI as Member 5's `SET/GET/DELETE/EXISTS/SIZE/CLEAR` interface. The Member 8 tests in this folder intentionally target the newer Member 5 CLI, which is also the interface described by Member 7's controller API.

## Build status / important project limitation

The supplied ZIP does **not** contain the core files included by the CLI, such as `hash_table.h`, `operations.h`, `management.h`, and their implementation `.c` files. The supplied `cli.c` includes these modules, and `main.c` depends on them, so a complete executable cannot be built from this ZIP alone.

Ask the team to add the missing core hash-table files to the project. Once present, build from the project root (adjust filenames if the team uses different names):

```bash
gcc -std=c99 -Wall -Wextra -pedantic \
  "Member_05/main.c" \
  "Member_05/cli.c" \
  "Member_05/parser.c" \
  hash.c operations.c management.c -o kvstore
```

This command is a starting point; the actual core source filenames must match the files supplied by Members 1–4. On Windows, use `-o kvstore.exe`.

## Build the C benchmark

After the missing core files from Members 1–4 are added, compile the benchmark with the same core modules and Member 5 CLI/parser sources. Example (replace core filenames if needed):

```bash
gcc -std=c99 -Wall -Wextra -pedantic \
  "benchmark_cli.c" \
  "../Member_05/cli.c" \
  "../Member_05/parser.c" \
  hash.c operations.c management.c -o benchmark_cli
```

Run it with an optional number of keys:

```bash
./benchmark_cli 10000
```

The C benchmark uses `clock()` to measure CPU time spent in the command handler. The Python benchmark measures end-to-end process time and writes a CSV file.

## Run the tests

From this folder, after building the executable:

Windows:
```powershell
python test_cli.py ..\kvstore.exe
python performance_test.py ..\kvstore.exe
```

Linux/macOS:
```bash
python3 test_cli.py ../kvstore
python3 performance_test.py ../kvstore
```

The scripts launch the executable with `--no-prompt`, which is supported by the supplied Member 5 `main.c`.

The tests are intentionally not marked as passed until they are run against the complete, compiled team project.
