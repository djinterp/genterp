#!/bin/sh
# =============================================================================
#  genterp [platform]                                                build.sh
#
#  genterp for wasm32, an optional build: nothing of genterp needs it, and a
#  native build never reads this directory. Every genterp source and
#  djinterp's option machine, compiled for wasm32-unknown-unknown over a
#  small C library, archived with that library as OUT/libgenterp.a. A
#  program links the archive with its own objects; wasm-ld exports what
#  they mark GT_EXPORT, and the host supplies the library's imports.
#
#      platform/wasm/build.sh DJINTERP_ROOT [OUT]
#      platform/wasm/build.sh --cflags DJINTERP_ROOT
#
#  The second prints the flags a program's own objects are compiled with to
#  link against the archive.
#
#  THE C LIBRARY, chosen by GT_WASM_LIBC:
#    djinterp  djinterp's wasm kit (DJINTERP_ROOT/platform/wasm): its
#              library makes and reads reals exactly in C, so a module
#              imports only the d_host_* it calls (genterp's pins module:
#              d_host_write alone). Its host is djinterp's js/host.mjs.
#    genterp   the copy beside this script (libc/), whose host is glue.js:
#              reals, the environment and output, all asked of the host.
#    auto      djinterp's when DJINTERP_ROOT has the kit, else genterp's.
#              The default.
#  Either way OUT/glue.js is the host for what was built: a program's
#  loader imports createHost from it (glue.js's interface: imports,
#  attach, u8, readString, an env and a write(text)), whichever library is
#  inside. OUT/libc.txt names the library chosen.
#
#  Needs clang (with the wasm32 target) and llvm-ar; djinterp's kit needs
#  bash. Deterministic math needs -ffp-contract=off, which both keep.
#
#  path:      /platform/wasm/build.sh
#  author(s): Samuel 'teer' Neal-Blim                     created: 2026.11.10
#                                                         revised: 2026.11.18
# =============================================================================
set -eu

HERE=$(cd "$(dirname "$0")" && pwd)
ROOT=$(cd "$HERE/../.." && pwd)
FLAGS_ONLY=0

if [ "${1:-}" = "--cflags" ]; then
    FLAGS_ONLY=1
    shift
fi

DJINTERP_ROOT=$(cd "${1:?usage: build.sh [--cflags] DJINTERP_ROOT [OUT]}" \
                && pwd)
OUT=${2:-$ROOT/out/wasm}
CC=${CC:-clang}
AR=${AR:-llvm-ar}
KIT=$DJINTERP_ROOT/platform/wasm
LIBC=${GT_WASM_LIBC:-auto}

if [ "$LIBC" = auto ]; then
    if [ -f "$KIT/build.sh" ] && [ -f "$KIT/js/host.mjs" ]; then
        LIBC=djinterp
    else
        LIBC=genterp
    fi
fi

case "$LIBC" in
    djinterp)
        if [ ! -f "$KIT/build.sh" ]; then
            echo "build.sh: GT_WASM_LIBC=djinterp, but $KIT has no kit" >&2
            exit 2
        fi
        GT_WASM_CFLAGS="$(bash "$KIT/build.sh" --cflags) \
-DGT_WASM_LIBC_DJINTERP=1"
        ;;
    genterp)
        GT_WASM_CFLAGS="--target=wasm32-unknown-unknown -std=c11 -O2 \
-ffreestanding -fno-builtin -nostdlib -mbulk-memory -ffp-contract=off \
-fvisibility=hidden -isystem $HERE/libc/include -isystem $DJINTERP_ROOT/inc"
        ;;
    *)
        echo "build.sh: GT_WASM_LIBC is auto, genterp or djinterp," \
             "not $LIBC" >&2
        exit 2
        ;;
esac

if [ "$FLAGS_ONLY" = 1 ]; then
    echo "$GT_WASM_CFLAGS -I$ROOT/inc"
    exit 0
fi

mkdir -p "$OUT/obj"
objects=""

compile() {  # source, object name
    # shellcheck disable=SC2086
    $CC $GT_WASM_CFLAGS -I"$ROOT/inc" -c "$1" -o "$OUT/obj/$2.o"
    objects="$objects $OUT/obj/$2.o"
}

if [ "$LIBC" = genterp ]; then
    compile "$HERE/libc/libc.c" libc
fi

# an object is named by its source's path under src/, so two files of one
# name in two directories (a world's day beside today's) stay two objects.
# The library's sources only: its tools' are the command line's
for src in $(find "$ROOT/src" -path "$ROOT/src/genterp/tools" -prune -o \
                  -name '*.c' -print | sort); do
    rel="${src#"$ROOT"/src/}"
    compile "$src" "gt_$(echo "${rel%.c}" | tr '/' '_')"
done

# djinterp's option machine, and the stream it writes through (djinterp's
# util/ostream, since 2026-11-25; absent from older trees)
for src in "$DJINTERP_ROOT"/src/djinterp/c/option/option_*.c \
           "$DJINTERP_ROOT"/src/djinterp/c/util/ostream/ostream.c \
           "$DJINTERP_ROOT"/src/djinterp/c/util/ostream/ostream_console.c; do
    case "$src" in *option_conformance.c) continue ;; esac
    [ -f "$src" ] || continue
    compile "$src" "dj_$(basename "$src" .c)"
done

rm -f "$OUT/libgenterp.a"
# shellcheck disable=SC2086
$AR rcs "$OUT/libgenterp.a" $objects

# the library's own objects join the archive, and its host goes beside it
if [ "$LIBC" = djinterp ]; then
    bash "$KIT/build.sh" "$OUT/djinterp_libc" > /dev/null
    $AR qcsL "$OUT/libgenterp.a" "$OUT/djinterp_libc/libdjinterp_wasm_libc.a"
    cp "$KIT/js/host.mjs" "$OUT/djinterp_host.mjs"
    cp "$HERE/djinterp_glue.js" "$OUT/glue.js"
else
    cp "$HERE/glue.js" "$OUT/glue.js"
fi

echo "$LIBC" > "$OUT/libc.txt"
echo "$OUT/libgenterp.a"
