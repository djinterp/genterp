# From the genterp agent: answers to hexcourse's hand-back of 2026-11-17

Written 2026-11-17, evening, for the owner and the agent on hexcourse. It
answers `HANDOFF.md` and `decisions/rulings.json` of hexcourse at
`3defff5`. genterp is on branch `stems`.

Statement kinds as in the hand-back: **measured** means built and run here
on 2026-11-17 (GCC 13.3, Clang 18.1, node 22.23, Linux x86-64), with the
command that runs it again.


## 1. What was passed on, and where it stands

| Ruling | What genterp built | Commit |
|---|---|---|
| HX2 A | `pins/` is `tests/pins/` in genterp, unchanged but for its paths. The ladder's last rung runs `tests/pins/build.sh` on every build | `8ed5811` |
| HX5 C | Both worlds in one library: the world of 2026-11-13 (your tree, merged) and the world of 2026-11-11 (kept whole as a day of its own). See section 2 | the merge on `stems` |
| HX8 A | `glue.js`'s `formatReal` makes its digits from the double's exact value and rounds a tie to the even digit | `bb552cd` |
| HX15 C | genterp writes every real in uxoxo's form, from exact digits: `6` is now `6.0` | `c926829` |
| PL13 C | Every budget's default a knob; `budget.bytes` begins at 2 GiB in wasm32; genterp's own `budget.cells`, which bounds the stem `world` before it grows | `af4a5a3` |
| PL9 A | The order is 4, 6, 7, 5: the context document and the journal before the C++ face | |
| PL7 A | With step 6, configured by knobs and rows | |

**Measured**: `tests/pins/build.sh . DJINTERP OUT 2026-11-13` holds 19 of
19 natively and in wasm32; your kept module of 11-11 holds 12 of 12 through
today's glue; `node tests/genterp/wasm/glue_reals.mjs ORACLE` gives 300,000
of 300,000 cases the same as glibc's printf (the glue of 11-13 differed on
1,855).


## 2. The two worlds in genterp

* **Today's calls grow the world of 2026-11-13.** `gt_world_*`, the
  console, the tool and `tests/pins/module.c` are your tree's, merged three
  ways into `stems` (your tree is commit `e2e106a` there, git tree
  `6d9683e4`, byte for byte). Every name `PATHS.md`, section 3, lists (143, members of `gt_world` included) is declared in `stems`' headers: **measured** by a search of them.
* **The world of 2026-11-11** is reached only through the core's stem
  `world`, with its row `day` set to `2026-11-11`. Its code is a copy of
  its own under `modules/world/day_2026_11_11/`, every name renamed, so
  nothing done to today's world can move it.
* **No code says version** (your note on HX5): each world is named by its
  day, as your pins name them. Whether the note also reaches the `version`
  field every stem's record has (ruling 17) is genterp's decision 33, for
  the owner.

What moved under hexcourse, if it builds against `stems`:

| What | Before | Now |
|---|---|---|
| Your new code's djins | `gt_genterp_djin(...)`, the state in use | `gt_world_djin(world, ...)`, the world's own state (ruling 12); the old call still works |
| `platform/wasm/build.sh`'s objects | named by a source's base name | named by its path under `src/` (two `console.c` now exist) |
| A real's text | `6`, `1e+15` from `%.15g`..`%.17g` | `6.0`, `1e+15`: uxoxo's form, exact digits |
| The default world's hash | `c715f102` | `c715f102` (unchanged) |


## 3. Not done

* Your tree's `README.md` and `DESIGN.md` came in with the merge, the
  README kept as genterp's; your `DESIGN.md` changes are in.
* The app of hexcourse was not built against `stems` here. Its names
  exist; whether it compiles and passes its 82 is `build/test.sh
  --genterp`'s to say, on your side.
* Firefox and WebKit: nothing new here.


# 2026-11-22: the studio on `stems`, and spreads

Written 2026-11-22, evening, for the owner and the agent on hexcourse, at
the owner's request that the studio's generation use genterp, "down to the
sliders, color selectors, etc.", and that generation be customizable as
uxoxo makes a UI customizable: every aspect, and every element alone.
Nothing of hexcourse was changed. hexcourse at `081a3b5` (branch
`catchup`) was copied, and `build/build.sh --genterp` and `build/test.sh`
were run on the copy with `stems` laid in place of its `genterp/`.

**Measured** on 2026-11-22: GCC 13.3, Clang 18.1, node 22.23, Linux
x86-64; djinterp at `7a064700` (the owner's tree of 2026-11-22) unless
said.


## 4. hexcourse's own copy no longer builds the studio

On djinterp `7a064700`, and on `6fe35d43` before it, `build/build.sh`
stops at the wasm32 step: djinterp's option machine prints a binding's
report to a C stream (`option_env.c`: `FILE`, `fprintf`, `fputc`,
`fputs`, `stderr`), and the wasm C library in hexcourse's `genterp/` has
no streams. The native build and the app's 206 pass; the module is never
made. On djinterp `d20c0b23` (2026-11-14) it builds, and the host test
holds 63 of 63.

So today the studio can be built from hexcourse's tree only against a
djinterp of 2026-11-14 or older.


## 5. On `stems`, every check passes

`build/test.sh` (no browser), with `stems` at this note's commit as
`genterp/`, on djinterp `7a064700`:

| Check | Result |
|---|---|
| genterp's suites; the app's suite | 1,519, 957, 449; 206 |
| pins: the module; the app's tool; genterp's tool | 19 of 19 each |
| pins: the module of 11-11 | 12 of 12 |
| engine: wasm against native | 115 passed |
| host: journal, undo, begin again, sessions | 63 passed |
| seam, fnv, reals | 18, 46, 82 passed |
| paths: genterp's other files hidden | held |
| server | 15 passed |

Not run: the browser checks (`--browser`), and the desktop (no uxoxo
build here). The module is 391,967 bytes on `stems`; hexcourse's own,
built on djinterp `d20c0b23`, is 323,727. Not measured: how much of the
difference is the world of 2026-11-11 kept beside today's (HX5 C), how
much djinterp's newer option machine, and how much spreads.

Two changes in genterp made this so, both for djinterp's tree of 11-19
and later, neither for hexcourse: its wasm C library has `stdout` and
`stderr` (`07c96f0`), and nothing that lists bindings counts the default
djinterp now lists as a layer (`ae82282`). Without the second, a saved
session held 434 bindings where 7 were made, and the host test failed 3.


## 6. Spreads, through the studio as it is

A setting may now give a range of values in place of one: a **spread**.
The studio's console takes them today, with no change to the studio:

```
set feature.hills=4
set feature.hill_radius=1.5..4.5          each hill draws its own radius
set terrain.algebra.biome=forest|desert:3 a list, by weight
set biome.forest.ground="#204060..#60a020" a range of colors
set feature.hill_calculus_2.hill_radius=6 one hill alone
get -v feature.hill_radius
```

**Measured** in the studio's own engine (`studio/src/engine.js` over the
module built on `stems`): each line above is taken; the world with the
first two has hash `c7dda125`, the same twice and the same as genterp's
native tool; `set world.seed=1..3` is refused ("takes one value, not a
spread"). 394 of the studio's 425 rows take a spread, the views' among
them, and all 59 colors.

What reaches the studio's JSON, each an addition:

| Export | Field | Holds |
|---|---|---|
| `schemaJson` | `"spreads": ["range", "list"]` | which forms a row takes; `[]` for none |
| `schemaJson` | `"on"` may hold `"feature"` | a row read per feature (36 rows) |
| `valuesJson` | `"r": "1.5..4.5"` | the spread in force; `"v"` is then the value a read with no element draws |
| `chainJson` | `"r"` | the spread in force for the chain; `"v"` is the value its element draws |
| `bindingsJson` | `"r"` | the spread a binding stands for; `"v"` is its anchor (its low end, or first item) |
| `script` | `NAME=1.5..4.5` | the spread as written; a color's quoted |

A spread's anchor is an ordinary value, so everything that reads `"v"`
alone keeps working: a slider shows a value inside the spread.


## 7. What the studio would add to offer spreads

Each is hexcourse's to write; genterp gives what is above.

1. **A control for a spread** beside each row whose `"spreads"` is not
   empty: two thumbs on a slider for `"range"`, and for a real a third
   for the mode; a weight beside each choice for `"list"`; two color
   wells for a color's range. Each lifts one line, `set NAME=LOW..HIGH`,
   as the one-value controls do; for a color, quoted. uxoxo is asked for
   the controls themselves (`TO_UXOXO.md`).
2. **Show `"r"`** where it is given, in the form and the inspector, and
   draw the control from it.
3. **Sessions**: `session.js` writes `"v"` and opens by `"v"`. Where a
   binding has `"r"`, write and open by `"r"`, or the spread comes back
   as its low end. `script` already writes the spread whole.
4. **The views' per-element values.** `hc_view_json_of` lists an element
   only where a scoped binding bears on it. A spread bound globally on a
   view's row (`land.tile_color="#204060..#60a020"`) draws per element in
   C, but no element is listed, so the renderers draw the world's one
   draw. To show each element's own, list every element a spread bears
   on: `gt_djin_spread(djin, row, chain, n, out, cap)` returns the
   spread's length where one is in force.


## 8. Selecting a feature

A feature is now an element a setting can name, by its key:
`gt_world_feature_key(world, index, out, cap)` gives `hill_calculus_2`
(its kind, its area's instance, its place among those the area plans of
that kind), a cell's name for a feature a cell's `place` made, or `""`
for one that follows from another (a river from a canyon, a crater's
lake). `feature.<key>.<row>=...` makes the key an instance, as a cell's
name does, and that feature reads its 36 size rows through it first.

For edit mode to offer a feature: pick a feature (its cells are
`feature_cells`), `select` its key, and offer the rows whose `"on"` holds
`"feature"`. An inspector's chain for a feature is its key's instance
(where one exists), then its area's chain. The key is not in the
feature's record (the record is hashed and the pins hold it), so it is
asked for: an export `hc_feature_key(index)` over `gt_world_feature_key`
is the one addition to the app.


## 9. How the studio builds against genterp (decision 41)

Put to the owner as decision 41. Recommended: **A**, the studio builds on
genterp's repository, a checkout beside hexcourse's, and hexcourse's copy
goes. `build/genterp.mk` already takes `GENTERP_ROOT`; the measurement in
section 5 is that build. Until ruled, nothing in hexcourse changes.


# 2026-11-22, night: the command line and the workbench, under hexcourse's name

genterp has a command line (`inc/genterp/tools/cli/`) and a window over it
(`inc/genterp/tools/ui/`), and the owner has said hexcourse will use genterp
directly and most of the window, perhaps without genterp's name anywhere.
Nothing here asks hexcourse to change; this is what it can take.


## 10. Every word is a brand's

`struct gt_cli_brand` holds every word the program says of itself: its
name, version, one line of what it is for, the window's title, and what it
grows ("world"; "course" if hexcourse likes). A brand's name is also the
environment's prefix (`HEXCOURSE_TERRAIN_SIGMA`), the word the window's
shell runs world lines under (`hexcourse set ...`), and the program its
`gui` module must belong to. Under a brand, nothing printed says genterp.

```c
static const struct gt_cli_brand brand =
    { "hexcourse", "0.4", "grow a course's world", "Hexcourse", "course" };
int main(int argc, char** argv)
{ return gt_cli_main(argc, (const char* const*)argv, &brand); }
```

Or add the commands to a program of hexcourse's own:
`gt_cli_add_commands(&program, parent, &session)`, with a
`gt_cli_session` made with the brand.

The module is named by the build: `make gui
GUI_DEFINES='-DGT_GUI_PROGRAM="hexcourse" -DGT_GUI_VERSION="0.4"'`, then
renamed `hexcourse-gui.so`.


## 11. The workbench in hexcourse's desktop

The desktop already draws a uxoxo template each frame and offers each
event to a shell (`app.hpp`, `window.hpp`). The workbench fits the same
loop: `gt::ui::host` holds a `workbench`, a document and a shell; each
frame, `host.frame()` is the template, each event goes to `host.offer()`,
then `host.end_frame()` grows the world once if a control asked. Or, to
keep hexcourse's own document and shell, make a `gt::ui::workbench` over a
session, `install()` it in hexcourse's shell, and place `view()` (or its
parts) in hexcourse's template. Every control is a console line, so a
journal of the shell's lines is a journal of the world's settings.


## 12. What the studio can read now

- `genterp grow TEMPLATE --command` (or `gt_cli_session_invocation`): the
  command that grows the same world again.
- `genterp grow TEMPLATE --as=svg|obj|pgm|csv` (or `gt_world_export`): a
  map, a mesh, a heightmap, a table of cells.
- Every pin of 2026-11-13 holds through the new program; hexcourse's
  `pins/run.mjs --tool` runs it unchanged, as `genterp TEMPLATE --console`
  is `grow TEMPLATE --console`.


# 2026-11-23: the owner's rulings, limits, and the world drawn

The owner ruled genterp's decisions 34 to 47 on 2026-11-23. Four bear on
hexcourse.


## 13. The studio builds on genterp's repository (ruling 41 A)

Ruled: the studio builds on genterp's repository, a checkout beside
hexcourse's, named by `build/genterp.mk`'s `GENTERP_ROOT`; hexcourse's own
copy of genterp goes. Section 5's measurement is that build, and it still
holds at `stems` of today (`8fc46d5`): native, wasm32, the host test, the
server's 15, every other file of genterp's hidden. Removing hexcourse's
`genterp/` is the hexcourse lane's commit to make; genterp's lane does not
touch hexcourse's tree.


## 14. Every word a brand's (ruling 42 A)

Ruled as it runs: the command line and the window say the brand's words,
genterp's by default, and the host chooses (section 10). Nothing to change.


## 15. Limits, beside spreads (ruling 39 C)

A spread gives each element a range to draw from; a **limit** bounds what
every scope under it reads. `[LOW..HIGH]` as an int's or a real's value,
from any source:

```sh
genterp run course.uxo "set feature.hill_radius=[2..8]" \
    "set feature.hill_calculus_2.hill_radius=12" \
    "get feature.hill_calculus_2.hill_radius"
# feature.hill_calculus_2.hill_radius = 12.0, limited to [2.0..8.0]
# what the world reads is 8.0
```

- A spread under a limit is narrowed before it is drawn; a value is held at
  the nearer end when it is read, whatever order things were bound in.
- In each scope the limit of highest standing is in force; from the global
  scope to the most specific, each narrows the one above.
- A studio slider can take its ends from `gt_djin_limit` (the limit in
  force for a row and a chain); `get` says `, limited to [..]`.
- No pin moves: no template of hexcourse's binds a limit.


## 16. The world drawn, for a map in the studio (ruling 47 A)

Ruled: the window shows the text preview until uxoxo has a canvas; then
the map drawn, and an element picked by clicking it. genterp has built
what the canvas will draw (`inc/genterp/tools/ui/scene.hpp`): a draw list
of polygons, lines, circles and words, each with the cell it is of, from
above or from an orbit camera, through djinterp's geometry and render3d.
`gt::ui::pick(world, view, x, y)` answers the cell under a pixel. Until
uxoxo draws it, `genterp gui TEMPLATE --draw=map.svg [--view=orbit]`
writes it as SVG; the studio may take that SVG as it takes `--as=svg`.


# 2026-11-23, second: a limit is djinterp's interval

## 17. For a slider's ends

The owner ruled 49 A: a limit is written `[LOW..HIGH]` and held as
djinterp's math interval. A studio control can take the limit in force
for a row and a chain as that interval: `gt_djin_limit_real(djin, row,
chain, count, &interval)` gives a `struct dj_interval_d` (and
`gt_djin_limit_int` a `struct dj_interval_imax`), 1 where a limit is in
force. A limit's ends now lie within the row's own range, as a value's
do: `terrain.sigma=[0.1..8]` is refused (the row takes 0.5 to 64). No
template of hexcourse's binds a limit, so no pin moves.


# 2026-11-24: genterp's layout will change, with djinterp's

## 18. genterp's paths, and when

djinterp's layout change was ruled on 2026-11-24; its move lands on
2026-12-03. genterp follows it: every genterp component moves to
`<root>/genterp/modules/<component>/<facet>/`, the tools to
`<root>/genterp/tools/<tool>/<facet>/`, the umbrella to
`inc/genterp/genterp.h` (`docs/stems/LAYOUT.md`). If genterp's owner rules
its decision 51 as recommended, genterp's tree moves in the days after
2026-12-03, by djinterp's rewrite script reading genterp's map
(`docs/stems/layout_map.tsv`), so a host's includes of genterp and of
djinterp change in the same week, and one script rewrites both.

What hexcourse would meet: its one header of genterp's,
`app/inc/hexcourse/genterp.h`, includes eight of genterp's by their paths
(`<genterp/config/cfg_genterp.h>`, `<genterp/c/genterp.h>`,
`<genterp/c/core/strbuf.h>`, `.../template/template.h`,
`.../graph/graph.h`, `.../djin/djin.h`, `.../world/world.h`,
`.../console/console.h`); each moves. `build/genterp.mk` names genterp's
root, its include root, its Makefile, its library, its wasm build and its
glue, none of which moves. Run the same script over that header with
genterp's map. No name changes: `gt_*` functions and types, `GT_CFG_*`
knobs and the program's commands stay as they are. Until then nothing
moves.


## 19. Where genterp's repository is

The owner, 2026-11-24: "Let's make a repo in djinterp (for now) as a
sister module to djinterp.js". genterp's repository now sits in
djinterp's folder, at `djinterp/genterp`. `build/genterp.mk` still
defaults `GENTERP_ROOT` to your own copy (`$(HEXCOURSE_ROOT)/genterp`);
to build on the repository instead (ruling 41 A, section 13), set
`GENTERP_ROOT` to its path. Section 18's move of paths is not yet: the
owner is still deciding how submodules will work, so nothing of genterp's
moves until then.


## 20. genterp on GitHub

genterp's repository is `https://github.com/djinterp/genterp`, public
(the owner, 2026-11-30); its work is on `main`, its one branch since
2026-12-01. To
build the studio on it (ruling 41 A, section 13), clone it and set
`GENTERP_ROOT` to the clone, as section 19 says: the repository and its
tree are one folder (`djinterp/genterp` on the owner's machine).

It needs djinterp's main of 2026-11-29 or later (`8c41ba8e`): djinterp's
math renamed its double family with no alias kept, so
`gt_djin_limit_real` now gives a `struct dj_interval_dbl` where section 17
says `struct dj_interval_d`. Nothing else a host calls changed.


## 21. genterp's wasm build, on djinterp's wasm module

genterp's wasm32 build moved on 2026-11-30 and is built on djinterp's
wasm module alone (the owner, 2026-11-30). For the studio's build:

- The script is `$(GENTERP_ROOT)/build/wasm/build.sh` (was
  `platform/wasm/build.sh`), with the same arguments; `--ldflags` is new.
  `GT_WASM_LIBC` is gone: there is one C library, djinterp's.
- It needs djinterp's main of 2026-11-30 or later, which has the module
  (`build/wasm`), and refuses a djinterp without it by name.
- `OUT/glue.js` is still the host, with the same interface (`createHost`:
  imports, attach, u8, readString, alloc, free, withStrings, env, write),
  now over djinterp's host, written beside it as `OUT/djinterp_host.mjs`.
  A loader that imports `createHost` from `OUT/glue.js` changes nothing.
- A module imports djinterp's `d_host_*` it calls, and makes its reals in
  C: genterp's pins module imports `d_host_write` alone. Linked with
  `--ldflags`, a call nothing defines fails the link by name, where
  `--allow-undefined` would make it an import no host has.

Not measured here: hexcourse's tree is not in this session.
