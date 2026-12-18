# DUMP Feature — Technical Implementation

## Overview

The `DUMP` command is a bonus feature that displays all currently stored
key-value pairs from the C hash table in a single operation. It complements the
existing `KEYS` command (which lists only key names) by also showing each key's
associated value.

## Implementation Path

The feature is implemented end-to-end through the existing architecture:

```
Python GUI (Member 06)
    |
    v
Python Controller (Member 07)
    |
    v
JSON Lines Protocol
    |
    v
C CLI Backend (Member 05)
    |
    v
C Operations (Member 03)
    |
    v
Hash Table Core (Members 01–02)
```

## C Implementation (Member 03 + Member 05)

### hash_table.h (Member 01)

No changes required — `ht_keys()` and `ht_get()` already exist as public API.

### operations.c / operations.h (Member 03)

`ht_keys()` was previously added for the `KEYS` command. `DUMP` reuses
`ht_keys()` to get all keys, then calls `ht_get()` for each key's value.

Memory ownership follows the existing contract:
- `ht_keys()` returns caller-owned key strings (must be freed by caller)
- `ht_get()` returns borrowed pointers (must NOT be freed)
- The caller frees the keys array and each key string after use

### cli.c / cli.h / parser.h / parser.c (Member 05)

**parser.h:** Added `CMD_DUMP` to the `CommandType` enum.

**parser.c:** Added `DUMP` case-insensitive recognition. `DUMP` takes no
arguments — extra arguments result in `CMD_INVALID`.

**cli.c:**
- Plain-text mode: Prints `=== STORE DUMP ===`, then each `key : value` pair,
  followed by a separator line and total entry count. Empty tables show
  "The table is empty."
- JSON mode: `json_response_dump()` emits `{"version":1,"ok":true,
  "command":"DUMP","size":N,"entries":[{"key":...,"value":...},...]}`
- `print_help()` and `help_text()` updated to include `DUMP`

## Python Protocol (Member 07)

### protocol.py

Added `"DUMP"` to `SUPPORTED_COMMANDS`. No changes to `encode_request()` or
`decode_response()` needed — `DUMP` takes no parameters and the response
structure is handled by `decode_response()`'s generic validation.

## Python Controller (Member 07)

### controller.py

Added `dump()` method:
```python
def dump(self) -> dict[str, Any]:
    return self.request("DUMP")
```

This sends the `DUMP` request to the C process via the existing JSON Lines
transport and returns the decoded response dict.

## Python GUI (Member 06)

### app.py

Added `dump()` to `DevMockController` and `Member7ControllerAdapter`.

### ui.py

- Added `dump` to the `StoreController` Protocol
- Added `entries: Optional[dict[str, str]]` to `ControllerResponse`
- Added `DUMP` button to the operations card
- Added `handle_dump()` method
- Added `"DUMP"` to `parse_cli_command()` zero-arg commands
- Added `DUMP` to `handle_quick_command()`
- Updated help text

## Memory Management

- `ht_keys()` allocates key strings and the array; caller frees both
- `ht_get()` returns borrowed pointers; caller must NOT free them
- All allocated memory is freed after use in both CLI and controller paths
- Allocation failures are handled gracefully (returns error response)

## Testing

### C Tests
- `Member_03/test_operations.c`: `test_keys()` — verifies `ht_keys()` with
  empty table, multiple keys, deletion, and clear
- `Member_08/test_main.c`: `test_keys()` — verifies `ht_keys()` through the
  public API

### CLI Tests
- `Member_05/test_cli.c`: `test_keys()` — verifies CLI-level `KEYS` command
- `Member_08/test_cli.py`: `test_keys()` — process-level `KEYS` test

### GUI Tests
- `Member_06/test_ui_frontend.py`: `test_keys_ui()` — verifies GUI `KEYS` button
- `Member_07/test_gui_integration.py`: `test_keys()` — controller-level `KEYS`

### Bonus Tests
- `BONUS/tests/test_dump.py` — comprehensive DUMP tests at CLI level

## Limitations

- The hash table has fixed capacity (no automatic resizing), per the Member 01
  contract. Very large datasets on a small capacity degrade to O(n) per
  operation on collision chains.
- `DUMP` output order follows hash-table bucket-and-chain traversal order, not
  alphabetical or insertion order.
- AddressSanitizer is not available on the MinGW 6.3.0 toolchain; deterministic
  fault injection is used instead for memory safety verification.