# Member 07 — GUI Backend & Integration

**Languages:** Python + C  
**Role:** Persistent C-process controller, JSON Lines protocol

## Responsibility

Member 7 owns the bridge between the Tkinter GUI (Member 6) and the compiled C
CLI (Member 5): `controller.py`, `protocol.py`, `requirements.txt`. The
controller starts one persistent C CLI process, sends JSON Lines requests over
stdin, and parses JSON Lines responses from stdout.

## Files Included

| File | Description |
|------|-------------|
| `controller.py` | `KVStoreController`: starts C process, sends requests, handles timeouts/errors/process exit |
| `protocol.py` | JSON Lines request encoder and response decoder (`encode_request`, `decode_response`) |
| `requirements.txt` | Python dependencies (standard library only; Tkinter is not a pip dependency) |
| `test_gui_integration.py` | Member 7 integration tests: protocol encoding/decoding, CRUD via fake CLI, error handling |
| `gui_integration.md` | Member 7 report: architecture, protocol specification, error handling |

## Interface Compatibility Adjustment

The recovered Member 7 controller originally exposed the class `KVController`.
Member 6's frontend (`Member_06/app.py`) expects the class to be named
`KVStoreController` (with `StoreController` and `Controller` as aliases, per
the documented contract in `hash_table.h`/architecture docs).

**Adjustment made:** The primary class was renamed to `KVStoreController`, with
`StoreController = KVStoreController`, `Controller = KVStoreController`, and
`KVController = KVStoreController` exported as aliases for backward
compatibility. The behaviour of the controller is unchanged.

## Protocol

UTF-8 JSON Lines: exactly one JSON object per line, terminated by `\n`.
Requests contain `version: 1` and `command` (SET/GET/DELETE/DEL/KEYS/DUMP/EXISTS/SIZE/CLEAR/HELP/EXIT).
Responses contain `version: 1` and boolean `ok`, plus optional `message`,
`value`, `exists`, `deleted`, `size`, `keys`, `entries`, or `error`.

## Connection to the Integrated Project

Member 7's `controller.py` launches `Integration/build/bin/kvstore.exe --json`
as a persistent child process. Member 6's GUI loads this controller at runtime.

## Runtime Dependencies

- Python 3 (standard library: `subprocess`, `threading`, `queue`, `json`)
- Tkinter (standard library, for the GUI)
- `Integration/build/bin/kvstore.exe` (built via `mingw32-make build`)

## Tests

```
python Member_07/test_gui_integration.py
```

Result: 6/6 tests pass.

## End-to-End

The full chain GUI → Member 7 controller → JSON Lines → C CLI → hash table
core was verified with 12/12 CRUD checks passing.
