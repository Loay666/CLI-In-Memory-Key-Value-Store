/*
 * Member 8 - System testing: test_stress.c
 *
 * Stress tests: many keys, collision-heavy small capacities, repeated
 * insert/delete cycles, and size/memory consistency through the public API.
 */

#include "hash_table.h"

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

static void test_many_keys_small_capacity(void)
{
    /* Small capacity forces many collisions; every key must stay retrievable. */
    HashTable *ht = ht_create(3);
    const size_t count = 2000;
    size_t i;
    char key[32];
    char value[32];

    CHECK(ht != NULL);
    if (ht == NULL) {
        return;
    }

    for (i = 0; i < count; ++i) {
        snprintf(key, sizeof key, "key%lu", (unsigned long)i);
        snprintf(value, sizeof value, "value%lu", (unsigned long)i);
        CHECK(ht_set(ht, key, value) == 1);
    }
    CHECK(ht_size(ht) == count);

    for (i = 0; i < count; ++i) {
        snprintf(key, sizeof key, "key%lu", (unsigned long)i);
        snprintf(value, sizeof value, "value%lu", (unsigned long)i);
        CHECK(ht_exists(ht, key) == 1);
        CHECK(ht_get(ht, key) != NULL);
        CHECK(strcmp(ht_get(ht, key), value) == 0);
    }

    /* Delete half, verify the rest remain reachable. */
    for (i = 0; i < count; i += 2) {
        snprintf(key, sizeof key, "key%lu", (unsigned long)i);
        CHECK(ht_delete(ht, key) == 1);
    }
    CHECK(ht_size(ht) == count / 2);

    for (i = 1; i < count; i += 2) {
        snprintf(key, sizeof key, "key%lu", (unsigned long)i);
        snprintf(value, sizeof value, "value%lu", (unsigned long)i);
        CHECK(ht_exists(ht, key) == 1);
        CHECK(ht_get(ht, key) != NULL);
        CHECK(strcmp(ht_get(ht, key), value) == 0);
    }

    ht_clear(ht);
    CHECK(ht_size(ht) == 0);
    for (i = 0; i < count; ++i) {
        snprintf(key, sizeof key, "key%lu", (unsigned long)i);
        CHECK(ht_exists(ht, key) == 0);
    }

    ht_destroy(ht);
    printf("  test_many_keys_small_capacity ... done\n");
}

static void test_insert_delete_cycle(void)
{
    HashTable *ht = ht_create(16);
    size_t round;

    CHECK(ht != NULL);
    if (ht == NULL) {
        return;
    }

    for (round = 0; round < 50; ++round) {
        char key[16];
        snprintf(key, sizeof key, "k%lu", (unsigned long)round);
        CHECK(ht_set(ht, key, "v") == 1);
        CHECK(ht_exists(ht, key) == 1);
        CHECK(ht_delete(ht, key) == 1);
        CHECK(ht_exists(ht, key) == 0);
        CHECK(ht_size(ht) == 0);
    }

    ht_destroy(ht);
    printf("  test_insert_delete_cycle ... done\n");
}

static void test_duplicate_does_not_grow(void)
{
    HashTable *ht = ht_create(5);
    size_t i;

    CHECK(ht != NULL);
    if (ht == NULL) {
        return;
    }

    for (i = 0; i < 100; ++i) {
        CHECK(ht_set(ht, "same", "value") == 1);
    }
    CHECK(ht_size(ht) == 1);
    CHECK(strcmp(ht_get(ht, "same"), "value") == 0);

    ht_destroy(ht);
    printf("  test_duplicate_does_not_grow ... done\n");
}

int main(void)
{
    printf("Member 8 stress tests\n");
    test_many_keys_small_capacity();
    test_insert_delete_cycle();
    test_duplicate_does_not_grow();

    if (g_failures == 0) {
        printf("RESULT: PASS\n");
        return 0;
    }
    printf("RESULT: FAIL (%d check(s) failed)\n", g_failures);
    return 1;
}
