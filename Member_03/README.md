# Member 03 — CRUD Operations

**Language:** C  
**Role:** SET, GET, EXISTS operations

## Responsibility

Member 3 owns the CRUD operations: `ht_set()`, `ht_get()`, and `ht_exists()`.
These use `ht_bucket_index()` (Member 2) to select a bucket, then walk the
separate-chaining collision list with `strcmp()`.

## Files Included

| File | Description |
|------|-------------|
| `operations.h` | Header with include guard, includes `hash_table.h`, declares `ht_set`, `ht_get`, `ht_exists` |
| `operations.c` | CRUD implementation: insert/update, borrowed-pointer get, exists check |
| `test_operations.c` | Member 3 tests: basic set/get, update-without-duplication, empty value, multiword value, invalid arguments, single-bucket collisions |
| `operations.md` | Member 3 report: CRUD behaviour, memory ownership, test coverage |

## Important: Original Folder Contents

The original Member 3 extraction folder (`M3/`) contained only `kvstore.c` — a
**standalone duplicate program** that redefines `Entry` and `HashTable`, has its
own `main()` and CLI vocabulary (`create/read/update/delete/list`), and does
**not** implement the assigned `ht_set`/`ht_get`/`ht_exists` contract against
`hash_table.h`.

The `operations.c` and `operations.h` in this folder were **written as a
replacement implementation** based on the `hash_table.h` contract, because the
original folder did not contain the assigned contract implementation. The
original `kvstore.c` was not integrated (it would conflict with Member 1's core
and Member 5's CLI) and is kept as reference only in the extraction folder.

## How the Component Works

- `ht_set()` rejects NULL table/key/value and empty key; accepts empty value.
- On duplicate key: allocates replacement value before freeing old one, then
  updates in place (size unchanged).
- On new key: allocates key copy, value copy, and node before linking; frees all
  partial allocations on failure; increments `size` only after successful link.
- `ht_get()` returns a borrowed pointer (never allocates) or NULL.
- `ht_exists()` returns 1 if present, 0 otherwise.
- Insertion is at the head of the collision chain (O(1)).

## Memory Ownership

Follows `hash_table.h`: table owns key/value copies; `ht_set()` failure leaves
table unchanged; caller never frees `ht_get()` result.

## Dependencies

- Includes `Member_01/hash_table.h` and `Member_02/hash.h` (via `hash_table.h`).

## Connection to the Integrated Project

Member 3's `operations.c` and `operations.h` are compiled and linked into the
integrated application via `Integration/Makefile`.

## Tests

Run from `Integration/`:
```
mingw32-make test   # runs test_operations.exe
```
