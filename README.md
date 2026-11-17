# genterp

Worlds from parameters, powered by djinterp: a template becomes a graph,
the graph becomes a world — layout (free, or a trail of hexes with side
and cross paths), terrain, water, biomes, the wilds' features, roads, decor,
a schematic route map and a cosmos — and every parameter of every stage is
a row of a djin whose default is a dconfig knob. See [DESIGN.md](DESIGN.md).

## Build and test

```sh
make DJINTERP_ROOT=../../djinterp CC=clang      # out/libgenterp.a, out/genterp, out/genterp_tests
make test DJINTERP_ROOT=../../djinterp          # 628 checks
platform/wasm/build.sh ../../djinterp           # out/wasm/libgenterp.a for wasm32
python3 tools/check_style.py                    # banners, guards, 80 columns
```

C11, no dependency but djinterp's `c/option` sources. clang and gcc build
it warning-free with `-Wall -Wextra -Wpedantic -Wshadow`.

## The tool

```sh
out/genterp tests/data/course.uxo --preview 72
out/genterp tests/data/course.uxo --terrain.sigma=4 --layout.kind=radial --json world.json
GENTERP_WORLD_SEED=7 out/genterp tests/data/course.uxo --console
out/genterp tests/data/course.uxo --cosmos.form=system --cosmos.algebra.holder=moon --json world.json
out/genterp tests/data/course.uxo --cosmos.tessellation=voxel --world.cell_limit=4294967295
out/genterp tests/data/course.uxo --layout.kind=trail --path.footprint=trail --path.gap=0 --path.linearity=1 --preview 90
out/genterp tests/data/course.uxo --layout.kind=trail --path.linearity=0 --path.shortcuts=3 --path.spurs=4
out/genterp tests/data/course.uxo --water.kind=none --feature.density=3 --feature.rivers=3 --preview 100
```

`--NAME=VALUE` binds from the command line, `--file PATH` loads a settings
file, `GENTERP_*` variables bind from the environment, and `--console` reads
console lines: `get -v terrain.sigma` says the value, its source, what it
won over, its default and the knob the default came from.

## Layout

| Path | What |
|---|---|
| `inc/genterp/config/` | `cfg_genterp.h` and one `cfg_*.h` a stage: every `GT_CFG_*` knob |
| `inc/genterp/c/core/` | portable math (exp, log, pow, sin, cos, atan, atan2, acos), random and noise in two and three dimensions, hex grids, arenas, string buffers |
| `inc/genterp/c/template/` | the `.uxo` reader |
| `inc/genterp/c/graph/` | vertices, edges, roles, instance names |
| `inc/genterp/c/djin/` | djins: rows with meta, chains, settings by full name, JSON |
| `inc/genterp/c/world/` | the world, its stages (layout, terrain, water, biome, feature, road, decor, route, cosmos) and its records: cells and their water levels, places, trails, features, roads, props, areas, routes; bodies, facets, corners, landings, lanes, asteroids |
| `src/genterp/c/world/path.c` | `layout.kind=trail` and `path.footprint`: the walk, side paths, cross paths, shortcuts, spurs |
| `src/genterp/c/world/feature.c` | the feature stage: lines, raised ground, craters, basins, glaciers, drainage and rivers, islands |
| `inc/genterp/c/console/` | the console |
| `platform/wasm/` | the wasm32 build, its C library and its host glue |
| `tools/` | the `genterp` tool, the style checker |
