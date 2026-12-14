/*
 * Member 8 - System testing: benchmark.c
 *
 * CPU-time benchmark of the CLI command handler (cli_execute) across SET,
 * GET, EXISTS and DELETE phases through the public Member 5 CLI API.
 * Links against the full core + CLI objects (APP_OBJS).
 */

#include "cli.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#define DEFAULT_COUNT 10000
#define LINE_BUFFER 256

static double run_phase(HashTable *ht, FILE *sink, const char *operation,
                        size_t count)
{
    char line[LINE_BUFFER];
    size_t i;
    clock_t start = clock();

    for (i = 0; i < count; ++i) {
        if (strcmp(operation, "SET") == 0) {
            snprintf(line, sizeof line, "SET key%lu value%lu",
                     (unsigned long)i, (unsigned long)i);
        } else if (strcmp(operation, "GET") == 0 ||
                   strcmp(operation, "EXISTS") == 0 ||
                   strcmp(operation, "DELETE") == 0) {
            snprintf(line, sizeof line, "%s key%lu", operation,
                     (unsigned long)i);
        } else {
            return -1.0;
        }
        (void)cli_execute(ht, line, sink);
    }

    return (double)(clock() - start) / (double)CLOCKS_PER_SEC;
}

int main(int argc, char **argv)
{
    size_t count = DEFAULT_COUNT;
    HashTable *ht;
    FILE *sink;
    double set_time, get_time, exists_time, delete_time;

    if (argc > 1) {
        char *end = NULL;
        unsigned long parsed = strtoul(argv[1], &end, 10);
        if (end == argv[1] || *end != '\0' || parsed == 0) {
            fprintf(stderr, "Usage: %s [positive-key-count]\n", argv[0]);
            return EXIT_FAILURE;
        }
        count = (size_t)parsed;
    }

    sink = tmpfile();
    if (sink == NULL) {
        perror("tmpfile");
        return EXIT_FAILURE;
    }
    ht = ht_create(0);
    if (ht == NULL) {
        fprintf(stderr, "Could not create hash table\n");
        fclose(sink);
        return EXIT_FAILURE;
    }

    set_time = run_phase(ht, sink, "SET", count);
    rewind(sink);
    get_time = run_phase(ht, sink, "GET", count);
    rewind(sink);
    exists_time = run_phase(ht, sink, "EXISTS", count);
    rewind(sink);
    delete_time = run_phase(ht, sink, "DELETE", count);

    printf("Keys: %lu\n", (unsigned long)count);
    printf("SET CPU time: %.6f seconds\n", set_time);
    printf("GET CPU time: %.6f seconds\n", get_time);
    printf("EXISTS CPU time: %.6f seconds\n", exists_time);
    printf("DELETE CPU time: %.6f seconds\n", delete_time);

    ht_destroy(ht);
    fclose(sink);
    return EXIT_SUCCESS;
}
