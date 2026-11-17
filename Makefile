# =============================================================================
#  genterp [build]                                                    Makefile
#
#  genterp's native build: its library, the genterp tool and the tests. The
#  wasm32 build is platform/wasm/build.sh.
#
#      make DJINTERP_ROOT=<djinterp> [CC=clang]
#      make test
#
#  The floor is C99, as djinterp's is. tools/ladder.sh builds and runs every
#  level above it, in C and as C++.
# =============================================================================

DJINTERP_ROOT ?= ../../djinterp
CC            ?= cc
OUT           ?= out
CFLAGS        ?= -O2
WARN          := -Wall -Wextra -Wpedantic -Wshadow
STD           := -std=c99 -ffp-contract=off
INC           := -Iinc -isystem $(DJINTERP_ROOT)/inc

SOURCES       := $(shell find src -name '*.c' | sort)
OPTION_SRC    := $(filter-out %option_conformance.c, \
                   $(wildcard $(DJINTERP_ROOT)/src/djinterp/c/option/option_*.c))
OBJECTS       := $(patsubst %.c,$(OUT)/obj/%.o,$(SOURCES))
OPTION_OBJ    := $(patsubst $(DJINTERP_ROOT)/%.c,$(OUT)/djinterp/%.o,$(OPTION_SRC))

all: $(OUT)/libgenterp.a $(OUT)/genterp $(OUT)/genterp_tests \
     $(OUT)/kit_tests $(OUT)/core_tests

$(OUT)/obj/%.o: %.c
	@mkdir -p $(dir $@)
	$(CC) $(STD) $(CFLAGS) $(WARN) $(INC) -MMD -MP -c $< -o $@

$(OUT)/djinterp/%.o: $(DJINTERP_ROOT)/%.c
	@mkdir -p $(dir $@)
	$(CC) $(STD) $(CFLAGS) -I$(DJINTERP_ROOT)/inc -c $< -o $@

$(OUT)/libgenterp.a: $(OBJECTS) $(OPTION_OBJ)
	ar rcs $@ $^

$(OUT)/genterp: tools/genterp.c $(OUT)/libgenterp.a
	$(CC) $(STD) $(CFLAGS) $(WARN) $(INC) $< $(OUT)/libgenterp.a -lm -o $@

$(OUT)/genterp_tests: tests/genterp_tests.c $(OUT)/libgenterp.a
	$(CC) $(STD) $(CFLAGS) $(WARN) $(INC) $< $(OUT)/libgenterp.a -lm -o $@

# the kit's suite needs the kit's headers and nothing else of genterp
$(OUT)/kit_tests: tests/genterp/c/kit/kit_tests.c $(wildcard inc/genterp/c/kit/*.h)
	@mkdir -p $(OUT)
	$(CC) $(STD) $(CFLAGS) $(WARN) $(INC) $< -lm -o $@

# the core's suite needs the core and the kit, and none of the old generator
$(OUT)/core_tests: tests/genterp/c/core_tests.c src/genterp/c/session.c \
                   $(wildcard inc/genterp/c/*.h inc/genterp/c/kit/*.h)
	@mkdir -p $(OUT)
	$(CC) $(STD) $(CFLAGS) $(WARN) $(INC) tests/genterp/c/core_tests.c \
	    src/genterp/c/session.c -lm -o $@

test: $(OUT)/genterp_tests $(OUT)/kit_tests $(OUT)/core_tests
	$(OUT)/kit_tests
	$(OUT)/core_tests
	$(OUT)/genterp_tests tests/data/course.uxo

# worlds grown on threads at once, each over a state of its own. POSIX
# only, so no rung of the ladder. TSAN=1 builds every source under
# ThreadSanitizer, in a directory of its own.
THREADS_OUT := $(if $(TSAN),$(OUT)/tsan,$(OUT)/threads)
THREADS_FLAGS := $(if $(TSAN),-O1 -g -fsanitize=thread,$(CFLAGS))

threads:
	@mkdir -p $(THREADS_OUT)
	$(CC) -std=c11 -ffp-contract=off $(THREADS_FLAGS) $(WARN) $(INC) \
	    tests/genterp/posix/threads_tests.c $(SOURCES) $(OPTION_SRC) \
	    -lm -lpthread -o $(THREADS_OUT)/threads_tests
	$(THREADS_OUT)/threads_tests tests/data/course.uxo

# the wasm glue's printf of a real held to the C library's, case by case
# (HX8). Needs node; the ladder's wasm32 rung runs it too.
glue_reals:
	@mkdir -p $(OUT)
	$(CC) -std=c99 $(CFLAGS) $(WARN) tests/genterp/wasm/printf_oracle.c \
	    -o $(OUT)/printf_oracle
	node tests/genterp/wasm/glue_reals.mjs $(OUT)/printf_oracle

# the JSON kit held to JSONTestSuite's cases: every y_ file accepted and
# every n_ file refused. POSIX only, so no rung of the ladder.
JSONTESTSUITE ?= ../JSONTestSuite

json_suite:
	@mkdir -p $(OUT)
	$(CC) -std=c99 -D_POSIX_C_SOURCE=200809L $(CFLAGS) $(WARN) $(INC) \
	    tests/genterp/posix/json_suite.c -o $(OUT)/json_suite
	$(OUT)/json_suite $(JSONTESTSUITE)/test_parsing

clean:
	rm -rf $(OUT)

# each object's headers, so a changed header rebuilds what includes it
-include $(OBJECTS:.o=.d)

.PHONY: all test threads json_suite glue_reals clean
