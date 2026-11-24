# genterp's layout, after djinterp's layout change

Written 2026-11-24, when djinterp's layout change was ruled
(`djinterp_layout_change_2026-11-24.md`; the move lands on djinterp's main
on 2026-12-03). genterp follows it: ruling 30 A made genterp's tree "one
layout, djinterp's own". When and how are decisions 51 to 54 (section 5);
the map is a draft until they are ruled.


## 1. In short

- Every component of genterp moves to one folder per root, as djinterp's
  do:

      <root>/genterp/modules/<component>/<facet>/...
      <root>/genterp/tools/<tool>/<facet>/...

  where `<facet>` is `c`, `cpp`, `env` or `config`, and `<root>` is `inc`,
  `src` or `tests`. The umbrella `genterp.h` sits above `modules/`.
- The include root does not change (`-I <genterp>/inc`). No name changes:
  functions, types, macros, knobs (`GT_CFG_*`) and the program's commands
  are not derived from paths. Include guards are, and follow the new paths
  (`tools/check_style.py` checks them).
- The map is `docs/stems/layout_map.tsv`, old path to new; `python3 -I
  tools/layout_check.py` dry-runs it over the tree. Today: 103 of 118 files
  move, into 35 folders, each in the shape, none on another's path.
- genterp's paths into djinterp change on 2026-12-03 too: 19 headers it
  includes, and the djinterp sources its builds compile (section 3).


## 2. genterp's components

| Component | Holds | From |
|---|---|---|
| `base` | genterp-wide knobs (`cfg_genterp.h`); the helpers of the old `core/`: `arena`, `strbuf`, `random`, `gt_math`, `hex` | `config/`, `c/core/` |
| `core` | the core as a host holds it: `session`, `stem`, the budgets' knobs; the core's suite | `c/`, `config/c/`, `tests/genterp/c/` |
| `kit` | the determinism kit: `row`, `random`, `record`, `hash`, `json`, `spread`, `table`, `real`; its suites | `c/kit/`, tests |
| `djin` | genterp's djins over djinterp's option machine, spreads and limits; its knobs; the threads suite | `c/djin/`, `config/c/djin/` |
| `console`, `graph`, `template` | as today | `c/console/`, `c/graph/`, `c/template/` |
| `world` | the world stem: the tree of 11-13 (version 2), the wrap and its records; its knobs | `c/world/`, `c/modules/world/`, `config/c/world/` |
| `world/day_2026_11_11` | the old generator of 11-11 (version 1), a nested module with its own knobs | `c/modules/world/day_2026_11_11/` |

| Tool | Holds | From |
|---|---|---|
| `cli` | the command line, and the program (`genterp.c`) | `tools/cli/`, `config/tools/`, root `tools/genterp.c` |
| `ui` | the window, on uxoxo (the ground rule's one place for it) | `tools/ui/` |

Unmoved: `tests/genterp/genterp_tests.c` and `tests/genterp/wasm/` (the
suites of the whole library, above `modules/`), `tests/pins/`,
`tests/data/`, `platform/wasm/`, the scripts in the root `tools/`, and
`docs/stems/`.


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
| the wasm kit | `platform/wasm` | not among the roots that move |

The rewrite of these is djinterp's script's, over genterp's sources, the
Makefile and `platform/wasm/build.sh` (decision 52).


## 4. The map's defaults

Each is what the draft does unless a ruling changes it (a note on decision
51 is enough):

| Question | Default |
|---|---|
| Where the umbrella goes | `inc/genterp/genterp.h`, above `modules/`, as djinterp's |
| What the old `core/` is | `base`, beside genterp-wide knobs; `core` is the core as `session.h` names it (ruling 1 found most of the old `core/` is not the core) |
| Where `cfg_genterp.h` goes | `modules/base/config/`, as djinterp's `cfg_common.h` |
| Whether `config/` keeps a language level | yes, `config/c/`, as djinterp's |
| Where the program goes | `src/genterp/tools/cli/c/genterp.c` (decision 30 left it in the root `tools/` "until you say where it belongs") |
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
