#include "parser.h"

#include <ctype.h>
#include <string.h>

static char *skip_spaces(char *s)
{
    while (*s == ' ' || *s == '\t') {
        s++;
    }
    return s;
}

/* Cuts the next word out of *s and advances *s past it. */
static char *next_word(char **s)
{
    char *start = skip_spaces(*s);
    char *end = start;

    if (*start == '\0') {
        *s = start;
        return NULL;
    }
    while (*end != '\0' && *end != ' ' && *end != '\t') {
        end++;
    }
    if (*end != '\0') {
        *end = '\0';
        end++;
    }
    *s = end;
    return start;
}

static int equals_ignore_case(const char *a, const char *b)
{
    while (*a != '\0' && *b != '\0') {
        if (toupper((unsigned char)*a) != toupper((unsigned char)*b)) {
            return 0;
        }
        a++;
        b++;
    }
    return *a == *b;
}

Command parse_command(char *line)
{
    Command cmd = {CMD_EMPTY, NULL, NULL};
    char *rest = line;
    char *name;
    size_t len = strlen(line);

    while (len > 0 && (line[len - 1] == '\n' || line[len - 1] == '\r')) {
        line[--len] = '\0';
    }

    name = next_word(&rest);
    if (name == NULL) {
        return cmd;
    }

    if (equals_ignore_case(name, "SET")) {
        cmd.type = CMD_SET;
        cmd.key = next_word(&rest);
        rest = skip_spaces(rest);
        if (cmd.key == NULL || *rest == '\0') {
            cmd.type = CMD_INVALID;
        } else {
            cmd.value = (strcmp(rest, "\"\"") == 0) ? "" : rest;
        }
        return cmd;
    }

    if (equals_ignore_case(name, "GET")) {
        cmd.type = CMD_GET;
    } else if (equals_ignore_case(name, "DELETE") ||
               equals_ignore_case(name, "DEL")) {
        cmd.type = CMD_DELETE;
    } else if (equals_ignore_case(name, "EXISTS")) {
        cmd.type = CMD_EXISTS;
    } else if (equals_ignore_case(name, "SIZE")) {
        cmd.type = CMD_SIZE;
    } else if (equals_ignore_case(name, "CLEAR")) {
        cmd.type = CMD_CLEAR;
    } else if (equals_ignore_case(name, "KEYS")) {
        cmd.type = CMD_KEYS;
    } else if (equals_ignore_case(name, "DUMP")) {
        cmd.type = CMD_DUMP;
    } else if (equals_ignore_case(name, "HELP")) {
        cmd.type = CMD_HELP;
    } else if (equals_ignore_case(name, "EXIT")) {
        cmd.type = CMD_EXIT;
    } else {
        cmd.type = CMD_UNKNOWN;
        return cmd;
    }

    /* GET / DELETE / EXISTS need exactly one key; the others take nothing. */
    if (cmd.type == CMD_GET || cmd.type == CMD_DELETE || cmd.type == CMD_EXISTS) {
        cmd.key = next_word(&rest);
        if (cmd.key == NULL) {
            cmd.type = CMD_INVALID;
        }
    }
    if (next_word(&rest) != NULL) {
        cmd.type = CMD_INVALID;
    }
    return cmd;
}
