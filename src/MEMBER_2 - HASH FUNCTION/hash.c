#include "hash.h"

/*
 * FNV-1a (32-bit) constants.
 * Using unsigned long keeps the public API compatible with hash_table.h.
 * The mask guarantees 32-bit hash arithmetic on platforms where
 * unsigned long is wider than 32 bits.
 */
#define FNV_OFFSET_BASIS 2166136261UL
#define FNV_PRIME        16777619UL
#define FNV_32_MASK      0xFFFFFFFFUL

unsigned long ht_hash(const char *key)
{
    unsigned long hash = FNV_OFFSET_BASIS;
    const unsigned char *current;

    if (key == NULL) {
        return 0UL;
    }

    current = (const unsigned char *)key;

    while (*current != '\0') {
        hash ^= (unsigned long)(*current);
        hash = (hash * FNV_PRIME) & FNV_32_MASK;
        ++current;
    }

    return hash;
}

size_t ht_bucket_index(const HashTable *ht, const char *key)
{
    if (ht == NULL || key == NULL || key[0] == '\0' ||
        ht->capacity == 0U) {
        return 0U;
    }

    return (size_t)(ht_hash(key) % (unsigned long)ht->capacity);
}
