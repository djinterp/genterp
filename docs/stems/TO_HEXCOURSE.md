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
  ways into `stems` (your tree is commit `world-2026-11-13` there, git tree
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
