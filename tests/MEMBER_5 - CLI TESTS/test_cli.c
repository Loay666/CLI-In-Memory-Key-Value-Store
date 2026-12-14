#include <stdio.h>
#include <string.h>

#include "cli.h"
#include "parser.h"

static int failures = 0;

static void check(int condition, const char *name)
{
    if (!condition) {
        printf("FAIL: %s\n", name);
        failures++;
    }
}

/* Runs one command through cli_execute and compares its full output. */
static void expect(HashTable *ht, const char *input, const char *expected)
{
    char line[CLI_MAX_LINE];
    char output[512] = "";
    size_t n;
    FILE *out = tmpfile();

    if (out == NULL) {
        check(0, "tmpfile");
        return;
    }
    strcpy(line, input);
    cli_execute(ht, line, out);
    rewind(out);
    n = fread(output, 1, sizeof output - 1, out);
    output[n] = '\0';
    fclose(out);

    if (strcmp(output, expected) != 0) {
        printf("FAIL: \"%s\" -> \"%s\" (expected \"%s\")\n", input, output, expected);
        failures++;
    }
}

static void test_parser(void)
{
    char a[] = "set name Aya Eslam\n";
    char b[] = "   ";
    char c[] = "GET";
    char d[] = "GET a b";
    char e[] = "SET k \"\"";
    char f[] = "FOO";
    char g[] = "SIZE now";
    Command cmd;

    cmd = parse_command(a);
    check(cmd.type == CMD_SET, "parse SET type");
    check(strcmp(cmd.key, "name") == 0, "parse SET key");
    check(strcmp(cmd.value, "Aya Eslam") == 0, "parse SET value with spaces");
    check(parse_command(b).type == CMD_EMPTY, "parse empty line");
    check(parse_command(c).type == CMD_INVALID, "parse GET without key");
    check(parse_command(d).type == CMD_INVALID, "parse GET extra args");
    cmd = parse_command(e);
    check(cmd.type == CMD_SET && strcmp(cmd.value, "") == 0, "parse empty value");
    check(parse_command(f).type == CMD_UNKNOWN, "parse unknown command");
    check(parse_command(g).type == CMD_INVALID, "parse SIZE extra args");
}

static void test_commands(void)
{
    HashTable *ht = ht_create(0);

    check(ht != NULL, "ht_create");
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
}

int main(void)
{
    test_parser();
    test_commands();
    if (failures > 0) {
        printf("Member 5 CLI tests: %d failure(s)\n", failures);
        return 1;
    }
    printf("Member 5 CLI tests: PASS\n");
    return 0;
}
