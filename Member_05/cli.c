#include "cli.h"
#include "parser.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int g_json_mode = 0;

int cli_json_mode(void)
{
    return g_json_mode;
}

/* ------------------------------------------------------------------ */
/* Minimal JSON string helpers (requests come from Member 7's encoder) */
/* ------------------------------------------------------------------ */

static const char *json_skip_ws(const char *p)
{
    while (*p == ' ' || *p == '\t' || *p == '\n' || *p == '\r') {
        p++;
    }
    return p;
}

/* Parses a JSON string starting at the opening quote. Copies the unescaped
 * characters into @p out and returns a pointer just after the closing quote,
 * or NULL on malformed input. */
static const char *json_parse_string(const char *p, char *out, size_t outsz)
{
    size_t n = 0;

    if (*p != '"') {
        return NULL;
    }
    p++;
    while (*p != '\0') {
        char c = *p++;
        if (c == '"') {
            if (n < outsz) {
                out[n] = '\0';
            }
            return p;
        }
        if (c == '\\') {
            char e = *p++;
            switch (e) {
            case '"':  c = '"';  break;
            case '\\': c = '\\'; break;
            case '/':  c = '/';  break;
            case 'b':  c = '\b'; break;
            case 'f':  c = '\f'; break;
            case 'n':  c = '\n'; break;
            case 'r':  c = '\r'; break;
            case 't':  c = '\t'; break;
            case 'u':  p += 4; c = '?'; break; /* \uXXXX -> placeholder */
            default:   return NULL;
            }
        }
        if (n + 1 < outsz) {
            out[n++] = c;
        }
    }
    return NULL; /* unterminated string */
}

#define JSON_COMMAND_LEN 64
#define JSON_KEY_LEN     256
#define JSON_VALUE_LEN   1024

typedef struct {
    char command[JSON_COMMAND_LEN];
    char key[JSON_KEY_LEN];
    char value[JSON_VALUE_LEN];
    int has_command;
    int has_key;
    int has_value;
} JsonRequest;

/* Skips a JSON value whose first character is at @p (not a string), e.g. a
 * number, true/false/null. Returns a pointer just after the value. Used for
 * members we do not capture (such as "version"). */
static const char *json_skip_value(const char *p)
{
    if (*p == '"') {
        return json_parse_string(p, (char *)"", 1); /* best-effort; caller does not use result */
    }
    if (*p == 't' || *p == 'f' || *p == 'n') {
        while (*p != '\0' && *p != ',' && *p != '}' && *p != ' ' && *p != '\t' &&
               *p != '\n' && *p != '\r') {
            p++;
        }
        return p;
    }
    /* number */
    if (*p == '-' || *p == '+') p++;
    while (*p >= '0' && *p <= '9') p++;
    if (*p == '.') {
        p++;
        while (*p >= '0' && *p <= '9') p++;
    }
    if (*p == 'e' || *p == 'E') {
        p++;
        if (*p == '+' || *p == '-') p++;
        while (*p >= '0' && *p <= '9') p++;
    }
    return p;
}
static int json_parse_request(const char *line, JsonRequest *req)
{
    const char *p;
    memset(req, 0, sizeof *req);

    p = json_skip_ws(line);
    if (*p != '{') {
        return 0;
    }
    p++;

    for (;;) {
        char member[128];
        const char *end;
        char val[1024];

        p = json_skip_ws(p);
        if (*p == '}') {
            return 1; /* empty object or end */
        }
        if (*p == ',') { /* tolerant of stray commas */
            p++;
            continue;
        }

        end = json_parse_string(p, member, sizeof member);
        if (end == NULL) {
            return 0;
        }
        p = end;

        p = json_skip_ws(p);
        if (*p != ':') {
            return 0;
        }
        p++;

        p = json_skip_ws(p);
        if (*p == '"') {
            end = json_parse_string(p, val, sizeof val);
            if (end == NULL) {
                return 0;
            }
            p = end;
            if (strcmp(member, "command") == 0) {
                if (strlen(val) < sizeof req->command) {
                    strcpy(req->command, val);
                    req->has_command = 1;
                }
            } else if (strcmp(member, "key") == 0) {
                if (strlen(val) < sizeof req->key) {
                    strcpy(req->key, val);
                    req->has_key = 1;
                }
            } else if (strcmp(member, "value") == 0) {
                if (strlen(val) < sizeof req->value) {
                    strcpy(req->value, val);
                    req->has_value = 1;
                }
            }
        } else {
            /* Non-string value (e.g. "version":1): skip it. */
            p = json_skip_value(p);
        }

        p = json_skip_ws(p);
        if (*p == ',') {
            p++;
            continue;
        }
        if (*p == '}') {
            return 1;
        }
        return 0;
    }
}

/* ------------------------------------------------------------------ */
/* JSON response output (Member 7 protocol)                           */
/* ------------------------------------------------------------------ */

static void json_write_string(FILE *out, const char *s)
{
    fputc('"', out);
    for (; *s != '\0'; ++s) {
        unsigned char c = (unsigned char)*s;
        switch (c) {
        case '"':  fputs("\\\"", out); break;
        case '\\': fputs("\\\\", out); break;
        case '\b': fputs("\\b", out); break;
        case '\f': fputs("\\f", out); break;
        case '\n': fputs("\\n", out); break;
        case '\r': fputs("\\r", out); break;
        case '\t': fputs("\\t", out); break;
        default:
            if (c < 0x20) {
                fprintf(out, "\\u%04x", c);
            } else {
                fputc(c, out);
            }
            break;
        }
    }
    fputc('"', out);
}

static void json_response(FILE *out, const char *command, int ok,
                          const char *message, const char *value,
                          int exists, int deleted, size_t size,
                          const char **keys, size_t key_count,
                          const char *error)
{
    fprintf(out, "{\"version\":1,\"ok\":%s,\"command\":",
            ok ? "true" : "false");
    json_write_string(out, command);
    if (message != NULL) {
        fputs(",\"message\":", out);
        json_write_string(out, message);
    }
    if (value != NULL) {
        fputs(",\"value\":", out);
        json_write_string(out, value);
    }
    if (exists >= 0) {
        fprintf(out, ",\"exists\":%s", exists ? "true" : "false");
    }
    if (deleted >= 0) {
        fprintf(out, ",\"deleted\":%s", deleted ? "true" : "false");
    }
    fprintf(out, ",\"size\":%zu", size);
    if (keys != NULL) {
        fputs(",\"keys\":[", out);
        for (size_t k = 0; k < key_count; ++k) {
            if (k > 0) {
                fputc(',', out);
            }
            json_write_string(out, keys[k]);
        }
        fputc(']', out);
    }
    if (error != NULL) {
        fputs(",\"error\":", out);
        json_write_string(out, error);
    }
    fputs("}\n", out);
    fflush(out);
}

/* ------------------------------------------------------------------ */
/* JSON response output for DUMP (list of key/value entries)          */
/* ------------------------------------------------------------------ */

static void json_response_dump(FILE *out, const char *command, int ok,
                               const char **keys, const char **values,
                               size_t count, const char *error)
{
    fprintf(out, "{\"version\":1,\"ok\":%s,\"command\":",
            ok ? "true" : "false");
    json_write_string(out, command);
    fprintf(out, ",\"size\":%zu", count);
    fputs(",\"entries\":[", out);
    for (size_t k = 0; k < count; ++k) {
        if (k > 0) {
            fputc(',', out);
        }
        fputs("{\"key\":", out);
        json_write_string(out, keys[k]);
        fputs(",\"value\":", out);
        json_write_string(out, values[k]);
        fputc('}', out);
    }
    fputs("]", out);
    if (error != NULL) {
        fputs(",\"error\":", out);
        json_write_string(out, error);
    }
    fputs("}\n", out);
    fflush(out);
}

/* ------------------------------------------------------------------ */
/* Plain-text mode                                                    */
/* ------------------------------------------------------------------ */

static void print_help(FILE *out)
{
    fprintf(out,
            "Commands:\n"
            "  SET key value   store value (use \"\" for an empty value)\n"
            "  GET key         print the value\n"
            "  DELETE key      remove the key\n"
            "  KEYS            list all keys\n"
            "  DUMP            dump all key/value pairs\n"
            "  EXISTS key      print 1 if the key exists, else 0\n"
            "  SIZE            print the number of keys\n"
            "  CLEAR           remove all keys\n"
            "  HELP            show this help\n"
            "  EXIT            quit\n");
}

static const char *help_text(void)
{
    static char text[512];
    snprintf(text, sizeof text,
             "Supported commands: SET key value, GET key, DELETE key (or DEL key), "
             "KEYS, DUMP, EXISTS key, SIZE, CLEAR, HELP, EXIT. Use \"\" for an empty value.");
    return text;
}

/* ------------------------------------------------------------------ */
/* JSON mode request dispatch                                         */
/* ------------------------------------------------------------------ */

static int cli_execute_json(HashTable *ht, char *line, FILE *out)
{
    JsonRequest req;
    const char *value;
    size_t size;

    (void)line; /* parsed into req below */
    if (!json_parse_request(line, &req)) {
        json_response(out, "", 0, NULL, NULL, -1, -1,
                      ht != NULL ? ht_size(ht) : 0, NULL, 0, "invalid request");
        return 0;
    }

    size = ht != NULL ? ht_size(ht) : 0;

    if (strcmp(req.command, "SET") == 0) {
        if (!req.has_key || !req.has_value) {
            json_response(out, "SET", 0, NULL, NULL, -1, -1, size,
                          NULL, 0, "key and value required");
            return 0;
        }
        if (ht_set(ht, req.key, req.value)) {
            json_response(out, "SET", 1, "Stored", NULL, -1, -1,
                          ht_size(ht), NULL, 0, NULL);
        } else {
            json_response(out, "SET", 0, NULL, NULL, -1, -1, ht_size(ht),
                          NULL, 0, "could not store key");
        }
        return 0;
    }

    if (strcmp(req.command, "GET") == 0) {
        if (!req.has_key) {
            json_response(out, "GET", 0, NULL, NULL, -1, -1, size,
                          NULL, 0, "key required");
            return 0;
        }
        value = ht_get(ht, req.key);
        if (value != NULL) {
            json_response(out, "GET", 1, "Found", value, -1, -1, ht_size(ht), NULL, 0, NULL);
        } else {
            json_response(out, "GET", 0, NULL, NULL, -1, -1, ht_size(ht),
                          NULL, 0, "key not found");
        }
        return 0;
    }

    if (strcmp(req.command, "DELETE") == 0 || strcmp(req.command, "DEL") == 0) {
        if (!req.has_key) {
            json_response(out, req.command, 0, NULL, NULL, -1, -1, size,
                          NULL, 0, "key required");
            return 0;
        }
        if (ht_delete(ht, req.key)) {
            json_response(out, req.command, 1, "Deleted", NULL, -1, 1,
                          ht_size(ht), NULL, 0, NULL);
        } else {
            json_response(out, req.command, 0, NULL, NULL, -1, 0,
                          ht_size(ht), NULL, 0, "key not found");
        }
        return 0;
    }

    if (strcmp(req.command, "EXISTS") == 0) {
        if (!req.has_key) {
            json_response(out, "EXISTS", 0, NULL, NULL, -1, -1, size,
                          NULL, 0, "key required");
            return 0;
        }
        json_response(out, "EXISTS", 1, NULL, NULL,
                      ht_exists(ht, req.key), -1, ht_size(ht), NULL, 0, NULL);
        return 0;
    }

    if (strcmp(req.command, "SIZE") == 0) {
        json_response(out, "SIZE", 1, NULL, NULL, -1, -1, ht_size(ht), NULL, 0, NULL);
        return 0;
    }

    if (strcmp(req.command, "CLEAR") == 0) {
        ht_clear(ht);
        json_response(out, "CLEAR", 1, "Cleared all entries", NULL, -1, -1,
                      ht_size(ht), NULL, 0, NULL);
        return 0;
    }

    if (strcmp(req.command, "HELP") == 0) {
        json_response(out, "HELP", 1, help_text(), NULL, -1, -1,
                      ht_size(ht), NULL, 0, NULL);
        return 0;
    }

    if (strcmp(req.command, "EXIT") == 0) {
        json_response(out, "EXIT", 1, "bye", NULL, -1, -1, ht_size(ht), NULL, 0, NULL);
        return 1;
    }

    if (strcmp(req.command, "KEYS") == 0) {
        static const char *empty_keys[] = { NULL };
        char **keys = NULL;
        int count = ht_keys(ht, &keys);
        if (keys == NULL && size > 0) {
            /* Allocation failure while collecting keys. */
            json_response(out, "KEYS", 0, NULL, NULL, -1, -1, size,
                          NULL, 0, "out of memory");
            return 0;
        }
        json_response(out, "KEYS", 1, NULL, NULL, -1, -1, size,
                      keys != NULL ? (const char **)keys : empty_keys,
                      keys != NULL ? (size_t)count : 0, NULL);
        if (keys != NULL) {
            for (int k = 0; k < count; ++k) {
                free(keys[k]);
            }
            free(keys);
        }
        return 0;
    }

    if (strcmp(req.command, "DUMP") == 0) {
        char **keys = NULL;
        char **values = NULL;
        int count = ht_keys(ht, &keys);
        if (keys == NULL && size > 0) {
            /* Allocation failure while collecting keys. */
            json_response_dump(out, "DUMP", 0, NULL, NULL, 0,
                               "out of memory");
            return 0;
        }
        values = malloc((size_t)(count > 0 ? count : 1) * sizeof(char *));
        if (values == NULL && count > 0) {
            for (int k = 0; k < count; ++k) free(keys[k]);
            free(keys);
            json_response_dump(out, "DUMP", 0, NULL, NULL, 0,
                               "out of memory");
            return 0;
        }
        int ok = 1;
        for (int k = 0; k < count; ++k) {
            const char *v = ht_get(ht, keys[k]);
            if (v == NULL) {
                ok = 0;
                break;
            }
            values[k] = (char *)v; /* borrowed pointer, do not free */
        }
        json_response_dump(out, "DUMP", ok,
                           keys != NULL ? (const char **)keys : NULL,
                           values != NULL ? (const char **)values : NULL,
                           (size_t)(ok ? count : 0), NULL);
        if (keys != NULL) {
            for (int k = 0; k < count; ++k) free(keys[k]);
            free(keys);
        }
        free(values);
        return 0;
    }

    json_response(out, req.command, 0, NULL, NULL, -1, -1, ht_size(ht),
                  NULL, 0, "unknown command");
    return 0;
}

int cli_execute(HashTable *ht, char *line, FILE *out)
{
    if (g_json_mode) {
        return cli_execute_json(ht, line, out);
    }

    {
        Command cmd = parse_command(line);
        const char *value;

        switch (cmd.type) {
        case CMD_EMPTY:
            break;
        case CMD_SET:
            if (ht_set(ht, cmd.key, cmd.value)) {
                fprintf(out, "OK\n");
            } else {
                fprintf(out, "ERROR could not store key\n");
            }
            break;
        case CMD_GET:
            value = ht_get(ht, cmd.key);
            if (value != NULL) {
                fprintf(out, "VALUE %s\n", value);
            } else {
                fprintf(out, "NOT_FOUND\n");
            }
            break;
        case CMD_DELETE:
            if (ht_delete(ht, cmd.key)) {
                fprintf(out, "DELETED\n");
            } else {
                fprintf(out, "NOT_FOUND\n");
            }
            break;
        case CMD_EXISTS:
            fprintf(out, "%d\n", ht_exists(ht, cmd.key));
            break;
        case CMD_SIZE:
            fprintf(out, "%lu\n", (unsigned long)ht_size(ht));
            break;
        case CMD_CLEAR:
            ht_clear(ht);
            fprintf(out, "OK\n");
            break;
        case CMD_KEYS: {
            char **keys = NULL;
            int count = ht_keys(ht, &keys);
            if (count > 0 && keys != NULL) {
                for (int k = 0; k < count; ++k) {
                    fprintf(out, "%s\n", keys[k]);
                }
                for (int k = 0; k < count; ++k) {
                    free(keys[k]);
                }
                free(keys);
            }
            break;
        }
        case CMD_DUMP: {
            char **keys = NULL;
            char **values = NULL;
            int count = ht_keys(ht, &keys);
            if (keys == NULL && count > 0) {
                /* Allocation failure while collecting keys. */
                fprintf(out, "=== STORE DUMP ===\n\n");
                fprintf(out, "ERROR: out of memory\n");
                fprintf(out, "\n------------------\n");
                fprintf(out, "Total Entries: 0\n");
                break;
            }
            values = malloc((size_t)(count > 0 ? count : 1) * sizeof(char *));
            if (values == NULL && count > 0) {
                for (int k = 0; k < count; ++k) free(keys[k]);
                free(keys);
                fprintf(out, "=== STORE DUMP ===\n\n");
                fprintf(out, "ERROR: out of memory\n");
                fprintf(out, "\n------------------\n");
                fprintf(out, "Total Entries: 0\n");
                break;
            }
            fprintf(out, "=== STORE DUMP ===\n\n");
            if (count == 0) {
                fprintf(out, "The table is empty.\n");
            } else {
                for (int k = 0; k < count; ++k) {
                    const char *v = ht_get(ht, keys[k]); /* borrowed pointer */
                    if (v == NULL) {
                        v = ""; /* defensive: should not happen */
                    }
                    fprintf(out, "%-16s : %s\n", keys[k], v);
                }
                for (int k = 0; k < count; ++k) {
                    free(keys[k]);
                }
                free(keys);
            }
            fprintf(out, "\n------------------\n");
            fprintf(out, "Total Entries: %d\n", count);
            free(values);
            break;
        }
        case CMD_HELP:
            print_help(out);
            break;
        case CMD_EXIT:
            fprintf(out, "BYE\n");
            fflush(out);
            return 1;
        case CMD_INVALID:
            fprintf(out, "ERROR wrong arguments, type HELP\n");
            break;
        case CMD_UNKNOWN:
        default:
            fprintf(out, "ERROR unknown command, type HELP\n");
            break;
        }
        fflush(out);
        return 0;
    }
}

int cli_run(FILE *in, FILE *out, int show_prompt, int json_mode)
{
    char line[CLI_MAX_LINE];
    HashTable *ht = ht_create(0);

    g_json_mode = json_mode;

    if (ht == NULL) {
        fprintf(out, "ERROR could not create table\n");
        return 1;
    }

    for (;;) {
        if (show_prompt) {
            fprintf(out, "> ");
            fflush(out);
        }
        if (fgets(line, sizeof line, in) == NULL) {
            break;
        }
        if (strchr(line, '\n') == NULL && !feof(in)) {
            int c;
            while ((c = fgetc(in)) != '\n' && c != EOF) {
            }
            fprintf(out, "ERROR line too long\n");
            fflush(out);
            continue;
        }
        /* In JSON mode, blank lines produce no response. */
        if (g_json_mode) {
            char *p = line;
            while (*p == ' ' || *p == '\t') p++;
            if (*p == '\n' || *p == '\r' || *p == '\0') {
                continue;
            }
        }
        if (cli_execute(ht, line, out)) {
            break;
        }
    }

    ht_destroy(ht);
    return 0;
}
