/*
 * Member 8 - System testing: test_main.c
 *
 * Core API tests exercised only through the public header hash_table.h.
 * Covers normal, boundary and error cases for the full Member 1-4 core.
 */

#include "hash_table.h"

#include <stdio.h>
#include <stdint.h>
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

static void test_set_get_exists_delete_cycle(void)
{
    HashTable *ht = ht_create(0);
    CHECK(ht != NULL);
    if (ht == NULL) {
        return;
    }

    CHECK(ht_size(ht) == 0);
    CHECK(ht_exists(ht, "alpha") == 0);
    CHECK(ht_get(ht, "alpha") == NULL);

    CHECK(ht_set(ht, "alpha", "one") == 1);
    CHECK(ht_set(ht, "beta", "two") == 1);
    CHECK(ht_set(ht, "gamma", "three") == 1);
    CHECK(ht_size(ht) == 3);

    CHECK(ht_exists(ht, "alpha") == 1);
    CHECK(ht_exists(ht, "beta") == 1);
    CHECK(ht_exists(ht, "gamma") == 1);
    CHECK(ht_exists(ht, "missing") == 0);

    CHECK(strcmp(ht_get(ht, "alpha"), "one") == 0);
    CHECK(strcmp(ht_get(ht, "beta"), "two") == 0);
    CHECK(strcmp(ht_get(ht, "gamma"), "three") == 0);
    CHECK(ht_get(ht, "missing") == NULL);

    CHECK(ht_delete(ht, "beta") == 1);
    CHECK(ht_size(ht) == 2);
    CHECK(ht_exists(ht, "beta") == 0);
    CHECK(ht_get(ht, "beta") == NULL);
    /* alpha and gamma still present. */
    CHECK(strcmp(ht_get(ht, "alpha"), "one") == 0);
    CHECK(strcmp(ht_get(ht, "gamma"), "three") == 0);

    CHECK(ht_delete(ht, "beta") == 0); /* already gone */

    ht_clear(ht);
    CHECK(ht_size(ht) == 0);
    CHECK(ht_exists(ht, "alpha") == 0);
    CHECK(ht_get(ht, "alpha") == NULL);

    ht_destroy(ht);
    printf("  test_set_get_exists_delete_cycle ... done\n");
}

static void test_empty_value_and_update(void)
{
    HashTable *ht = ht_create(4);
    CHECK(ht != NULL);
    if (ht == NULL) {
        return;
    }

    CHECK(ht_set(ht, "key", "") == 1);
    CHECK(ht_size(ht) == 1);
    CHECK(strcmp(ht_get(ht, "key"), "") == 0);

    /* Update an existing key. */
    CHECK(ht_set(ht, "key", "new value") == 1);
    CHECK(ht_size(ht) == 1); /* size does not grow on update */
    CHECK(strcmp(ht_get(ht, "key"), "new value") == 0);

    ht_destroy(ht);
    printf("  test_empty_value_and_update ... done\n");
}

static void test_invalid_arguments(void)
{
    HashTable *ht = ht_create(8);
    CHECK(ht != NULL);
    if (ht == NULL) {
        return;
    }

    CHECK(ht_set(NULL, "k", "v") == 0);
    CHECK(ht_set(ht, NULL, "v") == 0);
    CHECK(ht_set(ht, "k", NULL) == 0);
    CHECK(ht_set(ht, "", "v") == 0); /* empty key invalid */
    CHECK(ht_set(ht, "k", "") == 1); /* empty value valid */

    CHECK(ht_get(NULL, "k") == NULL);
    CHECK(ht_get(ht, NULL) == NULL);
    CHECK(ht_get(ht, "") == NULL);

    CHECK(ht_exists(NULL, "k") == 0);
    CHECK(ht_exists(ht, NULL) == 0);
    CHECK(ht_exists(ht, "") == 0);

    CHECK(ht_delete(NULL, "k") == 0);
    CHECK(ht_delete(ht, NULL) == 0);
    CHECK(ht_delete(ht, "") == 0);

    CHECK(ht_size(NULL) == 0);
    ht_clear(NULL); /* safe no-op */
    ht_destroy(NULL); /* safe no-op */

    ht_destroy(ht);
    printf("  test_invalid_arguments ... done\n");
}

static void test_duplicate_key_updates(void)
{
    HashTable *ht = ht_create(1);
    CHECK(ht != NULL);
    if (ht == NULL) {
        return;
    }

    /* Single bucket forces collisions / duplicate-key handling. */
    CHECK(ht_set(ht, "shared", "first") == 1);
    CHECK(ht_set(ht, "shared", "second") == 1);
    CHECK(ht_size(ht) == 1);
    CHECK(strcmp(ht_get(ht, "shared"), "second") == 0);

    ht_destroy(ht);
    printf("  test_duplicate_key_updates ... done\n");
}

static void test_capacity_and_destroy(void)
{
    HashTable *ht = ht_create(0);
    CHECK(ht != NULL);
    if (ht == NULL) {
        return;
    }
    CHECK(ht->capacity == HT_DEFAULT_CAPACITY);
    ht_destroy(ht);

    CHECK(ht_create(SIZE_MAX) == NULL); /* impossible capacity */
    ht_destroy(ht_create(1));
    printf("  test_capacity_and_destroy ... done\n");
}

int main(void)
{
    printf("Member 8 main tests\n");
    test_set_get_exists_delete_cycle();
    test_empty_value_and_update();
    test_invalid_arguments();
    test_duplicate_key_updates();
    test_capacity_and_destroy();

    if (g_failures == 0) {
        printf("RESULT: PASS\n");
        return 0;
    }
    printf("RESULT: FAIL (%d check(s) failed)\n", g_failures);
    return 1;
}
