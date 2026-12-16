# Member 04 — Delete & Memory Management

**Language:** C  
**Role:** DELETE, SIZE, CLEAR operations

## Responsibility

Member 4 owns memory management operations: `ht_delete()`, `ht_size()`, and
`ht_clear()`. `ht_destroy()` is intentionally NOT implemented here — it is
owned by Member 1.

## Files Included

| File | Description |
|------|-------------|
| `management.h` | Header with include guard, includes `hash_table.h`, declares `ht_delete`, `ht_size`, `ht_clear` |
| `management.c` | Memory management implementation: unlink/free, size query, clear-all |
| `test_memory.c` | Member 4 tests: delete/size, invalid/missing-key deletion, clear keeping table allocated, clear-then-destroy |
| `memory_management.md` | Member 4 report: delete/size/clear behaviour, memory ownership, test coverage |

## Important: Original Folder Contents

The original Member 4 extraction folder (`M4/`) contained only a
`Delete & Memory Management.slnx` — a Visual Studio **solution pointer file**
with no actual C source code. There was no `management.c` or `management.h`.

The `management.c` and `management.h` in this folder were **written as a
replacement implementation** based on the `hash_table.h` contract, because the
original folder contained no source code for the assigned module.

## How the Component Works

- `ht_delete()` unlinks the matching node from its bucket chain, frees its key,
  value, and node, decrements `size`, and returns 1. Returns 0 for missing key
  or invalid arguments.
- `ht_size()` returns `ht->size` (0 for NULL table).
- `ht_clear()` frees every chain, sets every bucket to NULL, sets `size = 0`,
  and retains the `HashTable` and bucket array (table remains valid and
  reusable). Safe no-op for NULL.

## Memory Ownership

Follows `hash_table.h`: deleted entries release key, value, and node exactly
once; `ht_clear()` releases all entries while keeping the table allocated.

## Dependencies

- Includes `Member_01/hash_table.h` and `Member_02/hash.h` (via `hash_table.h`).

## Connection to the Integrated Project

Member 4's `management.c` and `management.h` are compiled and linked into the
integrated application via `Integration/Makefile`.

## Tests

Run from `Integration/`:
```
mingw32-make test   # runs test_memory.exe
```
