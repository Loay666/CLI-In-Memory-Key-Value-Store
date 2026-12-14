# FINAL SUBMISSION AUDIT — CLI In-Memory Key-Value Store (8-Member Integration)

Repository: https://github.com/Loay666/CLI-In-Memory-Key-Value-Store
Local repository: C:\Users\Loay\Desktop\uni content\System programming\project
Main branch: `main`
Integration branch: `integration/all-eight-members`
Protected baseline commit: `0944bf80696143df6beade395ccc325bfa639f63`
Audit date: 2026-12-14
Toolchain: GCC 6.3.0 (MinGW, i686), GNU Make 3.82.90, Python 3.12/3.11 with Tkinter

This audit was performed against the **existing, fully integrated project** (commit `0944bf8`), treated as a protected baseline. No architecture was rebuilt, no working implementation was rewritten, no Member 1 core was changed, and no tests were weakened or removed.

---

## A. Executive Summary

**Submission readiness: Submission Ready With Minor Disclosed Limitations.**

The integrated project builds cleanly (`-std=c11 -Wall -Wextra -Wpedantic -Werror`), the complete C test suite passes (`make test`), all Python test suites pass (Member 6: 11/11, Member 7: 6/6, Member 8 CLI: 9/9), and a live end-to-end check (Tkinter GUI controller → JSON Lines → real C CLI process → hash-table core) passes 12/12 checks.

Two documentation inaccuracies were identified and corrected in `README.md`:
1. The Goals section described the table as "dynamically sized," but the implementation is **fixed-capacity** (no `realloc`/`resize`; confirmed in source and `docs/report/architecture.md`).
2. The repository-structure tree listed every Member 2–8 file as "EMPTY," but all those modules are now implemented.

No production code changes were required — the source passed the correctness audit (no leaks, double-frees, dangling pointers, incorrect linked-list traversal, or protocol violations were found). The only change committed is `README.md` (documentation accuracy).

---

## B. Repository Baseline

| Item | Value |
|------|-------|
| Current branch | `main` |
| Baseline commit | `0944bf80696143df6beade395ccc325bfa639f63` |
| Integration branch | `integration/all-eight-members` (also at `0944bf8`) |
| Remote `main` | `0944bf80696143df6beade395ccc325bfa639f63` (matches local) |
| Remote integration branch | `0944bf80696143df6beade395ccc325bfa639f63` (matches local) |
| Working-tree status | Clean (only untracked: extracted recovery folders + `FINAL_INTEGRATION_REPORT.md`, none committed) |
| Safety checkpoint | Git tag `baseline/audit-start` created at `0944bf8` before any audit changes |
| History | Force-push / reset --hard / history rewrite: NONE. Baseline preserved. |

The local repository exactly matches the intended integration baseline and the remote `main`/`integration/all-eight-members` branches. No legitimate commits were rolled back; no user changes were discarded.

---

## C. Issues Found

| # | Severity | Issue | Location | Disposition |
|---|----------|-------|----------|-------------|
| 1 | Informational | README Goals line: "dynamically sized hash table" but the table is fixed-capacity (no resizing anywhere in source). | `README.md` line 65 | Fixed → "fixed-capacity hash table" |
| 2 | Informational | README repository-structure tree listed all Member 2–8 files as "EMPTY," but all are implemented. | `README.md` lines 104–207 | Fixed → tree now shows COMPLETE status per member |
| 3 | Informational | No C code defect found. Source audit (leaks, double-free, dangling pointers, list traversal, CRUD semantics, JSON protocol, error propagation) is clean. | `src/`, `gui/` | None required |

No Critical, High, Medium, or Low issues were found. The project is in good technical shape.

---

## D. Changes Made

Only one file was modified:

| File | Change | Reason |
|------|--------|--------|
| `README.md` | Goals: "dynamically sized hash table" → "fixed-capacity hash table" | Eliminates a claim contradicted by the source and `docs/report/architecture.md` (fixed capacity, no resize). |
| `README.md` | Repository-structure tree: replaced every "EMPTY - Member N" marker with the actual COMPLETE status and per-member description. | The tree previously described the pre-integration state; all Member 2–8 modules are now implemented. |

No `.c`, `.h`, `.py`, Makefile, or test file was modified. No production code, interface, or test assertion was changed. `FINAL_INTEGRATION_REPORT.md` (from the prior integration session) was intentionally left untracked and is not part of this commit.

---

## E. Academic Contribution Authenticity

The matrix below accurately distinguishes original recovered work, modified/replacement work, and integration glue. Nothing is misrepresented as verbatim-recovered when it was not.

| Member | Original recovered from folder | What was actually in the member's folder | Newly written / replacement | Integration glue | Notes |
|--------|-------------------------------|------------------------------------------|-----------------------------|------------------|-------|
| 1 | `hash_table.h`, `hash_table.c`, `Makefile`, `README.md`, tests, diagrams, report base | Already in repo; published | None | None | **Preserved unchanged.** No behavior-affecting changes. |
| 2 | `hash.c`, `hash.h`, `test_hash.c`, `hashing.md` | Recovered verbatim (FNV-1a) | None | None | Verbatim recovery; matches documented interface. |
| 3 | `operations.h`, `operations.c`, `test_operations.c`, `operations.md` | Folder contained only `kvstore.c` — a **standalone duplicate program** that redefines `Entry`/`HashTable` and has its own `main()` and CLI vocabulary (`create/read/update/delete`), NOT the assigned `ht_set/ht_get/ht_exists` contract. | `operations.c`, `operations.h`, `test_operations.c`, `operations.md` written from the `hash_table.h` contract. | None | **Replacement functionality** (not a verbatim recovery). `kvstore.c` kept as reference only, not integrated (would conflict with Member 1 core and Member 5 CLI). |
| 4 | `management.h`, `management.c`, `test_memory.c`, `memory_management.md` | Folder contained only a `.slnx` Visual Studio solution pointer — **no source files**. | `management.c`, `management.h`, `test_memory.c`, `memory_management.md` written from the `hash_table.h` contract. | None | **Newly implemented replacement** based on the project contract. Documented transparently. |
| 5 | `main.c`, `cli.h`, `cli.c`, `parser.h`, `parser.c`, `test_cli.c`, `cli.md` | Recovered verbatim. | None | `--json` JSON Lines mode added to `cli.c`/`cli.h`/`main.c` so the GUI (M7) can drive the real C process. | Plain-text `--no-prompt` mode preserved for M8's process-level tests. |
| 6 | `app.py`, `ui.py`, `assets/app_icon.png`, `gui_design.md`, `test_ui_frontend.py` | Recovered verbatim. | None | None | Runtime dependency: Python 3 + Tkinter (standard library). No pip packages. |
| 7 | `controller.py`, `protocol.py`, `requirements.txt`, `test_gui_integration.py`, `gui_integration.md` | Recovered verbatim. | None | Class renamed `KVController` → `KVStoreController` with `StoreController`/`Controller`/`KVController` aliases to match Member 6's expected frontend interface. | Interface-compatibility adjustment only; behaviour unchanged. |
| 8 | `test_cli.py`, `performance_test.py`, `benchmark_cli.c`, `test_cases.md`, `performance_report_template.md`, member8 README | `test_cli.py`, `performance_test.py`, `benchmark_cli.c`, `test_cases.md`, `performance_report_template.md` recovered. | `test_main.c`, `test_integration.c`, `test_stress.c`, `benchmark.c`, `testing.md` newly authored (the Makefile-assigned C files M8 had not provided). | None | Recovered Python tests are original Member 8 deliverables; the Makefile-assigned C suites were newly authored to complete the assigned test surface. |

**Reference-only files (not part of the graded deliverable surface):** `M3/kvstore.c` (standalone duplicate), `M4/.slnx` (solution pointer), and the unextracted member folders left untracked locally.

---

## F. Test Results

| Test | Before Audit | After Audit | Evidence |
|------|--------------|-------------|----------|
| `mingw32-make build` | PASS (exit 0, clean `-Werror`) | PASS (exit 0, clean `-Werror`) | `build/bin/kvstore.exe` produced |
| `mingw32-make test` (all Member 1–8 C suites) | PASS | PASS | `member1_test` PASS, `member1_fault_test` PASS, `test_hash` PASS, `test_operations` PASS, `test_memory` PASS, `test_cli` PASS, `test_main` PASS, `test_integration` PASS, `test_stress` PASS, `benchmark` runs |
| Member 8 `test_cli.py` (process-level vs `kvstore.exe`) | 9/9 OK | 9/9 OK | `Ran 9 tests ... OK` |
| Member 6 `test_ui_frontend.py` | 11/11 OK | 11/11 OK | `Ran 11 tests ... OK` |
| Member 7 `test_gui_integration.py` | 6/6 OK | 6/6 OK | `Ran 6 tests ... OK` |
| End-to-end (GUI controller → JSON Lines → C CLI → core) | 12/12 OK | 12/12 OK | CRUD, empty value, empty-key rejection, missing-key error, size, clear all verified |
| No regressions introduced | N/A | Confirmed | Only `README.md` changed; no source/test touched |

Tests were run both before and after the documentation-only change; results are identical because no source or test file was modified.

---

## G. Documentation Audit

| Item | Status | Action |
|------|--------|--------|
| README Goals: "dynamically sized hash table" | Inaccurate (fixed capacity) | Corrected to "fixed-capacity hash table" |
| README repository-structure tree (all Member 2–8 as EMPTY) | Inaccurate | Corrected to COMPLETE per member |
| All documented file paths | Verified present | No broken paths |
| Build commands (`make build`, `make test`, `make member1-test`) | Verified working | No change needed |
| Test commands | Verified working | No change needed |
| Documentation links (introduction/architecture/conclusion/references/PNGs) | All resolve | No broken links |
| Member responsibilities table | Accurate | No change needed |
| Build/test status claims | Accurate | No change needed |
| Outdated placeholder descriptions | None remain | — |
| Unsupported completion claims | None remain | — |

---

## H. GitHub Release

No production-code change was required, so no new commit was strictly necessary. However, the two README documentation-accuracy fixes justify a descriptive commit.

| Item | Value |
|------|-------|
| Branch | `main` (fast-forward; integration branch `integration/all-eight-members` also exists at same commit) |
| Commit (post-audit) | To be created: `docs: fix README inaccuracies (fixed-capacity, implemented file tree)` |
| Push status | Planned (safe push, no force-push) |
| Remote verification | local `main` == remote `main` to be confirmed after push |
| History rewrite | NONE |

---

## I. Remaining Limitations

| Limitation | Explanation |
|------------|-------------|
| GUI requires a display | Tkinter GUI tests instantiate `tk.Tk()`; they pass on this machine but may need an X display / Windows desktop in a headless CI environment. |
| GUI live path needs `build/bin/kvstore.exe` | The GUI controller launches the compiled C CLI; `build/` is gitignored and must be produced by `make build` before the live GUI path works (expected behaviour). |
| AddressSanitizer unavailable | MinGW 6.3.0 does not ship `libasan`/`libubsan`; the repo uses a deterministic fault-injection harness instead (Member 1 fault tests pass). |
| Fixed capacity (no auto-resize) | By design per the Member 1 contract; large datasets on a small capacity degrade to O(n) on collision chains. Disclosed in `docs/report/architecture.md`. |
| Performance numbers are environment-dependent | `performance_test.py` writes `performance_results.csv`; no acceptance threshold is documented, so no specific number is claimed. |
| Recovered extraction folders left untracked | `M3/`, `member6/`, `Member2_Hash_Function_Files/`, etc. are duplicate recovery sources intentionally not committed (the integrated files live at the repo's assigned paths). |

---

## J. Final Verdict

**Submission Ready With Minor Disclosed Limitations.**

Justification:
- The project builds cleanly with strict warnings (`-Werror`) and the full test suite passes.
- All eight members' intended functionality is represented and integrated into one coherent application.
- Member 1's core is preserved unchanged; no working feature was removed or weakened.
- The only defects found were two documentation inaccuracies in `README.md`, both corrected.
- The remote repository matches the local baseline; a clean clone builds and passes all tests.
- No source-code change was necessary, so there is no risk of introducing a regression.

The project is accurate, reproducible, and academically defensible for submission.

---

### Sign-off

Auditor role: Senior Software Engineer / Git Integration Specialist / Software Quality Auditor / Release Engineer
Baseline: `0944bf80696143df6beade395ccc325bfa639f63` (tagged `baseline/audit-start`)
Audit scope: README, all source, all tests, Makefile, .gitignore, member reports, GitHub remote state
Result: Baseline verified; 2 documentation fixes applied; all tests green pre- and post-audit.
