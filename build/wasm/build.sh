#!/bin/sh
# =============================================================================
#  genterp [wasm]                                                    build.sh
#
#  genterp for wasm32, an optional build: nothing of genterp needs it, and a
#  native build never reads this directory. It is built on djinterp's wasm
#  module, and holds nothing of a wasm build of its own: every flag and the
#  host's imports are the module's (DJINTERP_ROOT/build/wasm: flags.txt and
#  imports.txt), the C library is the module's small one, and the host is
#  the module's (build/wasm/js/host.mjs).
#    Every genterp source but its tools', djinterp's option machine and the
#  stream it writes through, compiled for wasm32-unknown-unknown and
#  archived with djinterp's C library as OUT/libgenterp.a. A program links
#  the archive with its own objects, with --ldflags; wasm-ld exports what
#  they mark GT_EXPORT, and the host supplies the imports imports.txt
#  allows, and no others.
#
#      build/wasm/build.sh DJINTERP_ROOT [OUT]      the archive, into OUT
#                                                   (default: out/wasm)
#      build/wasm/build.sh --cflags DJINTERP_ROOT   a program's compile flags
#      build/wasm/build.sh --ldflags DJINTERP_ROOT  wasm-ld's flags
#
#  The option machine reads the environment through the module's
#  d_wasm_getenv (D_CFG_OPTION_ENV_GETENV, as djinterp's host.h has it),
#  over the host's d_host_getenv: its default reader goes through the
#  runtime's dstdlib.c, which no wasm32 build compiles (its library has no
#  setenv).
#    OUT/glue.js is the host for what was built, beside djinterp's as
#  OUT/djinterp_host.mjs: a program's loader imports createHost from it
#  (glue.js's interface: imports, attach, u8, readString, alloc, free,
#  withStrings, an env and a write(text)).
#
#  Needs clang (with the wasm32 target), llvm-ar and bash, as djinterp's
#  module does; a djinterp tree with the module, its main from 2026-11-30.
#  Deterministic math needs -ffp-contract=off, which the module's flags
#  keep.
#
#  path:      /build/wasm/build.sh
#  author(s): Samuel 'teer' Neal-Blim                     created: 2026.11.10
#                                                         revised: 2026.11.30
# =============================================================================
set -eu

HERE=$(cd "$(dirname "$0")" && pwd)
ROOT=$(cd "$HERE/../.." && pwd)
PRINT=""

case "${1:-}" in
    --cflags|--ldflags)
        PRINT=$1
        shift
        ;;
esac

USAGE="usage: build.sh [--cflags | --ldflags] DJINTERP_ROOT [OUT]"
DJINTERP_ROOT=$(cd "${1:?$USAGE}" && pwd)
OUT=${2:-$ROOT/out/wasm}
CC=${CC:-clang}
AR=${AR:-llvm-ar}
KIT=$DJINTERP_ROOT/build/wasm
DJ_SRC=$DJINTERP_ROOT/src/djinterp/c

if [ ! -f "$KIT/build.sh" ] || [ ! -f "$KIT/js/host.mjs" ]; then
    echo "build.sh: $DJINTERP_ROOT has no wasm module (build/wasm):" \
         "genterp's wasm32 build is built on it, which djinterp's main has" \
         "from 2026-11-30" >&2
    exit 2
fi

# the option machine's reader in a module (djinterp's host.h)
GT_WASM_CFLAGS="$(bash "$KIT/build.sh" --cflags) \
-DD_CFG_OPTION_ENV_GETENV=d_wasm_getenv -I$ROOT/inc"

case "$PRINT" in
    --cflags)
        echo "$GT_WASM_CFLAGS"
        exit 0
        ;;
    --ldflags)
        bash "$KIT/build.sh" --ldflags
        exit 0
        ;;
esac

mkdir -p "$OUT/obj"
objects=""

compile() {  # source, object name
    # shellcheck disable=SC2086
    $CC $GT_WASM_CFLAGS -c "$1" -o "$OUT/obj/$2.o"
    objects="$objects $OUT/obj/$2.o"
}

# an object is named by its source's path under src/, so two files of one
# name in two directories (a world's day beside today's) stay two objects.
# The library's sources only: its tools' are the command line's
for src in $(find "$ROOT/src" -path "$ROOT/src/genterp/tools" -prune -o \
                  -name '*.c' -print | sort); do
    rel="${src#"$ROOT"/src/}"
    compile "$src" "gt_$(echo "${rel%.c}" | tr '/' '_')"
done

# djinterp's option machine, the stream it writes through, and the wasm
# module's reader of the environment it reads through
for src in "$DJ_SRC"/option/option_*.c \
           "$DJ_SRC"/util/ostream/ostream.c \
           "$DJ_SRC"/util/ostream/ostream_console.c \
           "$DJ_SRC"/modules/wasm/host.c; do
    case "$src" in *option_conformance.c) continue ;; esac
    compile "$src" "dj_$(basename "$src" .c)"
done

rm -f "$OUT/libgenterp.a"
# shellcheck disable=SC2086
$AR rcs "$OUT/libgenterp.a" $objects

# djinterp's C library joins the archive, and the hosts go beside it
bash "$KIT/build.sh" "$OUT/djinterp" > /dev/null
$AR qcsL "$OUT/libgenterp.a" "$OUT/djinterp/libdjinterp_wasm_libc.a"
cp "$KIT/js/host.mjs" "$OUT/djinterp_host.mjs"
cp "$HERE/js/glue.js" "$OUT/glue.js"

echo "$OUT/libgenterp.a"
