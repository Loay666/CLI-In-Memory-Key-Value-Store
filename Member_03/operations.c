#include "operations.h"

#include <stdlib.h>
#include <string.h>

/*
 * Member 3 - CRUD operations (ht_set, ht_get, ht_exists).
 *
 * Built on Member 1's HashTable and Member 2's ht_bucket_index(). Follows
 * the memory-ownership and behavioural contract in hash_table.h exactly.
 */

/* Returns the address of the link (&bucket or &entry->next) that points to
 * the matching entry, or the address of the NULL at the end of the chain
 * (the insertion point) when the key is absent. Returns NULL for invalid
 * arguments. Walks the whole collision chain, not just the head. */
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

int ht_set(HashTable *ht, const char *key, const char *value)
{
    Entry **link;
    Entry *existing;
    char *key_copy = NULL;
    char *value_copy = NULL;
    Entry *node = NULL;

    if (ht == NULL || key == NULL || value == NULL || key[0] == '\0') {
        return 0;
    }

    link = find_link(ht, key);
    if (link == NULL) {
        return 0;
    }

    existing = *link;

    if (existing != NULL) {
        /* Update: allocate the replacement value before freeing the old one,
         * so a failure leaves the table unchanged. */
        value_copy = (char *)malloc(strlen(value) + 1);
        if (value_copy == NULL) {
            return 0;
        }
        strcpy(value_copy, value);

        free(existing->value);
        existing->value = value_copy;
        return 1;
    }

    /* Insert: allocate everything before linking, so a failure leaves the
     * table unchanged. */
    key_copy = (char *)malloc(strlen(key) + 1);
    if (key_copy == NULL) {
        return 0;
    }
    strcpy(key_copy, key);

    value_copy = (char *)malloc(strlen(value) + 1);
    if (value_copy == NULL) {
        free(key_copy);
        return 0;
    }
    strcpy(value_copy, value);

    node = (Entry *)malloc(sizeof(*node));
    if (node == NULL) {
        free(key_copy);
        free(value_copy);
        return 0;
    }

    node->key = key_copy;
    node->value = value_copy;
    node->next = *link; /* insert at head of the chain (O(1)) */
    *link = node;
    ht->size += 1;
    return 1;
}

const char *ht_get(const HashTable *ht, const char *key)
{
    Entry **link;
    Entry *entry;

    if (ht == NULL || key == NULL || key[0] == '\0' || ht->buckets == NULL) {
        return NULL;
    }

    link = find_link((HashTable *)ht, key);
    if (link == NULL) {
        return NULL;
    }

    entry = *link;
    return (entry != NULL) ? entry->value : NULL;
}

int ht_exists(const HashTable *ht, const char *key)
{
    Entry **link;
    Entry *entry;

    if (ht == NULL || key == NULL || key[0] == '\0' || ht->buckets == NULL) {
        return 0;
    }

    link = find_link((HashTable *)ht, key);
    if (link == NULL) {
        return 0;
    }

    entry = *link;
    return (entry != NULL) ? 1 : 0;
}

int ht_keys(HashTable *ht, char ***out_keys)
{
    size_t count = 0;
    size_t i;
    size_t j = 0;
    char **keys = NULL;

    if (ht == NULL || ht->buckets == NULL || out_keys == NULL) {
        return 0;
    }

    *out_keys = NULL;

    /* Count keys first. */
    for (i = 0; i < ht->capacity; ++i) {
        Entry *e;
        for (e = ht->buckets[i]; e != NULL; e = e->next) {
            ++count;
        }
    }

    if (count == 0) {
        /* Empty table: return a valid empty array. */
        keys = malloc(sizeof(char *));
        if (keys == NULL) {
            return 0;
        }
        keys[0] = NULL;
        *out_keys = keys;
        return 0;
    }

    keys = malloc((count + 1) * sizeof(char *));
    if (keys == NULL) {
        return 0;
    }

    for (i = 0; i < ht->capacity; ++i) {
        Entry *e;
        for (e = ht->buckets[i]; e != NULL; e = e->next) {
            keys[j] = (char *)malloc(strlen(e->key) + 1);
            if (keys[j] == NULL) {
                /* Clean up everything allocated so far. */
                while (j > 0) {
                    --j;
                    free(keys[j]);
                }
                free(keys);
                return 0;
            }
            strcpy(keys[j], e->key);
            ++j;
        }
    }

    keys[count] = NULL; /* sentinel */
    *out_keys = keys;
    return (int)count;
}
