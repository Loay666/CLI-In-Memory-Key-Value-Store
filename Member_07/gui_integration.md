# Member 7 — GUI Backend & Integration

## Scope

Member 7 owns `controller.py`, `protocol.py`, `requirements.txt`,
`test_gui_integration.py`, and this report. The Python layer is a bridge only;
it must not implement or store a second key-value table.

## Architecture

Tkinter frontend (M6) -> `KVController` (M7) -> one persistent C CLI process
(M5) -> C hash-table modules (M1–M4).

The controller starts the executable once, writes requests to standard input,
reads one response per request from standard output, and keeps the process
alive until the GUI closes.

## Proposed protocol — agreement with Member 5 required

The README says the exact request/response encoding must be agreed by M5 and
M7. This implementation proposes UTF-8 JSON Lines: exactly one JSON object per
line, terminated by `\n`. In `--json` mode the C program must not print prompts,
banners, debug messages, or other text to stdout. Diagnostics go to stderr.

Every request contains `version: 1` and `command`:

- `SET`: `{ "version": 1, "command": "SET", "key": "name", "value": "Ali" }`
- `GET`: `{ "version": 1, "command": "GET", "key": "name" }`
- `DELETE`: `{ "version": 1, "command": "DELETE", "key": "name" }`
- `EXISTS`: `{ "version": 1, "command": "EXISTS", "key": "name" }`
- `SIZE`, `CLEAR`, `HELP`, `EXIT`: command only.

Every response contains `version: 1` and boolean `ok`. Successful responses
may include `message`, `value`, `exists`, or `size`. Failed responses contain a
human-readable `error`, e.g. `{ "version": 1, "ok": false, "error": "key not found" }`.
An empty key is invalid; an empty value is valid. The C side must correctly
escape JSON strings so quotes, backslashes, control characters and Unicode
round-trip. `EXIT` returns a success response and then terminates the process.

The executable is expected at `build/bin/kvstore` (Windows:
`build/bin/kvstore.exe`) and must accept `--json`. Confirm this contract with M5
before final integration; the C CLI files are currently unimplemented.

## Frontend usage

```python
from controller import KVController

controller = KVController()
try:
    controller.set("name", "Ali")
    value = controller.get("name")["value"]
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
python -m unittest discover -s "tests/MEMBER_7 - GUI INTEGRATION TESTS" -v
```

Tests use a small protocol-compatible child process to validate encoding,
parsing, persistent communication, CRUD calls, empty values and C-reported
errors. They do not claim real C integration; that requires M5 to implement
and agree to this protocol.
