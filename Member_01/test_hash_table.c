/**
 * @file test_hash_table.c
 * @brief Independent tests for the Member 1 HashTable lifecycle.
 *
 * This harness deliberately does NOT call ht_set(), ht_get(), ht_exists(),
 * ht_delete(), ht_size() or ht_clear(), because those functions belong to
 * Members 3 and 4 and are intentionally absent from the Member 1 deliverable.
 *
 * The same source is compiled twice by the Makefile:
 *
 *   test_hash_table         - normal lifecycle and NULL/edge-case tests
 *   test_hash_table_fault   - allocation-failure and ownership tests, linked
 *                             against a copy of hash_table.c whose malloc,
 *                             calloc and free calls are redirected to the
 *                             tracking allocator below.
 *
 * The fault build provides deterministic verification that partial allocation
 * failures do not leak and that ht_destroy() releases manually prepared
 * entries. AddressSanitizer is used when the toolchain provides it.
 */

#include "hash_table.h"

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifdef FAULT_TESTS
void *fault_malloc(size_t size);
void *fault_calloc(size_t count, size_t size);
void fault_free(void *pointer);
#define TEST_MALLOC fault_malloc
#define TEST_FREE fault_free
#else
#define TEST_MALLOC malloc
#define TEST_FREE free
#endif

static int g_failures = 0;

#define CHECK(condition)                                                       \
    do {                                                                       \
        if (!(condition)) {                                                    \
            fprintf(stderr, "  FAIL %s:%d: %s\n", __FILE__, __LINE__,          \
                    #condition);                                               \
            ++g_failures;                                                      \
        }                                                                      \
    } while (0)

/* ------------------------------------------------------------------------- */
/* Normal tests                                                              */
/* ------------------------------------------------------------------------- */

static void test_default_capacity(void)
{
    HashTable *ht;

    printf("  test_default_capacity ... ");

    ht = ht_create(0);
    CHECK(ht != NULL);
    if (ht != NULL) {
        CHECK(ht->capacity == HT_DEFAULT_CAPACITY);
        CHECK(ht->size == 0);
        CHECK(ht->buckets != NULL);
        ht_destroy(ht);
    }

    printf("done\n");
}

static void test_explicit_capacity(void)
{
    size_t capacities[] = {1, 2, 7, 257};
    size_t i;

    printf("  test_explicit_capacity ... ");

    for (i = 0; i < sizeof(capacities) / sizeof(capacities[0]); ++i) {
        HashTable *ht = ht_create(capacities[i]);

        CHECK(ht != NULL);
        if (ht != NULL) {
            CHECK(ht->capacity == capacities[i]);
            CHECK(ht->size == 0);
            CHECK(ht->buckets != NULL);
            ht_destroy(ht);
        }
    }

    printf("done\n");
}

static void test_bucket_initialization(void)
{
    HashTable *ht;
    size_t i;

    printf("  test_bucket_initialization ... ");

    ht = ht_create(64);
    CHECK(ht != NULL);
    if (ht != NULL) {
        for (i = 0; i < ht->capacity; ++i) {
            CHECK(ht->buckets[i] == NULL);
        }
        ht_destroy(ht);
    }

    printf("done\n");
}

static void test_destroy_empty(void)
{
    HashTable *ht;

    printf("  test_destroy_empty ... ");

    ht = ht_create(32);
    CHECK(ht != NULL);
    ht_destroy(ht);

    printf("done\n");
}

static char *duplicate_text(const char *text)
{
    size_t length = strlen(text) + 1;
    char *copy = (char *)TEST_MALLOC(length);

    if (copy != NULL) {
        memcpy(copy, text, length);
    }
    return copy;
}

static Entry *make_entry(const char *key, const char *value, Entry *next)
{
    Entry *entry = (Entry *)TEST_MALLOC(sizeof(*entry));

    if (entry == NULL) {
        return NULL;
    }

    entry->key = duplicate_text(key);
    entry->value = duplicate_text(value);
    entry->next = next;

    if (entry->key == NULL || entry->value == NULL) {
        TEST_FREE(entry->key);
        TEST_FREE(entry->value);
        TEST_FREE(entry);
        return NULL;
    }

    return entry;
}

static void test_destroy_with_manual_entries(void)
{
    HashTable *ht;
    Entry *chain = NULL;
    size_t i;

    printf("  test_destroy_with_manual_entries ... ");

    ht = ht_create(8);
    CHECK(ht != NULL);
    if (ht != NULL) {
        /* Build two collision chains without using Members 2-4. */
        for (i = 0; i < 4; ++i) {
            char key[16];
            char value[16];

            sprintf(key, "key%lu", (unsigned long)i);
            sprintf(value, "value%lu", (unsigned long)i);
            chain = make_entry(key, value, chain);
            CHECK(chain != NULL);
        }

        ht->buckets[0] = chain;
        ht->buckets[7] = make_entry("last", "", NULL);
        CHECK(ht->buckets[7] != NULL);
        ht->size = 5;

        ht_destroy(ht);
    }

    printf("done\n");
}

static void test_null_handling(void)
{
    printf("  test_null_handling ... ");

    ht_destroy(NULL);

    printf("done\n");
}

static void test_impossible_capacity(void)
{
    HashTable *ht;

    printf("  test_impossible_capacity ... ");

    ht = ht_create(SIZE_MAX);
    CHECK(ht == NULL);

    printf("done\n");
}

/* ------------------------------------------------------------------------- */
/* Fault-injection tests                                                     */
/* ------------------------------------------------------------------------- */

#ifdef FAULT_TESTS

static size_t g_alloc_calls = 0;
static size_t g_live_blocks = 0;
static size_t g_fail_at = 0; /* 1-based allocation number to fail; 0 = never. */
static size_t g_double_frees = 0;

static void fault_reset(void)
{
    g_alloc_calls = 0;
    g_live_blocks = 0;
    g_fail_at = 0;
    g_double_frees = 0;
}

void *fault_malloc(size_t size)
{
    void *pointer;

    ++g_alloc_calls;
    if (g_fail_at != 0 && g_alloc_calls == g_fail_at) {
        return NULL;
    }

    pointer = malloc(size);
    if (pointer != NULL) {
        ++g_live_blocks;
    }
    return pointer;
}

void *fault_calloc(size_t count, size_t size)
{
    void *pointer;

    ++g_alloc_calls;
    if (g_fail_at != 0 && g_alloc_calls == g_fail_at) {
        return NULL;
    }

    pointer = calloc(count, size);
    if (pointer != NULL) {
        ++g_live_blocks;
    }
    return pointer;
}

void fault_free(void *pointer)
{
    if (pointer != NULL) {
        if (g_live_blocks == 0) {
            ++g_double_frees;
        } else {
            --g_live_blocks;
        }
        free(pointer);
    }
}

static char *fault_duplicate_text(const char *text)
{
    size_t length = strlen(text) + 1;
    char *copy = (char *)fault_malloc(length);

    if (copy != NULL) {
        memcpy(copy, text, length);
    }
    return copy;
}

static Entry *fault_make_entry(const char *key, const char *value, Entry *next)
{
    Entry *entry = (Entry *)fault_malloc(sizeof(*entry));

    if (entry == NULL) {
        return NULL;
    }

    entry->key = fault_duplicate_text(key);
    entry->value = fault_duplicate_text(value);
    entry->next = next;

    if (entry->key == NULL || entry->value == NULL) {
        fault_free(entry->key);
        fault_free(entry->value);
        fault_free(entry);
        return NULL;
    }

    return entry;
}

static void test_fault_table_allocation(void)
{
    HashTable *ht;

    printf("  test_fault_table_allocation ... ");

    fault_reset();
    g_fail_at = 1;
    ht = ht_create(8);
    CHECK(ht == NULL);
    CHECK(g_alloc_calls == 1);
    CHECK(g_live_blocks == 0);

    fault_reset();
    g_fail_at = 2;
    ht = ht_create(8);
    CHECK(ht == NULL);
    CHECK(g_alloc_calls == 2);
    CHECK(g_live_blocks == 0);

    fault_reset();
    ht = ht_create(8);
    CHECK(ht != NULL);
    CHECK(g_alloc_calls == 2);
    CHECK(g_live_blocks == 2);
    ht_destroy(ht);
    CHECK(g_live_blocks == 0);
    CHECK(g_double_frees == 0);

    printf("done\n");
}

static void test_fault_destroy_entries(void)
{
    HashTable *ht;
    Entry *chain = NULL;
    size_t i;

    printf("  test_fault_destroy_entries ... ");

    fault_reset();
    ht = ht_create(8);
    CHECK(ht != NULL);

    if (ht != NULL) {
        for (i = 0; i < 5; ++i) {
            char key[16];
            char value[16];

            sprintf(key, "key%lu", (unsigned long)i);
            sprintf(value, "value%lu", (unsigned long)i);
            chain = fault_make_entry(key, value, chain);
            CHECK(chain != NULL);
        }

        ht->buckets[0] = chain;
        ht->buckets[3] = fault_make_entry("third", "", NULL);
        CHECK(ht->buckets[3] != NULL);
        ht->size = 6;

        /* 2 table allocations + 5 chain entries * 3 + 1 extra entry * 3. */
        CHECK(g_live_blocks == 2 + 15 + 3);

        ht_destroy(ht);

        CHECK(g_live_blocks == 0);
        CHECK(g_double_frees == 0);
    }

    printf("done\n");
}

#endif /* FAULT_TESTS */

/* ------------------------------------------------------------------------- */
/* Entry point                                                               */
/* ------------------------------------------------------------------------- */

int main(void)
{
    printf("Member 1 HashTable lifecycle tests\n");

    test_default_capacity();
    test_explicit_capacity();
    test_bucket_initialization();
    test_destroy_empty();
    test_destroy_with_manual_entries();
    test_null_handling();
    test_impossible_capacity();

#ifdef FAULT_TESTS
    test_fault_table_allocation();
    test_fault_destroy_entries();
#endif

    if (g_failures == 0) {
        printf("RESULT: PASS\n");
        return EXIT_SUCCESS;
    }

    printf("RESULT: FAIL (%d check(s) failed)\n", g_failures);
    return EXIT_FAILURE;
}
