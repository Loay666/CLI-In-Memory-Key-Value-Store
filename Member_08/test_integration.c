/*
 * Member 8 - System testing: test_integration.c
 *
 * Cross-module integration tests: the Member 5 CLI (parser + cli_execute)
 * driving the Member 1-4 hash-table core through the public API.
 */

#include "cli.h"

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

static void expect(HashTable *ht, const char *input, const char *expected)
{
    char output[512] = "";
    FILE *out = tmpfile();
    size_t n;

    if (out == NULL) {
        CHECK(0);
        return;
    }
    {
        char line[CLI_MAX_LINE];
        strcpy(line, input);
        cli_execute(ht, line, out);
    }
    rewind(out);
    n = fread(output, 1, sizeof output - 1, out);
    output[n] = '\0';
    fclose(out);

    if (strcmp(output, expected) != 0) {
        fprintf(stderr, "  FAIL %s:%d: \"%s\" -> \"%s\" (expected \"%s\")\n",
                __FILE__, __LINE__, input, output, expected);
        ++g_failures;
    }
}

static void test_cli_drives_core(void)
{
    HashTable *ht = ht_create(0);
    CHECK(ht != NULL);
    if (ht == NULL) {
        return;
    }

    expect(ht, "SIZE", "0\n");
    expect(ht, "SET a 1", "OK\n");
    expect(ht, "SET b hello world", "OK\n");
    expect(ht, "GET b", "VALUE hello world\n");
    expect(ht, "SET a 2", "OK\n");
    expect(ht, "GET a", "VALUE 2\n");
    expect(ht, "SIZE", "2\n");
    expect(ht, "EXISTS a", "1\n");
    expect(ht, "EXISTS zzz", "0\n");
    expect(ht, "GET zzz", "NOT_FOUND\n");
    expect(ht, "SET empty \"\"", "OK\n");
    expect(ht, "GET empty", "VALUE \n");
    expect(ht, "DELETE a", "DELETED\n");
    expect(ht, "DELETE a", "NOT_FOUND\n");
    expect(ht, "SIZE", "2\n");
    expect(ht, "CLEAR", "OK\n");
    expect(ht, "SIZE", "0\n");
    expect(ht, "", "");
    expect(ht, "SET onlykey", "ERROR wrong arguments, type HELP\n");
    expect(ht, "HELLO", "ERROR unknown command, type HELP\n");
    expect(ht, "EXIT", "BYE\n");

    ht_destroy(ht);
    printf("  test_cli_drives_core ... done\n");
}

int main(void)
{
    printf("Member 8 integration tests\n");
    test_cli_drives_core();

    if (g_failures == 0) {
        printf("RESULT: PASS\n");
        return 0;
    }
    printf("RESULT: FAIL (%d check(s) failed)\n", g_failures);
    return 1;
}
