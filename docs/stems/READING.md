# genterp: the tree, read against the stems design

The stems design of 2026-11-14 was written without genterp's tree. This is
what the tree says to each question it left open, measured on the tree as
received (`dae3097`) against djinterp `main` at `d20c0b23`, with GCC 13.3
and Clang 18.1 on Linux x86-64. Where the design assumed otherwise, the
tree is right and the design is corrected.


## 1. The stages

Eight, the bits of `world.stages` (`world.h:225` to `232`): layout 1,
terrain 2, water 4, biome 8, road 16, decor 32, route 64, cosmos 128. Ten
djins hold their rows: `world`, `graph`, `layout`, `terrain`, `water`,
`biome`, `road`, `decor`, `route`, `cosmos`.

A stage's seed is derived from the world's seed and the stage's name; a
djin's own seed, when bound, takes the world's place in that derivation
(`world.c:48`).
`gt_seed_derive` (`random.c:101`) is FNV-1a-64 of the name, XORed into the
seed, then one step of splitmix64.

**Can the stages be wrapped as stems with no hash moving?** As one stem,
yes. As several, no: see section 4. This narrows the design's largest
assumption (its 3.6), and is ruling 9b.


## 2. The console

Twelve verbs in its table (`console.c:143` to `161`): `set`, `unset`,
`get`, `settings`, `bindings`, `djins`, `instances`, `reset`, `generate`,
`world`, `preview`, `help`. Two second spellings: `describe` is `get -v`
(`console.c:362`) and `regen` is `generate` (`console.c:535`). The notes'
"thirteen verbs" counts `describe`.

None of the design's proposed lines (`grow`, `rm`, `mv`, `open`, `save`,
`undo`, `redo`) collides with a verb or a spelling.


## 3. The sliders

`gt_djin_schema_json` (`djin.c:1678`) writes, for every row of every djin:
its name, kind, default, `min`, `max`, `step`, `group`, `hint`, help text,
knob, choice names, scope bits (`on`), and whether it is built yet. It has
no unit. A host draws its controls from this; the design guessed so.


## 4. The hash

`gt_internal_hash` (`world.c:659`) is FNV-1a-32 with the standard basis and
prime (2166136261, 16777619): the 32-bit function of `foundation/HASH.md`.

One state runs through thirteen arrays in a fixed order (`world.c:806`
on): cells (with `instance` masked to -1), places, points, props, route
points, bodies, facets, corners, landings, landing slots, lanes, lane
points, asteroids. Each is read as its bytes lie in memory.

- **It is one stream across every stage's output.** A chain of separate
  stems' hashes hashes hashes, and cannot give the same value. So the old
  generator is one stem at version 1.
- **Five arrays a renderer reads are outside it**: `slots`, `roads`,
  `areas`, `routes`, `stations`. A road's and a route's points are inside;
  their records are not. The comment above the hash says "everything a
  renderer reads".

### The pinned values

Twelve, not thirteen: the default world is the first of the twelve variants
its consumer runs. Only the first was a literal anywhere. All twelve are in
the suite now (`test_pins`), and hold on every rung of the ladder.

| # | Console lines | Hash |
|---|---|---|
| 1 | none | `3edd878b` |
| 2 | `set terrain.sigma=4` | `9c53bdfa` |
| 3 | `set world.seed=99` | `077a47eb` |
| 4 | `set layout.kind=radial` | `87172de2` |
| 5 | `set layout.kind=spiral`; `set world.stages=-decor` | `66f83616` |
| 6 | `set water.kind=lakes`; `set terrain.ladder="tundra swamp\|savanna mesa alpine"` | `e30a11de` |
| 7 | `set terrain.algebra.relief=3`; `set layout.calculus.at=4,-60` | `909b2ba1` |
| 8 | `set terrain.c3_m40.lift=6`; `set water.c10_m10.state=sea` | `53ec71a9` |
| 9 | `set graph.gate_types=nothing`; `set road.kind=straight` | `6e5119fd` |
| 10 | `set cosmos.form=system`; `set cosmos.algebra.holder=moon`; `set cosmos.geometry.tessellation=voxel` | `15276ff5` |
| 11 | `set cosmos.form=systems`; `set cosmos.group=area`; `set cosmos.tessellation=quad` | `74cdca7c` |
| 12 | `set cosmos.tessellation=points`; `set cosmos.resolution=12`; `set cosmos.binary=1`; `set cosmos.star=blue` | `ef8a0f3b` |

A line that sets the `graph` djin needs the graph built again before the
world is generated (`gt_world_rebuild`, then `gt_world_generate`), as the
tool does. Variant 9 gives another hash without it.


## 5. Padding

None, in any record the hash reads. `gt_cell` is 64 bytes, `gt_place` 64,
`gt_prop` 32, `gt_body` 112, `gt_facet` 64, `gt_landing` 32, `gt_lane` 32,
`gt_asteroid` 32, each of 4-byte fields alone: GCC's `-Wpadded` on x86-64
and Clang's on wasm32 report nothing in them. The other five hashed arrays
are plain `float` and `int32_t`.

So a field-by-field feeder, low byte first, gives today's values on
today's platforms and the same values on any other. Ruling 16.


## 6. The reader

`template/template.h` reads nodes, `key=value` attributes, children in
braces, `?name` holes and `#` comments, and keeps every value as text. It
has no writer. Which node types exist and what they mean is the graph
mapping's, set by the `graph` djin.

Reals are read with `strtod` (`template.c:536`) and written by a loop over
`snprintf` and `strtod` at 15 to 17 digits (`gt_format_real`,
`strbuf.c:200`). In the wasm build both are imports from the host
(`platform/wasm/glue.js`). djinterp's `decimal.h` reads a real exactly and
identically everywhere, with no library; it has no writer yet. See
RULINGS.md, 3.6.


## 7. The layout, the languages and the state

- **Layout**: `inc/genterp/c/{core, template, graph, djin, world,
  console}/` and `inc/genterp/config/`. No `cpp/`, no `modules/`.
- **C**: the tree said C11 and used nothing of it. Every source is clean
  at `-std=c99 -Wpedantic -Werror` under GCC and Clang. Ruling 5.
- **As C++**: one error as received, the member named `template`
  (`world.h:606`). With it renamed, and one compound literal in `layout.c`
  given a name, all sources build and run as C++17, C++20 and C++23 and
  give the same hash.
- **State at file scope**: ten variables. Nine in `djin/djin.c` (lines 27
  to 42: the djins, the instances and their text, the resolver and its
  context, the held bindings, `g_carrying`) and `g_biome_program`, 8,192
  bytes, in `world/djins.c:505`. Ruling 12 moves them into a session.
- **Randomness**: one generator, splitmix64 as a stream (`gt_rng`), and a
  stateless `gt_hash3`. `gt_rng_below(n)` is `(next >> 32) % n`, slightly
  biased where `n` does not divide 2^32. The old worlds depend on each of
  these exactly as it is.
- **What genterp names besides djinterp**: nothing in code. In text, see
  RULINGS.md, section 1.


## 8. djinterp, where genterp leans on it

Measured at `d20c0b23`:

- **The option machine** still gives a REAL row a default and no range
  (`option_env.h`: `minimum` and `maximum` are `int64_t`). genterp's meta
  beside the row holds it until that lands.
- **No hash module, no seeded generator, no noise** in djinterp's headers.
- **Math, transcendental**: the pure-arithmetic `d_math_d_*_c` functions
  are computed through `long double`, and their doubles differ with its
  width. Over 400,000 inputs, `sin` and `cos` differ between 64, 53 and
  113 bits; `exp` and `log` agree at 64 and 113 and differ at 53 (GCC, with
  `-mlong-double-64` and `-128`; not run under MSVC or in a browser).
  genterp's `gt_math` uses `double` alone. Forwarding to djinterp's math
  would move the pinned hashes, so it waits for a double-only family.
- **Math, decimal**: `d_math_decimal_to_d` is exact and the same at all
  three widths.


## 9. Not measured

- The wasm build was not run when this was written. It is run since
  `f5d21ae`, as a rung of the ladder: the twelve values hold in wasm32.
- MSVC, a big-endian host and a 32-bit native host were not tried.
- simterp's tree was not attached; nothing here is measured against it.
