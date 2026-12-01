#*******************************************************************************
# genterp [cmake]                                                 Djinterp.cmake
#
# djinterp, as genterp uses it: the modules genterp is built on, each named
# here and made once.
#
#     djinterp::headers     the include path: the environment layer, the
#                           root's kit, re_std's integers and the math
#                           module's headers (decimal, the intervals), and
#                           for the window geometry and render3d
#     djinterp::option      the option machine genterp's djins are made
#                           of: its sources, the stream it writes through
#                           (util/ostream) and the runtime's dstdlib.c, which
#                           it reads the environment through
#     djinterp::arg_parser  the command-line kit's argument parser, and
#     djinterp::cli         the kit, from the lists djinterp gives
#                           (DjinterpCliSources.cmake) with the option core
#                           taken out: the kit links djinterp::option, so no
#                           source is compiled twice. DjinterpCli.cmake then
#                           makes neither, and gives d_cli_add_plugin and
#                           d_cli_add_test.
#
#   The include directory is a SYSTEM one: djinterp is a dependency, and its
# headers are not genterp's to hold to its warnings; nor are its sources,
# which are compiled as djinterp's kit compiles them (C99, no extensions,
# position-independent, POSIX's names where a strict mode hides them, and
# under cl UTF-8 and the conforming preprocessor). A parent that already
# defines a target keeps its own.
#   DJINTERP_ROOT is djinterp's C tree, the directory with inc/ and src/:
# by default ../djinterp from genterp's root, as genterp sits in djinterp's
# folder beside it; a relative one is from genterp's root, as the
# Makefile's is. A tree without a module genterp needs is refused by name.
#
# path:      /build/cmake/config/cmake/Djinterp.cmake
# link(s):   TBA
# author(s): Samuel 'teer' Neal-Blim                         created: 2026.11.30
#                                                            revised: 2026.11.30
#*******************************************************************************
include_guard(GLOBAL)

if(NOT DJINTERP_ROOT)
    get_filename_component(DJINTERP_ROOT "${GENTERP_ROOT}/../djinterp"
                           ABSOLUTE)
endif()

set(DJINTERP_ROOT "${DJINTERP_ROOT}" CACHE PATH
    "djinterp's C tree: the directory with inc/ and src/")

# whole, from genterp's root as the Makefile's is, so that a source named
# here and one djinterp's lists name are one
get_filename_component(DJINTERP_ROOT "${DJINTERP_ROOT}" ABSOLUTE
                       BASE_DIR "${GENTERP_ROOT}")

if(NOT EXISTS "${DJINTERP_ROOT}/inc/djinterp/c/djinterp.h")
    message(FATAL_ERROR
        "genterp is built on djinterp, and ${DJINTERP_ROOT} is no djinterp "
        "tree (it has no inc/djinterp/c/djinterp.h). Set "
        "-DDJINTERP_ROOT=<djinterp's C tree>.")
endif()

set(_dj_src "${DJINTERP_ROOT}/src/djinterp/c")


#-------------------------------------------------------------------------------
# what genterp needs of djinterp, each refused by name when absent
#-------------------------------------------------------------------------------
# genterp_djinterp_require(<what> <file>...)
#   function: stops the configure, naming what genterp needs and the files a
# tree without it lacks.
function(genterp_djinterp_require _what)
    set(_missing "")

    foreach(_file ${ARGN})
        if(NOT EXISTS "${_file}")
            file(RELATIVE_PATH _relative "${DJINTERP_ROOT}" "${_file}")
            list(APPEND _missing "${_relative}")
        endif()
    endforeach()

    if(_missing)
        string(REPLACE ";" "\n    " _missing "${_missing}")
        message(FATAL_ERROR
            "djinterp at ${DJINTERP_ROOT} has no ${_what}, which genterp "
            "is built on; these are missing:\n    ${_missing}\n"
            "Point DJINTERP_ROOT at a djinterp tree that has it.")
    endif()
endfunction()

# the option machine: its sources, less its conformance suite's
file(GLOB _dj_option_sources CONFIGURE_DEPENDS "${_dj_src}/option/option_*.c")
list(FILTER _dj_option_sources EXCLUDE REGEX "option_conformance\\.c$")

genterp_djinterp_require("option machine"
    "${_dj_src}/option/option_env.c"
    "${_dj_src}/option/option_env_registry.c")
genterp_djinterp_require("stream (util/ostream, 2026-11-25 or later)"
    "${_dj_src}/util/ostream/ostream.c"
    "${_dj_src}/util/ostream/ostream_console.c")
genterp_djinterp_require("environment reader (dstdlib.c, 2026-11-30 or later)"
    "${_dj_src}/dstdlib.c")
genterp_djinterp_require("math intervals (their names of 2026-11-29 or later)"
    "${DJINTERP_ROOT}/inc/djinterp/c/modules/math/interval_float.h"
    "${DJINTERP_ROOT}/inc/djinterp/c/modules/math/decimal.h")
genterp_djinterp_require("integers (re_std's dstdint)"
    "${DJINTERP_ROOT}/inc/re_std/c/cstdint/dstdint.h")

set(_dj_option_sources
    ${_dj_option_sources}
    "${_dj_src}/util/ostream/ostream.c"
    "${_dj_src}/util/ostream/ostream_console.c"
    "${_dj_src}/dstdlib.c")


#-------------------------------------------------------------------------------
# the libraries
#-------------------------------------------------------------------------------
# genterp_djinterp_c_target(<target>)
#   function: a library of djinterp's C, compiled as djinterp's kit compiles
# its own (DjinterpCli.cmake's djinterp_cli_c_target): C99 with no
# extensions, position-independent, POSIX's names where a strict ISO mode
# hides them, and under cl the sources read as UTF-8 with the conforming
# preprocessor, which every unit including the library's headers gets too.
function(genterp_djinterp_c_target _target)
    set_target_properties(${_target} PROPERTIES
        C_STANDARD                99
        C_STANDARD_REQUIRED       ON
        C_EXTENSIONS              OFF
        POSITION_INDEPENDENT_CODE ON
        FOLDER                    "djinterp")
    target_link_libraries(${_target} PUBLIC djinterp::headers)
    target_compile_options(${_target} PUBLIC
        "$<$<COMPILE_LANG_AND_ID:C,MSVC>:/Zc:preprocessor>"
        "$<$<COMPILE_LANG_AND_ID:CXX,MSVC>:/Zc:preprocessor>")

    if(MSVC)
        target_compile_options(${_target} PRIVATE /utf-8)
        target_compile_definitions(${_target} PRIVATE
            _CRT_SECURE_NO_WARNINGS)
    elseif(UNIX AND NOT APPLE)
        target_compile_definitions(${_target} PRIVATE _XOPEN_SOURCE=700)
    endif()
endfunction()

if(NOT TARGET djinterp::headers)
    add_library(genterp_djinterp_headers INTERFACE)
    add_library(djinterp::headers ALIAS genterp_djinterp_headers)
    target_include_directories(genterp_djinterp_headers SYSTEM INTERFACE
        "${DJINTERP_ROOT}/inc")
endif()

if(NOT TARGET djinterp::option)
    add_library(genterp_djinterp_option STATIC ${_dj_option_sources})
    add_library(djinterp::option ALIAS genterp_djinterp_option)
    genterp_djinterp_c_target(genterp_djinterp_option)
endif()

# the command-line kit, made here so that it links the option machine above
# in place of compiling the option core again; DjinterpCli.cmake, included
# after, makes neither library and gives its functions
if(GENTERP_BUILD_CLI)
    set(_dj_cli_lists
        "${DJINTERP_ROOT}/build/cmake/config/djinterp/tools/cli")

    genterp_djinterp_require("command-line kit"
        "${_dj_cli_lists}/DjinterpCliSources.cmake"
        "${_dj_cli_lists}/DjinterpCli.cmake")

    include("${_dj_cli_lists}/DjinterpCliSources.cmake")

    if(NOT TARGET djinterp::arg_parser)
        add_library(genterp_djinterp_arg_parser STATIC
            ${DJINTERP_ARG_PARSER_SOURCES})
        add_library(djinterp::arg_parser ALIAS genterp_djinterp_arg_parser)
        genterp_djinterp_c_target(genterp_djinterp_arg_parser)
    endif()

    if(NOT TARGET djinterp::cli)
        set(_dj_cli_sources ${DJINTERP_CLI_SOURCES})
        list(REMOVE_ITEM _dj_cli_sources ${_dj_option_sources})

        add_library(genterp_djinterp_cli STATIC ${_dj_cli_sources})
        add_library(djinterp::cli ALIAS genterp_djinterp_cli)
        genterp_djinterp_c_target(genterp_djinterp_cli)
        # the loader of the window's module, where the platform keeps it apart
        target_link_libraries(genterp_djinterp_cli PUBLIC
            djinterp::arg_parser
            djinterp::option
            ${CMAKE_DL_LIBS})
    endif()

    include("${_dj_cli_lists}/DjinterpCli.cmake")
endif()
