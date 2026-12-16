/*
 * Member 3 - Operations tests: test_operations.c
 *
 * Tests ht_set(), ht_get() and ht_exists() through the public header
 * hash_table.h, using Member 2's ht_bucket_index() for bucket selection.
 */

#include "hash_table.h"
#include "operations.h"

#include <stdio.h>
#include <stdlib.h>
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

static void test_set_get_basic(void)
{
    HashTable *ht = ht_create(0);
    CHECK(ht != NULL);
    if (ht == NULL) {
        return;
    }

    CHECK(ht_set(ht, "apple", "red") == 1);
    CHECK(ht_set(ht, "banana", "yellow") == 1);
    CHECK(ht_size(ht) == 2);

    CHECK(strcmp(ht_get(ht, "apple"), "red") == 0);
    CHECK(strcmp(ht_get(ht, "banana"), "yellow") == 0);
    CHECK(ht_get(ht, "missing") == NULL);

    CHECK(ht_exists(ht, "apple") == 1);
    CHECK(ht_exists(ht, "banana") == 1);
    CHECK(ht_exists(ht, "missing") == 0);

    ht_destroy(ht);
    printf("  test_set_get_basic ... done\n");
}

static void test_update_does_not_duplicate(void)
{
    HashTable *ht = ht_create(4);
    CHECK(ht != NULL);
    if (ht == NULL) {
        return;
    }

    CHECK(ht_set(ht, "key", "first") == 1);
    CHECK(ht_set(ht, "key", "second") == 1);
    CHECK(ht_set(ht, "key", "third") == 1);

    CHECK(ht_size(ht) == 1);
    CHECK(strcmp(ht_get(ht, "key"), "third") == 0);
    CHECK(ht_exists(ht, "key") == 1);

    ht_destroy(ht);
    printf("  test_update_does_not_duplicate ... done\n");
}

static void test_empty_value(void)
{
    HashTable *ht = ht_create(8);
    CHECK(ht != NULL);
    if (ht == NULL) {
        return;
    }

    CHECK(ht_set(ht, "empty", "") == 1);
    CHECK(ht_size(ht) == 1);
    CHECK(strcmp(ht_get(ht, "empty"), "") == 0);
    CHECK(ht_exists(ht, "empty") == 1);

    ht_destroy(ht);
    printf("  test_empty_value ... done\n");
}

static void test_multiword_value(void)
{
    HashTable *ht = ht_create(8);
    CHECK(ht != NULL);
    if (ht == NULL) {
        return;
    }

    CHECK(ht_set(ht, "msg", "hello world") == 1);
    CHECK(strcmp(ht_get(ht, "msg"), "hello world") == 0);

    ht_destroy(ht);
    printf("  test_multiword_value ... done\n");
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
    CHECK(ht_set(ht, "", "v") == 0);   /* empty key invalid */

    /* Invalid arguments must not change the (still empty) table. */
    CHECK(ht_size(ht) == 0);
    CHECK(ht_exists(ht, "k") == 0);

    /* The empty value is valid: inserting it succeeds and grows the table. */
    CHECK(ht_set(ht, "k", "") == 1);
    CHECK(ht_size(ht) == 1);
    CHECK(strcmp(ht_get(ht, "k"), "") == 0);
    CHECK(ht_exists(ht, "k") == 1);

    CHECK(ht_get(NULL, "k") == NULL);
    CHECK(ht_get(ht, NULL) == NULL);
    CHECK(ht_get(ht, "") == NULL);

    CHECK(ht_exists(NULL, "k") == 0);
    CHECK(ht_exists(ht, NULL) == 0);
    CHECK(ht_exists(ht, "") == 0);

    ht_destroy(ht);
    printf("  test_invalid_arguments ... done\n");
}

static void test_single_bucket_collisions(void)
{
    /* Capacity 1 forces every key into one bucket (collision chain). */
    HashTable *ht = ht_create(1);
    const size_t count = 500;
    size_t i;
    char key[32];
    char value[32];

    CHECK(ht != NULL);
    if (ht == NULL) {
        return;
    }

    for (i = 0; i < count; ++i) {
        snprintf(key, sizeof key, "k%lu", (unsigned long)i);
        snprintf(value, sizeof value, "v%lu", (unsigned long)i);
        CHECK(ht_set(ht, key, value) == 1);
    }
    CHECK(ht_size(ht) == count);

    for (i = 0; i < count; ++i) {
        snprintf(key, sizeof key, "k%lu", (unsigned long)i);
        snprintf(value, sizeof value, "v%lu", (unsigned long)i);
        CHECK(ht_exists(ht, key) == 1);
        CHECK(ht_get(ht, key) != NULL);
        CHECK(strcmp(ht_get(ht, key), value) == 0);
    }

    ht_destroy(ht);
    printf("  test_single_bucket_collisions ... done\n");
}

static void test_keys(void)
{
    HashTable *ht = ht_create(0);
    char **keys = NULL;
    int count;
    int i;

    CHECK(ht != NULL);
    if (ht == NULL) {
        return;
    }

    /* Empty table: KEYS returns empty array */
    count = ht_keys(ht, &keys);
    CHECK(count == 0);
    CHECK(keys != NULL);
    CHECK(keys[0] == NULL);
    free(keys);
    keys = NULL;

    /* Insert keys */
    CHECK(ht_set(ht, "name", "Loay") == 1);
    CHECK(ht_set(ht, "age", "20") == 1);
    CHECK(ht_set(ht, "city", "Cairo") == 1);
    CHECK(ht_size(ht) == 3);

    count = ht_keys(ht, &keys);
    CHECK(count == 3);
    CHECK(keys != NULL);

    /* All three keys should be present (order may vary) */
    CHECK(keys[0] != NULL);
    CHECK(keys[1] != NULL);
    CHECK(keys[2] != NULL);
    CHECK(keys[3] == NULL); /* sentinel */

    /* Verify each expected key is in the array */
    int found_name = 0, found_age = 0, found_city = 0;
    for (i = 0; i < count; ++i) {
        if (strcmp(keys[i], "name") == 0) found_name = 1;
        if (strcmp(keys[i], "age") == 0) found_age = 1;
        if (strcmp(keys[i], "city") == 0) found_city = 1;
        free(keys[i]);
    }
    CHECK(found_name == 1);
    CHECK(found_age == 1);
    CHECK(found_city == 1);
    free(keys);
    keys = NULL;

    /* Delete one key, verify it's gone from KEYS */
    CHECK(ht_delete(ht, "name") == 1);
    count = ht_keys(ht, &keys);
    CHECK(count == 2);
    found_name = 0;
    found_age = 0;
    found_city = 0;
    for (i = 0; i < count; ++i) {
        if (strcmp(keys[i], "name") == 0) found_name = 1;
        if (strcmp(keys[i], "age") == 0) found_age = 1;
        if (strcmp(keys[i], "city") == 0) found_city = 1;
        free(keys[i]);
    }
    CHECK(found_name == 0);
    CHECK(found_age == 1);
    CHECK(found_city == 1);
    free(keys);
    keys = NULL;

    /* Clear all, verify empty */
    ht_clear(ht);
    count = ht_keys(ht, &keys);
    CHECK(count == 0);
    CHECK(keys != NULL);
    CHECK(keys[0] == NULL);
    free(keys);

    ht_destroy(ht);
    printf("  test_keys ... done\n");
}

int main(void)
{
    printf("Member 3 operations tests\n");
    test_set_get_basic();
    test_update_does_not_duplicate();
    test_empty_value();
    test_multiword_value();
    test_invalid_arguments();
    test_single_bucket_collisions();
    test_keys();

    if (g_failures == 0) {
        printf("RESULT: PASS\n");
        return 0;
    }
    printf("RESULT: FAIL (%d check(s) failed)\n", g_failures);
    return 1;
}
