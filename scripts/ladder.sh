#!/bin/sh
# =============================================================================
#  genterp [scripts]                                                 ladder.sh
#
#  genterp's ladder: the library, the tool and the suite, built and run on
#  every rung the tree promises. A rung is a compiler and a level: C99, C11,
#  C17 and C23, and the same sources as C++17, C++20 and C++23, each under
#  GCC and under Clang, with no warning let through. A rung passes when its
#  suites report no failure and its tool prints the pinned hash of the
#  default world. The suites are genterp's, the kit's and the core's, each
#  shown as passed/failed; a C++ rung also
#  builds the kit's compile-time suite, whose static assertions hold the
#  kit's kernels to the same values in constant expressions.
#
#  One rung more is wasm32: the library as platform/wasm builds it, linked
#  with the suites' harness and run in node. It passes when the kit's suite
#  reports no failure there and each pinned world has the hash it has
#  natively, in 32 and in 64 bits, and the glue's printf of a real writes
#  what the C library's does on 200,000 cases. That rung is built on
#  genterp's own C library (platform/wasm/libc); where DJINTERP_ROOT has
#  djinterp's wasm kit, the rung wasm32-dj builds and runs the same on its
#  library, and is reported absent where it has none. It needs clang with the wasm32 target,
#  wasm-ld and node; where one is missing the rung is reported absent, and
#  is not a failure.
#
#  Last come the pins (tests/pins): the kit that hexcourse wrote and
#  genterp keeps (HX2) builds genterp's tool and genterp alone as a wasm32
#  module outside the tree, and holds both to every pin of each world the
#  tree grows.
#
#      scripts/ladder.sh DJINTERP_ROOT [OUT]
#
#  DJINTERP_ROOT is the directory holding djinterp's inc/ and src/. OUT is
#  where the rungs are built: out/ladder unless given. djinterp's option
#  machine is C on every rung, as djinterp builds it.
#
#  path:      /scripts/ladder.sh
#  author(s): Samuel 'teer' Neal-Blim                     created: 2026.11.16
# =============================================================================

set -u

DJINTERP_ROOT="${1:?usage: scripts/ladder.sh DJINTERP_ROOT [OUT]}"
OUT="${2:-out/ladder}"
PIN="c715f102"
# the worlds of tests/pins/pins.json this tree grows, by day
PIN_WORLDS="2026-11-13"
WARN="-Wall -Wextra -Wpedantic -Wshadow -Werror"
FLOAT="-O2 -ffp-contract=off"
INC="-Iinc -isystem ${DJINTERP_ROOT}/inc"
# the library's sources only: its tools' are the command line's
SOURCES="$(find src -path src/genterp/tools -prune -o -name '*.c' -print \
           | sort)"
# djinterp's option machine, the stream it writes through (djinterp's
# util/ostream, since 2026-11-25) and the runtime's environment it reads
# through (dstdlib.c, since 2026-11-30); each absent from older trees
OPTION="$(ls "${DJINTERP_ROOT}"/src/djinterp/c/option/option_*.c \
          | grep -v option_conformance)
$(ls "${DJINTERP_ROOT}"/src/djinterp/c/util/ostream/ostream.c \
      "${DJINTERP_ROOT}"/src/djinterp/c/util/ostream/ostream_console.c \
      "${DJINTERP_ROOT}"/src/djinterp/c/dstdlib.c \
      2>/dev/null)"
# the command line: its sources in the rung's language, djinterp's CLI kit
# as plain C, as the option sources are; both with POSIX's declarations
CLI="$(find src/genterp/tools/cli -name '*.c' | sort)"
KIT="$(ls "${DJINTERP_ROOT}"/src/djinterp/c/modules/parse/cli/arg_parser/*.c \
          "${DJINTERP_ROOT}"/src/djinterp/c/util/sink_common.c \
          "${DJINTERP_ROOT}"/src/re_std/c/cstdint/dstdint.c \
          "${DJINTERP_ROOT}"/src/djinterp/tools/cli/c/*.c \
          "${DJINTERP_ROOT}"/src/djinterp/c/filesys/file_*.c)"

failed=0

# first_level
#   the first of the given -std levels that the compiler takes: a compiler
# older than a level's final name knows it by its working name.
first_level()
{
    compiler="$1"
    language="$2"

    shift 2

    for level in "$@"
    do
        if echo 'int main(void) { return 0; }' \
           | "${compiler}" -x "${language}" "-std=${level}" -fsyntax-only - \
             >/dev/null 2>&1
        then
            echo "${level}"

            return 0
        fi
    done

    return 1
}

# rung
#   builds and runs one rung, and prints one line for it.
rung()
{
    name="$1"
    compiler="$2"
    language="$3"
    level="$4"
    plain_c="$5"
    dir="${OUT}/${name}"
    log="${dir}/log.txt"
    objects=""
    state="ok"

    rm -rf "${dir}"
    mkdir -p "${dir}/obj"
    : > "${log}"

    for source in ${OPTION}
    do
        object="${dir}/obj/dj_$(basename "${source}" .c).o"
        system=""

        # the stream's console asks the system whether a channel is a
        # terminal (fileno, isatty), which strict C99 does not declare
        # (dstdlib.c asks for POSIX's setenv itself)
        case "${source}" in
            */util/ostream/*) system="-D_GNU_SOURCE" ;;
        esac

        "${plain_c}" -std=c99 ${system} ${FLOAT} "-I${DJINTERP_ROOT}/inc" \
            -c "${source}" -o "${object}" >>"${log}" 2>&1 || state="build"
        objects="${objects} ${object}"
    done

    for source in ${SOURCES}
    do
        object="${dir}/obj/$(echo "${source}" | tr '/' '_' | sed 's/\.c$//').o"

        "${compiler}" -x "${language}" "-std=${level}" ${FLOAT} ${WARN} \
            ${INC} -c "${source}" -o "${object}" >>"${log}" 2>&1 \
            || state="build"
        objects="${objects} ${object}"
    done

    tool=""

    for source in ${KIT}
    do
        object="${dir}/obj/kit_$(echo "${source#"${DJINTERP_ROOT}"/}" \
                                 | tr '/' '_' | sed 's/\.c$//').o"

        "${plain_c}" -std=c99 -D_GNU_SOURCE ${FLOAT} \
            "-I${DJINTERP_ROOT}/inc" -c "${source}" -o "${object}" \
            >>"${log}" 2>&1 || state="build"
        tool="${tool} ${object}"
    done

    for source in ${CLI} src/genterp/tools/genterp/genterp_main.c
    do
        object="${dir}/obj/cli_$(echo "${source}" | tr '/' '_' \
                                 | sed 's/\.c$//').o"

        "${compiler}" -x "${language}" "-std=${level}" -D_GNU_SOURCE \
            ${FLOAT} ${WARN} ${INC} -c "${source}" -o "${object}" \
            >>"${log}" 2>&1 || state="build"
        tool="${tool} ${object}"
    done

    # the link's driver is the rung's own, so a C++ rung links as C++
    "${compiler}" ${tool} ${objects} -lm -ldl -o "${dir}/genterp" \
        >>"${log}" 2>&1 || state="build"

    object="${dir}/obj/main_genterp_tests.o"
    "${compiler}" -x "${language}" "-std=${level}" ${FLOAT} ${WARN} \
        ${INC} -c tests/genterp_tests.c -o "${object}" >>"${log}" 2>&1 \
        || state="build"
    "${compiler}" "${object}" ${objects} -lm -o "${dir}/genterp_tests" \
        >>"${log}" 2>&1 || state="build"

    # the kit's suite: the kit's headers alone, in the rung's language
    "${compiler}" -x "${language}" "-std=${level}" ${FLOAT} ${WARN} ${INC} \
        tests/genterp/c/kit/kit_tests.c -lm -o "${dir}/kit_tests" \
        >>"${log}" 2>&1 || state="build"

    # the core's suite: the core and the kit, and none of the old generator
    "${compiler}" -x "${language}" "-std=${level}" ${FLOAT} ${WARN} ${INC} \
        tests/genterp/c/core_tests.c src/genterp/c/session.c -lm \
        -o "${dir}/core_tests" >>"${log}" 2>&1 || state="build"

    # and, on a C++ rung, the kit at compile time
    if [ "${language}" = "c++" ]
    then
        "${compiler}" "-std=${level}" ${FLOAT} ${WARN} ${INC} \
            tests/genterp/cpp/kit/kit_constexpr_tests.cpp \
            -o "${dir}/kit_constexpr_tests" >>"${log}" 2>&1 || state="build"
    fi

    suite="-"
    kit="-"
    core="-"
    hash="-"

    if [ "${state}" = "ok" ]
    then
        suite="$("${dir}/genterp_tests" tests/data/course.uxo 2>&1 | tail -1)"
        kit="$("${dir}/kit_tests" 2>&1 | tail -1)"
        core="$("${dir}/core_tests" 2>&1 | tail -1)"

        case "${core}" in
            *"failed: 0") ;;
            *) state="core" ;;
        esac
        hash="$("${dir}/genterp" tests/data/course.uxo 2>&1 \
                | sed -n 's/.*hash \([0-9a-f]\{8\}\).*/\1/p' | head -1)"

        case "${suite}" in
            *"failed: 0") ;;
            *) state="suite" ;;
        esac

        case "${kit}" in
            *"failed: 0") ;;
            *) state="kit" ;;
        esac

        if [ "${language}" = "c++" ]
        then
            case "$("${dir}/kit_constexpr_tests" 2>&1 | tail -1)" in
                *"failed: 0") ;;
                *) state="kit" ;;
            esac
        fi

        [ "${hash}" = "${PIN}" ] || state="hash"
    fi

    [ "${state}" = "ok" ] || failed=$((failed + 1))

    printf '%-14s %-6s %-8s %-11s %-11s %-11s %s\n' \
        "${name}" "${state}" "${hash}" "$(tally "${suite}")" \
        "$(tally "${kit}")" "$(tally "${core}")" "${level}"

    return 0
}

# tally
#   a suite's last line, `passed: N   failed: M`, as `N/M`.
tally() {
    echo "$1" | sed -n 's/^passed: \([0-9]*\) *failed: \([0-9]*\)$/\1\/\2/p' \
        | grep . || echo "-"
}

printf '%-14s %-6s %-8s %-11s %-11s %-11s %s\n' \
    "rung" "state" "hash" "suite" "kit" "core" "level"

for pair in "gcc:g++" "clang:clang++"
do
    c_compiler="${pair%%:*}"
    cxx_compiler="${pair##*:}"

    command -v "${c_compiler}" >/dev/null 2>&1 || continue

    for want in "c99" "c11" "c17" "c23 c2x"
    do
        # shellcheck disable=SC2086
        level="$(first_level "${c_compiler}" c ${want})" || continue

        rung "${c_compiler}-${want%% *}" "${c_compiler}" c "${level}" \
             "${c_compiler}"
    done

    command -v "${cxx_compiler}" >/dev/null 2>&1 || continue

    for want in "c++17" "c++20" "c++23 c++2b"
    do
        # shellcheck disable=SC2086
        level="$(first_level "${cxx_compiler}" c++ ${want})" || continue

        rung "${cxx_compiler}-${want%% *}" "${cxx_compiler}" c++ "${level}" \
             "${c_compiler}"
    done
done

# the wasm32 rung, on one C library (platform/wasm/build.sh's GT_WASM_LIBC):
# wasm_rung NAME LIBRARY
wasm_rung() {
    name="$1"
    library="$2"
    dir="${OUT}/${name}"
    log="${dir}/log.txt"

    mkdir -p "${dir}"
    : > "${log}"

    if ! command -v clang >/dev/null 2>&1                    \
       || ! command -v wasm-ld >/dev/null 2>&1               \
       || ! command -v node >/dev/null 2>&1                  \
       || ! clang --print-targets 2>/dev/null | grep -q wasm32
    then
        printf '%-14s %-6s %-8s %-11s %-11s %-11s %s\n' \
            "${name}" "absent" "-" "-" "-" "-" \
            "needs clang (wasm32), wasm-ld, node"

        return 0
    fi

    state="ok"
    suite="-"
    kit="-"
    core="-"
    hash="-"

    GT_WASM_LIBC="${library}" \
        platform/wasm/build.sh "${DJINTERP_ROOT}" "${dir}" >>"${log}" 2>&1 \
        || state="build"
    flags="$(GT_WASM_LIBC="${library}" \
                 platform/wasm/build.sh --cflags "${DJINTERP_ROOT}")"

    # shellcheck disable=SC2046
    clang ${flags} -Wall -Wextra \
        -Werror -c tests/genterp/wasm/harness.c -o "${dir}/harness.o" \
        >>"${log}" 2>&1 || state="build"

    # the core's suite is its own file, its main given another name
    # shellcheck disable=SC2046
    clang ${flags} -Wall -Wextra \
        -Werror -include tests/genterp/wasm/host.h \
        -Dmain=gt_internal_core_main -c tests/genterp/c/core_tests.c \
        -o "${dir}/core_tests.o" >>"${log}" 2>&1 || state="build"

    wasm-ld --no-entry --allow-undefined --export=malloc --export=free \
        -z stack-size=1048576 -O2 --strip-debug -o "${dir}/harness.wasm" \
        "${dir}/harness.o" "${dir}/core_tests.o" "${dir}/libgenterp.a" \
        >>"${log}" 2>&1 || state="build"

    if [ "${state}" = "ok" ]
    then
        said="$(node tests/genterp/wasm/run.mjs "${dir}/harness.wasm" \
                    tests/data/course.uxo "${dir}/glue.js" 2>&1)"
        echo "${said}" >>"${log}"
        suite="$(echo "${said}" | tail -1)"
        kit="$(echo "${said}" | sed -n 's/^kit //p' | tail -1)"
        core="$(echo "${said}" | sed -n 's/^core //p' | tail -1)"

        case "${core}" in
            *"failed: 0") ;;
            *) state="core" ;;
        esac

        case "${suite}" in
            *"failed: 0") hash="${PIN}" ;;
            *) state="suite" ;;
        esac

        case "${kit}" in
            *"failed: 0") ;;
            *) state="kit" ;;
        esac

        # the glue's printf of a real, held to the C library's (HX8): the
        # host of genterp's own library alone; djinterp's kit checks its own
        if [ "${library}" != genterp ]
        then
            :
        elif cc -std=c99 -O2 tests/genterp/wasm/printf_oracle.c \
               -o "${dir}/printf_oracle" >>"${log}" 2>&1
        then
            glue="$(node tests/genterp/wasm/glue_reals.mjs \
                        "${dir}/printf_oracle" 2>&1)"
            echo "glue ${glue}" >>"${log}"

            case "$(echo "${glue}" | tail -1)" in
                *"failed: 0") ;;
                *) state="glue" ;;
            esac
        else
            state="build"
        fi
    fi

    [ "${state}" = "ok" ] || failed=$((failed + 1))

    printf '%-14s %-6s %-8s %-11s %-11s %-11s %s\n' \
        "${name}" "${state}" "${hash}" "$(tally "${suite}")" \
        "$(tally "${kit}")" "$(tally "${core}")" \
        "c11, in node, on ${library}'s C library"
}

wasm_rung wasm32 genterp

# djinterp's wasm kit, where the djinterp tree has one: an optional build of
# an optional build, so its absence is not a failure
if [ -f "${DJINTERP_ROOT}/platform/wasm/build.sh" ]
then
    wasm_rung wasm32-dj djinterp
else
    printf '%-14s %-6s %-8s %-11s %-11s %-11s %s\n' \
        "wasm32-dj" "absent" "-" "-" "-" "-" \
        "DJINTERP_ROOT has no platform/wasm"
fi

# pins_rung
#   the pins (tests/pins, HX2): genterp's tool and genterp alone as a wasm32
# module, built by the pins' own kit outside the tree, each held to every
# pin of each world this tree grows. One line for it, with the count held.
pins_rung()
{
    dir="${OUT}/pins"
    log="${dir}/log.txt"

    mkdir -p "${dir}"
    : >"${log}"

    if ! command -v node >/dev/null 2>&1                    \
       || ! command -v wasm-ld >/dev/null 2>&1               \
       || ! clang --print-targets 2>/dev/null | grep -q wasm32
    then
        printf '%-14s %-6s %s\n' "pins" "absent" \
            "needs clang (wasm32), wasm-ld, node"

        return 0
    fi

    state="ok"
    held=""

    for world in ${PIN_WORLDS}
    do
        if tests/pins/build.sh . "${DJINTERP_ROOT}" "${dir}/${world}" \
               "${world}" >>"${log}" 2>&1
        then
            held="${held} ${world}"
        else
            state="FAIL"
        fi
    done

    [ "${state}" = "ok" ] || failed=$((failed + 1))

    printf '%-14s %-6s %s\n' "pins" "${state}" \
        "$(grep -c ' held (' "${log}") builds held:${held:- none}"
}

pins_rung

if [ "${failed}" -ne 0 ]
then
    echo "ladder: ${failed} rung(s) failed; each rung's log is ${OUT}/<rung>/log.txt"

    exit 1
fi

echo "ladder: every rung passed"

exit 0
