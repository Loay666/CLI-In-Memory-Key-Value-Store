#ifndef HASH_H
#define HASH_H

#include "hash_table.h"

/*
 * Member 2 - Hash Function
 *
 * ht_hash:
 *   Computes a 32-bit FNV-1a hash for a string key.
 *   Returns 0 when key is NULL.
 *
 * ht_bucket_index:
 *   Maps a key to a valid bucket in the given hash table.
 *   Returns 0 for invalid input (NULL table/key, empty key,
 *   or a table with zero capacity).
 */

unsigned long ht_hash(const char *key);
size_t ht_bucket_index(const HashTable *ht, const char *key);

#endif /* HASH_H */
