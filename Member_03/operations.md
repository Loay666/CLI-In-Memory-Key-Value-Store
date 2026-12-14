# Member 3 — Operations Report

## Scope

Member 3 owns the CRUD operations `ht_set()`, `ht_get()` and `ht_exists()`
implemented in `src/MEMBER_3 - CRUD OPERATIONS/operations.c` with header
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
- All operations select the bucket via `ht_bucket_index()` and walk the
  separate-chaining collision list with `strcmp()`; new entries are appended
  to the end of the chain.

## Memory ownership

Follows `hash_table.h`: the table owns key/value copies; callers never free
`ht_get()` results; a failed `ht_set()` leaves the table unchanged.

## Tests

`tests/MEMBER_3 - OPERATIONS TESTS/test_operations.c` covers basic set/get,
update-without-duplication, empty value, multiword value, invalid arguments,
and single-bucket collisions.
