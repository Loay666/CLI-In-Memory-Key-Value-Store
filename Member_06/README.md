# Member 06 — GUI Frontend

**Language:** Python  
**Role:** Tkinter desktop frontend

## Responsibility

Member 6 owns the Tkinter graphical user interface (`app.py`, `ui.py`) and its
design document (`gui_design.md`). The GUI delegates all storage operations to
Member 7's controller — it never implements its own key-value store.

## Files Included

| File | Description |
|------|-------------|
| `app.py` | GUI entry point: loads Member 7's controller (live) or `DevMockController` (mock, dev-only) |
| `ui.py` | Tkinter widgets, layout, `ControllerResponse`, `KVStoreUI`, command parsing |
| `assets/app_icon.png` | Application icon |
| `test_ui_frontend.py` | Member 6 GUI unit tests (mock backend): CRUD, empty key/value, error handling |
| `gui_design.md` | Member 6 report: UI layout, component map, contract mapping |

## How the Component Works

The GUI provides:
- Key/value input fields with SET/GET/EXISTS/DELETE/KEYS/DUMP/SIZE/CLEAR/HELP/EXIT buttons
- A quick command bar accepting CLI-style commands (e.g. `SET key value`)
- A result card showing status, message, and returned value
- A session activity log (capped at 250 rows)
- Backend status badge (mock mode vs. C core process)

## Runtime Dependencies

- Python 3 with Tkinter (standard library, no pip packages required)
- Member 7's `controller.py` for the live backend (or `DevMockController` for development)

## Connection to the Integrated Project

Member 6's `app.py` dynamically loads Member 7's `Member_07/controller.py` at
runtime. If Member 7's controller is unavailable, it falls back to
`DevMockController` (development-only). In production, the GUI sends commands
through Member 7's controller → JSON Lines → real C CLI process → hash table
core.

The implementation was **recovered verbatim** from the original Member 6 folder.

## Tests

```
python Member_06/test_ui_frontend.py
```

Result: 11/11 tests pass.

## Launch

From the repository root:
```powershell
python Member_06/app.py --mock
```
(For live backend: `python Member_06/app.py` — requires `Integration/build/bin/kvstore.exe` to be built first.)
