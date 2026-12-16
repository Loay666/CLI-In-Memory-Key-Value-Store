/**
 * @file hash_table.h
 * @brief Shared API contract and data structures for the in-memory key-value
 *        store.
 *
 * This header is the SINGLE SOURCE OF TRUTH for the C core. Every C module
 * (Members 1-5 and 8) must include this header and must NOT redefine Entry or
 * HashTable anywhere else.
 *
 * ---------------------------------------------------------------------------
 * DATA STRUCTURE
 * ---------------------------------------------------------------------------
 * The table uses separate chaining:
 *
 *   buckets[0] -> Entry -> Entry -> NULL
 *   buckets[1] -> NULL
 *   ...
 *   buckets[capacity - 1] -> Entry -> NULL
 *
 * Each Entry owns a dynamically allocated copy of its key and value. The
 * bucket array owns the Entry nodes. HashTable owns the bucket array.
 *
 * ---------------------------------------------------------------------------
 * MEMORY OWNERSHIP CONTRACT (binding for all members)
 * ---------------------------------------------------------------------------
 *  1. The HashTable owns every stored key and value.
 *  2. ht_set() must store its own copies of the caller's strings. It must not
 *     retain pointers supplied by the caller.
 *  3. The caller must never free a stored key or value.
 *  4. ht_get() returns a BORROWED pointer owned by the HashTable.
 *  5. The caller must never call free() on a pointer returned by ht_get().
 *  6. A pointer returned by ht_get() becomes invalid when its entry is
 *     updated, deleted or cleared, or when the table is destroyed.
 *  7. ht_destroy() releases every remaining table allocation.
 *  8. ht_clear() removes all entries but keeps the HashTable itself and its
 *     bucket array allocated.
 *  9. Every allocation failure must leave the table in a valid, uncorrupted
 *     state. A failed ht_set() must not change the table.
 *
 * ---------------------------------------------------------------------------
 * BEHAVIOURAL CONTRACT (binding for all members)
 * ---------------------------------------------------------------------------
 *  - ht_create(0) uses HT_DEFAULT_CAPACITY (16). Positive capacities are used
 *    as requested. An impossible capacity (larger than SIZE_MAX divided by
 *    sizeof(Entry *)) is rejected and NULL is returned.
 *  - ht_create() returns NULL on allocation failure.
 *  - ht_destroy(NULL) is safe and does nothing.
 *  - Every operation that receives a NULL HashTable pointer must fail safely:
 *      ht_set()          -> 0
 *      ht_get()          -> NULL
 *      ht_exists()       -> 0
 *      ht_delete()       -> 0
 *      ht_size()         -> 0
 *      ht_clear()        -> no-op
 *      ht_destroy()      -> no-op
 *  - NULL keys and NULL values are invalid for operations that require a
 *    string. NULL keys are rejected by ht_set(), ht_get(), ht_exists() and
 *    ht_delete().
 *  - The EMPTY KEY ("") is explicitly INVALID and must be rejected by
 *    ht_set(), ht_get(), ht_exists() and ht_delete(). This avoids ambiguous
 *    CLI/GUI input and guarantees that every stored entry is addressable.
 *  - The EMPTY VALUE ("") is VALID and must be stored and returned normally.
 *  - Duplicate keys UPDATE the existing entry's value; they never create a
 *    second entry for the same key.
 *  - ht_set() returns 1 on success (insert or update) and 0 on invalid
 *    arguments or allocation failure. On failure the table is unchanged.
 *  - ht_get() returns the borrowed value, or NULL if the key is missing or
 *    the arguments are invalid.
 *  - ht_exists() returns 1 if the key is present, otherwise 0.
 *  - ht_delete() returns 1 if an entry was removed, otherwise 0 (not found or
 *    invalid arguments).
 *  - ht_size() returns the number of stored entries (0 for NULL).
 *  - ht_clear() removes every entry and leaves a valid, empty table.
 *  - ht_hash() and ht_bucket_index() require a non-NULL key. ht_hash(NULL)
 *    returns 0. ht_bucket_index() requires a valid table with capacity > 0;
 *    it returns 0 for invalid input as a defensive fallback.
 *
 * ---------------------------------------------------------------------------
 * FUNCTION OWNERSHIP (do not implement another member's function)
 * ---------------------------------------------------------------------------
 *   Member 1  hash_table.c : ht_create(), ht_destroy()
 *   Member 2  hash.c       : ht_hash(), ht_bucket_index()
 *   Member 3  operations.c : ht_set(), ht_get(), ht_exists(), ht_keys()
 *   Member 4  management.c : ht_delete(), ht_size(), ht_clear()
 *
 * ---------------------------------------------------------------------------
 * HEADER DEPENDENCY RULES
 * ---------------------------------------------------------------------------
 *   hash.h         -> #include "hash_table.h"
 *   operations.h   -> #include "hash_table.h"
 *   management.h   -> #include "hash_table.h"
 *   cli.h          -> includes the operation headers it uses
 *   main.c         -> #include "cli.h"
 *   No header may include another header circularly.
 *   No .c file may #include another .c file.
 */

#ifndef HASH_TABLE_H
#define HASH_TABLE_H

#include <stddef.h>

/**
 * @brief Default number of buckets used when ht_create(0) is called.
 *
 * The value is part of the public contract so tests and the CLI can report the
 * effective capacity without hard-coding the number independently.
 */
#define HT_DEFAULT_CAPACITY ((size_t)16)

/**
 * @brief A single key/value pair stored in a bucket's singly linked list.
 *
 * Both @c key and @c value are owned by the table and are heap-allocated
 * copies. @c next points to the next entry in the same bucket or NULL.
 */
typedef struct Entry {
    char *key;   /**< Owned, NUL-terminated copy of the key. */
    char *value; /**< Owned, NUL-terminated copy of the value. */
    struct Entry *next;
} Entry;

/**
 * @brief The hash table.
 *
 * @c buckets is an array of @c capacity bucket heads. Every element is either
 * NULL or the head of a singly linked Entry list. @c size is the total number
 * of entries across all buckets.
 */
typedef struct HashTable {
    Entry **buckets; /**< Owned array of @c capacity bucket heads. */
    size_t capacity; /**< Number of buckets; always >= 1 for a valid table. */
    size_t size;     /**< Total number of stored entries. */
} HashTable;

/* ------------------------------------------------------------------------- */
/* Core lifecycle -- implemented by Member 1 (hash_table.c)                  */
/* ------------------------------------------------------------------------- */

/**
 * @brief Allocate and initialise a hash table.
 *
 * @param capacity Number of buckets. 0 selects HT_DEFAULT_CAPACITY.
 * @return A valid empty table, or NULL if allocation fails or @p capacity is
 *         impossibly large.
 *
 * Complexity: O(capacity) time, O(capacity) space.
 */
HashTable *ht_create(size_t capacity);

/**
 * @brief Destroy a table and release every allocation it owns.
 *
 * Safe to call with NULL. After this call the pointer must not be used again.
 *
 * Complexity: O(capacity + size) time.
 */
void ht_destroy(HashTable *ht);

/* ------------------------------------------------------------------------- */
/* CRUD operations -- implemented by Member 3 (operations.c)                 */
/* ------------------------------------------------------------------------- */

/**
 * @brief Insert a new entry or update the value of an existing key.
 *
 * The implementation must copy both strings. See the ownership contract.
 *
 * @return 1 on success, 0 on invalid arguments or allocation failure.
 */
int ht_set(HashTable *ht, const char *key, const char *value);

/**
 * @brief Look up a key.
 *
 * @return A borrowed pointer to the stored value, or NULL if not found or the
 *         arguments are invalid. Never free the returned pointer.
 */
const char *ht_get(const HashTable *ht, const char *key);

/**
 * @brief Test whether a key is present.
 *
 * @return 1 if present, 0 otherwise (including invalid arguments).
 */
int ht_exists(const HashTable *ht, const char *key);

/* ------------------------------------------------------------------------- */
/* Management -- implemented by Member 4 (management.c)                     */
/* ------------------------------------------------------------------------- */

/**
 * @brief Remove a key and release its key, value and Entry node.
 *
 * @return 1 if an entry was removed, 0 if not found or arguments are invalid.
 */
int ht_delete(HashTable *ht, const char *key);

/**
 * @brief Return the number of stored entries.
 *
 * @return Entry count, or 0 if @p ht is NULL.
 */
size_t ht_size(const HashTable *ht);

/**
 * @brief Remove all entries while keeping the table and bucket array.
 *
 * The table remains valid and empty. Safe to call with NULL (no-op).
 */
void ht_clear(HashTable *ht);

/* ------------------------------------------------------------------------- */
/* Hashing -- implemented by Member 2 (hash.c)                              */
/* ------------------------------------------------------------------------- */

/**
 * @brief Compute a hash value for a NUL-terminated key.
 *
 * @param key Non-NULL string. NULL returns 0 (defensive fallback).
 * @return Hash value. The distribution and algorithm are owned by Member 2.
 */
unsigned long ht_hash(const char *key);

/**
 * @brief Map a key to a bucket index in [0, ht->capacity).
 *
 * The implementation must guarantee that the returned index is always less
 * than ht->capacity. Invalid arguments return 0 defensively.
 */
size_t ht_bucket_index(const HashTable *ht, const char *key);

#endif /* HASH_TABLE_H */
