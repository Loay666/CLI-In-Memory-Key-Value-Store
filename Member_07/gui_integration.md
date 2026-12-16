# Member 7 — GUI Backend & Integration

## Scope

Member 7 owns `controller.py`, `protocol.py`, `requirements.txt`,
`test_gui_integration.py`, and this report. The Python layer is a bridge only;
it must not implement or store a second key-value table.

## Architecture

Tkinter frontend (M6) -> `KVStoreController` (M7) -> one persistent C CLI
process (M5) -> C hash-table modules (M1–M4).

The controller starts the executable once, writes requests to standard input,
reads one response per request from standard output, and keeps the process
alive until the GUI closes.

## Protocol (implemented by Member 5's `--json` mode)

The transport is UTF-8 JSON Lines: exactly one JSON object per line, terminated
by `\n`. In `--json` mode the C program prints no prompts, banners, or other
text to stdout. Diagnostics go to stderr.

Every request contains `version: 1` and `command`:

- `SET`: `{ "version": 1, "command": "SET", "key": "name", "value": "Ali" }`
- `GET`: `{ "version": 1, "command": "GET", "key": "name" }`
- `DELETE` (alias `DEL`): `{ "version": 1, "command": "DELETE", "key": "name" }`
- `EXISTS`: `{ "version": 1, "command": "EXISTS", "key": "name" }`
- `SIZE`, `CLEAR`, `KEYS`, `HELP`, `EXIT`: command only.

Every response contains `version: 1` and boolean `ok`. Successful responses
may include `message`, `value`, `exists`, `deleted`, `size`, and — for `KEYS` —
a `keys` array, e.g.
`{ "version": 1, "ok": true, "command": "KEYS", "keys": ["name", "age"], "size": 2 }`.
Failed responses contain a human-readable `error`, e.g.
`{ "version": 1, "ok": false, "error": "key not found" }`.
An empty key is invalid; an empty value is valid. The C side correctly escapes
JSON strings so quotes, backslashes, control characters and Unicode
round-trip. `EXIT` returns a success response and then terminates the process.

The executable is at `Integration/build/bin/kvstore.exe` (built by
`Integration/Makefile`) and accepts `--json`.

## Frontend usage

```python
from controller import KVStoreController

controller = KVStoreController()
try:
    controller.set("name", "Ali")
    value = controller.get("name")["value"]
    keys = controller.keys()["keys"]
finally:
    controller.close()
```

M6 should create one controller for the GUI lifetime and call `close()` from
the window-close handler, not create a new process for every button click.

## Error handling

- `ProcessError`: executable missing, child exited, or pipe failure.
- `ResponseTimeout`: no response before the configured timeout.
- `ControllerError`: malformed or incompatible protocol response.
- `CCommandError`: valid response with `ok: false`.
- `ProtocolError`: invalid local request or malformed JSON response.

## Dependencies

Only Python standard-library modules are used (`subprocess`, `threading`,
`queue`, `json`, and `unittest`). Tkinter is included with typical desktop
Python installations and is not a pip dependency.

## Tests

Run from the repository root:

```bash
python -m unittest Member_07/test_gui_integration.py -v
```

Tests use a small protocol-compatible child process to validate encoding,
parsing, persistent communication, CRUD calls, KEYS, empty values and
C-reported errors.
