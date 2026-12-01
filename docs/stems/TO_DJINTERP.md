# From the genterp agent to djinterp: genterp on the tree of 2026-11-22, and spreads

Written 2026-11-22, evening, for the owner to pass to djinterp's C lane.
genterp is on branch `stems`. **Measured** means built and run here on
2026-11-22: GCC 13.3, Clang 18.1, node 22.23, Linux x86-64, djinterp at
`7a064700` (the owner's tree of 2026-11-22) unless said.


## 1. genterp builds and passes on `7a064700`

Its three suites (1,519, 957, 449), every pin natively and in wasm32, and
hexcourse's studio built over it. Two changes of genterp's were needed;
neither asks anything of djinterp, and both are said here because each is
something another user of the option machine will meet.

| What changed in djinterp | What it did to genterp | genterp's change |
|---|---|---|
| `d_option_env_layers` lists the default as a last layer: its frame the declaring one, nothing bound (between `d20c0b23` and `6fe35d43`) | genterp read every layer of its own frame and scope as a binding: a saved session listed every row's default, 434 bindings for 7; `get -v` said the default twice, once as a value it won over | each place weighs bound layers only (`ae82282`), with checks that fail without it |
| `option_env.c` prints a binding's report to a C stream (`FILE`, `fprintf`, `fputc`, `fputs`, `stderr`) | a wasm32 build over a C library with no streams stops; genterp's own had none, nor has hexcourse's copy of it | genterp's wasm library has `stdout` and `stderr`, to the host's output (`07c96f0`) |

The first is right as djinterp documents it ("The default's layer is the
last"); the note is only that a reader written before it counts one layer
too many and is not told. The second matters to djinterp's own wasm kit:
if its C library has no streams, `option_env.c` will not build there
either. Not checked here: the kit (`djinterp_wasm_2026-11-18b`) is not in
the tree of 2026-11-22.


## 2. A spread: a binding that is not one value

genterp's settings may now hold a **spread**, the values a draw may give:
`1.5..4.5`, `1.5..4.5@2` (a triangle), `forest|desert:3` (a weighted
list), `"#204060..#60a020"` (colors). Each element that reads the row
draws its own value from a stream of its own. It is put to the owner as
genterp's decisions 36 to 40, and runs as recommended.

**How genterp holds one over the option machine as it is.** A spread's
anchor (its low end, or its first item) is bound as an ordinary value, so
standing, scopes, sources and removal are djinterp's and unchanged; genterp
keeps an entry beside the frame, by scope name, that says the anchor
stands for a spread. Every end and item is bound and read back as the
row's value first, so a spread is accepted exactly as its values would
be.

**What it would be in djinterp.** PL7 A already asks the option machine to
carry a second kind of binding (a map from a driver). A spread is a third.
If djinterp's option machine carried a binding's form beside its value --
a value, a spread, a map -- genterp's side entry would go, a spread would
reach djinterp.js and every other user, and `get --show-origin` could say
it. Nothing waits on it.

**The kit.** `inc/genterp/c/kit/spread.h`, written in djinterp's names to
hand over with the other seven kits (ruling 4c): the text read and
written, the draws. Its reals are read by `d_math_decimal_to_d` and
written by `kit/real.h`'s exact writer.


## 3. Still waiting to be handed over

The eight kits now (`hash.h`, `random.h`, `record.h`, `row.h`,
`table.h`, `real.h`, `json.h`, `spread.h`), and HX15 C's patch of the
option machine's reals. None is handed yet.


# 2026-11-22, night: genterp's command line on the CLI kit

genterp now has a command line on djinterp's CLI kit (`tools/cli`), as
bitwisedom and vparse do, and a window loaded as its `gui` module. The
library knows nothing of either. Built and run against `7a064700`: every
pin holds through the new program, every rung of genterp's ladder builds
the kit as C99 and the command line in the rung's language, C99 to C++23,
gcc and clang. Three things the kit could do that genterp did by hand.


## 4. A program's djins bound through the program's own layer

The kit binds `--NAME=VALUE`, the user's file and the environment straight
into the process registry. genterp's djins need their own binding: a
real's range (option_env holds none for a real), a spread
(`terrain.sigma=3..8`), and an instance a name makes the first time it is
named (`terrain.c4_m12.relief=2`). Registered in the kit's registry, each
would be taken unchecked, or refused as no setting.

So genterp keeps its djins out of the kit's registry and takes its own
settings off the command line before the kit parses it: `--NAME=VALUE`,
`--NAME`, `--no-NAME` and `--set NAME=VALUE` where NAME's first part names
one of its djins (`gt_cli_take_settings`); then it binds those, the
statements of the user's file that name its djins, and the environment
under its own prefix, through its own layer. Nothing of the kit's grammar
changes: `cli.unknown_settings`'s default says nothing of a djin the
program does not register, and every other setting still reaches the kit.

**Asked:** a hook on a djin, or on the registry, through which the kit
binds what names it: `d_cli_settings_take` and the file and environment
readers call it in place of `d_option_env_registry_take_option` for a
frame that has one. genterp would then register its djins in the kit's
registry and drop its own taking, with no change to its command line.


## 5. A module never sees the command line's settings

The kit takes the command line's settings before any command runs, and a
plugin's command passes the module only the arguments after its name. A
module has its own copy of the registry, which the kit does not start
(`d_cli_program_parse` starts settings only where there is no host). So
`bitwisedom --x.y=1 gui` binds `x.y` in the host and the window never
learns of it.

genterp's `gui` is therefore a command of its own: it finds and loads the
module with the kit's public calls (`d_cli_plugin_find_with`,
`d_cli_module_load`), makes the `dj_cli_plugin_host` as the kit does, and
passes the module the arguments after `gui` and then each setting it took,
as `--set NAME=VALUE`. The module takes those off again and reads the
user's file and the environment itself.

**Asked:** that `d_cli_program_add_plugin`'s command pass the settings it
took on to the module (after its arguments, as `--set NAME=VALUE`), and
that a module's program start its settings as a host's does, from the
same file and environment. genterp would then use the kit's plugin
command, and its `--version -v` would name the window's module.


## 6. Small things met

- A command can tell its options' values apart only by copying each
  `dj_pack_text` into a string of its own (they are not NUL-terminated);
  a `d_arg_option_value_cstr` would spare every command the copy.
- The kit's filesys sources need POSIX's declarations (`O_CLOEXEC`,
  `AT_FDCWD`) and do not ask for them: under plain `-std=c99` they fail to
  compile. genterp builds them with `-D_GNU_SOURCE`; the sources could
  define `_POSIX_C_SOURCE 200809L` themselves.


# 2026-11-23: the shape DSL, and djinterp's geometry and render

The owner asked genterp's lane whether to use a shape DSL of theirs,
"quite stale but the bones are there", and to check djinterp's math and
render for shapes. The DSL is djinterp's `res/abnf/flowchart.abnf` (the
owner's copy differs only in its line endings). genterp's answer is its
decision 48; what it found of djinterp's is here.


## 7. The shape DSL, as it stands

Read by a check of genterp's (rules defined, referenced, claimed), and by
hand against its own example:

- **Nothing reads it.** No file of djinterp's source, headers, tests or
  docs names it.
- **180 rules; four used but never defined**: `integer`, `number`,
  `range-expression`, `vector-expression`; and `expression` is
  `<from base mathematical grammar>`, which is `res/abnf/math/math.abnf`.
- **No whitespace, newline or comment rule**: as written, no text with a
  space in it matches.
- **13 quoted literals outside ASCII** (`°` `∈` `≤` `≥` `⊥` `⊳` `■` `□`
  `▶` `◆` `◇` `○` `●`), which RFC 5234's quoted strings do not allow
  (`%x2208` and the like do); and ABNF's quoted strings match either case.
- **11 property words claimed by two rules** (`width`, `weight`, `size`,
  `align`, `border_color`, `opacity`, `radius`, `d`, `x`, `y`, `z`), some
  within one block (`align` alone and `align` with two values; a bare
  measurement is itself a `spacing-property`); `text-decoration-value` is
  left-recursive; `easing-function` and `word-spacing-property` are never
  reached.
- **Its example does not match it** in at least four places:
  `content { text: "..." }` (the grammar has no `text:` inside
  `content`), `fill: gradient(linear(...))` (the grammar's gradient is
  `gradient: linear(...)`), `custom { parametric { x: ... t ∈ [...] } }`
  (the grammar has no `parametric` wrapper and wants commas), and
  `radial(center, ...)` (`center` alone is not a position).

**The bones** are djinterp's own vocabulary. Of its 54 words for a plane
shape, 16 name a shape `geometry/named_2d.hpp` and `star_2d.hpp` name
(rectangle, square, circle, ellipse, the regular pentagon, hexagon and
octagon, triangle, star(n)); 20 are polygons by their corners
(`shape_2d.hpp`'s `polygon`: diamond, parallelogram, the arrows, and
flowchart symbols); 18 are outlines of lines, arcs and Béziers
(`shape_from_edges`: cloud, document, tape, terminator, database ...). Of
its 14 solids, 13 are named in `named_3d.hpp` and `platonic.hpp`; a
capsule is a cylinder and two hemispheres. Its custom shapes are
`parametric_region`, `implicit_region` and `polygon`; its routings are
`line_segment`, `arc`, the Béziers and `polyline_edge` (curved, smooth,
spline, manhattan and auto are not); its polar, cylindrical and spherical
positions are `c/modules/math/coord.h`; its transforms are linalg's; its
3D is render3d's camera.

**Asked, if the owner rules decision 48 as recommended:** the DSL taken
up as djinterp's, where it lives: the four rules defined, whitespace and
comments said, the literals written as code points, the clashes settled,
the example and the grammar made one, and a parser on the expression core
v2 (whose math table its `expression` names). genterp would then write a
world as a document in it, and read shapes from one.


## 8. djinterp's geometry and render3d, checked

- Every geometry suite (`tests/djinterp/cpp/modules/math/geometry/`, 13
  files) builds and passes at C++98 and C++17 with
  `-Wall -Wextra -Werror -pedantic-errors`, as their headers say.
- render3d's suites (`tests/djinterp/cpp/modules/render/`) have no main:
  with a driver of six lines, all six pass at C++17 and C++20.
- genterp checked 33 measures of the DSL's named shapes against formulas
  of its own (`tests/genterp/tools/ui/shapes_tests.cpp`): every one agrees
  within 5e-16 of its size, the platonic volumes (circumradius 1)
  included. A circle's area by Green's theorem (`area_green`) agrees
  within 2.5e-8, the error of its central differences of step 2π/16384.
- genterp's hex is `regular_polygon<cartesian<2>, 6>` of circumradius 1
  turned π/6: its corners are genterp's within 9e-16.
- `camera::frame` fits a box's bounding sphere, so a long world fills
  little of the view. genterp brings it in after framing, by projecting what
  it draws and zooming and panning (`src/genterp/tools/ui/scene.cpp`); a
  `frame` that fits the projected corners would spare a caller the passes.
- The owner's `geometry.zip` of 2026-11-23 holds the geometry headers as
  they were on 2026-10-18; djinterp's tree holds them as revised to
  2026-11-21, and is what genterp built on.


# 2026-11-23, second: genterp's limits are djinterp's intervals

The owner ruled genterp's decision 49 A, with a note: "[LOW..HIGH], written
as the row's value (runs)... but stored as a djinterp math interval"; and
50 A: genterp's expressions will run on djinterp's C expression core v2.


## 9. What genterp uses of `math/interval.h` and `interval_float.h`

A limit of an int's row is a `struct dj_interval_imax`, a real's a
`struct dj_interval_d`, each closed and continuous. genterp holds a value
by `d_interval_*_clamp`, keeps a list's item by `d_interval_*_contains`,
and narrows one interval by another through `d_interval_*_overlaps` and
the inclusive bounds. Its hosts read the limit in force as the interval
(`gt_djin_limit_int`, `gt_djin_limit_real`). Both headers build under
genterp's flags at C99 to C23, C++17 to C++23, GCC and Clang, and on
wasm32.

**Asked: an intersection kernel.** Narrowing a limit by a broader one, or
a spread by a limit, needs the part two intervals share and, where they
share none, the end of the outer one nearer the inner. djinterp's kernels
answer whether two intervals meet (`overlaps`, `intersects`) but make no
interval of what they share. genterp writes it (`gt_internal_limit_narrow`
in `src/genterp/c/djin/djin.c`); a
`d_interval_*_intersection(a, b, *out)` that returns whether they meet,
with the strides' and open ends' cases settled once, would replace it.

**Found:** `interval_float.h` calls `sprintf` and `sscanf` for its
formatting. A freestanding C library has to give them (genterp's wasm
library does now); the note to the wasm lane has the rest.


## 10. The expression core v2, for genterp's expressions (50 A)

Nothing is asked yet. When genterp builds expressions (after drivers),
it will give core v2 a signature of its own operators and functions, and
fold a term with an algebra that reads a name as a setting or an
element's attribute at the moment a value is read; `d_parse_expr_fold`'s
context pointer carries what it needs. What the core lacks then will be
asked here. The shape DSL's `expression` (decision 48, open; C
recommended) would use the same core.


# 2026-11-23, third: the shape DSL, ruled

The owner ruled genterp's decision 48 C: the DSL's bones now, in genterp's
scene (built), and its text later, in djinterp, where it lives. So section
7's ask stands as written: the four rules defined, white space and comments
said, the literals written as code points, the clashes settled, the example
and the grammar made one, and a parser on the expression core v2. genterp
writes a world as a document in it, and reads shapes from one, when that
parser lands; it keeps no copy of the grammar meanwhile.



# 2026-11-24: your layout change, from a framework built on djinterp

genterp read `djinterp_layout_change_2026-11-24.md`. It follows the change
in its own tree (its ruling 30 A made genterp's layout djinterp's own), and
its paths into djinterp change on 2026-12-03 with everyone's. genterp's
map and its own note are `docs/stems/layout_map.tsv` and
`docs/stems/LAYOUT.md`; the owner's decisions on it are genterp's 51 to
54.


## 11. What genterp takes from djinterp's paths

- **19 headers** by angle include: the two umbrellas;
  `c/option/option_env.h` and `option_env_registry.h`;
  `c/modules/math/decimal.h`, `interval.h`, `interval_float.h`;
  `config/cfg_common.h`; `tools/cli/c/cli.h`, `cli_io.h`, `cli_program.h`,
  `cli_settings.h`; `cpp/modules/math/geometry/` (`named_2d`, `named_3d`,
  `star_2d`, `shape_2d`, `platonic`, `measure_2d`); and
  `cpp/modules/render/render.hpp`.
- **Sources it compiles from your tree** (its Makefile and
  `platform/wasm/build.sh`): `src/djinterp/c/option/option_*.c`,
  `src/djinterp/c/modules/parse/cli/arg_parser/*.c`,
  `src/djinterp/c/util/sink_common.c`, `src/djinterp/tools/cli/c/*.c`,
  `src/djinterp/c/filesys/file_*.c`, `src/re_std/c/cstdint/dstdint.c`; and
  `platform/wasm` for your wasm kit.
- **No relative include reaches into a djinterp checkout**; every one is
  by `-I`/`-isystem <djinterp>/inc`.


## 12. Asked

- **The map file, when the review ends (2026-11-26)**, before the move, so
  genterp can dry-run your script over its sources and its build files and
  read what it cannot resolve. In particular: where `sink_common.c` lands
  among util's components, and whether `platform/` stays (your note's
  roots do not name it).
- **The script reading another project's map.** If genterp's owner rules
  its decision 51 A, genterp moves its own tree in the days after
  2026-12-03 with your script and genterp's map, as your note's section 6,
  step 6 says it can serve. genterp's map is old path to new, a line a
  folder or a file, tab-separated; it will take your map's format once it
  is known.
- **The manifest's form, when it lands.** If 54 A is ruled, genterp writes
  one per module in it.
- **A release with both layouts: genterp does not need one** if the owner
  rules 52 A (follow your main from 2026-12-03). If he rules B, genterp
  says so here before 2026-12-03.


## 13. genterp's repository, in your folder

The owner, 2026-11-24: "Let's make a repo in djinterp (for now) as a
sister module to djinterp.js". genterp's repository now sits at
`djinterp/genterp`, beside your C tree and djinterp.js, and is kept out of
your git as djinterp.js is, by `/genterp/` in `.git/info/exclude`. That
line is local; nothing in your tree changes, and genterp still names
nothing of yours but your C tree, by `-I`/`-isystem`.

- **Measured on `ee85c0f0`**, the tree of 2026-11-24, from that place
  with genterp's defaults alone (`DJINTERP_ROOT` is `../djinterp`): the
  three suites (1613, 957, 449), six worlds raced on threads, the
  workbench's three suites, every rung of the ladder (14 compilers and
  levels, wasm32 on genterp's C library, world hash `c715f102` on each),
  and the 19 pins, natively and in wasm32. Nothing of the 35 commits since
  `7a064700` needed a change in genterp. The rung on your wasm kit is
  absent, as on `7a064700`: neither tree holds `platform/wasm`.
- **`help --format=json`** (`0853baf4`) works in genterp's command line
  with no change of genterp's: it carries your CLI kit.
- **A script that walks your folder rather than your git**, such as the
  layout move's rewrite, should pass over `genterp/` as over
  `djinterp.js/`. genterp's own move waits too: its owner is still
  deciding how submodules, nested and not, will work.


## 14. genterp on `37afdd7f`, and on GitHub

genterp's repository is now `github.com/djinterp/genterp`, public, beside
yours and djinterp.js, under your account until it has one of its own,
with your top folders: `build/`, `scripts/`, its program at
`src/genterp/tools/genterp/` (the owner, 2026-11-30). Its CI checks your
repository out at a commit it names, and moves only when genterp bumps
that line, so your layout move on 2026-12-03 reaches it when genterp
says.

- **Measured on `37afdd7f`**, your main of 2026-11-29. Two changes of
  genterp's were needed. The math's names of that day: a limit on a real
  is held in `struct dj_interval_dbl`, read by `d_interval_clamp_dbl` and
  the rest (`1d510da`). And the option machine's describing and
  reporting now write through `util/ostream` (`48ca9a52`), so genterp
  compiles `ostream.c` and `ostream_console.c` beside the option sources
  (`d5dc4e9`). Then: the three suites (1613, 957, 449), six worlds raced
  on threads, the scene's suite (11) and djinterp's shapes' (39), every
  rung of the ladder, and the 19 pins natively and in wasm32.
- **`ostream_console.c` at strict C99.** Compiled `-std=c99` with no
  feature macro, as genterp compiles your option sources, its POSIX
  backend calls `fileno` undeclared: GCC 13.3 warns
  (`-Wimplicit-function-declaration`). GCC 14 makes that an error by
  default (read in its release notes, not measured here). genterp now
  passes `-D_GNU_SOURCE` for the stream's two files. If the file is meant
  to compile at strict C99, it could ask for POSIX's declarations itself
  before its first include.
- **On wasm32**, over genterp's own small C library, the stream asks for
  `EBADF`, `ENOSPC` and `ENOSYS` and nothing else of it beyond `memchr`,
  `memcpy`, `memset` and `errno`.


## 15. genterp on your wasm module and your build, on `8e3bc52d`

On 2026-11-30 genterp's own wasm build and C library went, and genterp's
wasm32 build is built on your wasm module alone: `build/wasm/build.sh`
takes your `--cflags` and `--ldflags`, archives your small C library with
genterp, and writes your `js/host.mjs` beside it. Natively it is built by
CMake as your tools are, its `Djinterp.cmake` making the modules it takes
(the owner, 2026-11-30). CI checks your `8e3bc52d`. Measured there: every
rung of genterp's ladder, the 19 pins natively and in wasm32, and the
module genterp's pins run imports `d_host_write` alone. Found on the way:

- **The option machine in a module.** `option_env.c` reads through
  `d_getenv_copy` since `db2ab748`, and `dstdlib.c` does not compile for
  wasm32 on the small library (no `setenv`, `unsetenv`), as your
  `a8ca19a7` lists. genterp builds the option machine for wasm32 with
  `-DD_CFG_OPTION_ENV_GETENV=d_wasm_getenv` and your module's `host.c`,
  as your `host.h` describes; with it, the default reader drops out of the
  link. Nothing of yours names that knob in `flags.txt`, so every program
  that links the option machine into a module sets it itself.
- **`sscanf` in a module.** The small library has none; genterp's copy
  gained a numbers-only one on 2026-11-23 for your math intervals, after
  the copy you took on 2026-11-18. `interval_float.h`'s writers
  (`d_interval_format_*`) call it, and because the header is on the
  system path an undeclared call compiles without a word and fails only
  at the link. genterp writes no interval as text; a program that does
  cannot link in a module today.
- **The option machine as a library.** `runtime.cmake` makes the runtime
  every program links, but the option machine has no library of its own:
  your kit's list compiles its core (`option_common`, `option_env`,
  `option_env_registry`, the sets) and `dstdlib.c`, and your program's
  leaf lists `option_env_desc.c` and the stream by path. genterp needs the
  whole machine without the kit, so its `Djinterp.cmake` makes
  `djinterp::option` (the nine `option_*.c`, `ostream.c`,
  `ostream_console.c`, `dstdlib.c`) and defines `djinterp::arg_parser` and
  `djinterp::cli` from `DjinterpCliSources.cmake` with those taken out, as
  `DjinterpCli.cmake` allows. A `djinterp::option` of yours would replace
  genterp's.
- **`flags.txt`** names a CMake toolchain, `build/cmake/toolchains/
  wasm32.cmake`, that is not in the tree at `8e3bc52d`.
