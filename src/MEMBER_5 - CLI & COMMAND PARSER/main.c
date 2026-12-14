#include <stdio.h>
#include <string.h>

#include "cli.h"

/* Pass --no-prompt when another program (the GUI) drives the CLI.
 * Pass --json to emit JSON Lines responses (Member 7 protocol) instead of
 * plain text. No prompts are printed in JSON mode. */
int main(int argc, char *argv[])
{
    int show_prompt = 1;
    int json_mode = 0;
    int i;

    for (i = 1; i < argc; ++i) {
        if (strcmp(argv[i], "--no-prompt") == 0) {
            show_prompt = 0;
        } else if (strcmp(argv[i], "--json") == 0) {
            json_mode = 1;
            show_prompt = 0;
        }
    }

    return cli_run(stdin, stdout, show_prompt, json_mode);
}
