# BONUS — DUMP Command Feature

## What is DUMP?

The `DUMP` command is a bonus feature added to the CLI In-Memory Key-Value Store
that displays all currently stored key-value pairs in a single operation.

Unlike `KEYS`, which lists only the keys, `DUMP` shows both the key and its
corresponding value for every entry in the hash table.

## Why was DUMP added?

The original project specification (Project 51) required `SET`, `GET`, `DEL`,
and `KEYS`. The `KEYS` command lists key names but does not show their values.
`DUMP` complements `KEYS` by providing a complete view of the store's contents
— both keys and values — in one command.

## How does DUMP differ from KEYS?

| Command | Output | Purpose |
|---------|--------|---------|
| `KEYS` | List of key names only | Quickly check which keys exist |
| `DUMP` | All key-value pairs | Full inspection of store contents |

## How does DUMP work internally?

1. **CLI (Member 05):** The parser recognizes `DUMP` (case-insensitive), and the
   executor calls `ht_keys()` (Member 03) to get all keys, then `ht_get()`
   (Member 03) to retrieve each value.
2. **Hash Table Core (Members 01–04):** The C hash table stores all data. No
   Python dictionary or secondary storage is used — C remains the single source
   of truth.
3. **JSON Lines Protocol (Member 07):** The CLI emits a JSON response with an
   `entries` array containing `{key, value}` objects.
4. **Python Controller (Member 07):** Sends the `DUMP` request to the C process
   and decodes the JSON response.
5. **Python GUI (Member 06):** Displays all key-value pairs in a readable format.

## Example Commands and Output

### Plain-text CLI mode

```
KVStore> SET name Loay
OK
KVStore> SET age 20
OK
KVStore> SET city Cairo
OK
KVStore> DUMP

=== STORE DUMP ===

name       : Loay
age        : 20
city       : Cairo

------------------
Total Entries: 3
```

### Empty store

```
KVStore> DUMP

=== STORE DUMP ===
The table is empty.

------------------
Total Entries: 0
```

### JSON Lines mode

```json
{"version":1,"ok":true,"command":"DUMP","size":3,
 "entries":[{"key":"name","value":"Loay"},
            {"key":"age","value":"20"},
            {"key":"city","value":"Cairo"}]}
```

## How to Run the Tests

From the repository root:

```powershell
# C test suite (includes DUMP tests in Member_03 and Member_08)
mingw32-make -f Integration/Makefile test

# Process-level CLI tests (includes DUMP test)
python Member_08/test_cli.py Integration/build/bin/kvstore.exe

# GUI integration tests (includes DUMP test)
python Member_07/test_gui_integration.py

# GUI frontend tests (includes DUMP UI test)
python Member_06/test_ui_frontend.py

# Bonus-specific DUMP tests
python BONUS/tests/test_dump.py Integration/build/bin/kvstore.exe
```

## Build Instructions

```powershell
mingw32-make -f Integration/Makefile build
```

This produces `Integration/build/bin/kvstore.exe`.

## Run Instructions

```powershell
# Interactive CLI
Integration/build/bin/kvstore.exe

# Non-interactive CLI
Integration/build/bin/kvstore.exe --no-prompt

# JSON Lines mode (for GUI integration)
Integration/build/bin/kvstore.exe --json
```

## GUI Instructions

```powershell
# Launch GUI with mock backend (development)
python Member_06/app.py --mock

# Launch GUI with live C backend (requires build/bin/kvstore.exe)
python Member_06/app.py --live
```

Click the **DUMP** button in the GUI to dump all key-value pairs from the real C backend.

## Member Responsibilities

| Member | Responsibility for DUMP |
|--------|------------------------|
| Member 03 | `ht_keys()` in operations.c — used to enumerate all keys |
| Member 05 | CLI parser/executor integration — parses `DUMP` command, formats output |
| Member 07 | JSON protocol + controller — `DUMP` in SUPPORTED_COMMANDS, `dump()` method |
| Member 06 | GUI — DUMP button and display |
| Member 08 | Tests — C tests in test_main.c/test_operations.c, Python tests in BONUS/tests/ |
