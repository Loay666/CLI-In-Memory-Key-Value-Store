# Member 05 — CLI & Command Parser

**Language:** C  
**Role:** Command-line interface, command parsing, output

## Responsibility

Member 5 owns the CLI: `main.c`, `cli.h`, `cli.c`, `parser.h`, `parser.c`. The CLI
creates exactly one `HashTable` per process with `ht_create()` and destroys it
with `ht_destroy()` on exit. Parsing lives in `parser.c`, command dispatch and
output in `cli.c`; `main.c` only starts the loop.

## Files Included

| File | Description |
|------|-------------|
| `main.c` | CLI entry point: parses `--no-prompt` and `--json`, starts the command loop |
| `cli.h` | CLI API: `cli_execute()`, `cli_run()`, `cli_json_mode()` |
| `cli.c` | Command loop, dispatch, plain-text and JSON Lines response output |
| `parser.h` | Command types (`CommandType`) and `Command` struct; `parse_command()` |
| `parser.c` | Case-insensitive command parsing: SET, GET, DELETE/DEL, KEYS, DUMP, EXISTS, SIZE, CLEAR, HELP, EXIT |
| `test_cli.c` | Member 5 tests: parser and command-level behaviour |
| `cli.md` | Member 5 report: commands, modes, behaviour |

## Integration Modifications

The recovered Member 5 CLI originally supported only plain-text responses
(`OK`, `VALUE ...`, `DELETED`, `NOT_FOUND`, `BYE`) with a `--no-prompt` flag.

**Integration glue added:** A `--json` mode was added to `cli.c`, `cli.h`, and
`main.c`. In `--json` mode, the CLI emits JSON Lines responses matching Member 7's
protocol (`{"version":1,"ok":true,...}`), prints no prompts, and sends
diagnostics to stderr. This enables Member 7's controller to drive the real C
process for the GUI.

The plain-text `--no-prompt` mode is preserved for Member 8's process-level tests.

## Commands

`SET key value`, `GET key`, `DELETE key` (alias `DEL key`), `KEYS`,
`DUMP`, `EXISTS key`, `SIZE`, `CLEAR`, `HELP`, `EXIT`. Commands are
case-insensitive. `SET key ""` stores an empty value; empty keys are
rejected. `KEYS` lists all stored keys (nothing when the table is empty).
`DUMP` displays all key/value pairs with a separator and total count
(nothing when the table is empty).

## Memory Ownership

Follows `hash_table.h`: one `HashTable` per process, destroyed on exit; all
CRUD operations delegate to Members 1–4.

## Dependencies

- Includes `Member_01/hash_table.h` and `Member_02/hash.h` (via operation headers).

## Connection to the Integrated Project

Member 5's CLI is compiled and linked into `build/bin/kvstore.exe` via
`Integration/Makefile`. Member 7's controller launches this executable with
`--json` to drive the GUI.

## Tests

Run from `Integration/`:
```
mingw32-make test   # runs test_cli.exe
```
Process-level tests (Python):
```
python Member_08/test_cli.py Integration/build/bin/kvstore.exe
```
