# Member 8 — Functional Test Cases

| ID | Area | Input / action | Expected result |
|---|---|---|---|
| TC01 | Startup | Start CLI | Process starts and accepts commands |
| TC02 | SET | `SET name Omar` | `OK` |
| TC03 | GET | `GET name` after TC02 | `VALUE Omar` |
| TC04 | SET/update | `SET name Ahmed` | `OK`; later GET returns `VALUE Ahmed` |
| TC05 | Missing key | `GET absent` | `NOT_FOUND` |
| TC06 | EXISTS true | `EXISTS name` when present | `1` |
| TC07 | EXISTS false | `EXISTS absent` | `0` |
| TC08 | DELETE existing | `DELETE name` | `DELETED` |
| TC09 | DELETE missing | Delete same key again | `NOT_FOUND` |
| TC10 | SIZE | Empty table then insert two distinct keys | `0`, then `2` |
| TC11 | CLEAR | Insert keys, run `CLEAR`, then `SIZE` | `OK`, then `0` |
| TC12 | Multiword value | `SET message hello world` | `OK`; GET returns `VALUE hello world` |
| TC13 | Empty value | `SET empty ""` | `OK`; GET returns `VALUE ` |
| TC14 | Invalid arguments | `GET` or `SET key` | `ERROR wrong arguments, type HELP` |
| TC15 | Unknown command | `HELLO` | `ERROR unknown command, type HELP` |
| TC16 | Case-insensitive command | `set k v`, `get k` | `OK`, then `VALUE v` |
| TC17 | Help | `HELP` | Help text lists supported commands |
| TC18 | Exit | `EXIT` | `BYE`, process exits with code 0 |
| TC19 | Collision handling | Insert keys chosen by core team to share a bucket | Every key remains retrievable |
| TC20 | Large dataset | Insert/retrieve many distinct keys | All values correct; no crash |
| TC21 | Memory cleanup | Exit after populated table | Clean process exit; run under a leak checker |
| TC22 | Input boundary | Long input line near CLI_MAX_LINE | No crash; defined error/handling |
| TC23 | KEYS | `KEYS` on empty table, then after SETs, after DELETE, after CLEAR | No output when empty; otherwise one line per stored key; deleted keys absent |
| TC24 | DEL alias | `DEL key` | Same behaviour as `DELETE key` (`DELETED` / `NOT_FOUND`) |

## Notes

- The existing Member 5 `test_cli.c` already contains parser and command-level checks. Member 8's Python suite adds process-level testing through the actual executable.
- Collision-specific keys should be generated using the final hash function and table capacity from Members 1–2; these details are not present completely in the supplied ZIP.
- Memory-leak and peak-memory measurements must be collected on the completed executable, not inferred from source inspection.
