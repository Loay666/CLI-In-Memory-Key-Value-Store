#ifndef PARSER_H
#define PARSER_H

typedef enum {
    CMD_EMPTY,
    CMD_SET,
    CMD_GET,
    CMD_DELETE,
    CMD_EXISTS,
    CMD_SIZE,
    CMD_CLEAR,
    CMD_KEYS,
    CMD_DUMP,
    CMD_HELP,
    CMD_EXIT,
    CMD_UNKNOWN,
    CMD_INVALID
} CommandType;

typedef struct {
    CommandType type;
    const char *key;   /* points into the parsed line, or NULL */
    const char *value; /* points into the parsed line, or NULL */
} Command;

/* Parses one input line in place (the line is modified).
 * SET key value  -> value is the rest of the line; "" means empty value.
 * CMD_INVALID means a known command with wrong arguments. */
Command parse_command(char *line);

#endif /* PARSER_H */
