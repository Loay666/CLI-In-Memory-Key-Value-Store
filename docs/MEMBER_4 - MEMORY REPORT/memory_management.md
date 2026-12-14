# Member 4 — Memory Management Report

## Scope

Member 4 owns `ht_delete()`, `ht_size()` and `ht_clear()` implemented in
`src/MEMBER_4 - MEMORY MANAGEMENT/management.c` with header `management.h`.
The module builds on Member 1's `HashTable` and Member 2's `ht_bucket_index()`,
and follows the contract in `hash_table.h`. `ht_destroy()` is intentionally NOT
implemented here; it is owned by Member 1.

## Behaviour

- `ht_delete()` unlinks the matching node from its bucket chain, frees its key,
  value and node, decrements `size`, and returns 1. Returns 0 for a missing key
  or invalid arguments.
- `ht_size()` returns `ht->size` (0 for a NULL table).
- `ht_clear()` frees every chain, sets every bucket to NULL, sets `size = 0`,
  and retains the `HashTable` and its bucket array (the table stays valid and
  reusable). Safe no-op for NULL.

## Memory ownership

Follows `hash_table.h`: deleted entries release key, value and node exactly
once; `ht_clear()` releases all entries while keeping the table allocated.

## Tests

`tests/MEMBER_4 - MEMORY TESTS/test_memory.c` covers delete/size, invalid and
missing-key deletion, clear keeping the table allocated and reusable, and
clear-then-destroy of a populated table.
