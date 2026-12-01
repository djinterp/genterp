#!/bin/sh
# =============================================================================
#  genterp [pins]                                                    build.sh
#
#  The builds the pins are checked on, made from a genterp tree and nothing
#  of hexcourse's: genterp's own tool, natively, and genterp alone as one
#  wasm32 module (module.c). Then every pin, on both.
#
#      tests/pins/build.sh GENTERP_ROOT DJINTERP_ROOT OUT [WORLD]
#
#  Nothing is written into GENTERP_ROOT: the native build goes to
#  OUT/native, the module to OUT/genterp_pins.wasm. WORLD is the world
#  whose pins are held, by its day, as 2026-11-13 (default: any -- the one
#  the tree grows whole). Exits non-zero when a hash differs. The module is
#  built on the C library platform/wasm/build.sh chooses (GT_WASM_LIBC:
#  djinterp's wasm kit when DJINTERP_ROOT has one, else genterp's own) and
#  run on the host it writes beside the archive.
#
#  This is the whole of what a session on genterp needs to check its
#  branch: a commit that changes no world passes with the world it began
#  from.
#
#  path:      /tests/pins/build.sh
#  author(s): Samuel 'teer' Neal-Blim                     created: 2026.11.16
# =============================================================================
set -eu

HERE=$(cd "$(dirname "$0")" && pwd)
GENTERP_ROOT=$(cd "${1:?usage: build.sh GENTERP_ROOT DJINTERP_ROOT OUT [WORLD]}" && pwd)
DJINTERP_ROOT=$(cd "${2:?usage: build.sh GENTERP_ROOT DJINTERP_ROOT OUT [WORLD]}" && pwd)
mkdir -p "${3:?usage: build.sh GENTERP_ROOT DJINTERP_ROOT OUT [WORLD]}"
OUT=$(cd "$3" && pwd)
WORLD=${4:-any}
CC=${CC:-clang}
LD=${LD:-wasm-ld}
WASM_BUILD=$GENTERP_ROOT/platform/wasm/build.sh
GLUE=$OUT/wasm/glue.js  # the host build.sh wrote for the library it chose

# 1. genterp's tool, natively, its products kept out of its tree
make -s -C "$GENTERP_ROOT" DJINTERP_ROOT="$DJINTERP_ROOT" OUT="$OUT/native" \
     "$OUT/native/genterp"

# 2. genterp for wasm32, and module.c linked with it
"$WASM_BUILD" "$DJINTERP_ROOT" "$OUT/wasm" > /dev/null
CFLAGS=$("$WASM_BUILD" --cflags "$DJINTERP_ROOT")
# shellcheck disable=SC2086
$CC $CFLAGS -c "$HERE/module.c" -o "$OUT/wasm/pins_module.o"
$LD --no-entry --allow-undefined --export=malloc --export=free \
    -z stack-size=1048576 -O2 --strip-debug \
    -o "$OUT/genterp_pins.wasm" "$OUT/wasm/pins_module.o" \
    "$OUT/wasm/libgenterp.a"

# 3. every pin, on both
status=0
node "$HERE/run.mjs" --tool "$OUT/native/genterp" --world "$WORLD" || status=1
node "$HERE/run.mjs" --wasm "$OUT/genterp_pins.wasm" --prefix pin_ \
     --glue "$GLUE" --world "$WORLD" || status=1
exit $status
