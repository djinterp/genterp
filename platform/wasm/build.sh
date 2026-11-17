#!/bin/sh
# =============================================================================
#  genterp [platform]                                                build.sh
#
#  genterp for wasm32: every genterp source, djinterp's option machine and
#  the libc shim beside this script, compiled for wasm32-unknown-unknown
#  and archived as out/wasm/libgenterp.a. A program links the archive with
#  its own objects; wasm-ld exports what they mark GT_EXPORT, and the host
#  supplies the shim's imports (glue.js: formatting and reading reals, the
#  environment, output).
#
#      platform/wasm/build.sh DJINTERP_ROOT [OUT]
#      platform/wasm/build.sh --cflags DJINTERP_ROOT
#
#  The second prints the flags a user's own objects must be compiled with
#  to link against the archive.
#
#  Needs clang (with the wasm32 target) and llvm-ar. Deterministic math
#  needs -ffp-contract=off, which the flags below keep.
#
#  path:      /platform/wasm/build.sh
#  author(s): Samuel 'teer' Neal-Blim                     created: 2026.11.10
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

# the flags every wasm32 object of genterp and its users is built with
GT_WASM_CFLAGS="--target=wasm32-unknown-unknown -std=c11 -O2 -ffreestanding \
-fno-builtin -nostdlib -mbulk-memory -ffp-contract=off -fvisibility=hidden \
-isystem $HERE/libc/include -isystem $DJINTERP_ROOT/inc"

if [ "$FLAGS_ONLY" = 1 ]; then
    echo "$GT_WASM_CFLAGS -I$ROOT/inc"
    exit 0
fi

mkdir -p "$OUT/obj"
objects=""

compile() {  # source, object name
    $CC $GT_WASM_CFLAGS -I"$ROOT/inc" -c "$1" -o "$OUT/obj/$2.o"
    objects="$objects $OUT/obj/$2.o"
}

compile "$HERE/libc/libc.c" libc

# an object is named by its source's path under src/, so two files of one
# name in two directories (a world's day beside today's) stay two objects
for src in $(find "$ROOT/src" -name '*.c' | sort); do
    rel="${src#"$ROOT"/src/}"
    compile "$src" "gt_$(echo "${rel%.c}" | tr '/' '_')"
done

for src in "$DJINTERP_ROOT"/src/djinterp/c/option/option_*.c; do
    case "$src" in *option_conformance.c) continue ;; esac
    compile "$src" "dj_$(basename "$src" .c)"
done

rm -f "$OUT/libgenterp.a"
# shellcheck disable=SC2086
$AR rcs "$OUT/libgenterp.a" $objects
echo "$OUT/libgenterp.a"
