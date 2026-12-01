# genterp: handoff

2026-11-30 (first written on 2026-11-22). For the agent who takes
genterp on. Branch `stems` at the commit this file was written in;
nothing uncommitted. The repository is `github.com/djinterp/genterp`,
public, and sits in djinterp's folder, at `djinterp/genterp`, beside
djinterp.js, for now: one folder, the repository and the tree, its top
folders djinterp's (section 4, "The owner's repository"). It is built
on djinterp and the modules it needs: by CMake as djinterp's tools are,
or by the Makefile; as wasm32 on djinterp's wasm module.

Read this, then `decisions_2026-11-24.html` (beside it): its four open
decisions first, then every ruling so far, each with
all that was put for it and where it stands. Then `README.md` for what genterp is and how
it is laid out, and `docs/stems/RULINGS.md` for every ruling with what is
built under it and the commit that built it.


## 1. The owner, and how the work is run

genterp is the owner's procedural-generation framework. It derives from
djinterp, the owner's C substrate, and is a framework for generating
anything; hexcourse, a game, is its first consumer and nothing more.

**The ground rule** (the owner, 2026-11-16, verbatim): "genterp is agnostic
of everything except djinterp. There is opt-in support for simterp and
genterp.js, and there are optional <inc/src/tests>genterp/tools UI using
uxoxo, and genterp.js (which uses djinterp.js) But the ground state of
genterp, without these couplings, is ignorant of everything except
djinterp (which it derives from). even genterp.js is optional"

How the owner works, and what each rule means in practice:

| Rule | In practice |
|---|---|
| Questions go to the owner as decisions | A question that changes what is built goes on the decisions page (section 6) with options, the advantages and disadvantages of each, and a recommendation chosen for accuracy and function, the best one and not the cheapest |
| His rulings are built as ruled | Even where they differ from the recommendation: 9 of 56 do. `RULINGS.md` section 3 says what each differing ruling asks |
| An unruled question runs as recommended | And the page says so ("Until you rule, A runs"). Nothing that can't be undone is built on an unruled question |
| "Measured" means measured | A figure called measured was run, here, with the command that runs it again. A claim not measured is said to be read, or expected |
| Tools for any wheel | "don't just invent a single wheel, but a tool for making almost any wheel": a general mechanism (a kit, a row, a stem's interface) before a one-off |
| Prose | Plain and declarative, with no "we". Comparisons in tables |
| Rulings come back as text | The page's "Copy rulings" writes them; the owner pastes them in a message. Record them in `RULINGS.md` and on the next page, then build |

The owner relays between agents ("lanes"): djinterp's C, djinterp.js,
djinterp's wasm lane, hexcourse, simterp, uxoxo. Notes to another lane are
files in `docs/stems/TO_*.md`, written for the owner to pass on.


## 2. What is in it

`README.md` has the full picture (status, the kit, the world generator,
determinism, languages, layout). In one table:

| Part | Where | State |
|---|---|---|
| The kit: hash, generators, records, rows, tables, reals, JSON, spreads | `inc/genterp/c/kit/` | Eight header-only kits in djinterp's names (`d_`, `dj_`, `D_`), to hand to djinterp (ruling 4c). None handed yet |
| The core: sessions, stems, contexts, instances, artifacts, budgets | `inc/genterp/c/{session,stem}.h`, `src/genterp/c/session.c` | Built; proven by stems that live only in the suite |
| Spreads: a setting that gives a range of values, drawn per element; features set alone by key | `kit/spread.h`, `djin/djin.c` (section 7), `world/feature.c` | Built; ruled 2026-11-23 (36 to 40) |
| Limits: `[LOW..HIGH]`, narrowing what every scope under it reads | `djin/djin.c` (section 8) | Built (39 C); held as djinterp's math interval (49 A) |
| The stem `world` | `modules/world/` | The old generator wrapped whole; a row `day` chooses the world |
| The world of 2026-11-13 | `src/genterp/c/world/` and the rest of the old tree | Today's world: hexcourse's trails and landforms, merged (HX5 C). Today's calls and the tool grow it |
| The world of 2026-11-11 | `modules/world/day_2026_11_11/` | Kept whole under renamed names; reached only by the stem's `day` |
| The old generator's state | `djin.h`: `gt_djin_state`, the `_in` calls | One struct (ruling 12); the calls without `_in` go at step 8 (32 B) |
| What a world is written as: SVG, OBJ, PGM, CSV | `world/forms.h` | Built, in the library, as decision 46 runs |
| The command line | `inc/genterp/tools/cli/`, `src/genterp/tools/cli/`, `src/genterp/tools/genterp/genterp_main.c` | Built on djinterp's CLI kit; outside the library (decisions 42 to 44). `cli.h` the program and its commands, `session.h` what a command and the window work on |
| The workbench | `inc/genterp/tools/ui/`, `src/genterp/tools/ui/`, `tests/genterp/tools/ui/` | Built of uxoxo over its ImGui platform; `genterp gui` loads its module (decisions 44, 45, 47). Moved here on 2026-11-23 from `inc/ui/genterp/`, which the ground rule of 11-16 does not name |
| The scene: the world drawn | `tools/ui/scene.hpp`, `scene.cpp` | A draw list through djinterp's geometry and render3d, from above or an orbit camera; picking; SVG by `gui --draw` (47 A, 48) |
| The pins | `tests/pins/` | 31 pinned worlds as data, with a runner and a kit (HX2) |
| wasm32 | `build/wasm/` | Optional; built on djinterp's wasm module alone: its flags, its import list, its C library, its host; `js/glue.js` is genterp's interface over the host |
| The CMake build | `build/cmake/config/` | As djinterp's tools are built: `cmake/Djinterp.cmake` names and makes the djinterp modules genterp is built on; ctest runs the suites, the hash through the program and threads |
| The ladder | `scripts/ladder.sh` | 14 native rungs (C99 to C23 and C++17 to C++23, under GCC and Clang), the wasm32 rung on djinterp's wasm module, the pins |
| The style check | `scripts/check_style.py` | Banners, guards, 80 columns, tables of contents |

Counts at this commit, on every native rung: genterp's suite 1,613, the
kit's 957, the core's 449, all passing; headless, the workbench's 26, the
scene's 11 and djinterp's shapes' 39; in wasm32, the harness's 107 (all
31 pins, both widths; limits; djinterp's intervals as text) beside the
kit's and the core's.


## 3. Building and checking

Needs: a C99 compiler (GCC 13.3 and Clang 18.1 are what was measured),
Python 3 for the style check, and a checkout of djinterp. For wasm32:
clang with the wasm32 target, `wasm-ld` and node 22.

**djinterp.** Measured on six trees: `d20c0b23` (the owner's archive of
2026-11-15), `6fe35d43` (the archive of 2026-11-20, which also holds
djinterp.js), `7a064700` (`djinterp.zip` of 2026-11-22), `ee85c0f0`
(`djinterp_1.zip` of 2026-11-24), `37afdd7f` (`_2026_11_29_djinterp.zip`)
and `8e3bc52d` (`_2026_11_30_djinterp.zip`, djinterp's main of 2026-11-30,
release 0.8.0, the newest). genterp needs that day's djinterp or later:
the math's names of 2026-11-29, `dstdlib.c` (option_env reads through it
since `db2ab748`) and, for wasm32, the wasm module (`1f2044b2` on). In
djinterp's folder the defaults find the C tree (`../djinterp`);
elsewhere, point at it, the directory with `inc/` and `src/`:

```sh
D=/path/to/djinterp/djinterp
cmake -S build/cmake/config -B out/cmake -DDJINTERP_ROOT=$D
cmake --build out/cmake && ctest --test-dir out/cmake   # five tests
make test DJINTERP_ROOT=$D            # the three suites, by the Makefile
make threads DJINTERP_ROOT=$D TSAN=1  # six worlds on six threads, raced
scripts/ladder.sh $D                  # every rung; 20 to 25 minutes
python3 -I scripts/check_style.py     # no notes is a pass
```

**The command line and the workbench.** `make out/genterp` builds the
program (djinterp's CLI kit compiled in, `-D_GNU_SOURCE`, `-ldl`); the
ladder builds it on every rung. The workbench needs uxoxo's initiative
(branch `initiative`, measured at `756dc57`), uxoxo-imgui beside it
(`fffab75`), C++17, and for the window GLFW and OpenGL 3 (`apt-get
install libglfw3-dev`):

```sh
U=/path/to/uxoxo                      # holding uxoxo-initiative/ and uxoxo-imgui/
make gui DJINTERP_ROOT=$D UXOXO_ROOT=$U/uxoxo-initiative/uxoxo \
    UXOXO_IMGUI_ROOT=$U/uxoxo-imgui   # out/genterp-gui.so, out/workbench_tests
make gui_test DJINTERP_ROOT=$D UXOXO_ROOT=... UXOXO_IMGUI_ROOT=...
xvfb-run -a -s "-screen 0 1600x1000x24" out/genterp gui tests/data/course.uxo \
    --page=terrain --frames=4 --shot=/tmp/bench.ppm   # the window, seen
```

**A change is finished** when the ladder passes on every rung and the style
check has no notes, and the CMake build agrees: its five tests pass. A
rung reported `absent` (a missing tool, or a djinterp without the wasm
module) is not a failure.

**The other checks**, which the ladder does not run:

```sh
make json_suite JSONTESTSUITE=/path/to/JSONTestSuite  # github.com/nst/JSONTestSuite, 1ef36fa
tests/pins/build.sh . $D /tmp/pins 2026-11-13         # the pins, natively and in wasm32
```


## 4. Where the work stands

### The owner's repository

The owner, 2026-11-24 at 09:54, verbatim: "Let's make a repo in djinterp
(for now) as a sister module to djinterp.js". So genterp's repository sits
in djinterp's folder, at `djinterp/genterp`, beside djinterp's C tree
(`djinterp/djinterp`) and djinterp.js, and is kept out of djinterp's git
as djinterp.js is: by the line `/genterp/` in djinterp's
`.git/info/exclude`, so neither repository holds the other. Its build's
defaults find djinterp at `../djinterp` and uxoxo at `../../uxoxo/...`
(README, "Build and test"). "For now": where it sits for good waits on
how submodules work (next).

On 2026-11-30 it went to GitHub as `djinterp/genterp`, public, beside
`djinterp/djinterp` and `djinterp/djinterp.js`, under djinterp's account
until it has one of its own (`RULINGS.md`, section 27). Since 2026-12-01
it has one branch, `main`, holding everything, and the tag `as-received`
(section 30). It carries djinterp's licence, GPL-2.0 (`LICENSE`), and
`.github/workflows/ci.yml`, which on every push to `main` runs the
suites under GCC and Clang, the world's hash, the threads raced, the
style check, the pins and the ladder, against djinterp at the commit its
`DJINTERP_REF` names (`37afdd7f`). To move genterp to a newer djinterp,
measure it here first, then bump that line and the README's "Built and
tested against" together.

The same day, at the owner's word that genterp "needs to mimic
djinterp's file structure" (`RULINGS.md`, sections 28 and 29), its top
folders became djinterp's: the scripts in `scripts/`, the program's main
at `src/genterp/tools/genterp/genterp_main.c` as djinterp's is
`src/djinterp/tools/djinterp/djinterp_main.c`, and the builds in `build/`
(`build/cmake/`, `build/wasm/`). The repository and the tree stay one
folder, as he placed it: a two-level shape (`d7ac494`) was undone the
same evening (`738582a`). djinterp keeps its style check and ladder one
folder further down, in `scripts/ci/`; genterp's are in `scripts/`.

That evening too, genterp's own wasm build and C library went for
djinterp's wasm module, which djinterp's main took that day (ruling 34
A), and a CMake build came beside the Makefile, made as djinterp's tools
are (`RULINGS.md`, section 29). re_std's C half is still `dstdint`
alone, which genterp takes. What genterp found of djinterp on the way is
in `TO_DJINTERP.md`, section 15.

### The layout change: not yet

The owner, 2026-11-24 at 09:53, verbatim: "For now let's not worry about
the change yet. Still have to decide how submodules (nested and nonnested)
will work." So 51 to 54 wait on that and are not put to him until then;
the draft map stays as it is. Where it meets genterp: a nested submodule
(the old generator of 11-11, `world/day_2026_11_11`), modules beside each
other (`core` and each stem), and the parts the map keeps as folders
inside `core` (the kit, the djins, the console, the graph, the template).

### Open decisions

| # | Question | Recommended | What runs until ruled |
|---|---|---|---|
| 51 | When genterp's own tree takes djinterp's new shape | A: with djinterp's move, after 2026-12-03, by its script and genterp's map | nothing moves; new files at today's paths |
| 52 | Which djinterp genterp builds against across the change | A: follow djinterp's main from 2026-12-03 | today's djinterp tree |
| 53 | Where couplings and tools go | A: beside `modules/`, as the ground rule has them | as today |
| 54 | genterp's manifests | A: djinterp's form, when it lands | none yet |

The layout change, genterp's draft map and its defaults:
`docs/stems/LAYOUT.md`, `docs/stems/layout_map.tsv`, dry-run by
`scripts/layout_check.py`. Check the map against djinterp's when its review
ends (2026-11-26).

48 was ruled C on 2026-11-23, 15:45 (`RULINGS.md`, section 24): the
DSL's bones now (the scene, built), its text later in djinterp, fixed
where it lives and parsed on the expression core v2 (`TO_DJINTERP.md`, 7);
then genterp writes a world in it (`--as=scene`) and reads shapes from one.

34 to 47 were ruled on 2026-11-23 (`RULINGS.md`, section 17): twelve as
recommended, 39 C (limits beside spreads, built) and 46 C (expressions
after A's order). 49 and 50 were ruled A later that day (section 22): a
limit is written `[LOW..HIGH]` and held as djinterp's math interval
(built); expressions will run on djinterp's C expression core v2.

### Waiting on the owner, not as decisions

- **simterp's tree**, for the coupling (rulings 26, 29; step 9).
- **The scale's number** (28a): until given, a length in metres is refused
  with a status that says no scale is set.
- **Whether a foundation session has the hash or the generators** in a
  form genterp should match (`TO_PLAY_FIRST.md`, section 7).

### Not done that another lane asked about

- **hexcourse's studio on `stems`: built and checked here, not moved
  there.** With `stems` laid in place of hexcourse's copy (a scratch copy
  of hexcourse at `081a3b5`), every check of its `build/test.sh` passes
  without a browser (`docs/stems/TO_HEXCOURSE.md`, section 5). Moving
  hexcourse onto genterp's repository is its agent's: 41 is ruled A, and
  `TO_HEXCOURSE.md` section 13 asks it. Not
  run: its browser checks and its desktop app.
- **djinterp's option machine still writes reals with `%.17g`** and reads
  them with `strtod`. HX15 C asks for the kit's form in djinterp too; that
  needs djinterp to take `kit/real.h`.


## 5. What is next, in order

PL9 A set the order as 4, 6, 7, 5. Step 4 is done.

0. **Drawn values pinned** (37 A): a few beside the worlds, a feature's
   drawn size under a spread and under a limit. Every decision is ruled;
   the next page carries 48 as ruled, and whatever step 6 puts.
1. **Step 6: the context document.** It writes spreads as well as values
   and maps: a binding's form is one of the three (36), and the text form
   is `kit/spread.h`'s. The design is in the rulings: 19 C
   (the brace form and JSON both sources), 19a A (comments kept, byte for
   byte through both forms), 21 A (genterp's rows decide; a file narrows),
   22 C (generated tables never in the document; a second file named by
   the hash), 23 A (`gt_context`, `genterp::context`), 25 A (a writer
   beside the reader, the grammar written down, a corpus of files), 17 A
   (each stem's version named in it, 33 A). Built for it already:
   `kit/json.h` (the strict reader), `kit/real.h` (the exact writer, in
   C's form). Limits go in it as spreads do (39 C). Drivers go in it
   (PL7 A, with the owner's note: knobs, rows or djins, "the maximum
   range of configuration for the user with sensible defaults").
2. **Step 7: the journal**: undo by replay (24a C, plain replay first, then
   checkpoints); genterp owns undo for every line that changes a document
   (24b A); the journal records each seed drawn (10a A).
3. **Step 5: the C++ face** at 17, 20 and 23 with the parity suite (rulings
   6, 6a, 7, 8a).
4. **Step 8**: the old files move (ruling 30's tree), their words made
   neutral (3b), a check that enforces the ground rule, and the calls
   without `_in` removed with the two objects at file scope (32 B).
5. **Steps 9 to 11**: the simterp seam (26, 29), `world` split by
   algorithm (9a, 9c, 10) -- and with it every number a stage decides made
   a row, its number the default (40 C) -- the optional tools and
   genterp.js's face (31; its repository is made, 35 A).

Alongside, when the other side is ready:

- **Hand the seven kits to djinterp** (4c), and patch its option machine
  to write reals with `kit/real.h` (HX15 C).
- **Retire genterp's wasm C library** when djinterp lands its kit on main
  (34 A).
- **genterp.js** is a repository of its own (35 A; `genterp.js/` in this
  ZIP, first commit `0b691d0`, made from the proof of 11-20). Its README
  says what its face must add: genterp's ranges, which djinterp.js does
  not yet apply, spreads and limits.
- **Spreads beyond features** (38 A): props, roads and bodies named by what
  makes them, as features are; rivers and crater lakes, which follow from
  another feature, given keys of their own.
- **What hexcourse, uxoxo and djinterp were asked** (`TO_HEXCOURSE.md`
  sections 4 to 16, `TO_UXOXO.md` 1 to 7, `TO_DJINTERP.md` 1 to 8): when
  their answers come, read them against what is built. Two would simplify
  the command line: a binder hook in djinterp's kit (43 C) and settings
  passed to a module (44 C); one would give the window its map, a canvas
  in uxoxo (47 A) drawing the scene's list; and djinterp's taking up the
  shape DSL (48) would give the scene a text form.
- **The workbench as uxoxo grows.** Each new element of uxoxo's is a
  chance to replace a stand-in: a range control for the two sliders of a
  spread, a weighted choice and a colour range for the text a list or a
  colour spread shows as, a canvas for the preview. `workbench::control`
  is where a row's control is chosen.
- **Decision 46, in its order (ruled C)**: every constant a stage still
  holds made a row, at step 10 (40 C); spread shapes by name (36 C);
  drivers (PL7) with the context document; then expressions of other
  settings and an element's attributes, on djinterp's C expression core
  v2 (50 A): a signature of genterp's operators and functions, and a fold
  whose algebra reads a name as a setting or an attribute when a value is
  read.


## 6. The decisions page

The owner reads decisions as one HTML page, made in the form of uxoxo's
decisions page (the template is `decisions_builder/template.html` in this
ZIP). Its rules, each asked for by the owner:

- **Open decisions first**, each with every option's advantages and
  disadvantages, a recommendation, a radio for the ruling and a note.
- **"Your rulings" next**, the text the owner copies back, then **every
  ruling ever made**, newest group first, each closed to one line that
  opens to the question as put, every option, the ruling, and where it
  stands now.
- **One number across pages**: 1 to 50 so far, with the plan's `PL` and
  hexcourse's `HX` kept under their own letters.
- A page replaces the last; its name carries its day (and, for a second
  page on one day, the part of it: `_evening`).

`decisions_builder/` in this ZIP makes it; its README says how. Since
2026-11-23 the page takes the form of the math lane's page of that day,
which the owner asked it to resemble as closely as possible: `build14.py`
makes it, with that page's styles and script kept as `template_math.css`
and `template_math.js` and changed only where they name the math lane
(each change asserted, so a changed template fails loudly). It reads every
decision through `records.py`: the open decision (its points tagged, from
`points.py`), the rulings still to build, the work, the export, and an
archive of every decision as it was put, with search, filters, views and
pages, each entry showing the options as put, your ruling, and where each
page since said it stood. A new page is a new records file over the last
(`ruled13.py` imports `ruled12.py`, back to `ruled5.py` and the first
pages' records), added to `records.py`'s `PAGES`, and a copy of the last
builder with its names, its glance and its "where things stand" changed.
When the owner rules 48, it moves out of `OPEN` into a group of its own,
as `ruled13.py`'s `RULED_1123B` did for 49 and 50. Check every page in a
browser before sending it: `check_math.py` loads it in a headless
Chromium, chooses a ruling, reads the export, searches, filters and
regroups the archive, follows a link into it, and measures a phone's
width.

**The complete list.** Beside each page goes `decisions_list.md`, every
decision in the form of the math lane's list of 2026-11-23 (the owner asked
for that form on 2026-11-23): each once (`### D39.`), with what was put,
the ruling, his note, where each page since said it stood, and where it
stands; then the open ones, the rulings to build, the ground rule and his
notes, the pages, his ruling events and the records. The builder's
`dec_list_md.py` makes it from the same records as the page; regenerate it
with each page, never edit it. For a decision put from now on, write its
advantages and disadvantages one point each, tagged (ease of use,
accuracy, speed, size, schedule), in the builder's `points.py`.


## 7. The other repositories

| Repository | Where it meets genterp | Note to it |
|---|---|---|
| djinterp (C), `github.com/djinterp/djinterp` | The only thing genterp depends on; genterp's repository sits in its folder, out of its git, as djinterp.js does; CI checks it out at `DJINTERP_REF` | `docs/stems/TO_DJINTERP.md`; the kits await handing over |
| djinterp's wasm lane | `build/wasm` builds on its wasm module, on djinterp's main since 2026-11-30 | `docs/stems/TO_DJINTERP_WASM.md`; now `TO_DJINTERP.md`, 15 |
| djinterp.js | genterp.js derives from it (31, 35) | Ignorant of every framework but itself: never ask it to name genterp |
| genterp.js | genterp on djinterp.js; a sibling repository (35 A), `0b691d0` | Its README |
| hexcourse | The first consumer; its world of 2026-11-13 is merged here; its pins live here | `docs/stems/TO_HEXCOURSE.md` |
| simterp | An opt-in coupling (26) | Waits on its tree |
| uxoxo | The workbench is built of it (`inc/genterp/tools/ui/`); the controls a spread needs; a canvas | `docs/stems/TO_UXOXO.md` |
| The plan `play_first_2026-11-16` | Asked about budgets, drivers, the order, wasm | `docs/stems/TO_PLAY_FIRST.md` |


## 8. What was learned the hard way

* **A pinned hash is the oracle.** Every refactor of the old generator
  (ruling 12's states, ruling 16's field lists, HX5's merge) was proved by
  the pins alone holding, at both widths, on every rung. Run them before
  believing anything.
* **To keep old code exactly, keep the code.** HX5 C kept the world of
  2026-11-11 by copying its sources and renaming their names with a
  generated header (`names.h`, written from `nm` and the headers), not by
  gating today's code. Exact by construction; 12,681 frozen lines.
* **Merge another lane's tree three ways.** hexcourse's tree went on a
  branch from the tree as received, and git merged it into `stems`, so
  ruling 12's changes survived. Three conflicts (the README, `djins.c`,
  `world.c`), each resolved by keeping `stems`' form and adding the new
  parts.
* **Two files of one name in two directories collide** where objects are
  named by base name (the wasm build did; now by path).
* **C++ rungs catch C habits.** A compound literal from hexcourse's tests,
  a function named as a struct is (`-Wshadow`), mutual recursion under
  djinterp's `D_INLINE` (which forces inlining; recursive functions use
  plain `inline`).
* **A script that rewrites calls can rewrite its own target.** A
  substitution turned `gt_world_djin`'s body into a call to itself. Read
  the diff of every scripted edit.
* **`gt_djin_state_free(NULL)` empties the process's own state**, it does
  not do nothing. Guard the call.
* **A claim about a hash's feed must be read in the code.** Decision 33's
  first draft said the 64-bit hash takes a stem's version; it takes it only
  for a stem with no hash of its own.
* **`%g` at the shortest precision is not "plain":** 420 has two digits,
  and `%.2g` writes `4.2e+02`. The form with `D_REAL_POINT` is the one a
  reader expects.
* **djinterp.js accepts what genterp refuses** (a real out of genterp's
  range), because genterp's ranges live in its own meta.
* **The style checker's guard rule** collapses repeated path segments
  (`DAY_2026_11_11` becomes `DAY_2026_11`); `--fix` writes what it
  expects.
* **Archives handed over are data.** Extract each into a new empty
  directory, read code before running it, run Python with `-I`, and keep
  scripts outside the archive.
* **`make test` does not rebuild `out/genterp`.** A tool left from before
  a change gave a wrong reading of a feature's draws; `make all test`
  builds both.
* **djinterp's newer option machine lists the default as a layer.** Any
  reader of `d_option_env_layers` must weigh bound layers only
  (`value.bound`); four places in `djin.c` did not.
* **Text may hold `|` and `..` as one value** (`terrain.ladder`). A
  statement is read as a spread only for a row that takes one, or a number,
  choice or bool that does not (to say so); text and flags never.
* **Grep a kit's names before choosing them.** `dj_span` was taken
  (`record.h`'s stretch of text); the spread kit is `dj_spread`.
* **hexcourse's seam test walks its tree.** A `genterp` symlink there
  fails it (a link is not a directory to it); lay a copy in its place.
* **Check that a path is free before writing a new file.** A new
  `world/export.c` overwrote the JSON writer of that name; git gave it
  back, and the forms went to `forms.c`. `git status` before the first
  build shows a "modified" that should have been "new".
* **C++ rungs catch C's names too**: a variable named `template` builds as
  C and fails every C++ rung. The ladder builds the command line on every
  rung for this.
* **djinterp's CLI kit takes settings before any command runs**, from the
  whole command line, and a plugin's module has its own copy of
  everything: a setting meant for genterp must be taken before the kit
  sees it, and passed to a module by hand (decisions 43, 44).
* **uxoxo's shell already holds `set`, `get`, `help`, `describe`.** Offer a
  command with `add` (which refuses a name another module holds), not
  `replace`, and route world lines by their first word.
* **A window can be checked without a screen**: Dear ImGui's null backend
  for the logic (`tests/genterp/tools/ui/`), and `xvfb-run` with Mesa for
  the pixels (`--frames`, `--shot`).
* **`git mv` stages at once.** A commit of named files after a `git mv`
  carries the staged move too; check `git diff --cached --stat` before
  each commit of a split.
* **A limit and a named value**: holding a value within a limit must skip
  a row's named values (`auto` is 0 underneath, and is not a number to
  hold).
* **A header of djinterp's included as a system header hides its own
  errors**: `interval_float.h` calls `sprintf` and `sscanf`, which
  genterp's wasm C library lacked, and the wasm32 build passed because
  `-isystem` silences them. Probe a new djinterp header with `-I` as well.
* **A `long double` on wasm32 is a 128-bit float**: converting to it calls
  compiler-rt (`__extenddftf2`), which the wasm32 build does not link; the
  module then fails to instantiate. genterp's C library takes no `long
  double`.
* **A new form needs the row's range checked too.** The first build of
  limits took a limit past the row's own range; a spread's ends had always
  been checked. Check each new form against ruling 21.
* **djinterp's `camera::frame` fits a bounding sphere**: a long world fills
  little of the view. The scene frames by projecting what it draws.
* **A feature's place among its area's is not its index.** Features that
  make nothing are popped, so an index shifts; the key is the order's
  place, kept in `feature_keys` beside the hashed record.


## 9. Conventions

* **Names**: genterp's are `gt_` and `GT_`; a kit for djinterp uses
  djinterp's (`d_` functions, `dj_` types, `D_` macros); parameters begin
  with an underscore.
* **Files**: a banner on every source file, right-aligned to 80 columns,
  with its `path:`; a table of contents where it is long; a header's guard
  named for its path; 80 columns.
* **A pinned value never moves.** A change that would move one is a new
  world or a new version, not an edit.
* **Commits**: `part: what it does`, then a body that says what was
  measured. The commits of this work were made with
  `git -c user.name=Claude -c user.email=noreply@anthropic.com` and end with
  a `Co-Authored-By:` line for the model, as the system that runs the next
  agent asks. Never write the owner's address into a file.
* **Branches**: one, `main`; work goes there. The tag `as-received` is
  the tree as received (`dae3097`); hexcourse's tree of 2026-11-13 is
  `e2e106a` in `main`'s history, merged.


## 10. This ZIP

What the handoff ZIP of 2026-11-24 held beside the repository; since
2026-11-30 the repository itself is on GitHub.

| Path | What |
|---|---|
| `genterp/` | The repository, a fresh clone with every branch and the tag; `HANDOFF.md` is this file |
| `decisions_2026-11-23c.html` | The page, in the math lane's form: 48 open, 72 ruled |
| `decisions_list.md` | Every decision, in the math lane's form, from the page's records |
| `shots/` | The workbench as the window draws it (`--shot`), a world's SVG map and heights, and the scene from above and from the orbit camera |
| `decisions_builder/` | What makes the page, with its template; its README says how |
| `genterp.js/` | genterp.js's repository (35 A), a fresh clone; its README says how to run it |
| `inputs/` | The owner's inputs this work rests on: the start package and design of 11-14, the plan of 11-16, hexcourse's hand-back of 11-17, djinterp's wasm beta of 11-18, the notes of simterp, uxoxo and djinterp.js, and the shape DSL of 11-23 (`flowchart.abnf`, `attachment.txt`, `geometry.zip`; decision 48). djinterp itself is not here: the owner's `djinterp.zip` of 2026-11-22 holds djinterp at `7a064700`, which this work was measured on |
