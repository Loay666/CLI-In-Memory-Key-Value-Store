#ifndef OPERATIONS_H
#define OPERATIONS_H

#include "hash_table.h"

/*
 * Member 3 - CRUD operations
 *
 * ht_set:    insert a new entry or update the value of an existing key.
 * ht_get:    look up a key and return a borrowed pointer to its value.
 * ht_exists: test whether a key is present.
 *
 * All three use ht_bucket_index() (Member 2) to select the bucket and walk
 * the separate-chaining collision list with strcmp(). Entry and HashTable
 * are defined only in Member 1's hash_table.h; this header does not
 * redefine them.
 */

int ht_set(HashTable *ht, const char *key, const char *value);
const char *ht_get(const HashTable *ht, const char *key);
int ht_exists(const HashTable *ht, const char *key);

#endif /* OPERATIONS_H */
