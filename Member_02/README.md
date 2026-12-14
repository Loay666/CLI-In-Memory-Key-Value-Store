# Member 02 — Hash Function & Collision Resolution

**Language:** C  
**Role:** Hash function and bucket mapping

## Responsibility

Member 2 owns the hash function (`ht_hash`) and the bucket index mapping
(`ht_bucket_index`). The implementation uses **FNV-1a (32-bit)** with the standard
offset basis and prime, masked to 32 bits. Bucket index is computed as
`ht_hash(key) % ht->capacity`, guaranteed to be in `[0, capacity)`.

## Files Included

| File | Description |
|------|-------------|
| `hash.h` | Header with include guard, includes `hash_table.h`, declares `ht_hash` and `ht_bucket_index` |
| `hash.c` | FNV-1a hash implementation and bucket index mapping |
| `test_hash.c` | Member 2 tests: FNV-1a test vectors, NULL handling, deterministic bucket mapping, invalid inputs |
| `hashing.md` | Member 2 report: algorithm choice, bucket mapping, defensive behaviour, collision handling notes |

## How the Component Works

- `ht_hash(NULL)` returns `0` (defensive fallback).
- For non-NULL keys, FNV-1a XORs each byte with the current hash, then multiplies
  by the FNV prime, masking to 32 bits.
- `ht_bucket_index()` returns `0` for NULL table, NULL key, empty key, or
  zero-capacity table. Otherwise returns `ht_hash(key) % ht->capacity`.
- Collision resolution is handled by Member 3's separate-chaining linked list;
  Member 2 only computes the bucket index.

## Memory Ownership

No memory allocation. No ownership concerns.

## Dependencies

- Includes `Member_01/hash_table.h` for the `HashTable` type.

## Connection to the Integrated Project

Member 2's `hash.c` and `hash.h` are compiled and linked into the integrated
application via `Integration/Makefile`. The implementation was **recovered
verbatim** from the original Member 2 folder.

## Tests

Run from `Integration/`:
```
mingw32-make test   # runs test_hash.exe
```
