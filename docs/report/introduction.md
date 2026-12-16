# Introduction

## Background

A key-value store is one of the simplest and most widely used data abstractions
in computing. Operating systems, databases, caches, configuration systems and
web services all rely on the ability to associate a key with a value and later
retrieve, update or remove it efficiently.

For small in-memory workloads, a hash table is the natural implementation. It
offers average-case constant-time insertion, lookup and deletion when the hash
function distributes keys well. When two keys map to the same bucket, the
implementation must resolve the collision; this project uses **separate
chaining**, where every bucket is the head of a linked list of entries.

The project also exposes the store through two interfaces:

1. a **command-line interface (CLI)** written in C, suitable for scripts and
   direct use; and
2. a **Python Tkinter GUI** that drives the real C process rather than
   reimplementing the data structure.

The work is divided among eight team members so that the data structure,
hashing, operations, memory management, CLI, GUI frontend, GUI backend and
system testing can be developed in parallel. That parallel structure only works
if the shared types and function signatures are fixed up front. Member 1
therefore owns the shared API, the hash-table lifecycle, the build system and
the integration documentation.

## Problem statement

Building a key-value store as a team raises several concrete problems:

- **Interface drift.** If each member defines their own `Entry` or `HashTable`,
  the translation units will disagree about layout and the project will not
  link or will fail at runtime.
- **Unclear ownership.** Strings copied into the table, strings returned to
  callers, and nodes removed from collision chains must have exactly one owner.
  Ambiguous ownership causes leaks, double frees and dangling pointers.
- **Partial implementations.** Empty or stubbed modules can make a build appear
  successful while core behaviour is missing. The build must fail honestly.
- **Edge cases.** Null pointers, empty keys, empty values, duplicate keys,
  impossible capacities and allocation failures must have documented,
  consistent behaviour.
- **Collision handling.** A hash table without a deliberate collision strategy
  is not a hash table. Separate chaining must be implemented, tested and
  explained.
- **Integration.** The GUI must talk to the C core through a persistent process
  and a structured protocol. It must not create a second, Python-only store.

## Project objectives

1. Implement a dynamic hash table in C11 with separate chaining, an array of
   bucket heads, dynamically allocated entries, and owned copies of keys and
   values.
2. Publish a single shared header, `hash_table.h`, that defines `Entry`,
   `HashTable`, `HT_DEFAULT_CAPACITY` and every public function signature.
3. Assign every function to exactly one owner and keep module boundaries
   explicit.
4. Specify memory ownership and error behaviour precisely enough that Members
   2–8 can implement their modules without changing the core.
5. Provide a build system that handles the required directory names (which
   contain spaces and `&`), supports object files and dependency tracking, and
   fails rather than silently ignoring missing modules.
6. Verify the Member 1 core with normal, edge-case, NULL, capacity and
   allocation-failure tests.
7. Produce architecture and flowchart diagrams plus documentation that explains
   the design, the contracts and the integration path.
8. Leave every file owned by Members 2–8 empty so that those members can start
   from a clean, conflict-free baseline.

## Scope

### In scope

- In-memory storage of string keys and string values.
- A configurable initial bucket count with a documented default.
- Separate-chaining collision resolution.
- `SET`, `GET`, `EXISTS`, `DELETE`, `SIZE` and `CLEAR` semantics.
- A CLI command loop and parser.
- A Tkinter GUI that communicates with the C core through a persistent child
  process.
- Unit, integration, stress and performance testing.
- Documentation of design, ownership, module boundaries and test results.

### Out of scope

- Persistent storage on disk or in a database.
- Network protocols, remote clients or multi-user access.
- Multi-threaded or concurrent access. The core is single-threaded.
- Automatic resizing/rehashing. The initial capacity is fixed for the lifetime
  of a table; resizing may be proposed later but is not part of this contract.
- Encryption, authentication or access control.
- Production deployment and packaging.

## Intended audience

This report is written for the course instructor, the eight project members,
and any developer who needs to compile, test or extend the store. All eight
members have since implemented their modules; `docs/report/architecture.md`
documents the shared contracts they were built against, and
`docs/PROJECT_REPORT.md` is the complete academic project report for the
integrated system.

## Document map

- `docs/report/architecture.md` — system architecture, data structure, module
  boundaries, shared API and per-member integration instructions.
- `docs/report/conclusion.md` — project goals versus the actual current state.
- `docs/PROJECT_REPORT.md` — complete academic project report (requirements,
  design, implementation, testing, results, limitations).
- `docs/report/references.md` — sources for C, GCC, hash tables, separate
  chaining, Python and Tkinter.
- `Member_01/architecture.png` — layered architecture.
- `Member_01/flowchart.png` — command execution flow.
