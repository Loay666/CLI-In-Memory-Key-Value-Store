# Member 5 — CLI Report

## Scope

Member 5 owns the command-line interface: `main.c`, `cli.h`, `cli.c`,
`parser.h`, `parser.c` in `src/MEMBER_5 - CLI & COMMAND PARSER/`. The CLI
creates exactly one `HashTable` per process with `ht_create()` and destroys it
with `ht_destroy()` on exit. Parsing lives in `parser.c`, command dispatch and
output in `cli.c`; `main.c` only starts the loop.

## Commands

`SET key value`, `GET key`, `DELETE key`, `EXISTS key`, `SIZE`, `CLEAR`,
`HELP`, `EXIT`. Commands are case-insensitive. `SET key ""` stores an empty
value; empty keys are rejected. Duplicate `SET` updates the existing key.

## Modes

- Default / `--no-prompt`: plain-text, human-readable responses (`OK`,
  `VALUE ...`, `DELETED`, `NOT_FOUND`, `1`/`0`, size number, `BYE`), optional
  prompt. Used by interactive sessions and Member 8's process-level tests.
- `--json`: JSON Lines responses matching Member 7's protocol
  (`{"version":1,"ok":bool,...}`), no prompts. This is the transport the GUI
  (Member 6) uses through Member 7's controller to drive the real C process.

JSON mode parses structured request objects and emits structured responses
(including `size`, `exists`, `deleted`, `value`, `error` fields), with JSON
string escaping for keys and values.

## Behaviour

Follows `hash_table.h`: empty key rejected, empty value accepted, NULL arguments
failed safely, `ht_set()`/`ht_delete()` failures reported, table unchanged on
allocation failure.

## Tests

`tests/MEMBER_5 - CLI TESTS/test_cli.c` covers the parser and command-level
behaviour (SET/GET/DELETE/EXISTS/SIZE/CLEAR/HELP/EXIT/unknown/invalid).
