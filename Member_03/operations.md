# Member 3 — Operations Report

## Scope

Member 3 owns the CRUD operations `ht_set()`, `ht_get()`, `ht_exists()` and
`ht_keys()` implemented in `Member_03/operations.c` with header
`operations.h`. The module builds on Member 1's `HashTable` and Member 2's
`ht_bucket_index()`, and follows the contract in `hash_table.h`.

## Behaviour

- `ht_set()` rejects NULL table/key/value and the empty key; accepts the empty
  value. On a duplicate key it allocates the replacement value before freeing
  the old one, then updates in place (size unchanged). On a new key it
  allocates key copy, value copy and node before linking, freeing all partial
  allocations on failure, and increments `size` only after a successful link.
- `ht_get()` returns a borrowed pointer to the stored value (never allocates)
  or NULL when missing/invalid.
- `ht_exists()` returns 1 if present, 0 otherwise.
- `ht_keys()` collects every stored key into a caller-owned, NULL-terminated
  array of string copies (in bucket order, then chain order). It returns the
  key count, or 0 for an empty table or invalid arguments; the caller frees
  the array and each string. Allocation failure frees all partial results and
  leaves the table unchanged.
- All operations select the bucket via `ht_bucket_index()` and walk the
  separate-chaining collision list with `strcmp()`; new entries are inserted
  at the head of the chain (O(1)).

## Memory ownership

Follows `hash_table.h`: the table owns key/value copies; callers never free
`ht_get()` results; a failed `ht_set()` leaves the table unchanged.

## Tests

`Member_03/test_operations.c` covers basic set/get,
update-without-duplication, empty value, multiword value, invalid arguments,
single-bucket collisions, and `ht_keys()` (empty table, multiple keys,
deletion, clear).
