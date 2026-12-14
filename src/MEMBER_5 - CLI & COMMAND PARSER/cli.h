#ifndef CLI_H
#define CLI_H

#include <stdio.h>

#include "hash_table.h"
#include "operations.h"
#include "management.h"

#define CLI_MAX_LINE 1024

/* Executes one command line and writes the response to out.
 * Returns 1 when the command was EXIT, otherwise 0. */
int cli_execute(HashTable *ht, char *line, FILE *out);

/* Runs the command loop until EXIT or end of input.
 * When json_mode is set, responses are emitted as JSON Lines (Member 7
 * protocol) and no prompts are printed.
 * Returns the process exit code (0 = ok, 1 = could not create the table). */
int cli_run(FILE *in, FILE *out, int show_prompt, int json_mode);

/* Returns 1 when the CLI is running in JSON Lines mode, 0 otherwise.
 * Used by cli_execute to choose the response format without changing its
 * signature (keeps the Member 5 unit tests calling it directly unchanged). */
int cli_json_mode(void);

#endif /* CLI_H */
