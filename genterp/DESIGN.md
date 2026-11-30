# genterp — design

genterp is djinterp's sister project for **generating worlds from
parameters**. It reads a template, makes a graph of it, and generates a
world from the graph — and every parameter of every stage is a row of a
djin, djinterp's option machine, whose default is a dconfig knob. It draws
nothing: drawing belongs to the programs that use it (hexcourse's views).

```
template (.uxo text) ──read──▶ gt_template ──graph djin──▶ gt_graph
                                                              │
         world · layout · terrain · water · biome · road · decor · route
                                                              ▼
                                       gt_world: cells, places, roads,
                                       props, areas, routes, stations
```

## Decisions

**D1. Generation only.** genterp makes graphs and worlds; it has no idea
how they look on screen. A world is plain arrays of fixed-size records
(`gt_cell` is 16 fields of 4 bytes), so a host in any language reads them
without a parser, and genterp can be the same code in a terminal, a test
and a browser.

**D2. The template is uxoxo's text form.** `type attr=value { children }`,
`#` comments, quoted values. genterp reads it with a reader of its own
(`template/`): uxoxo is C++, genterp is C so it can be WebAssembly with no
C library.

**D3. The graph is basic: vertices and edges.** Elements become vertices
and `edge from= to=` elements become edges. What is an area, a site, a gate
or an edge, and which attributes name, title, weigh and gate them, are
rows of the djin `graph` — another template, with other words, maps without
code. Weights (`tier`, `difficulty`, an edge's `weight`, `need`) are read
only to generate: the graph's meaning is its edges.

**D4. The knob-and-option pattern, everywhere.** Each stage has a djin
(`world`, `graph`, `layout`, `terrain`, `water`, `biome`, `road`, `decor`,
`route`, `cosmos`); each row's default is a `GT_CFG_*` knob, `#ifndef`-guarded, one
canonical default. A build sets defaults; a file, the environment, the
command line or the console overrides them, by djinterp's standing
(DEFAULT < PROGRAM < FILE < ENVIRONMENT < COMMAND_LINE < OVERRIDE); and
`get -v` names the knob a default came from.

**D5. Every instance is a scope.** Each vertex, each edge, and each cell a
setting names (`c12_m30` is q=12, r=−30) has an identifier, its *instance*,
and the djins that read per instance are scoped by them. A stage reads a
row through a **chain** — a tile, its site, its region, the course —
by option_env's rule widened to the chain: the binding of highest standing
wins, and among equals the most specific. A console binding for the whole
world still beats a file's for one region; a region's beats the world's
from the same source.

**D6. Real knobs are checked when their djin registers.** The preprocessor
cannot compare reals, so a real knob has no `#error`: its row carries a
range in genterp's meta, a default outside it refuses to register (naming
the knob), and a binding outside it is refused at once, the source's
previous binding restored. djinterp has `_KNOB` forms for every kind but
REAL; genterp adds `GT_OPTION_ENV_REAL_KNOB`, made the way djinterp's are.

**D7. Worlds are the same everywhere.** `exp`, `log`, `pow`, `sin` and `cos`
are computed from IEEE 754's exact operations (`GT_CFG_MATH_PORTABLE`),
objects are built with `-ffp-contract=off`, and each stage's seed is derived
from the world's seed and the stage's name. A world's hash covers
everything generated; the wasm32 build and the native build produce the
same hash (hexcourse's `engine.test.mjs` checks twelve variants, three of
them cosmos forms).

**D8. Bindings follow their instances by name.** option_env keys a scoped
binding by its scope's id — an instance's place in the list — but a setting
means the instance's name. When a template is loaded or the graph rebuilt,
every scoped binding is written out by name, unbound and bound again under
the new places. A binding naming an instance the new graph lacks is
**held** and tried again at every change after (uxoxo's overlay rule: an
edit outlives a template that loses its instance for a while). `bindings`
shows what is held.

**D9. Cells are instances on demand.** 3,500 cells as scopes would be
3,500 scopes for nothing. A setting naming `c4_m12` makes that cell an
instance as it binds (the resolver), so any cell on screen can be
customized and none costs anything until it is.

**D10. Biomes are a named djin with a program script.** The biome djin's
scopes are the biomes; their defaults are tables (one text knob a biome,
`GT_CFG_BIOME_FOREST_TABLE`) bound from PROGRAM at registration, so a file
can override `biome.forest.tree` and a reset brings the table back.

**D11. The wasm32 build needs only djinterp's option machine.** genterp
keeps its own arena and vector (two dozen lines) instead of djinterp's
memory module, and `platform/wasm/libc` supplies the little C library the
code uses; real formatting, real parsing and the environment are host
imports (`glue.js`), whose ECMAScript conversions are exact.

**D12. What is ruled but not built says so.** A choice a build leaves out
(the `force` layout, the `volcanic` biome, a view) refuses with "ruled but
not built" rather than "no such name", so a file written for a fuller
build explains itself.

**D13. Scoped rows say what reads them.** A scoped row's meta carries
`GT_ON_VERTEX`, `GT_ON_EDGE` and `GT_ON_CELL` bits, so an inspector offers a
cell only the rows read for cells, and the schema says so to any form.

**D14. The console is the API.** `set`, `unset`, `get -v`, `settings`,
`bindings`, `reset`, `instances`, `generate`, `world`, `preview`, `help`;
a line genterp does not know is returned as unknown for the host's own
verbs. Every control a host builds should lift itself to one of these
lines, so a session is a script.

**D15. The cosmos wraps the land; it does not make another.** The stage
`cosmos` (bit 128) runs last. It plans systems -- a core, a star or a pair,
the worlds that hold the course, scenery planets and giants, moons, belts
and comets -- and gives each an orbit as elements (semi-major axis,
eccentricity, inclination, node, phase, period by Kepler's third law),
never a position, so a host moves them at any time for free. Each rocky
world is tessellated (a Goldberg sphere, an equal-angle cube-sphere, a
voxel shell found column by column, or a Fibonacci sphere) and its facets
take the land by an azimuthal equidistant projection about the land's
center: within the cap, the cell beneath; beyond it, wilds from 3D noise
with a sea level set at the world's ocean share. Places land on facets --
each footprint slot on a facet no other has claimed, so every tile has its
own however coarse the world -- or circle as stations; edges become lanes
over one world's ground or through space between two. The form only
decides who holds what (D3's areas): one planet, a world each, or many
systems by tier, one apiece or N in course order; `holder` and `system`
move a single area.

**D16. Inverse trigonometry from exact operations.** The cosmos needs
`atan`, `atan2` and `acos`; they are fdlibm's (`s_atan.c`), so the native
and wasm builds give bit-identical worlds like the rest of `gt_math`. 3D
Perlin noise joins the 2D. Nothing the stage draws from the generator sits
in an initializer list, whose order of evaluation C leaves unspecified.

**D17. The cell limit is an unsigned 32-bit count.** `world.cell_limit`
takes 1 to 4294967295; 65536 is an arbitrary default. It bounds each stage
on its own -- the land's cells, the cosmos's facets -- and a generation
past it stops with what it would have needed, before it allocates.

**D18. A trail is laid before there is land.** `layout.kind=trail` walks
the course hex by hex on the bare grid: places in course order (tier,
area, rank), each hung off another -- the main way's last place, or, down
a side path, its latest prerequisite; `path.linearity` is the share of
forks that go straight on. A walk steers by an ideal point moving along its
heading, so a way between two hex directions zigzags as a drawn one does;
it keeps `path.clearance` from what it does not join, never touches itself,
and backs up from a dead end. What a walk cannot place is put in the
nearest room and joined by a routed trail, so the layout never fails. An
edge the tree does not follow is routed afterwards: through the places
between when one end is on the other's way (it adds no hexes), else round
footprints as a cross path that shares trails already laid and parts from
them at junctions. The plan -- every footprint's hexes by slot
(`slot_hexes`) and every trail's (`trails`, `trail_hexes`) -- is the
layout's output for every kind; the terrain raises land around the plan
breadth first, each cell blending toward its nearest planned hex, a
trail's hexes climbing evenly from plateau to plateau; the road stage lays
an edge's road along its trail. So the older kinds still work as before:
their plan is hexagons and no trails.

**D19. Footprints are shapes.** `path.footprint` is read per site in any
layout: `cluster` (the hexagon, spiral order), `coil` (the same hexagon as
one chain), `trail`, `line`, or `branch`, which reads the site's own edges:
each child stands beside its latest earlier prerequisite, straight on the
first time and to a side after, and beside a second prerequisite too when
a hex allows -- forks and crossings among a unit's own hexes. A chain is
shaped before it is placed, so a free layout keeps room for it.

**D20. Features shape only the wilds.** The stage `feature` (bit 256) runs
inside the terrain, after the course's ground is set and before slopes and
colors. Nothing it does touches a footprint or a trail; ground within
`feature.clearance` fades back to the course's, so a world's course is the
same with the stage off. How many an area holds is its count row, or its
biome's weight (`biome.<b>.features`) scaled by its wild ground. Order
matters and is fixed: lines, raised ground, craters, terraces again,
glaciers, basins, rivers, islands.

**D21. Water has a level.** A cell's water stands at `levels[cell]`; its
height stays its floor. A basin's level is set from its real shores -- every
cell beside one it floods -- so a lake always holds, and a new lake raises
a bank where wild ground is low rather than draining. Rivers follow a
drainage worked out once by a priority flood from the sea, the map's edge
and the lakes: each cell knows where its water runs and the level it would
stand at, so a river never climbs, falls where the ground drops
(`GT_CELL_FALLS`), fills a small hollow on its way as a lake, and passes
under a trail on a bridge (`GT_CELL_BRIDGE`: the cell's height is its
deck's) rather than cutting the course. Roads laid later bridge rivers the
same way.
