# Member 01 — Hash Table Core & Data Structure Lifecycle

**Language:** C  
**Role:** Core data structure and lifecycle management

## Responsibility

Member 1 owns the hash table data structure (`Entry` and `HashTable`), its lifecycle
(`ht_create`, `ht_destroy`), the shared API contract header (`hash_table.h`), and
the memory-ownership / behavioural contract that all other members must follow.

## Files Included

| File | Description |
|------|-------------|
| `hash_table.h` | Shared API contract — `Entry`, `HashTable`, all function signatures, memory ownership and behavioural rules |
| `hash_table.c` | Implementation of `ht_create()` and `ht_destroy()` |
| `test_hash_table.c` | Member 1 test harness: lifecycle, fault-injection, NULL handling, impossible capacity |
| `architecture.png` | Layered architecture diagram |
| `flowchart.png` | Command execution flowchart |

## How the Component Works

The hash table uses **separate chaining**: each bucket is the head of a singly
linked list of `Entry` nodes. `ht_create()` allocates the `HashTable` and a
bucket array (calloc'd to NULL). `ht_destroy()` walks every bucket, frees all
entries, then frees the bucket array and the table itself.

## Memory Ownership

The `HashTable` owns every stored key and value. `ht_set()` must store its own
copies. `ht_get()` returns a borrowed pointer that must never be freed by the
caller. Every allocation failure must leave the table in a valid, uncorrupted
state.

## Dependencies

- C11 compiler (`gcc -std=c11`)
- No dependencies on other members (this is the foundation layer)

## Connection to the Integrated Project

All other members (2–5, 8) include `hash_table.h` and implement against its
contract. Member 1's `hash_table.c` is compiled and linked into the integrated
application via the `Integration/Makefile`. Member 1's code is **preserved
unchanged** from the original repository.

## Tests

Run from `Integration/`:
```
mingw32-make member1-test
```
