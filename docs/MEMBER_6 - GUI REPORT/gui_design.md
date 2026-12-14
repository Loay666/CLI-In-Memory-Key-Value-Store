# Member 6 — GUI Frontend Design Report

## 1. Overview and Role in the System

Member 6 owns the **Tkinter desktop frontend** for the **CLI In-Memory Key-Value Store**. Per `docs/report/architecture.md`, the GUI sits at the top layer of the five-layer architecture and delegates all storage operations to Member 7's backend controller, which drives the compiled C core process (`kvstore.exe`):

```text
Member 6 (app.py, ui.py, assets/)
   │  StoreController Python calls
   ▼
Member 7 (controller.py, protocol.py)
   │  stdin / stdout line protocol
   ▼
Member 5 (C CLI) ──► Members 1–4 (C HashTable Core)
```

### Architectural Rules Honored
- **Zero Python hash table in production:** `ui.py` has no key-value dictionary of its own. All state resides behind `StoreController`.
- **Development-only mock isolation:** `DevMockController` lives in `app.py` purely so Member 6 can build and verify the UI while Member 7's `controller.py` is empty (0 bytes). Once Member 7 implements `controller.py`, `app.py` automatically loads it (and `--live` enforces it).
- **No C API changes:** No files under `src/` or `tests/` are modified, and the GUI never assumes undocumented operations like `LIST` or `KEYS`.
- **Standard library only:** Uses Python 3 `tkinter` and `ttk` (`clam` theme) with zero third-party `pip` dependencies.

---

## 2. Visual Layout and Components (`ui.py`)

```text
+-----------------------------------------------------------------------+
| In-Memory Key-Value Store                                 [Entries: N]|
+-----------------------------------------------------------------------+
| Store Operations                                                      |
| Key (non-empty): [________________]  Value (empty allowed): [_______] |
| [SET] [GET] [EXISTS] [DELETE] [SIZE] [CLEAR]            [HELP] [EXIT] |
| Quick Command:   [____________________________________] [Run Command] |
+-----------------------------------------------------------------------+
| Latest Response                                          [Copy Value] |
| [STATUS PILL]  Human-readable outcome message                         |
| Value:         [ returned value / "" (empty string) / NULL ]          |
+-----------------------------------------------------------------------+
| Session Activity Log (double-click a row to reuse key)  [Clear UI Log]|
| Time     | Command | Key       | Status    | Details                  |
| 14:42:01 | GET     | user      | FOUND     | value=alice              |
+-----------------------------------------------------------------------+
```

### Key UI Components
1. **Header Bar:** Displays the application title and live `Entries: N` badge refreshed via `controller.size()`.
2. **Store Operations Card:**
   - **Key & Value inputs** with keyboard shortcuts (`Enter` in Key triggers `GET`, `Enter` in Value triggers `SET`).
   - **Action buttons** for every operation in the C contract: `SET`, `GET`, `EXISTS`, `DELETE`, `SIZE`, `CLEAR` (protected by confirmation prompt), `HELP` (`F1`), and `EXIT`.
   - **Quick Command Bar:** Accepts CLI-style single-line commands (`SET key value`, `SET key ""`, `GET key`, `EXISTS key`, `DELETE key`, `SIZE`, `CLEAR`, `HELP`, `EXIT`) and parses them via `parse_cli_command()`.
3. **Latest Response Card:** Separates status (`STORED`, `FOUND`, `NOT FOUND`, `EXISTS (1)`, `ABSENT (0)`, `DELETED`, `ERROR`, `BACKEND ERROR`), message, and returned value, plus a **Copy Value** button.
4. **Session Activity Log (`ttk.Treeview`):** Records commands executed during the GUI session (capped at 250 rows). Double-clicking any entry copies its key back into the `Key` field. `Clear UI Log` (`Ctrl+L`) clears only the visual history table, never the C hash table.
5. **Custom Icon Asset (`assets/app_icon.png`):** 64×64 PNG emblem loaded via `tk.PhotoImage` (with safe fallback if unavailable).

---

## 3. Mapping to the `hash_table.h` Behavioural Contract

| Contract Rule (`hash_table.h`) | Member 6 Frontend Behaviour |
|---|---|
| Empty key `""` is **invalid** | Rejected immediately by `_validate_key()` for `SET`/`GET`/`EXISTS`/`DELETE` with `INVALID KEY` status; never sent as a valid empty key. |
| Empty value `""` is **valid** | Accepted by both the Value entry and `SET key ""` / `SET key` in Quick Command; displayed distinctly as `"" (empty string)`. |
| Missing key returns `NULL` | Displayed clearly as `NOT FOUND` with `NULL (key not found)`, distinct from a stored empty value `""`. |
| Duplicate key updates existing entry | `SET` updates the value and updates `Entries: N` from the controller response without inflating size. |
| `ht_clear()` keeps table allocated | `CLEAR` prompts for confirmation, invokes `controller.clear()`, and resets `Entries: 0`. |
| No `LIST` / `KEYS` function in API | The UI maintains a **Session Activity Log** of operations rather than pretending to enumerate the C hash table. |

---

## 4. Member 6 ↔ Member 7 Controller Interface

Member 6 expects Member 7's `gui/MEMBER_7 - GUI BACKEND & INTEGRATION/controller.py` to expose `KVStoreController` (or `StoreController` / `Controller`) implementing:

```python
set(key: str, value: str) -> ControllerResponse | dict
get(key: str) -> ControllerResponse | dict
exists(key: str) -> ControllerResponse | dict
delete(key: str) -> ControllerResponse | dict
size() -> ControllerResponse | dict
clear() -> ControllerResponse | dict
is_connected() -> bool
close() -> None
```

`Member7ControllerAdapter` in `app.py` normalizes either `ControllerResponse` instances or plain dictionaries (`ok`/`success`, `command`, `message`, `value`, `exists`, `deleted`, `size`, `raw`).

---

## 5. Error Handling and Lifecycle

- Every backend call goes through `_execute_backend()`, catching exceptions (such as subprocess crash, broken pipe, timeout, or malformed protocol response), flipping the header badge to red (`Backend: Disconnected`), and logging `BACKEND ERR` without crashing the Tkinter event loop.
- Window close (`WM_DELETE_WINDOW`) and the `EXIT` button invoke `handle_exit()`, which calls `controller.close()` once before destroying the Tk root window.

---

## 6. Verification and Integration Mapping

### Verification
- `python -m py_compile member6/app.py member6/ui.py member6/test_ui_frontend.py`
- `python -m unittest discover -s member6 -p "test_*.py" -v`

### Official Repository Path Mapping (for Team Integration)

When merging Member 6's files from `member6/` into the main repository tree:

| Staging File (`member6/`) | Official Repository Destination |
|---|---|
| `member6/app.py` | `gui/MEMBER_6 - GUI FRONTEND/app.py` |
| `member6/ui.py` | `gui/MEMBER_6 - GUI FRONTEND/ui.py` |
| `member6/assets/app_icon.png` | `gui/MEMBER_6 - GUI FRONTEND/assets/app_icon.png` |
| `member6/gui_design.md` | `docs/MEMBER_6 - GUI REPORT/gui_design.md` |
