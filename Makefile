# =============================================================================
#  genterp [build]                                                    Makefile
#
#  genterp's native build: its library, the genterp tool and the tests. The
#  wasm32 build is platform/wasm/build.sh.
#
#      make [DJINTERP_ROOT=<djinterp>] [CC=clang]
#      make test
#
#  genterp's repository sits in djinterp's folder, beside djinterp's C tree
#  (djinterp/djinterp) and djinterp.js, so DJINTERP_ROOT's default finds it.
#
#  The floor is C99, as djinterp's is. scripts/ladder.sh builds and runs every
#  level above it, in C and as C++.
# =============================================================================

DJINTERP_ROOT ?= ../djinterp
CC            ?= cc
OUT           ?= out
CFLAGS        ?= -O2
WARN          := -Wall -Wextra -Wpedantic -Wshadow
STD           := -std=c99 -ffp-contract=off
INC           := -Iinc -isystem $(DJINTERP_ROOT)/inc

# the library: every source but its tools', which it knows nothing of
SOURCES       := $(shell find src -path src/genterp/tools -prune -o \
                   -name '*.c' -print | sort)
# djinterp's option machine, the stream it writes through (djinterp's
# util/ostream, since 2026-11-25) and the runtime's environment it reads
# through (dstdlib.c, since 2026-11-30); each absent from older trees
DJINTERP_C    := $(DJINTERP_ROOT)/src/djinterp/c
OPTION_SRC    := $(filter-out %option_conformance.c, \
                   $(wildcard $(DJINTERP_C)/option/option_*.c)) \
                 $(wildcard $(DJINTERP_C)/util/ostream/ostream.c \
                            $(DJINTERP_C)/util/ostream/ostream_console.c \
                            $(DJINTERP_C)/dstdlib.c)
OBJECTS       := $(patsubst %.c,$(OUT)/obj/%.o,$(SOURCES))
OPTION_OBJ    := $(patsubst $(DJINTERP_ROOT)/%.c,$(OUT)/djinterp/%.o,$(OPTION_SRC))

# the command line (tools/cli): genterp's commands on djinterp's CLI kit,
# whose files and modules want POSIX's and the system's own declarations
CLI_SRC       := $(shell find src/genterp/tools/cli -name '*.c' | sort)
# the program's main, beside its tools as djinterp's is
PROGRAM_SRC   := src/genterp/tools/genterp/genterp_main.c
KIT_SRC       := $(wildcard \
                   $(DJINTERP_ROOT)/src/djinterp/c/modules/parse/cli/arg_parser/*.c) \
                 $(DJINTERP_ROOT)/src/djinterp/c/util/sink_common.c \
                 $(DJINTERP_ROOT)/src/re_std/c/cstdint/dstdint.c \
                 $(wildcard $(DJINTERP_ROOT)/src/djinterp/tools/cli/c/*.c) \
                 $(wildcard $(DJINTERP_ROOT)/src/djinterp/c/filesys/file_*.c)
CLI_OBJ       := $(patsubst %.c,$(OUT)/cli/%.o,$(CLI_SRC))
KIT_OBJ       := $(patsubst $(DJINTERP_ROOT)/%.c,$(OUT)/kit/%.o,$(KIT_SRC))
SYSTEM        := -D_GNU_SOURCE
DJ_SYSTEM     :=

all: $(OUT)/libgenterp.a $(OUT)/genterp $(OUT)/genterp_tests \
     $(OUT)/kit_tests $(OUT)/core_tests

$(OUT)/obj/%.o: %.c
	@mkdir -p $(dir $@)
	$(CC) $(STD) $(CFLAGS) $(WARN) $(INC) -MMD -MP -c $< -o $@

$(OUT)/djinterp/%.o: $(DJINTERP_ROOT)/%.c
	@mkdir -p $(dir $@)
	$(CC) $(STD) $(DJ_SYSTEM) $(CFLAGS) -I$(DJINTERP_ROOT)/inc -c $< -o $@

# the stream's console asks the system whether a channel is a terminal
# (fileno, isatty), which strict C99 does not declare (dstdlib.c asks for
# POSIX's setenv itself)
$(OUT)/djinterp/src/djinterp/c/util/ostream/%.o: DJ_SYSTEM := $(SYSTEM)

$(OUT)/cli/%.o: %.c
	@mkdir -p $(dir $@)
	$(CC) $(STD) $(SYSTEM) $(CFLAGS) $(WARN) $(INC) -MMD -MP -c $< -o $@

$(OUT)/kit/%.o: $(DJINTERP_ROOT)/%.c
	@mkdir -p $(dir $@)
	$(CC) $(STD) $(SYSTEM) $(CFLAGS) -I$(DJINTERP_ROOT)/inc -c $< -o $@

$(OUT)/libgenterp.a: $(OBJECTS) $(OPTION_OBJ)
	ar rcs $@ $^

# the command line, apart: a host links it, or the library alone
$(OUT)/libgenterp_cli.a: $(CLI_OBJ) $(KIT_OBJ)
	ar rcs $@ $^

$(OUT)/genterp: $(PROGRAM_SRC) $(OUT)/libgenterp_cli.a $(OUT)/libgenterp.a
	$(CC) $(STD) $(SYSTEM) $(CFLAGS) $(WARN) $(INC) $< \
	    $(OUT)/libgenterp_cli.a $(OUT)/libgenterp.a -lm -ldl -o $@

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
	$(CC) -std=c11 $(SYSTEM) -ffp-contract=off $(THREADS_FLAGS) $(WARN) \
	    $(INC) tests/genterp/posix/threads_tests.c $(SOURCES) \
	    $(OPTION_SRC) -lm -lpthread -o $(THREADS_OUT)/threads_tests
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

# -----------------------------------------------------------------------------
#  the workbench (inc/genterp/tools/ui): the window over the command line, on
#  uxoxo, drawn by its Dear ImGui platform. `make gui` builds the module
#  `genterp gui` loads, beside the program, and the headless suite; `make
#  gui_test` runs the suite. Needs C++17, uxoxo's initiative and its ImGui
#  platform, and, for the module, GLFW and OpenGL.
#
#      make gui UXOXO_ROOT=<initiative>/uxoxo UXOXO_IMGUI_ROOT=<uxoxo-imgui>
#
#  GT_GUI_PROGRAM and GT_GUI_VERSION name the program the module belongs to:
#  a host that carries the command line under its own name builds the module
#  under it too (GUI_DEFINES='-DGT_GUI_PROGRAM="hexcourse"').
# -----------------------------------------------------------------------------
UXOXO_ROOT       ?= ../../uxoxo/uxoxo-initiative/uxoxo
UXOXO_IMGUI_ROOT ?= ../../uxoxo/uxoxo-imgui
IMGUI_ROOT       ?= $(UXOXO_IMGUI_ROOT)/third-party/imgui
CXX              ?= c++
CXXSTD           := -std=c++17 -ffp-contract=off
GUI_DEFINES      ?=
GUI_INC          := -Iinc -isystem $(UXOXO_ROOT)/inc \
                    -isystem $(UXOXO_IMGUI_ROOT)/inc -isystem $(IMGUI_ROOT) \
                    -isystem $(IMGUI_ROOT)/backends \
                    -isystem $(DJINTERP_ROOT)/inc
GUI_LIBS         ?= -lglfw -lGL

UI_SRC        := $(shell find src/genterp/tools/ui -name '*.cpp' 2>/dev/null \
                   | sort)
UI_MODEL_SRC  := $(filter-out %gui_module.cpp,$(UI_SRC))
IMGUI_SRC     := $(IMGUI_ROOT)/imgui.cpp $(IMGUI_ROOT)/imgui_draw.cpp \
                 $(IMGUI_ROOT)/imgui_tables.cpp $(IMGUI_ROOT)/imgui_widgets.cpp \
                 $(IMGUI_ROOT)/misc/cpp/imgui_stdlib.cpp \
                 $(UXOXO_IMGUI_ROOT)/src/uxoxo/platform/imgui_platform.cpp
IMGUI_GLFW    := $(IMGUI_ROOT)/backends/imgui_impl_glfw.cpp \
                 $(IMGUI_ROOT)/backends/imgui_impl_opengl3.cpp
IMGUI_NULL    := $(IMGUI_ROOT)/backends/imgui_impl_null.cpp

# every object the module holds is position-independent: it is loaded
PIC           := $(OUT)/pic
PIC_C         := $(patsubst %.c,$(PIC)/genterp/%.o,$(SOURCES) $(CLI_SRC)) \
                 $(patsubst $(DJINTERP_ROOT)/%.c,$(PIC)/djinterp/%.o, \
                   $(OPTION_SRC) $(KIT_SRC))
PIC_UI        := $(patsubst %.cpp,$(PIC)/genterp/%.o,$(UI_MODEL_SRC))
PIC_MODULE    := $(patsubst %.cpp,$(PIC)/genterp/%.o,$(filter \
                   %gui_module.cpp,$(UI_SRC)))
PIC_IMGUI     := $(patsubst $(IMGUI_ROOT)/%.cpp,$(PIC)/imgui/%.o, \
                   $(filter $(IMGUI_ROOT)/%,$(IMGUI_SRC))) \
                 $(PIC)/imgui/imgui_platform.o
PIC_GLFW      := $(patsubst $(IMGUI_ROOT)/%.cpp,$(PIC)/imgui/%.o,$(IMGUI_GLFW))
PIC_NULL      := $(PIC)/imgui/backends/imgui_impl_null.o

$(PIC)/genterp/%.o: %.c
	@mkdir -p $(dir $@)
	$(CC) $(STD) $(SYSTEM) -fPIC $(CFLAGS) $(WARN) $(INC) -c $< -o $@

$(PIC)/djinterp/%.o: $(DJINTERP_ROOT)/%.c
	@mkdir -p $(dir $@)
	$(CC) $(STD) $(SYSTEM) -fPIC $(CFLAGS) -I$(DJINTERP_ROOT)/inc -c $< -o $@

$(PIC)/genterp/%.o: %.cpp
	@mkdir -p $(dir $@)
	$(CXX) $(CXXSTD) $(SYSTEM) -fPIC $(CFLAGS) $(WARN) $(GUI_DEFINES) \
	    $(GUI_INC) -MMD -MP -c $< -o $@

$(PIC)/imgui/%.o: $(IMGUI_ROOT)/%.cpp
	@mkdir -p $(dir $@)
	$(CXX) $(CXXSTD) -fPIC $(CFLAGS) $(GUI_INC) -c $< -o $@

$(PIC)/imgui/imgui_platform.o: \
        $(UXOXO_IMGUI_ROOT)/src/uxoxo/platform/imgui_platform.cpp
	@mkdir -p $(dir $@)
	$(CXX) $(CXXSTD) -fPIC $(CFLAGS) $(GUI_INC) -c $< -o $@

$(OUT)/genterp-gui.so: $(PIC_MODULE) $(PIC_UI) $(PIC_IMGUI) $(PIC_GLFW) \
                       $(PIC_C)
	$(CXX) -shared -o $@ $^ $(GUI_LIBS) -ldl -lm

$(OUT)/workbench_tests: tests/genterp/tools/ui/workbench_tests.cpp \
                        $(PIC_UI) $(PIC_IMGUI) $(PIC_NULL) $(PIC_C)
	$(CXX) $(CXXSTD) $(SYSTEM) $(CFLAGS) $(WARN) $(GUI_INC) $^ -ldl -lm \
	    -o $@

# the scene, over djinterp's geometry and render3d; and djinterp's geometry
# checked for the shapes the scene and the shape DSL draw with
$(OUT)/scene_tests: tests/genterp/tools/ui/scene_tests.cpp $(PIC_UI) $(PIC_C)
	$(CXX) $(CXXSTD) $(SYSTEM) $(CFLAGS) $(WARN) $(GUI_INC) $^ -ldl -lm \
	    -o $@

$(OUT)/shapes_tests: tests/genterp/tools/ui/shapes_tests.cpp
	$(CXX) $(CXXSTD) $(CFLAGS) $(WARN) -isystem $(DJINTERP_ROOT)/inc $< \
	    -lm -o $@

gui: $(OUT)/genterp $(OUT)/genterp-gui.so $(OUT)/workbench_tests \
     $(OUT)/scene_tests $(OUT)/shapes_tests

gui_test: $(OUT)/workbench_tests $(OUT)/scene_tests $(OUT)/shapes_tests
	$(OUT)/workbench_tests tests/data/course.uxo
	$(OUT)/scene_tests tests/data/course.uxo
	$(OUT)/shapes_tests

clean:
	rm -rf $(OUT)

# each object's headers, so a changed header rebuilds what includes it
-include $(OBJECTS:.o=.d) $(CLI_OBJ:.o=.d) $(PIC_UI:.o=.d) $(PIC_MODULE:.o=.d)

.PHONY: all test threads json_suite glue_reals gui gui_test clean
