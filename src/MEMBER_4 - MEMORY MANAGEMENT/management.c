#include "management.h"

#include <stdlib.h>
#include <string.h>

/*
 * Member 4 - Memory management (ht_delete, ht_size, ht_clear).
 *
 * Built on Member 1's HashTable and Member 2's ht_bucket_index(). Follows
 * the memory-ownership and behavioural contract in hash_table.h exactly.
 * ht_destroy() is deliberately NOT implemented here; it is owned by Member 1.
 */

/* Returns the address of the link (&bucket or &entry->next) that points to
 * the matching entry, or the address of the NULL at the end of the chain
 * when the key is absent. Returns NULL for invalid arguments. Walks the
 * whole collision chain, not just the head. */
static Entry **find_link(HashTable *ht, const char *key)
{
    size_t index;
    Entry **link;

    if (ht == NULL || key == NULL || key[0] == '\0' || ht->buckets == NULL) {
        return NULL;
    }

    index = ht_bucket_index(ht, key);
    if (index >= ht->capacity) {
        return NULL;
    }

    link = &ht->buckets[index];
    while (*link != NULL && strcmp((*link)->key, key) != 0) {
        link = &(*link)->next;
    }
    return link;
}

/* Frees every entry in a single chain and returns the (now empty) head. */
static Entry *free_chain(Entry *head)
{
    Entry *entry = head;

    while (entry != NULL) {
        Entry *next = entry->next;

        free(entry->key);
        free(entry->value);
        free(entry);

        entry = next;
    }

    return NULL;
}

int ht_delete(HashTable *ht, const char *key)
{
    Entry **link;
    Entry *victim;

    if (ht == NULL || key == NULL || key[0] == '\0') {
        return 0;
    }

    link = find_link(ht, key);
    if (link == NULL) {
        return 0;
    }

    victim = *link;
    if (victim == NULL) {
        return 0; /* key not present */
    }

    *link = victim->next; /* unlink from the chain */

    free(victim->key);
    free(victim->value);
    free(victim);

    ht->size -= 1;
    return 1;
}

size_t ht_size(const HashTable *ht)
{
    if (ht == NULL) {
        return 0;
    }
    return ht->size;
}

void ht_clear(HashTable *ht)
{
    size_t i;

    if (ht == NULL || ht->buckets == NULL) {
        return;
    }

    for (i = 0; i < ht->capacity; ++i) {
        ht->buckets[i] = free_chain(ht->buckets[i]);
    }

    ht->size = 0;
}
