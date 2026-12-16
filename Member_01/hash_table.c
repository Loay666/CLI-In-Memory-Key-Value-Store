/**
 * @file hash_table.c
 * @brief HashTable lifecycle implementation (Member 1).
 *
 * Member 1 owns ONLY:
 *   - ht_create()
 *   - ht_destroy()
 *
 * The hash function (Member 2), CRUD operations (Member 3) and management
 * operations (Member 4) are intentionally NOT implemented here. They are
 * compiled from their own translation units and linked against this core.
 */

#include "hash_table.h"

#include <stdint.h>
#include <stdlib.h>

/**
 * @brief Free a singly linked list of entries.
 *
 * Releases the owned key and value of every node, then the node itself.
 * Iterative by design so very long collision chains cannot exhaust the stack.
 */
static void free_entry_list(Entry *entry)
{
    while (entry != NULL) {
        Entry *next = entry->next;

        free(entry->key);
        free(entry->value);
        free(entry);

        entry = next;
    }
}

HashTable *ht_create(size_t capacity)
{
    HashTable *ht;

    if (capacity == 0) {
        capacity = HT_DEFAULT_CAPACITY;
    }

    /*
     * calloc() is required to fail on overflowing multiplication in conforming
     * implementations, but an explicit check documents the limit and makes the
     * contract independent of the C library.
     */
    if (capacity > SIZE_MAX / sizeof(Entry *)) {
        return NULL;
    }

    ht = (HashTable *)malloc(sizeof(*ht));
    if (ht == NULL) {
        return NULL;
    }

    ht->buckets = (Entry **)calloc(capacity, sizeof(*ht->buckets));
    if (ht->buckets == NULL) {
        free(ht);
        return NULL;
    }

    ht->capacity = capacity;
    ht->size = 0;

    return ht;
}

void ht_destroy(HashTable *ht)
{
    size_t i;

    if (ht == NULL) {
        return;
    }

    if (ht->buckets != NULL) {
        for (i = 0; i < ht->capacity; ++i) {
            free_entry_list(ht->buckets[i]);
        }
    }

    free(ht->buckets);
    free(ht);
}
