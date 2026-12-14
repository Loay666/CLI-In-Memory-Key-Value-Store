# Member 2 — Hash Function Report

## Chosen algorithm: FNV-1a (32-bit)

This module uses the 32-bit FNV-1a string hash algorithm.

For each byte in the key, FNV-1a:
1. XORs the byte with the current hash value.
2. Multiplies the result by the FNV prime.

The implementation uses:
- Offset basis: `2166136261`
- FNV prime: `16777619`
- 32-bit mask: `0xFFFFFFFF`

The byte is read as `unsigned char`, so characters with the high bit set are
handled consistently and do not become negative values.

## Bucket mapping

`ht_bucket_index()` maps a hash to the table's bucket array using:

`ht_hash(key) % ht->capacity`

Therefore, for valid input and a non-zero capacity, the returned index is
always smaller than `ht->capacity`.

## Defensive behaviour

- `ht_hash(NULL)` returns `0`.
- `ht_bucket_index()` returns `0` for a NULL table, NULL key, empty key,
  or zero-capacity table.
- The module does not allocate or free memory.
- `Entry` and `HashTable` are defined only in Member 1's `hash_table.h`.

## Collision handling

This module calculates the bucket index only. The project uses separate
chaining, so Member 3's insertion and search operations traverse the linked
list at the selected bucket when multiple keys map to the same index.

## Testing

`test_hash.c` checks standard FNV-1a test vectors, NULL handling, deterministic
bucket mapping, and invalid table/key/capacity inputs.
