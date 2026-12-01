#*******************************************************************************
# genterp [cmake]                                                 CMakeLists.txt
#
# genterp's build, as djinterp's tools are built: the library, the command
# line and its program, and the suites, on the djinterp modules
# cmake/Djinterp.cmake names and makes. The Makefile at genterp's root
# builds the same, and the window besides (make gui), until the two are one;
# the wasm32 build is build/wasm/build.sh.
#
#   Configure, from genterp's root:
#
#     cmake -S build/cmake/config -B out/cmake
#     cmake --build out/cmake
#     ctest --test-dir out/cmake
#
#   With Visual Studio, as djinterp's tree is configured:
#
#     cmake -G "Visual Studio 17 2022" -A x64 -S build/cmake/config ^
#           -B build/cmake/msvs
#
#   The cache:
#     DJINTERP_ROOT          djinterp's C tree (default: ../djinterp, beside
#                            genterp in djinterp's folder)
#     GENTERP_BUILD_CLI      the command line and the program, genterp (ON)
#     GENTERP_BUILD_TESTS    the suites, run by ctest (ON): the kit's, the
#                            core's and genterp's; the default world's hash
#                            through the program; on POSIX, worlds grown on
#                            threads at once
#     GENTERP_JSONTESTSUITE  a checkout of JSONTestSuite: the JSON kit held to
#                            its cases, on POSIX (default: none, no test)
#
#   genterp's sources are C99 with no extensions, with no fused multiply-add
# (a*b+c rounded twice, as written, on every platform: the worlds' hashes
# rest on it), held to -Wall -Wextra -Wpedantic -Wshadow under GCC and
# Clang. The command line, and the suites that need them, take POSIX's and
# the system's own declarations, as the Makefile gives them.
#
# path:      /build/cmake/config/CMakeLists.txt
# link(s):   TBA
# author(s): Samuel 'teer' Neal-Blim                         created: 2026.11.30
#                                                            revised: 2026.11.30
#*******************************************************************************
cmake_minimum_required(VERSION 3.21)

project(genterp
    DESCRIPTION "Procedural generation of anything, the same on every platform"
    LANGUAGES   C)

# a build with no type is optimised as the Makefile's is (-O2), where the
# generator takes one type; Visual Studio's are chosen as it builds
if( (NOT CMAKE_BUILD_TYPE) AND (NOT CMAKE_CONFIGURATION_TYPES) )
    set(CMAKE_BUILD_TYPE RelWithDebInfo CACHE STRING
        "Debug, Release, RelWithDebInfo or MinSizeRel" FORCE)
endif()

# genterp's root, three folders up: the directory with inc/, src/, tests/
get_filename_component(GENTERP_ROOT "${CMAKE_CURRENT_LIST_DIR}/../../.."
                       ABSOLUTE)

option(GENTERP_BUILD_CLI   "Build genterp's command line and its program" ON)
option(GENTERP_BUILD_TESTS "Build genterp's suites, run by ctest"         ON)
set(GENTERP_JSONTESTSUITE "" CACHE PATH
    "A checkout of JSONTestSuite, to hold the JSON kit to its cases")

if(GENTERP_BUILD_TESTS)
    enable_testing()
endif()

# djinterp, as genterp uses it
include("${CMAKE_CURRENT_LIST_DIR}/cmake/Djinterp.cmake")


#-------------------------------------------------------------------------------
# how genterp's own C is compiled
#-------------------------------------------------------------------------------
# genterp_c_target(<target> [SYSTEM])
#   function: genterp's C99, with no extensions and no fused multiply-add,
# its warnings, and genterp's headers on the path; with SYSTEM, POSIX's and
# the system's own declarations too.
function(genterp_c_target _target)
    cmake_parse_arguments(PARSE_ARGV 1 _arg "SYSTEM" "" "")

    set_target_properties(${_target} PROPERTIES
        C_STANDARD          99
        C_STANDARD_REQUIRED ON
        C_EXTENSIONS        OFF
        FOLDER              "genterp")
    target_include_directories(${_target} PUBLIC "${GENTERP_ROOT}/inc")
    target_link_libraries(${_target} PUBLIC djinterp::headers)

    if(CMAKE_C_COMPILER_ID MATCHES "^(GNU|Clang|AppleClang)$")
        target_compile_options(${_target} PRIVATE
            -ffp-contract=off -Wall -Wextra -Wpedantic -Wshadow)
    elseif(MSVC)
        target_compile_options(${_target} PRIVATE /fp:precise /utf-8)
    endif()

    if(_arg_SYSTEM AND UNIX AND NOT APPLE)
        target_compile_definitions(${_target} PRIVATE _GNU_SOURCE)
    endif()
endfunction()

# the math library, where the platform keeps it apart
set(GENTERP_LIBM "")

if(UNIX)
    set(GENTERP_LIBM m)
endif()


#-------------------------------------------------------------------------------
# the library: every source but its tools', which it knows nothing of
#-------------------------------------------------------------------------------
file(GLOB_RECURSE _genterp_sources CONFIGURE_DEPENDS
     "${GENTERP_ROOT}/src/*.c")
list(FILTER _genterp_sources EXCLUDE REGEX "/src/genterp/tools/")

add_library(genterp STATIC ${_genterp_sources})
genterp_c_target(genterp)
target_link_libraries(genterp PUBLIC djinterp::option ${GENTERP_LIBM})


#-------------------------------------------------------------------------------
# the command line, apart: a host links it, or the library alone; and the
# program, its main beside its tools as djinterp's is
#-------------------------------------------------------------------------------
if(GENTERP_BUILD_CLI)
    file(GLOB _genterp_cli_sources CONFIGURE_DEPENDS
         "${GENTERP_ROOT}/src/genterp/tools/cli/*.c")

    add_library(genterp_cli STATIC ${_genterp_cli_sources})
    genterp_c_target(genterp_cli SYSTEM)
    target_link_libraries(genterp_cli PUBLIC genterp djinterp::cli)

    add_executable(genterp_program
        "${GENTERP_ROOT}/src/genterp/tools/genterp/genterp_main.c")
    genterp_c_target(genterp_program SYSTEM)
    set_target_properties(genterp_program PROPERTIES OUTPUT_NAME genterp)
    target_link_libraries(genterp_program PRIVATE genterp_cli)
endif()


#-------------------------------------------------------------------------------
# the suites
#-------------------------------------------------------------------------------
if(GENTERP_BUILD_TESTS)
    # the kit's suite needs the kit's headers and nothing else of genterp
    add_executable(genterp_kit_tests
        "${GENTERP_ROOT}/tests/genterp/c/kit/kit_tests.c")
    genterp_c_target(genterp_kit_tests)
    target_link_libraries(genterp_kit_tests PRIVATE ${GENTERP_LIBM})
    add_test(NAME genterp.kit COMMAND genterp_kit_tests)

    # the core's suite needs the core and the kit, and none of the old
    # generator
    add_executable(genterp_core_tests
        "${GENTERP_ROOT}/tests/genterp/c/core_tests.c"
        "${GENTERP_ROOT}/src/genterp/c/session.c")
    genterp_c_target(genterp_core_tests)
    target_link_libraries(genterp_core_tests PRIVATE ${GENTERP_LIBM})
    add_test(NAME genterp.core COMMAND genterp_core_tests)

    # genterp's suite, over the template every pin is grown from
    add_executable(genterp_tests "${GENTERP_ROOT}/tests/genterp_tests.c")
    genterp_c_target(genterp_tests)
    target_link_libraries(genterp_tests PRIVATE genterp)
    add_test(NAME genterp.suite
             COMMAND genterp_tests tests/data/course.uxo
             WORKING_DIRECTORY "${GENTERP_ROOT}")

    # the default world's hash, through the program as a user runs it
    if(GENTERP_BUILD_CLI)
        d_cli_add_test(genterp.hash
            COMMAND           genterp_program tests/data/course.uxo
            STATUS            0
            MATCHES           "hash c715f102"
            WORKING_DIRECTORY "${GENTERP_ROOT}")
    endif()

    # worlds grown on threads at once, each over a state of its own: POSIX
    # only. Configure with -DCMAKE_C_FLAGS=-fsanitize=thread to look for
    # races, as the Makefile's TSAN=1 does
    if(UNIX)
        find_package(Threads REQUIRED)

        add_executable(genterp_threads_tests
            "${GENTERP_ROOT}/tests/genterp/posix/threads_tests.c")
        genterp_c_target(genterp_threads_tests SYSTEM)
        set_target_properties(genterp_threads_tests PROPERTIES
            C_STANDARD 11)
        target_link_libraries(genterp_threads_tests PRIVATE
            genterp Threads::Threads)
        add_test(NAME genterp.threads
                 COMMAND genterp_threads_tests tests/data/course.uxo
                 WORKING_DIRECTORY "${GENTERP_ROOT}")
    endif()

    # the JSON kit held to JSONTestSuite's cases: every y_ file accepted and
    # every n_ file refused, where a checkout is named
    if(UNIX AND GENTERP_JSONTESTSUITE)
        add_executable(genterp_json_suite
            "${GENTERP_ROOT}/tests/genterp/posix/json_suite.c")
        genterp_c_target(genterp_json_suite)
        target_compile_definitions(genterp_json_suite PRIVATE
            _POSIX_C_SOURCE=200809L)
        add_test(NAME genterp.json_suite
                 COMMAND genterp_json_suite
                         "${GENTERP_JSONTESTSUITE}/test_parsing")
    endif()
endif()
