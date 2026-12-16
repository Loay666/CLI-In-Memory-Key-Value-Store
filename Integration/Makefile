# =============================================================================
# CLI-In-Memory-Key-Value-Store
# =============================================================================
# Build system for the eight-member project.
#
# Source files are organized by member contribution under Member_01..Member_08.
# The integrated application is built from the Integration/ directory.
# Object files live under build/ so that no generated path contains a space.
#
# Verified with GNU Make on Windows (cmd.exe) and POSIX sh. Use `mingw32-make`
# on Windows if `make` is not available.
# =============================================================================

# GNU Make predefines CC as "cc"; replace only that default so command-line
# and environment overrides still work.
ifeq ($(origin CC),default)
CC := gcc
endif

STD := -std=c11
WARN := -Wall -Wextra -Wpedantic -Werror
OPT ?= -O2
DEBUG_OPT := -O0 -g3 -DDEBUG

BUILD_DIR := build
OBJ := $(BUILD_DIR)/obj
BIN := $(BUILD_DIR)/bin

# Member source directories (relative to Integration/).
M1_DIR := ../Member_01
M2_DIR := ../Member_02
M3_DIR := ../Member_03
M4_DIR := ../Member_04
M5_DIR := ../Member_05
M8_DIR := ../Member_08

# Include paths for the C compiler.
M1_INC := -I"$(M1_DIR)"
M2_INC := -I"$(M2_DIR)"
M3_INC := -I"$(M3_DIR)"
M4_INC := -I"$(M4_DIR)"
M5_INC := -I"$(M5_DIR)"
INCLUDES := $(M1_INC) $(M2_INC) $(M3_INC) $(M4_INC) $(M5_INC)

# -----------------------------------------------------------------------------
# Platform-specific helpers
# -----------------------------------------------------------------------------
ifeq ($(OS),Windows_NT)
EXEEXT := .exe
MKDIR_P = if not exist "$(1)" mkdir "$(1)"
RM_RF = if exist "$(1)" rmdir /S /Q "$(1)"
define CHECK_FILE
@if not exist "$(1)" (echo MISSING - file not found: "$(1)" & exit /B 1)
@for %%F in ("$(1)") do @if %%~zF==0 (echo PENDING - file is empty: "$(1)" & exit /B 1)
endef
else
EXEEXT :=
MKDIR_P = mkdir -p "$(1)"
RM_RF = rm -rf "$(1)"
define CHECK_FILE
@if [ ! -f "$(1)" ]; then echo "MISSING - file not found: $(1)"; exit 1; fi
@if [ ! -s "$(1)" ]; then echo "PENDING - file is empty: $(1)"; exit 1; fi
endef
endif

# -----------------------------------------------------------------------------
# Objects
# -----------------------------------------------------------------------------
CORE_OBJS := $(OBJ)/hash_table.o $(OBJ)/hash.o $(OBJ)/operations.o \
             $(OBJ)/management.o
CLI_OBJS := $(OBJ)/cli.o $(OBJ)/parser.o
APP_OBJS := $(CORE_OBJS) $(CLI_OBJS)
MAIN_OBJ := $(OBJ)/main.o

TEST_BINS := $(BIN)/test_hash$(EXEEXT) \
             $(BIN)/test_operations$(EXEEXT) \
             $(BIN)/test_memory$(EXEEXT) \
             $(BIN)/test_cli$(EXEEXT) \
             $(BIN)/test_main$(EXEEXT) \
             $(BIN)/test_integration$(EXEEXT) \
             $(BIN)/test_stress$(EXEEXT) \
             $(BIN)/benchmark$(EXEEXT)

# -----------------------------------------------------------------------------
# Phony targets
# -----------------------------------------------------------------------------
.PHONY: all build run test clean debug member1-test module-tests \
        check-modules check-test-modules help

all: build

# A full build is only attempted after the Member 2-5 production files are
# non-empty. This prevents empty translation units from producing a confusing
# compiler error and makes the pending modules explicit.
check-modules:
	@echo "Checking required C module files (Members 2-5)..."
	$(call CHECK_FILE,$(M2_DIR)/hash.h)
	$(call CHECK_FILE,$(M2_DIR)/hash.c)
	$(call CHECK_FILE,$(M3_DIR)/operations.h)
	$(call CHECK_FILE,$(M3_DIR)/operations.c)
	$(call CHECK_FILE,$(M4_DIR)/management.h)
	$(call CHECK_FILE,$(M4_DIR)/management.c)
	$(call CHECK_FILE,$(M5_DIR)/main.c)
	$(call CHECK_FILE,$(M5_DIR)/cli.h)
	$(call CHECK_FILE,$(M5_DIR)/cli.c)
	$(call CHECK_FILE,$(M5_DIR)/parser.h)
	$(call CHECK_FILE,$(M5_DIR)/parser.c)
	@echo "All required C module files are present."

build: check-modules
	@$(MAKE) --no-print-directory $(BIN)/kvstore$(EXEEXT)

run: build
	@"$(BIN)/kvstore$(EXEEXT)"

# Current verifiable target: compiles the real Member 1 source with a small
# independent harness. It does not link any Member 2-8 implementation.
member1-test: $(BIN)/member1_test$(EXEEXT) $(BIN)/member1_fault_test$(EXEEXT)
	@echo "Running Member 1 lifecycle tests..."
	@"$(BIN)/member1_test$(EXEEXT)"
	@echo "Running Member 1 fault-injection tests..."
	@"$(BIN)/member1_fault_test$(EXEEXT)"
	@echo "Member 1 tests: PASS"

# Full test target: runs Member 1 tests and then the Member 2-8 suites.
test: member1-test module-tests

check-test-modules:
	@echo "Checking required C test files (Members 2-5 and 8)..."
	$(call CHECK_FILE,$(M2_DIR)/test_hash.c)
	$(call CHECK_FILE,$(M3_DIR)/test_operations.c)
	$(call CHECK_FILE,$(M4_DIR)/test_memory.c)
	$(call CHECK_FILE,$(M5_DIR)/test_cli.c)
	$(call CHECK_FILE,$(M8_DIR)/test_main.c)
	$(call CHECK_FILE,$(M8_DIR)/test_integration.c)
	$(call CHECK_FILE,$(M8_DIR)/test_stress.c)
	$(call CHECK_FILE,$(M8_DIR)/benchmark.c)
	@echo "All required C test files are present."

module-tests: check-test-modules
	@$(MAKE) --no-print-directory $(TEST_BINS)
	@echo "Running Member 2 hash tests..."
	@"$(BIN)/test_hash$(EXEEXT)"
	@echo "Running Member 3 operations tests..."
	@"$(BIN)/test_operations$(EXEEXT)"
	@echo "Running Member 4 memory tests..."
	@"$(BIN)/test_memory$(EXEEXT)"
	@echo "Running Member 5 CLI tests..."
	@"$(BIN)/test_cli$(EXEEXT)"
	@echo "Running Member 8 main tests..."
	@"$(BIN)/test_main$(EXEEXT)"
	@echo "Running Member 8 integration tests..."
	@"$(BIN)/test_integration$(EXEEXT)"
	@echo "Running Member 8 stress tests..."
	@"$(BIN)/test_stress$(EXEEXT)"
	@echo "Running Member 8 benchmark..."
	@"$(BIN)/benchmark$(EXEEXT)"
	@echo "All C tests: PASS"

debug:
	@$(MAKE) --no-print-directory clean
	@$(MAKE) --no-print-directory member1-test OPT="$(DEBUG_OPT)"

clean:
	@$(call RM_RF,$(BUILD_DIR))
	@echo "Cleaned build artifacts."

help:
	@echo "Targets:"
	@echo "  all / build   Build the full application (requires Members 2-5)."
	@echo "  member1-test  Compile and test the Member 1 core in isolation."
	@echo "  test          Run all C test suites (requires Members 2-8)."
	@echo "  run           Build and run the CLI."
	@echo "  debug         Rebuild Member 1 tests with -O0 -g3 -DDEBUG."
	@echo "  clean         Remove build artifacts."

# -----------------------------------------------------------------------------
# Member 1 sources (implemented)
# -----------------------------------------------------------------------------
$(OBJ)/hash_table.o: $(M1_DIR)/hash_table.c $(M1_DIR)/hash_table.h
	@$(call MKDIR_P,$(OBJ))
	$(CC) $(STD) $(WARN) $(OPT) $(M1_INC) -MMD -MP \
		-c "$(M1_DIR)/hash_table.c" -o "$@"

# Fault-injected copy of the same production source. Only the allocator names
# are redirected; the implementation is byte-for-byte the real Member 1 code.
$(OBJ)/hash_table_fault.o: $(M1_DIR)/hash_table.c $(M1_DIR)/hash_table.h
	@$(call MKDIR_P,$(OBJ))
	$(CC) $(STD) $(WARN) $(OPT) $(M1_INC) -MMD -MP \
		-Dmalloc=fault_malloc -Dcalloc=fault_calloc -Dfree=fault_free \
		-c "$(M1_DIR)/hash_table.c" -o "$@"

# -----------------------------------------------------------------------------
# Member 2 sources
# -----------------------------------------------------------------------------
$(OBJ)/hash.o: $(M2_DIR)/hash.c $(M2_DIR)/hash.h $(M1_DIR)/hash_table.h
	@$(call MKDIR_P,$(OBJ))
	$(CC) $(STD) $(WARN) $(OPT) $(INCLUDES) -MMD -MP \
		-c "$(M2_DIR)/hash.c" -o "$@"

# -----------------------------------------------------------------------------
# Member 3 sources
# -----------------------------------------------------------------------------
$(OBJ)/operations.o: $(M3_DIR)/operations.c $(M3_DIR)/operations.h $(M1_DIR)/hash_table.h
	@$(call MKDIR_P,$(OBJ))
	$(CC) $(STD) $(WARN) $(OPT) $(INCLUDES) -MMD -MP \
		-c "$(M3_DIR)/operations.c" -o "$@"

# -----------------------------------------------------------------------------
# Member 4 sources
# -----------------------------------------------------------------------------
$(OBJ)/management.o: $(M4_DIR)/management.c $(M4_DIR)/management.h $(M1_DIR)/hash_table.h
	@$(call MKDIR_P,$(OBJ))
	$(CC) $(STD) $(WARN) $(OPT) $(INCLUDES) -MMD -MP \
		-c "$(M4_DIR)/management.c" -o "$@"

# -----------------------------------------------------------------------------
# Member 5 sources
# -----------------------------------------------------------------------------
$(OBJ)/main.o: $(M5_DIR)/main.c $(M5_DIR)/cli.h
	@$(call MKDIR_P,$(OBJ))
	$(CC) $(STD) $(WARN) $(OPT) $(INCLUDES) -MMD -MP \
		-c "$(M5_DIR)/main.c" -o "$@"

$(OBJ)/cli.o: $(M5_DIR)/cli.c $(M5_DIR)/cli.h $(M5_DIR)/parser.h
	@$(call MKDIR_P,$(OBJ))
	$(CC) $(STD) $(WARN) $(OPT) $(INCLUDES) -MMD -MP \
		-c "$(M5_DIR)/cli.c" -o "$@"

$(OBJ)/parser.o: $(M5_DIR)/parser.c $(M5_DIR)/parser.h
	@$(call MKDIR_P,$(OBJ))
	$(CC) $(STD) $(WARN) $(OPT) $(INCLUDES) -MMD -MP \
		-c "$(M5_DIR)/parser.c" -o "$@"

# -----------------------------------------------------------------------------
# Application
# -----------------------------------------------------------------------------
$(BIN)/kvstore$(EXEEXT): $(MAIN_OBJ) $(APP_OBJS)
	@$(call MKDIR_P,$(BIN))
	$(CC) $(OPT) $^ -o "$@"

# -----------------------------------------------------------------------------
# Member 1 test objects and binaries
# -----------------------------------------------------------------------------
$(OBJ)/test_hash_table.o: $(M1_DIR)/test_hash_table.c $(M1_DIR)/hash_table.h
	@$(call MKDIR_P,$(OBJ))
	$(CC) $(STD) $(WARN) $(OPT) $(M1_INC) -MMD -MP \
		-c "$(M1_DIR)/test_hash_table.c" -o "$@"

$(OBJ)/test_hash_table_fault.o: $(M1_DIR)/test_hash_table.c $(M1_DIR)/hash_table.h
	@$(call MKDIR_P,$(OBJ))
	$(CC) $(STD) $(WARN) $(OPT) $(M1_INC) -DFAULT_TESTS -MMD -MP \
		-c "$(M1_DIR)/test_hash_table.c" -o "$@"

$(BIN)/member1_test$(EXEEXT): $(OBJ)/test_hash_table.o $(OBJ)/hash_table.o
	@$(call MKDIR_P,$(BIN))
	$(CC) $(OPT) $^ -o "$@"

$(BIN)/member1_fault_test$(EXEEXT): $(OBJ)/test_hash_table_fault.o \
                                    $(OBJ)/hash_table_fault.o
	@$(call MKDIR_P,$(BIN))
	$(CC) $(OPT) $^ -o "$@"

# -----------------------------------------------------------------------------
# Member 2-8 test objects and binaries
# -----------------------------------------------------------------------------
$(OBJ)/test_hash.o: $(M2_DIR)/test_hash.c
	@$(call MKDIR_P,$(OBJ))
	$(CC) $(STD) $(WARN) $(OPT) $(INCLUDES) -MMD -MP \
		-c "$(M2_DIR)/test_hash.c" -o "$@"

$(OBJ)/test_operations.o: $(M3_DIR)/test_operations.c
	@$(call MKDIR_P,$(OBJ))
	$(CC) $(STD) $(WARN) $(OPT) $(INCLUDES) -MMD -MP \
		-c "$(M3_DIR)/test_operations.c" -o "$@"

$(OBJ)/test_memory.o: $(M4_DIR)/test_memory.c
	@$(call MKDIR_P,$(OBJ))
	$(CC) $(STD) $(WARN) $(OPT) $(INCLUDES) -MMD -MP \
		-c "$(M4_DIR)/test_memory.c" -o "$@"

$(OBJ)/test_cli.o: $(M5_DIR)/test_cli.c
	@$(call MKDIR_P,$(OBJ))
	$(CC) $(STD) $(WARN) $(OPT) $(INCLUDES) -MMD -MP \
		-c "$(M5_DIR)/test_cli.c" -o "$@"

$(OBJ)/test_main.o: $(M8_DIR)/test_main.c
	@$(call MKDIR_P,$(OBJ))
	$(CC) $(STD) $(WARN) $(OPT) $(INCLUDES) -MMD -MP \
		-c "$(M8_DIR)/test_main.c" -o "$@"

$(OBJ)/test_integration.o: $(M8_DIR)/test_integration.c
	@$(call MKDIR_P,$(OBJ))
	$(CC) $(STD) $(WARN) $(OPT) $(INCLUDES) -MMD -MP \
		-c "$(M8_DIR)/test_integration.c" -o "$@"

$(OBJ)/test_stress.o: $(M8_DIR)/test_stress.c
	@$(call MKDIR_P,$(OBJ))
	$(CC) $(STD) $(WARN) $(OPT) $(INCLUDES) -MMD -MP \
		-c "$(M8_DIR)/test_stress.c" -o "$@"

$(OBJ)/benchmark.o: $(M8_DIR)/benchmark.c
	@$(call MKDIR_P,$(OBJ))
	$(CC) $(STD) $(WARN) $(OPT) $(INCLUDES) -MMD -MP \
		-c "$(M8_DIR)/benchmark.c" -o "$@"

$(BIN)/test_hash$(EXEEXT): $(OBJ)/test_hash.o $(CORE_OBJS)
	@$(call MKDIR_P,$(BIN))
	$(CC) $(OPT) $^ -o "$@"

$(BIN)/test_operations$(EXEEXT): $(OBJ)/test_operations.o $(CORE_OBJS)
	@$(call MKDIR_P,$(BIN))
	$(CC) $(OPT) $^ -o "$@"

$(BIN)/test_memory$(EXEEXT): $(OBJ)/test_memory.o $(CORE_OBJS)
	@$(call MKDIR_P,$(BIN))
	$(CC) $(OPT) $^ -o "$@"

$(BIN)/test_cli$(EXEEXT): $(OBJ)/test_cli.o $(APP_OBJS)
	@$(call MKDIR_P,$(BIN))
	$(CC) $(OPT) $^ -o "$@"

$(BIN)/test_main$(EXEEXT): $(OBJ)/test_main.o $(APP_OBJS)
	@$(call MKDIR_P,$(BIN))
	$(CC) $(OPT) $^ -o "$@"

$(BIN)/test_integration$(EXEEXT): $(OBJ)/test_integration.o $(APP_OBJS)
	@$(call MKDIR_P,$(BIN))
	$(CC) $(OPT) $^ -o "$@"

$(BIN)/test_stress$(EXEEXT): $(OBJ)/test_stress.o $(APP_OBJS)
	@$(call MKDIR_P,$(BIN))
	$(CC) $(OPT) $^ -o "$@"

$(BIN)/benchmark$(EXEEXT): $(OBJ)/benchmark.o $(APP_OBJS)
	@$(call MKDIR_P,$(BIN))
	$(CC) $(OPT) $^ -o "$@"

# -----------------------------------------------------------------------------
# Dependency tracking
# -----------------------------------------------------------------------------
-include $(wildcard $(OBJ)/*.d)
