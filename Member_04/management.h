#ifndef MANAGEMENT_H
#define MANAGEMENT_H

#include "hash_table.h"

/*
 * Member 4 - Memory management
 *
 * ht_delete: remove a key and release its key, value and Entry node.
 * ht_size:   return the number of stored entries.
 * ht_clear:  remove all entries while keeping the table and bucket array.
 *
 * Entry and HashTable are defined only in Member 1's hash_table.h; this
 * header does not redefine them. ht_destroy() is intentionally NOT declared
 * here; it is owned by Member 1.
 */

int ht_delete(HashTable *ht, const char *key);
size_t ht_size(const HashTable *ht);
void ht_clear(HashTable *ht);

#endif /* MANAGEMENT_H */
