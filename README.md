# genterp

Procedural generation of anything, the same on every platform. genterp is a
C99 library with a C++ face, derived from
[djinterp](#what-genterp-depends-on) and dependent on nothing else. The same
parameters and the same seed give the same result, byte for byte, and a hash
says so.

It generates; it draws nothing. What it makes is plain data that a host in
any language reads.

Its repository is [djinterp/genterp](https://github.com/djinterp/genterp),
a sister of [djinterp.js](https://github.com/djinterp/djinterp.js) beside
[djinterp](https://github.com/djinterp/djinterp), for now (the owner,
2026-11-24). Everything is on one branch, `main`. The repository is the
tree, at `djinterp/genterp` beside djinterp's C tree, and its top folders
are djinterp's: `build/`, `docs/`, `inc/`, `scripts/`, `src/`, `tests/`
(the owner, 2026-11-30). It is built on djinterp and the modules it
needs: natively by CMake, as djinterp's tools are, or by its Makefile;
as wasm32 on djinterp's wasm module.

- [Status](#status)
- [What genterp depends on](#what-genterp-depends-on)
- [Build and test](#build-and-test)
- [The world generator](#the-world-generator)
- [Spreads: every aspect, and every element](#spreads-every-aspect-and-every-element)
- [What a world is written as](#what-a-world-is-written-as)
- [The command line](#the-command-line)
- [The workbench](#the-workbench)
- [Determinism](#determinism)
- [The kit](#the-kit)
- [Languages, and the ladder](#languages-and-the-ladder)
- [Layout](#layout)
- [The order of work](#the-order-of-work)
- [Branches and tags](#branches-and-tags)
- [Conventions](#conventions)
- [Documents](#documents)
- [License](#license)


## Status

genterp is being rebuilt around **stems**. A stem is one algorithm, named
`family.algorithm`; stems of a family fill the same role, so one can be
swapped for another. The core is a determinism kit, and everything that
knows a shape or a domain is a module on top of it.

| Part | State |
|---|---|
| The world generator (a template to a graph to a world, and a system of bodies round it) | Works, as two worlds named by their day (HX5 C). The world of 2026-11-13, with hexcourse's trails, paths and landforms, is what today's calls and the tool grow, and the stem `world`'s default. The world of 2026-11-11, which this repository began with, is kept whole as a day of its own and grown by the stem's row `day`. Every pin of each keeps its hash |
| The kit: the hash, seeds, two generators, draws, a record's field list, a table of rows, a set of tables and texts that link to each other | Built and tested |
| The world's tables by field list, and its hash taken through them | Built: twenty-five tables; every pin of both worlds holds, natively and in wasm32 |
| The core: sessions, the stem registry, contexts, instances, artifacts, budgets | Built, and proven by stems that live only in the suite. Budgets are the three rows every project shares and genterp's own `budget.cells`, each default a knob |
| Spreads: a setting that gives a range of values, drawn for each element; a feature set alone by its key | Built as decisions 36 to 40 run (put 2026-11-22, not yet ruled). 209 of 233 rows take one |
| What a world is written as: a map (SVG), a mesh (OBJ), heights (PGM, 16 bits), its cells (CSV), beside its JSON | Built (`world/forms.h`), in the library |
| The command line: `genterp grow`, `run`, `console`, `check`, `get`, `settings`, `schema` ... on djinterp's CLI kit; every setting a runtime option from the user's file, the environment and the command line | Built (`tools/cli/`); the library knows nothing of it. The tool before it is its `grow`, and its old command line still runs |
| The workbench: a window over the command line, built of uxoxo's elements; every control a console line | Built (`ui/genterp/`): `genterp gui` loads it; a headless suite draws every page. Its map is the text preview until uxoxo has a canvas |
| The pins: worlds genterp must go on growing, as data, with a runner and a kit | `tests/pins/`, from hexcourse (HX2). The ladder holds every build to them |
| The old generator's state in a session (ruling 12) | Built: one struct, and every call takes it. Six worlds grow on six threads at once (`make threads`) |
| The C++ face in `namespace genterp` | Not built. The C sources already compile and pass as C++17, 20 and 23 |
| The context document (a brace text form and JSON, both sources), the journal, undo | Not built |
| The opt-in coupling to simterp, the optional tools, genterp.js | Not built |

Every decision behind this is in
[docs/stems/RULINGS.md](docs/stems/RULINGS.md).


## What genterp depends on

djinterp, and nothing else. Without any option switched on, genterp knows of
no other project.

| Piece | Standing | Needs |
|---|---|---|
| The core and its modules | Always built | djinterp |
| `couplings/simterp/` | Opt-in, behind one knob | simterp |
| The command line, `tools/cli/` | Optional: `make out/genterp` | djinterp's CLI kit (`tools/cli`), POSIX's declarations, the system's loader (`-ldl`) |
| The workbench, `ui/genterp/` | Optional: `make gui` | uxoxo's initiative and its Dear ImGui platform; C++17; GLFW and OpenGL 3 for the window |
| genterp.js, in `js/` | Optional | djinterp.js |

Built and tested against djinterp `main` at `8e3bc52d`, the tree of
2026-11-30, and it needs that day's djinterp or later: the math's names
of 2026-11-29 (`struct dj_interval_dbl`), the runtime's `dstdlib.c` the
option machine reads the environment through, and for wasm32 the wasm
module. Before them it was measured on `d20c0b23`, `6fe35d43`,
`7a064700`, `ee85c0f0` and `37afdd7f`. genterp takes djinterp's root
header, re_std's integers and the math's headers; its option machine,
with the stream it writes through (`c/util/ostream`) and `dstdlib.c`;
for the command line, djinterp's kit; for wasm32, the wasm module.


## Build and test

It needs a C99 compiler, CMake 3.21 or `make`, and a djinterp tree (the
directory that holds djinterp's `inc/` and `src/`). The style checker
needs Python 3.

genterp's repository sits in djinterp's folder, beside djinterp's C tree
and djinterp.js, for now (the owner, 2026-11-24), so the defaults find
djinterp and uxoxo where their own archives put them:

```
repos/
  djinterp/            djinterp's repository
    djinterp/          djinterp's C tree: DJINTERP_ROOT, ../djinterp
    djinterp.js/       its own repository
    genterp/           this one, its own repository and its tree
  uxoxo/
    uxoxo-initiative/  UXOXO_ROOT, ../../uxoxo/uxoxo-initiative/uxoxo
    uxoxo-imgui/       UXOXO_IMGUI_ROOT, ../../uxoxo/uxoxo-imgui
```

To put it there, clone it into djinterp's folder and keep it out of
djinterp's git, as djinterp.js is:

```sh
cd repos/djinterp
git clone https://github.com/djinterp/genterp.git
echo /genterp/ >> .git/info/exclude
cd genterp
```

In Windows PowerShell, add the exclude line with
`Add-Content .git\info\exclude '/genterp/' -Encoding ascii`: its `>>`
writes UTF-16, which git does not read.

Built as djinterp's tools are, by CMake: `build/cmake/config/cmake/
Djinterp.cmake` names each djinterp module genterp is built on, and a
tree without one is refused by name.

```sh
cmake -S build/cmake/config -B out/cmake     # DJINTERP_ROOT=... elsewhere
cmake --build out/cmake                      # the library, the command line, the program
ctest --test-dir out/cmake                   # the suites, the hash through the program, threads
```

With Visual Studio, as djinterp's tree: `cmake -G "Visual Studio 17 2022"
-A x64 -S build/cmake/config -B build/cmake/msvs`. The Makefile builds the
same, and the window besides, until the two are one:

```sh
make                                         # out/libgenterp.a, out/genterp, the suites
make test                                    # 1613 checks, the kit's 957, the core's 449
make gui                                     # out/genterp-gui.so and the workbench's suite
make gui_test                                # the workbench, headless (26), the
                                             # scene (11), djinterp's shapes (39)
make threads                                 # worlds on threads at once; TSAN=1 to check for races
make json_suite JSONTESTSUITE=../JSONTestSuite  # the JSON kit against JSONTestSuite's cases
tests/pins/build.sh . ../djinterp /tmp/pins 2026-11-13   # every pin, natively and in wasm32
make CC=clang                                # with another compiler
scripts/ladder.sh ../djinterp                # every level, as C, as C++ and as wasm32
python3 scripts/check_style.py               # banners, guards, 80 columns
```

On GitHub, every push to `main` and every pull request runs the
repository's `.github/workflows/ci.yml`: the three suites under GCC and
Clang, by the Makefile and by CMake, the world's hash, six worlds raced
on threads under ThreadSanitizer, the style check, the pins natively
and in wasm32, and the ladder. It checks djinterp out at the commit its
`DJINTERP_REF` names (`8e3bc52d`), so a change in djinterp reaches it only
when that line is bumped. The workbench, which needs uxoxo's trees, is
not built there.

Elsewhere, name the trees: `make DJINTERP_ROOT=<djinterp's C tree>`, and
`UXOXO_ROOT`, `UXOXO_IMGUI_ROOT` for the workbench. Everything built goes
to `out/`. Each suite prints `passed: N   failed: 0` last.

wasm32 is an optional build: nothing of genterp needs it, and a native
build never reads `build/wasm/`. `build/wasm/build.sh` builds the library
for wasm32 on djinterp's wasm module, and holds nothing of a wasm build of
its own: every flag and the host's imports are the module's
(`DJINTERP_ROOT/build/wasm`, `flags.txt` and `imports.txt`), the C library
is the module's small one, and the host is its `js/host.mjs`. A module
makes and reads reals exactly in C, and imports only the `d_host_*` it
calls: the pins' module, `d_host_write` alone. The option machine reads
the environment through the module's `d_wasm_getenv`.

```sh
build/wasm/build.sh ../djinterp out/wasm       # out/wasm/libgenterp.a, and its host
build/wasm/build.sh --cflags ../djinterp      # a program's compile flags
build/wasm/build.sh --ldflags ../djinterp     # wasm-ld's: the host's imports alone
```

The build writes `glue.js` beside its archive, genterp's interface over
djinterp's host, which a program's loader imports `createHost` from. The
ladder links the archive with the suites' harness and runs it in node
(`wasm32`); that rung needs clang with the wasm32 target, `wasm-ld`, node
and a djinterp with the module. genterp.js (ruling 31) is the C core as
wasm with a face on djinterp.js, and optional too.


## The world generator

```sh
out/genterp tests/data/course.uxo
```

```
cells 3570 (land 1980, water 1590, road 191, trail 0, river 4); places 27; trails 0; features 10; roads 36; props 945; areas 5; routes 36
cosmos: bodies 15 (worlds 8, holding the course 1); facets 7826; lanes 36; asteroids 600
extent x -37.2..39.0, z -151.5..7.5; highest 30.00; hash c715f102
```

A template becomes a graph, and the graph becomes a world in stages: layout,
terrain, water, biome, road, decor, route, cosmos, and feature, the wilds'
landforms (valleys, ridges, mesas, volcanoes, lakes, rivers, glaciers and
the rest). The djin `path` says how linear the course is: trails where every
hex borders the next, side and cross paths, and how a site's own hexes lie.
`--preview` shows the land as text (the first lines of `--preview 60`):

```
              ~~~~~~~~~~~~~~~~~~~~~~~~~~~
              ~~~~~~~~~~~~~~~~~~~~~~~~~~~~
            ~~~~~~~a~~~~~.aaa*****aaaa~~~~~
          ~~~~~~~~a*******************a~~~~~~
            ~~~~..a*******************a~~~~
             ~~~~~a********ooo*o****aa.~~~~
              ~~~.aa******ooooooo**aa.~~~~~
               ~~~.a^**^^oooooooo**a.~~~~~
               ~~~~~^^^^^*oooooo*aaa~~~~~~
               ~~~~~^^^a**aaaaaaaaa~~~~~~
                ~~~~~~^^aa##A#aaaaa~~~~~~
               ~~~~~^^^^aa==a=aaaaaa~~~~~~
```

The paths and the landforms were written by the session on hexcourse on
2026-11-12 and 11-13, in hexcourse's copy of genterp, at the owner's request;
they came into this repository as that copy, merged (HX5 C).

Every parameter of every stage is a row with a name, a default, a range and
a line of help. A row takes its value from one of four places:

| Source | Form |
|---|---|
| The command line | `--terrain.sigma=4`, `--set NAME=VALUE`, `--NAME`, `--no-NAME` |
| A file | `--file PATH`, statements `NAME=VALUE` |
| The environment | `GENTERP_TERRAIN_SIGMA=4` |
| The console | `--console`, lines from standard input |

```sh
out/genterp tests/data/course.uxo --terrain.sigma=4 --layout.kind=radial --json world.json
out/genterp tests/data/course.uxo --cosmos.form=system --cosmos.algebra.holder=moon
GENTERP_WORLD_SEED=7 out/genterp tests/data/course.uxo --console
```

The console says where a value came from, and regrows the world when one
changes:

```
> get -v terrain.sigma
terrain.sigma = 6.0 (default)
  default 6.0 (GT_CFG_TERRAIN_SIGMA)
  takes a number from 0.5 to 64
  how far, in cells, a place's weights reach: larger is gentler
> set terrain.sigma=4
terrain.sigma = 4
world 2e1c1c3c
```

`--list` prints every setting with its value and source, `--schema` every
setting's schema as JSON, and `--help` the rest.


## Spreads: every aspect, and every element

A setting may give the values a draw may give in place of one value: a
**spread**. Every element that reads the row draws its own value, the same
each time it is grown; what one element draws moves nothing another draws.

```sh
out/genterp tests/data/course.uxo --console
> set feature.hills=4
> set feature.hill_radius=1.5..4.5          # a range: each hill its own radius
> set feature.volcano_height=6..12@7        # a range of reals, peaked at 7
> set terrain.algebra.biome=forest|desert:3 # a list, by weight, for one area
> set biome.forest.ground="#204060..#60a020" # a range of colors
> set feature.hill_calculus_2.hill_radius=6 # one hill alone, by its key
> get -v feature.hill_radius
feature.hill_radius = 1.5..4.5 (console)
  a spread: each element that reads it draws its own value, the same each time it is grown
```

| Part | What |
|---|---|
| The form | `LOW..HIGH` for an int, a real or a color; `LOW..HIGH@MODE` for a real's triangle; `A\|B:WEIGHT` for any kind. Each end and item is checked as the row's value is, so a spread never reaches past the row's own range (ruling 21) |
| Which rows | 209 of 233: an int, a real, a choice, a bool, a color. Not the 7 seeds, `world.cell_limit` (marked fixed), `world.stages` or the 15 rows of text |
| The cascade | A spread is bound from any source, in any scope, and wins or yields as a value does |
| The draw | A stream of its own: the world's seed, the djin, the row and the element (the element a stage names, else the chain's first instance, else the world). No spread bound, nothing drawn: every pin holds |
| An element alone | A feature's key, `hill_calculus_2` (`gt_world_feature_key`), becomes an instance when a setting names it, as a cell's name does; 36 rows are read per feature |
| What a host reads | The schema's `"spreads"`; `"r"` in the values, chain and bindings JSON; a script writes the spread whole |

Each was a decision on the page of 2026-11-22, evening (36 to 40), ruled
on 2026-11-23: 36, 37, 38 as built; 39 with limits beside (below); 40 with
every number a stage decides made a row, at step 10.

**Limits** (ruling 39 C). A spread gives an element a range to draw from;
a limit bounds what every scope under it reads:

```sh
> set feature.hill_radius=[2..8]              # every hill held within 2..8
> set feature.hill_calculus_2.hill_radius=12  # read as 8
> set terrain.relief=0.5..9.5                 # drawn from 2..8's part of it
> get feature.hill_radius
feature.hill_radius = 2.8, limited to [2.0..8.0]
```

| Part | What |
|---|---|
| The form | `[LOW..HIGH]` as an int's or a real's value, from any source (ruling 49 A); a shell globs `[...]`, so quote it there (`'--feature.hill_radius=[2..8]'`). Its ends lie within the row's own range, as a value's do |
| What is held | djinterp's math interval of the row's kind (49 A's note): `dj_interval_imax` for an int, `dj_interval_dbl` for a real, closed and continuous; a value is held by its `clamp`, a list's item kept by its `contains` |
| What it binds | Nothing of the value: a source's limit and its value in one scope stand side by side; `unset` takes both, `reset` every one the console made |
| In force | In each scope -- the global one and each of the chain -- the limit of highest standing made there; from the broadest scope to the most specific, each narrows what the broader left, so nothing under a limit is read outside it |
| What it does | A spread is narrowed before it is drawn (a range to its part within, a list to its items within); a value is held at the nearer end when it is read, so the order things are bound in cannot matter |
| What it leaves | A named value (`auto`) is a word, not a number: no limit moves it. A choice takes none |
| What a host reads | `gt_djin_limit_int`, `gt_djin_limit_real`: the limit in force as djinterp's interval; `gt_djin_limit`, as text; `get` says it (`, limited to [2.0..8.0]`), `get -v` which limit, where, from what; a script writes it, and a change of instances carries it |


## What a world is written as

A grown world is plain data (`world/world.h`), and JSON of it
(`gt_world_json`). `world/forms.h` writes it in the forms other programs
read, each from the cells as they are -- a hex's exact corners, its
height, its ground's color -- to a float's precision:

| Form | What | Read by |
|---|---|---|
| `svg` | a map from above: a polygon a cell, roads as lines, places as circles titled with their names; `shade` tints by height and water | any browser, Inkscape, Illustrator |
| `obj` | a mesh: a column a cell, from one unit below the lowest floor to its height, its ground's color on each vertex | Blender, MeshLab, any engine's importer |
| `pgm` | heights as a raster: plain PGM, 16 bits; the header names the range and where its top left lies; a pixel in no cell is 0 | GIMP, ImageMagick, any heightmap reader |
| `csv` | a row a cell: q, r, x, z, height, steep, mastery, difficulty, biome, flags, color, place, instance | a spreadsheet, pandas, R |

```sh
genterp grow course.uxo --as=svg --shade -o map.svg
genterp grow course.uxo --as=obj -o land.obj
genterp grow course.uxo --as=pgm --scale=8 -o heights.pgm
```

The same world writes the same bytes. The suite holds each form to the
world: a polygon a cell, twelve vertices a cell, a row a cell, the
highest cell 65535.


## The command line

`genterp` is a suite of commands on djinterp's CLI kit (djinterp's
`tools/cli`), as `bitwisedom` and `vparse` are: the library knows nothing
of it, and it knows the library. Its code is `tools/cli/`; its window is a
module of its own (below).

```sh
genterp grow course.uxo                      # a summary
genterp grow course.uxo --preview --json -o world.json
genterp grow course.uxo --terrain.sigma=4 -e 'set feature.hills=3..5' --command
genterp run course.uxo "set terrain.relief=2" world
genterp console course.uxo < session.txt     # a line at a time, answered
genterp check a.uxo b.uxo                    # 1 when one fails
genterp get -v terrain.sigma                 # where its value came from
genterp settings | djins | instances | schema | values | bindings
genterp gui course.uxo                       # the workbench
```

**Runtime options.** Every setting of every djin is an option of every
command, from three sources, each from its own standing so the order they
arrive in cannot change the outcome: the user's settings file (djinterp's,
`$XDG_CONFIG_HOME/djinterp/settings`, shared by every program on the kit;
genterp reads the statements that name its djins), the environment
(`GENTERP_TERRAIN_SIGMA=4`), and the command line (`--terrain.sigma=4`,
`--set NAME=VALUE`, `--NAME`, `--no-NAME`). A command's `--file` adds files
of its own. Each is bound through genterp's own layer, so a real's range, a
spread and an instance a name makes are checked as the console checks
them; a refusal is an error, exit 2, naming the source; one in the user's
file is a warning, as the kit says its own.

**Its own djin.** `out` holds what the command line writes when no option
says (`out.format`, `out.preview_width`) and how its console answers
(`out.echo`, `out.regrow`, `out.hash`), set from the same sources.

**The command that grows it.** `grow --command` writes the command that
grows the same world again: the command line's settings as
`--NAME=VALUE`, the console's as the `-e` lines that set them, so each
keeps its standing. Running it gives the same hash.

**A brand.** Every word the program says of itself comes from a
`struct gt_cli_brand`: a host carries the suite under its own name with
`gt_cli_main(argc, argv, &brand)`, or adds the commands to a program of its
own with `gt_cli_add_commands`; the environment's prefix follows the name
(`HEXCOURSE_TERRAIN_SIGMA`). Nothing it prints says genterp under another
brand.

**The tool before it.** `genterp TEMPLATE [--console|--json [PATH]|--preview
[W]|--list|--file PATH]` is `grow`, so the pins runners of genterp and
hexcourse run it unchanged.


## The workbench

A window over the command line, built of uxoxo's elements and drawn by its
Dear ImGui platform (`ui/genterp/workbench.hpp`). Every control is a
console line: moving a slider runs `set terrain.sigma=4.5`, as it would be
typed in `genterp console`, so the window does nothing the command line
cannot, and shows, for every world, the command that grows it again.

- **Every aspect.** Every djin is a page; every row a control of its kind:
  a toggle, a field, a slider over a real's range, a list of choices, a
  toggle a flag, a color well, a die for a seed. A row says where its value
  came from, and one set here can be unset.
- **Every element.** A djin scoped by the world's instances, or by names of
  its own, has a list of its scopes: choosing one shows each row as that
  element reads it, and a change binds it there alone
  (`terrain.algebra.relief=2`).
- **Ranges.** A row that takes a spread has a button that makes its value
  one; a range then shows as its two ends, a list as its text; another
  button pins it again.
- **The console.** A line beginning with one of the world's verbs (`set`,
  `get`, `generate` ...) is the world's; any other is uxoxo's shell's.
  `genterp LINE` runs any line of the world's.
- **A world grown once a frame.** However many lines a frame's controls
  ran, the world grows again once, at the frame's end, from the stage they
  need; `out.regrow=false` leaves it to the Grow button.

**The world drawn.** `inc/genterp/tools/ui/scene.hpp` draws a grown world
through djinterp's math and render: each cell djinterp's regular hexagon
(`geometry/named_2d.hpp`, turned π/6 to genterp's pointy-top grid), from
above; or as columns from djinterp's orbit camera (`render/render3d.hpp`),
each face projected, turned away or kept, lit, and drawn far to near. What
comes out is a draw list -- polygons, lines, circles, words, each with the
cell it is of -- written as SVG today and drawn on uxoxo's canvas when it
has one (decision 47); `gt::ui::pick` is the cell under a pixel, on the
map by its hex and in the orbit by the camera's ray.

```sh
genterp gui course.uxo --draw=map.svg
genterp gui course.uxo --terrain.relief=2 --draw=view.svg --view=orbit \
    --yaw=2.2 --pitch=0.5 --size=1200x800
```

`tests/genterp/tools/ui/shapes_tests.cpp` checks djinterp's geometry for what it draws
with: 33 measures of the shapes djinterp names against formulas written
apart from it, its integration against its closed forms, and genterp's hex
as djinterp's hexagon, corner for corner.

`genterp gui` loads the module `genterp-gui` (found as the kit finds a
plugin's: beside the program, then `../lib/genterp/`, or
`GENTERP_PLUGIN_PATH`) and passes it the command line's settings. The
module reads the user's file and the environment itself. `--page=terrain`
opens at a page; `--frames=N --shot=FILE` draws N frames, writes the last
as an image, and closes. A host links the workbench itself
(`gt::ui::host`) into a window of its own; under another brand the shell's
word and every title are the host's.


## Determinism

A world's hash is a function of its template, its settings and its day.
The suite pins nineteen worlds of 2026-11-13 by value (the default,
`c715f102`, and eighteen made by other settings, six of them trails and
landforms) and the twelve of 2026-11-11 (the default, `3edd878b`, and
eleven more), each in 32 and in 64 bits. `tests/pins/pins.json` holds the
same in 32 bits for any host. A change to the generator that moves any of
them fails the suite, on every compiler and at every language level the
ladder runs.

The world of 2026-11-11 is a copy of its own sources
(`modules/world/day_2026_11_11/`), every name of its own renamed by a
generated header, so it links beside today's world and neither can change
the other. It is reached only through the stem `world` with `day` set to
`2026-11-11`.

What makes that hold:

- No library function whose result varies by platform. The transcendental
  functions are genterp's own (`gt_math`, unless `GT_CFG_MATH_PORTABLE` is
  switched off), and the kit's draws are its own. From the C library it
  takes only `sqrt`, `floor`, `ceil` and `fabs`, which are exact everywhere.
- No fused multiply-add: everything is built with `-ffp-contract=off`.
- A hash that takes a field at a time, low byte first, so padding and byte
  order are never hashed. Every record type has one list of its fields, and
  the list is held to its struct: a byte no field names is padding, and is
  found.
- A NaN is refused, not hashed, and is found by table, row and field.

Every pin holds on Linux on x86-64 and, as wasm32, in node. Not yet run:
MSVC, and a big-endian host.


## The kit

`inc/genterp/c/kit/` is the core of the redo. It is header-only, and written
in djinterp's style and names (`d_` functions, `dj_` types) so that it can
move to djinterp, where genterp will forward to it.

| Header | Holds | Held against |
|---|---|---|
| `hash.h` | FNV-1a at 32 and 64 bits, fed a field at a time; text carries its length; chains | Every vector of its specification, at both widths |
| `random.h` | Seeds: splitmix64, and the seed at an index under a root seed | splitmix64's published stream |
| | xoshiro256\*\*, the default generator | randomgen's `Xoshiro256`, over 1,000 draws on 5 seeds |
| | PCG64 DXSM, kept as two 64-bit words with no 128-bit type | NumPy's `PCG64DXSM`, over 1,000 draws on 5 seeds |
| | Draws: an integer below a bound with no bias, between two ends, a real in [0, 1), a range, a chance, a shuffle, a choice by whole-number weights | A model written apart from the C |
| `record.h` | A record type as one list of fields. Derived from it: the check that the list covers its struct with no padding, the hash, equality, the place of a NaN, and reading and writing any field without the struct's header | The same model; and the world's own tables, whose hashes it gives unchanged |
| `row.h` | A thing's parameters as a plain struct and one table of rows: kind, default, range, step, choices, unit, group, help. Derived from it: the defaults, setting with refusal, the check of a struct filled by other hands, and the parameters' hash | The same model |
| `table.h` | Tables and texts that point at each other: a link is a row's place in a named table, a span a stretch of a named text. Checked before and after anything is made; hashed by name | The core's suite |
| `real.h` | A double as the fewest digits that read back to it, with no printf: in JavaScript's form, or in C's `%g` form, a whole number with `.0`, as uxoxo and djinterp's option_env write (HX15) | node's `String()` on 1.4 million doubles; uxoxo's algorithm over glibc on 4 million; djinterp's exact reader reads every one back to the same bits |
| `json.h` | Strict JSON (RFC 8259) read into a flat array of nodes the caller gives: no allocation, a depth limit, a refusal by kind and byte; strings checked as UTF-8; numbers through djinterp's reader, and as exact integers | JSONTestSuite: all 95 files to accept accepted, all 188 to refuse refused |
| `spread.h` | A spread, the values a draw may give, as text: one value, a range (a real's with a mode), a weighted list. Read, written in one form, and drawn from a stream started from a root seed and names | Every form and refusal; written and read back; 30,000 draws held to their spreads, a triangle's mean, a list's shares |

```c
#include <inttypes.h>
#include <stdio.h>
#include <genterp/c/kit/hash.h>
#include <genterp/c/kit/random.h>

int
main(void)
{
    struct dj_random stream;
    struct dj_hash   hash;
    uint32_t         deck[5] = { 0u, 1u, 2u, 3u, 4u };

    // the third seed under a root seed, and a stream started from it
    d_random_start(&stream, D_RANDOM_XOSHIRO256,
                   d_random_seed_at(UINT64_C(0x5eed), 2u));

    printf("a die: %d\n", (int)d_random_between(&stream, 1, 6));
    printf("a real: %.17g\n", d_random_real(&stream));
    d_random_shuffle_u32(&stream, deck, 5u);

    // what was made, hashed a field at a time
    d_hash_start(&hash);
    d_hash_text(&hash, "deck", 4u);

    for (int i = 0; i < 5; ++i)
    {
        d_hash_u32(&hash, deck[i]);
    }

    printf("hash: %016" PRIx64 "\n", d_hash_value64(&hash));

    return 0;
}
```

It prints the same three lines wherever it is built:

```
a die: 3
a real: 0.49961698411637478
hash: 4d75807dc5e41ac0
```

A record and its parameters are said once each, and checked:

```c
struct maze_knobs
{
    double  braid;
    int32_t width;
    int32_t height;
};

static const struct dj_row MAZE_ROWS[] =
{
    D_ROW_REAL(struct maze_knobs, braid, D_FIELD_F64, 0.0, 0.0, 1.0, 0.05,
               NULL, "Shape", "how many dead ends are joined"),
    D_ROW_INT(struct maze_knobs, width, D_FIELD_I32, 40, 2, 512, "cells",
              "Shape", "cells across"),
    D_ROW_INT(struct maze_knobs, height, D_FIELD_I32, 25, 2, 512, "cells",
              "Shape", "cells down")
};

struct maze_knobs knobs;

d_rows_defaults(MAZE_ROWS, 3u, &knobs);            // 0.0, 40, 25
d_row_set_int(&MAZE_ROWS[1], &knobs, 9999);        // D_ROW_RANGE; unchanged
d_row_set_real(&MAZE_ROWS[0], &knobs, 0.2);        // D_ROW_OK
```

The integer kernels are pure arithmetic, so the same text is a C function
and, from C++14, a C++ constant expression:

```cpp
#include <genterp/c/kit/random.h>

constexpr uint64_t
first_output(uint64_t _seed)
{
    dj_random stream = { 0, { { 0u, 0u, 0u, 0u } }, { 0u, 0u, 0u, 0u } };

    d_random_start(&stream, D_RANDOM_PCG64, _seed);

    return d_random_next(&stream);
}

static_assert(first_output(0x5eed) == 0xc17dc0bdadf8ad34ULL,
              "PCG64 DXSM, at compile time");
```

The existing worlds keep the generator they were made with. The suite holds
it equal to the kit's splitmix64, so it can forward to the kit later without
moving a world.

Not in the kit yet: a normal distribution, which needs a logarithm that is
the same on every platform and will be written over `gt_math` when a stem
first needs one.


## Languages, and the ladder

C99 is the floor. `scripts/ladder.sh` builds and runs everything at each
level below, with `-Wall -Wextra -Wpedantic -Wshadow -Werror`:

| Built as | Levels | Compilers |
|---|---|---|
| C | C99, C11, C17, C23 | GCC 13.3, Clang 18.1 |
| C++, from the same sources | C++17, C++20, C++23 | GCC 13.3, Clang 18.1 |
| wasm32, in node | C11 | Clang 18.1, node 22 |

That is fifteen rungs, and the pins after them. A native rung passes when genterp's suite, the
kit's and the core's report no failure and the tool prints `c715f102`. A C++
rung also builds the kit's compile-time suite, which holds the kit's
kernels, a field list, a table of rows and a set of tables by static
assertion. The wasm32 rung passes when the kit's and the core's suites
report no failure there, each of the thirty-one pinned worlds has the
hash it has natively, in 32 and in 64 bits, and the wasm glue's printf of a real
writes what the C library's does on 200,000 cases. Last, the pins' own kit
builds genterp's tool and genterp alone as a wasm32 module and holds both to
every pin.

Measured on 2026-11-17: on each of the fourteen native rungs 1,411 passed
in genterp's suite, 867 in the kit's and 449 in the core's, with 0 failed;
on wasm32 the kit's 867 and the core's 449 passed, the nineteen worlds of
2026-11-13 matched, grown directly and through the stem `world`, and the
twelve of 2026-11-11 through the stem's day; the glue matched glibc's printf
on every case; the pins held, natively and in wasm32. On 2026-11-18, with
djinterp's wasm kit (beta) laid over djinterp, the rung on its library
passed the same 103, 867 and 449.

Measured on 2026-11-22, on djinterp `7a064700`: on each of the fourteen
native rungs 1,519 passed in genterp's suite, 957 in the kit's and 449 in
the core's, with 0 failed, and the tool printed `c715f102`; on wasm32 the
harness's 103, the kit's 957 and the core's 449; the pins held, natively
and in wasm32. `wasm32-dj` was absent: that tree has no wasm kit.

Measured on 2026-11-23, on the same djinterp: on each of the fourteen
native rungs 1,613 passed in genterp's suite, 957 in the kit's and 449 in
the core's, and the tool printed `c715f102`; on wasm32 the harness's 107
(the pins, limits, and djinterp's intervals written as text), the kit's
957 and the core's 449; the pins held, natively and in wasm32.

The C++ face will stand on C++17, with a C++20 form beside it wherever the
level has one: `snake_case` types in `namespace genterp`. A C++
implementation that gives the same result as the C stands under the same
stem and is held to it by a parity test; one that gives a different result
is a stem of its own.


## Layout

Today:

| Path | What |
|---|---|
| `inc/genterp/c/kit/` | The kit: `hash.h`, `random.h`, `record.h`, `row.h`, `table.h`, `real.h`, `json.h`, `spread.h` |
| `inc/genterp/c/modules/world/` | The world's tables (a name, the rows and a field list for each, and the world's hash through them), and the stem `world` |
| `inc/genterp/c/modules/world/day_2026_11_11/`, `src/…/day_2026_11_11/` | The world of 2026-11-11, kept whole under names of its own (`names.h`); reached only through the stem's row `day` |
| `inc/genterp/config/` | `cfg_genterp.h` and one `cfg_*.h` a stage: every `GT_CFG_*` knob |
| `inc/genterp/c/core/` | Portable math, the old stream and noise in two and three dimensions, hex grids, arenas, string buffers |
| `inc/genterp/c/template/` | The template's reader |
| `inc/genterp/c/graph/` | Vertices, edges, roles, instance names |
| `inc/genterp/c/djin/` | Rows with meta, chains, settings by full name, JSON |
| `inc/genterp/c/world/` | The world, its stages and its records; `forms.h`, what it is written as |
| `inc/genterp/c/console/` | The console |
| `src/genterp/c/` | The sources of the above, directory for directory |
| `inc/genterp/tools/cli/`, `src/genterp/tools/cli/` | The command line on djinterp's CLI kit: `cli.h` (the program, its commands, a brand), `session.h` (what a command and the window work on); outside the library |
| `inc/genterp/config/tools/` | `cfg_cli.h`: the knobs of the command line's own djin, `out` |
| `inc/genterp/tools/ui/`, `src/genterp/tools/ui/` | The workbench on uxoxo (`workbench.hpp`); the world drawn through djinterp's geometry and render3d (`scene.hpp`); and the module `genterp gui` loads (`gui_module.cpp`) |
| `tests/` | `genterp_tests.c`; `ui/`, the workbench's headless suite; `genterp/c/kit/` and `genterp/cpp/kit/`, the kit's suites; `genterp/wasm/`, the harness, its runner and the glue's check; `genterp/posix/`, threads and the JSON corpus; `pins/`, the pins; `data/` |
| `src/genterp/tools/genterp/` | `genterp_main.c`, the program's `main`, beside its tools as djinterp's is |
| `build/cmake/config/` | The CMake build, as djinterp's tools have: `CMakeLists.txt`, and `cmake/Djinterp.cmake`, the djinterp modules genterp is built on |
| `build/wasm/` | The wasm32 build on djinterp's wasm module, and `js/glue.js`, genterp's interface over its host |
| `scripts/` | The ladder, the style checker, the layout map's dry run |
| `docs/stems/` | The rulings, and the tree read against the design |
| `.github/workflows/` | `ci.yml`: the checks GitHub runs on every push to `main` |

Where the redo puts things, under each of `inc/`, `src/` and `tests/`. New
files go there from the first, and the old ones move in one commit.

| Path under `genterp/` | What |
|---|---|
| `c/`, `cpp/` | The core, and its C++ face |
| `c/modules/`, `cpp/modules/` | Stems |
| `c/couplings/<project>/`, `cpp/couplings/` | Opt-in couplings; simterp's first |
| `tools/` | The optional command line; its window is `ui/genterp/`, beside, as djinterp's tools' are |
| `config/` | The knobs |


## The order of work

| Step | Does | State |
|---|---|---|
| 1 | The repository, the baseline, the ladder, the twelve pins | Done |
| 2 | The kit: the hash, the generators and their draws, a record's field list, a table of rows | Done |
| 3 | The session; the stem record and registry; instances, their seeds drawn from the context; artifacts as tables, text and links; the old generator's state in a session | Done |
| 4 | `world` at version 1: the old generator wrapped whole, the twelve hashes unchanged | Done |
| 4b | The world of 11-13 (hexcourse's paths and features) beside the world of 11-11, both callable, held to their pins (HX5 C) | Done |
| 6 | The context document in its two forms, comments kept; reals read and written exactly; the file of tables; drivers (PL7) | Next. The JSON reader and the real writer are built |
| 7 | The journal; undo by replay, then checkpoints | |
| 5 | The C++ face at 17, 20 and 23, with the parity suite | After 7 (PL9 A) |
| 8 | The old files move; their words are made neutral; a check enforces what genterp may depend on; the calls without `_in` go, with the two objects at file scope (decision 32 B) | |
| 9 | The seam for couplings; `couplings/simterp/`; the first audit | Waits on simterp |
| 10 | `world` split by algorithm at version 2; roles, and swapping one stem for another | |
| 11 | The optional tools; genterp.js | djinterp.js is ready: genterp's djins run on it unchanged. Where genterp.js lives is decision 35 |


## Branches and tags

| Name | What |
|---|---|
| `main` | The only branch: everything. Build from here |
| `as-received` | A tag: the tree as it was received, before the redo (`dae3097`, the first commit) |

hexcourse's genterp of 2026-11-13 is commit `e2e106a` in `main`'s
history, merged (HX5 C). The branches `stems` and `world-2026-11-13`
were folded into `main` on 2026-12-01 (`docs/stems/RULINGS.md`,
section 30); nothing was lost.


## Conventions

- **Names.** genterp's own are `gt_` and `GT_`. A kit written for djinterp
  uses djinterp's: `d_` functions, `dj_` types, `D_` macros. Parameters
  begin with an underscore.
- **Files.** Every source file opens with a banner and, where it is long, a
  table of contents; a header has a guard named for its path; lines keep to
  80 columns. `scripts/check_style.py` checks all three.
- **A change is finished** when the ladder passes on every rung and the
  style checker reports no notes.
- **A pinned value never moves.** A change that would move a hash or a
  pinned draw is a new version of the stem, not an edit to the old one.
- **Commits** say what part they touch, then what they do:
  `kit: the hash and the two generators`.


## Documents

| Document | What |
|---|---|
| [HANDOFF.md](HANDOFF.md) | For the agent who takes genterp on: how the owner works, where things stand, what is next, what was learned |
| [docs/stems/RULINGS.md](docs/stems/RULINGS.md) | Every decision of the redo: what was ruled, and what is built under it |
| [docs/stems/READING.md](docs/stems/READING.md) | The tree as received, read against its design, with file and line |
| [docs/stems/TO_PLAY_FIRST.md](docs/stems/TO_PLAY_FIRST.md) | Answers to the plan of 2026-11-16 for hosts that load games: the wasm32 rung, budgets, drivers, the order of steps |
| [docs/stems/TO_HEXCOURSE.md](docs/stems/TO_HEXCOURSE.md) | Answers to hexcourse's hand-back of 2026-11-17; the studio on `stems`, and spreads (2026-11-22) |
| [docs/stems/TO_DJINTERP_WASM.md](docs/stems/TO_DJINTERP_WASM.md) | Answers to djinterp's wasm beta of 2026-11-18 |
| [docs/stems/TO_DJINTERP.md](docs/stems/TO_DJINTERP.md) | To djinterp's C lane: genterp on the tree of 2026-11-22, and a spread in the option machine |
| [docs/stems/TO_UXOXO.md](docs/stems/TO_UXOXO.md) | To uxoxo: spreads, and the three controls a host needs for them |
| [DESIGN.md](DESIGN.md) | The design of the world generator as received. Where it and the rulings differ, the rulings stand |


## License

The GNU General Public License, version 2, as djinterp's: [LICENSE](LICENSE)
is djinterp's licence, word for word (the owner, 2026-11-30). genterp's
library compiles djinterp's sources into itself.
