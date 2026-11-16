# genterp

Worlds from parameters, powered by djinterp: a template becomes a graph,
the graph becomes a world — layout, terrain, water, biomes, roads, decor and
a schematic route map — and every parameter of every stage is a row of a
djin whose default is a dconfig knob. See [DESIGN.md](DESIGN.md).

## Build and test

```sh
make DJINTERP_ROOT=../../djinterp CC=clang      # out/libgenterp.a, out/genterp, the suites
make test DJINTERP_ROOT=../../djinterp          # 565 checks, and the kit's 400
tools/ladder.sh ../../djinterp                  # every level, in C and as C++
platform/wasm/build.sh ../../djinterp           # out/wasm/libgenterp.a for wasm32
python3 tools/check_style.py                    # banners, guards, 80 columns
```

C99, as djinterp is, with no dependency but djinterp's `c/option` sources.
The ladder builds and runs it at C99, C11, C17 and C23, and the same sources
as C++17, C++20 and C++23, under GCC and Clang, with `-Wall -Wextra
-Wpedantic -Wshadow -Werror`. Every rung must pass the suite and the kit's
suite and print the default world's hash, `3edd878b`; a C++ rung also builds
the kit's compile-time suite, whose static assertions hold the kit to the
same values in constant expressions.

## The tool

```sh
out/genterp tests/data/course.uxo --preview 72
out/genterp tests/data/course.uxo --terrain.sigma=4 --layout.kind=radial --json world.json
GENTERP_WORLD_SEED=7 out/genterp tests/data/course.uxo --console
out/genterp tests/data/course.uxo --cosmos.form=system --cosmos.algebra.holder=moon --json world.json
out/genterp tests/data/course.uxo --cosmos.tessellation=voxel --world.cell_limit=4294967295
```

`--NAME=VALUE` binds from the command line, `--file PATH` loads a settings
file, `GENTERP_*` variables bind from the environment, and `--console` reads
console lines: `get -v terrain.sigma` says the value, its source, what it
won over, its default and the knob the default came from.

## Layout

| Path | What |
|---|---|
| `inc/genterp/config/` | `cfg_genterp.h` and one `cfg_*.h` a stage: every `GT_CFG_*` knob |
| `inc/genterp/c/kit/` | the determinism kit, header-only and written for djinterp: `hash.h` (FNV-1a at 32 and 64 bits, fed a field at a time) and `random.h` (splitmix64 seeds, xoshiro256\*\* and PCG64 DXSM, draws without bias, a shuffle, a choice by whole-number weights) |
| `inc/genterp/c/core/` | portable math (exp, log, pow, sin, cos, atan, atan2, acos), random and noise in two and three dimensions, hex grids, arenas, string buffers |
| `inc/genterp/c/template/` | the `.uxo` reader |
| `inc/genterp/c/graph/` | vertices, edges, roles, instance names |
| `inc/genterp/c/djin/` | djins: rows with meta, chains, settings by full name, JSON |
| `inc/genterp/c/world/` | the world, its stages (layout, terrain, water, biome, road, decor, route, cosmos) and its records: cells, places, roads, props, areas, routes; bodies, facets, corners, landings, lanes, asteroids |
| `inc/genterp/c/console/` | the console |
| `platform/wasm/` | the wasm32 build, its C library and its host glue |
| `tools/` | the `genterp` tool, the style checker |
