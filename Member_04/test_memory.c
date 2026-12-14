/*
 * Member 4 - Memory management tests: test_memory.c
 *
 * Tests ht_delete(), ht_size() and ht_clear() through the public header
 * hash_table.h, using Member 2's ht_bucket_index() for bucket selection.
 */

#include "hash_table.h"
#include "management.h"

#include <stdio.h>
#include <string.h>

static int g_failures = 0;

#define CHECK(condition)                                                  \
    do {                                                                  \
        if (!(condition)) {                                               \
            fprintf(stderr, "  FAIL %s:%d: %s\n", __FILE__, __LINE__,   \
                    #condition);                                          \
            ++g_failures;                                                 \
        }                                                                 \
    } while (0)

static void test_delete_and_size(void)
{
    HashTable *ht = ht_create(0);
    CHECK(ht != NULL);
    if (ht == NULL) {
        return;
    }

    CHECK(ht_size(ht) == 0);

    CHECK(ht_set(ht, "a", "1") == 1);
    CHECK(ht_set(ht, "b", "2") == 1);
    CHECK(ht_set(ht, "c", "3") == 1);
    CHECK(ht_size(ht) == 3);

    CHECK(ht_delete(ht, "b") == 1);
    CHECK(ht_size(ht) == 2);
    CHECK(ht_exists(ht, "b") == 0);
    CHECK(ht_get(ht, "b") == NULL);

    /* Remaining entries still reachable. */
    CHECK(strcmp(ht_get(ht, "a"), "1") == 0);
    CHECK(strcmp(ht_get(ht, "c"), "3") == 0);

    /* Deleting again returns 0. */
    CHECK(ht_delete(ht, "b") == 0);
    CHECK(ht_delete(ht, "missing") == 0);
    CHECK(ht_size(ht) == 2);

    ht_destroy(ht);
    printf("  test_delete_and_size ... done\n");
}

static void test_delete_nonexistent_and_invalid(void)
{
    HashTable *ht = ht_create(8);
    CHECK(ht != NULL);
    if (ht == NULL) {
        return;
    }

    CHECK(ht_delete(NULL, "k") == 0);
    CHECK(ht_delete(ht, NULL) == 0);
    CHECK(ht_delete(ht, "") == 0);
    CHECK(ht_delete(ht, "nope") == 0);

    CHECK(ht_size(NULL) == 0);
    CHECK(ht_size(ht) == 0);

    ht_destroy(ht);
    printf("  test_delete_nonexistent_and_invalid ... done\n");
}

static void test_clear_keeps_table_allocated(void)
{
    HashTable *ht = ht_create(4);
    CHECK(ht != NULL);
    if (ht == NULL) {
        return;
    }

    CHECK(ht_set(ht, "x", "1") == 1);
    CHECK(ht_set(ht, "y", "2") == 1);
    CHECK(ht_set(ht, "z", "3") == 1);
    CHECK(ht_size(ht) == 3);

    ht_clear(ht);
    CHECK(ht_size(ht) == 0);
    CHECK(ht_exists(ht, "x") == 0);
    CHECK(ht_get(ht, "x") == NULL);
    CHECK(ht_exists(ht, "y") == 0);
    CHECK(ht_get(ht, "z") == NULL);

    /* Table remains valid and reusable after clear. */
    CHECK(ht_set(ht, "x", "10") == 1);
    CHECK(ht_size(ht) == 1);
    CHECK(strcmp(ht_get(ht, "x"), "10") == 0);

    ht_clear(NULL); /* safe no-op */
    ht_destroy(ht);
    printf("  test_clear_keeps_table_allocated ... done\n");
}

static void test_clear_then_destroy(void)
{
    HashTable *ht = ht_create(16);
    size_t i;

    CHECK(ht != NULL);
    if (ht == NULL) {
        return;
    }

    for (i = 0; i < 100; ++i) {
        char key[16];
        snprintf(key, sizeof key, "k%lu", (unsigned long)i);
        CHECK(ht_set(ht, key, "v") == 1);
    }
    CHECK(ht_size(ht) == 100);

    ht_clear(ht);
    CHECK(ht_size(ht) == 0);
    ht_destroy(ht); /* must free everything cleanly */
    printf("  test_clear_then_destroy ... done\n");
}

int main(void)
{
    printf("Member 4 memory management tests\n");
    test_delete_and_size();
    test_delete_nonexistent_and_invalid();
    test_clear_keeps_table_allocated();
    test_clear_then_destroy();

    if (g_failures == 0) {
        printf("RESULT: PASS\n");
        return 0;
    }
    printf("RESULT: FAIL (%d check(s) failed)\n", g_failures);
    return 1;
}
