#include <assert.h>
#include <stdio.h>
#include <string.h>

#include "hash.h"

static void test_known_hash_values(void)
{
    /* Standard 32-bit FNV-1a test vectors. */
    assert(ht_hash("") == 2166136261UL);
    assert(ht_hash("a") == 3826002220UL);
    assert(ht_hash("foobar") == 3214735720UL);
}

static void test_null_hash_input(void)
{
    assert(ht_hash(NULL) == 0UL);
}

static void test_bucket_index(void)
{
    HashTable table;
    size_t index;

    table.buckets = NULL;
    table.capacity = 16U;
    table.size = 0U;

    index = ht_bucket_index(&table, "apple");
    assert(index < table.capacity);

    /* Same key and capacity must always map to the same bucket. */
    assert(index == ht_bucket_index(&table, "apple"));

    /* Different capacities still produce an in-range index. */
    table.capacity = 7U;
    assert(ht_bucket_index(&table, "apple") < table.capacity);
}

static void test_invalid_bucket_inputs(void)
{
    HashTable table;

    table.buckets = NULL;
    table.capacity = 16U;
    table.size = 0U;

    assert(ht_bucket_index(NULL, "key") == 0U);
    assert(ht_bucket_index(&table, NULL) == 0U);
    assert(ht_bucket_index(&table, "") == 0U);

    table.capacity = 0U;
    assert(ht_bucket_index(&table, "key") == 0U);
}

int main(void)
{
    test_known_hash_values();
    test_null_hash_input();
    test_bucket_index();
    test_invalid_bucket_inputs();

    puts("Member 2 hash tests: PASS");
    return 0;
}
