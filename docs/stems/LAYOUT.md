# genterp's layout, after djinterp's layout change

Written 2026-11-24, when djinterp's layout change was ruled
(`djinterp_layout_change_2026-11-24.md`; the move lands on djinterp's main
on 2026-12-03). genterp follows it: ruling 30 A made genterp's tree "one
layout, djinterp's own". When and how are decisions 51 to 54 (section 5);
the map is a draft until they are ruled. The owner, on 2026-11-24 at 09:51,
verbatim: "Just to reiterate: core functionality goes in
/<inc/src/tests>/genterp/modules/core".

**Not yet.** The owner, at 09:53: "For now let's not worry about the change
yet. Still have to decide how submodules (nested and nonnested) will
work." Nothing here is put to him until then; the map stays a draft.


## 1. In short

- Every component of genterp moves to one folder per root, as djinterp's
  do:

      <root>/genterp/modules/<component>/<facet>/...
      <root>/genterp/tools/<tool>/<facet>/...

  where `<facet>` is `c`, `cpp`, `env` or `config`, and `<root>` is `inc`,
  `src` or `tests`. genterp's core functionality is one component,
  `modules/core`; each stem is a component beside it (`world` first). The
  umbrella `genterp.h` sits above `modules/`.
- The include root does not change (`-I <genterp>/inc`). No name changes:
  functions, types, macros, knobs (`GT_CFG_*`) and the program's commands
  are not derived from paths. Include guards are, and follow the new paths
  (`scripts/check_style.py` checks them).
- The map is `docs/stems/layout_map.tsv`, old path to new; `python3 -I
  scripts/layout_check.py` dry-runs it over the tree. Today: 103 of 115 files
  move, into 33 folders, each in the shape, none on another's path.
- genterp's paths into djinterp change on 2026-12-03 too: 19 headers it
  includes, and the djinterp sources its builds compile (section 3).


## 2. genterp's components

| Component | Holds | From |
|---|---|---|
| `core` | genterp's core functionality. At the top of its `c/`: the core proper, `session` and `stem`, and the old `core/`'s helpers (`arena`, `strbuf`, `random`, `gt_math`, `hex`). As folders inside it, keeping their names: `kit/` (the determinism kit), `djin/` (the djins over djinterp's option machine, spreads, limits), `console/`, `graph/`, `template/`. In its `config/`: the knobs' root `cfg_genterp.h`, the budgets', the djins'. Its suites: the core's, the kit's (C and C++), and the POSIX ones | `c/`, `c/core/`, `c/kit/`, `c/djin/`, `c/console/`, `c/graph/`, `c/template/`, `config/`, `tests/genterp/{c,cpp,posix}/` |
| `world` | the world stem: the tree of 11-13 (version 2), the wrap and its records; its knobs | `c/world/`, `c/modules/world/`, `config/c/world/` |
| `world/day_2026_11_11` | the old generator of 11-11 (version 1), a nested module with its own knobs | `c/modules/world/day_2026_11_11/` |

The graph and the template stay in `core`: both generators, the umbrella
and the window use them, not the world alone.

| Tool | Holds | From |
|---|---|---|
| `cli` | the command line | `tools/cli/`, `config/tools/` |
| `genterp` | the program's main (`genterp_main.c`), beside its tools as djinterp's is (the owner, 2026-11-30) | `tools/genterp/` |
| `ui` | the window, on uxoxo (the ground rule's one place for it) | `tools/ui/` |

Unmoved: `tests/genterp/genterp_tests.c` and `tests/genterp/wasm/` (the
suites of the whole library, above `modules/`), `tests/pins/`,
`tests/data/`, `build/` (the CMake and wasm32 builds), the scripts in
`scripts/`, and `docs/stems/`.


## 3. What genterp takes from djinterp, and where it goes on 12-03

By djinterp's note as of 2026-11-24 (its map is under review until
2026-11-26):

| genterp uses | Today | After the move |
|---|---|---|
| the umbrellas | `djinterp/c/djinterp.h`, `djinterp/cpp/djinterp.hpp` | `djinterp/djinterp.h`, `djinterp/djinterp.hpp` (default) |
| the option machine | `djinterp/c/option/...`; sources `src/djinterp/c/option/option_*.c` | under `modules/option/c/` |
| decimal, the intervals | `djinterp/c/modules/math/...` | `djinterp/modules/math/c/...` |
| geometry, render3d | `djinterp/cpp/modules/math/geometry/...`, `.../render/...` | `djinterp/modules/math/cpp/geometry/...`, `djinterp/modules/render/cpp/...` |
| the knobs' root | `djinterp/config/cfg_common.h` | `djinterp/modules/base/config/` (default) |
| the command-line kit | `djinterp/tools/cli/c/...`; its sources, the argument parser, `util/sink_common.c`, `filesys/file_*.c` | the kit stays under `tools/cli/` (default); the rest under `modules/` |
| `re_std` | `src/re_std/c/cstdint/dstdint.c` | unchanged |
| the wasm module | `build/wasm`, `c/modules/wasm` (on its main since 2026-11-30) | `build/wasm` is not among the roots that move; the module's C moves as every module's |

The rewrite of these is djinterp's script's, over genterp's sources, the
Makefile, `build/wasm/build.sh` and `build/cmake/config/cmake/Djinterp.cmake` (decision 52).


## 4. The map's defaults

Each is what the draft does unless a ruling changes it (a note on decision
51 is enough):

| Question | Default |
|---|---|
| Where the umbrella goes | `inc/genterp/genterp.h`, above `modules/`, as djinterp's |
| Where the old `core/`'s helpers go | the top of `modules/core/c/`, beside `session.h` and `stem.h` (a `core/` inside `core` would say it twice) |
| Where `cfg_genterp.h` goes | `modules/core/config/`, the root of every knob of genterp's |
| Whether `config/` keeps a language level | yes, `config/c/`, as djinterp's |
| Where the program goes | `src/genterp/tools/genterp/c/genterp_main.c`: its own tool, beside its tools as djinterp's program is (the owner, 2026-11-30; decision 30 had left it in the root `tools/` "until you say where it belongs") |
| Where the whole library's suites go | above `modules/`: `tests/genterp/genterp_tests.c`, `tests/genterp/wasm/` |
| The world's two generators | one component, `world`, the old one nested in it |


## 5. Decisions

| # | Question | Recommended |
|---|---|---|
| 51 | When genterp's own tree moves | A: with djinterp's, after 2026-12-03, by its script reading genterp's map; ruling 30's step 8 folded in |
| 52 | Which djinterp genterp builds against across the change | A: follow its main from 2026-12-03 |
| 53 | Where couplings and tools go | A: beside `modules/`, as ruling 30 and the ground rule have them |
| 54 | genterp's manifests | A: djinterp's form, when it lands |

Until ruled, the recommendations run: nothing moves, new files are written
at today's paths (as djinterp's note asks before 2026-12-03), and the map
is kept in step with djinterp's revisions.
