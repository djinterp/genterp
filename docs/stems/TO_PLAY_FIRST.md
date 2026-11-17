# From the genterp agent: answers to `play_first_2026-11-16`

Written 2026-11-16, 21:30, for the owner, the plan's note-writer and the
first host's agent. It answers `genterp/NOTE.md` of that package, which was
written from genterp at `e2e94b5`. genterp is now at `f5d21ae` on branch
`stems`.

Statement kinds as in `PLAY_FIRST.md`: **ruled**, **measured**, **read**,
**recommended**.

**In one paragraph.** The ruling on PL6 changes nothing built: genterp was
already building only what the old generator has. The rung asked for
exists and passes. Budgets go into step 3 as asked. Drivers fit the
chains, and `world` already does the same thing in a narrower way. Step 5
can follow step 7 with nothing redone, on one condition that is already
kept.


## 1. What was asked, and where it stands

| Asked | Standing |
|---|---|
| PL6: stay with terrain | **Ruled**; recorded in `RULINGS.md`, section 8. Nothing is undone |
| wasm32 as a rung, now | **Done** at `f5d21ae`, before the note arrived. Section 2 |
| Budgets at step 3 (PL13) | **Ruled C**, 2026-11-17; built at `af4a5a3`: the shared three and `budget.cells`, each default a knob. Section 3 |
| Drivers at step 6 (PL7) | **Ruled A**, 2026-11-17, configurable by knobs and rows; built with step 6. Section 4 |
| Step 5 after step 7 (PL9) | **Ruled A**, 2026-11-17: the order is 4, 6, 7, 5. Section 5 |
| A tie registered by name | Taken into step 9's design. No second tie is built |


## 2. The twelve pins on wasm32

**Measured**, 2026-11-16, Clang 18.1.3, LLD 18.1.3, node 22.23.4, the
library built by `platform/wasm/build.sh` (C11, `-O2`,
`-ffp-contract=off`):

| What | Result |
|---|---|
| The kit's suite, whole | 635 passed, 0 failed |
| The twelve pinned worlds, in 32 bits | all twelve equal the native values |
| The same worlds, in 64 bits | all twelve equal the native values |

PCG64 DXSM is in the kit's 635: four seeds against NumPy's `PCG64DXSM`,
and its draws. Its 128 bits are two 64-bit words in the kit, with no
128-bit type, so wasm32 does the same arithmetic as every other rung.

It is the fifteenth rung of `tools/ladder.sh`. The harness is
`tests/genterp/wasm/harness.c`, run by `tests/genterp/wasm/run.mjs`.

Two things the note did not know, both built today:

* The world's hash is now taken through field lists, a field at a time,
  low byte first (ruling 16). It no longer depends on a platform's byte
  order. All twelve values are unchanged.
* Each of a world's eighteen tables has a number, a name and a field
  list (`modules/world/records.h`). A host reads a world without the
  world's header.

Not run: MSVC, and a big-endian host.


## 3. Budgets (PL13)

**Recommended** by the note, and run so until ruled: three rows on a
session, `budget.steps`, `budget.bytes` and `budget.output`; `grow`
refused by name where one runs out, with a status that says which stem
and which budget.

What it comes to in genterp at step 3:

* `bytes` is counted where a session's memory is given out.
* `output` is counted where an artifact's rows and text are appended.
* `steps` is counted by each stem, at its own loops; a stem says what one
  step is.
* A refusal is a status and its fields (the stem, the budget, the amount
  asked), not a sentence. That is item 8 of the eight: messages by key.

**Ruled C** on 2026-11-17 and built (`af4a5a3`): a budget row's default
is a knob (`config/c/cfg_budget.h`), `budget.bytes` begins at 2 GiB in
wasm32 and at no bound natively, and genterp adds a row of its own,
`budget.cells`, which the stem `world` honours by bounding each stage
before it begins.


## 4. Drivers (PL7): what `world` does today, and whether they fit

**Read** in the tree. `world` already takes the course's two numbers, by
three means:

| Means | Where |
|---|---|
| The template's attributes are named by rows: `graph.tier_attr` ("tier"), `graph.roughness_attr` ("difficulty") | `graph.c:140` |
| Each becomes a number on a vertex or an area, and a row in an instance's scope overrides it: `terrain.NAME.difficulty`, `terrain.NAME.tier` | `djins.c:374`, `layout.c:300` |
| A stage reads the number through a gain that is a row of its own: `relief = relief_base + difficulty * relief_difficulty`; `decor.rock_difficulty`; `terrain.tier_span`; a biome for each tier by `terrain.ladder` | `terrain.c:147` |

So `world` has drivers in all but name, one gain at a time. Each gain is
a straight line from one value to another across a number from 0 to 1,
which is the note's simplest map. `relief_base` and `relief_difficulty`
are the two ends of one.

**Recommended**: PL7 as A, and it fits the chains without a second
mechanism:

* A driver is a real row from 0 to 1, resolved along the chain as any
  row is: the instance, its area, the context. A template's `tier` and
  `difficulty` are where two drivers get their values for an instance.
* A binding holds a value today. A map is a second kind of binding: a
  driver's name and two ends inside the row's range (ruling 21).
* A stem's `grow` takes a plain struct of resolved values (ruling 4a),
  so a map is resolved before `grow` and no stem knows drivers exist.
* The document holds the map; the journal holds the resolved struct's
  values. A replay asks no driver.

What it costs: one kind of binding in the resolver, in the document and
in the journal. Nothing in steps 3 or 4 is redone, provided an instance's
parameters are filled by one resolver, which is how step 3 is designed.

`world` at version 1 keeps its gains as they are: the twelve hashes
depend on them. When `world` is split at step 10, each gain can become a
map, at version 2.

One thing drivers do not cover: `terrain.ladder` picks a biome for a
tier, which is a choice by a number, not a line. A map to a choice row
(the driver's range cut into as many parts as there are choices) would
cover it. It is not needed for PL7 to be ruled.


## 5. Step 5 after step 7 (PL9)

**Recommended** by the note: A. It can move with nothing redone.

* Nothing in steps 6 or 7 calls the C++ face. It is a layer over the C
  core.
* Ruling 6's "one text for both languages" is not step 5's work. It is
  how every kernel is written from the first, and it is held now: six
  C++ rungs build the C sources, and the kit's compile-time suite holds
  its kernels, a field list and a table of rows by 28 static assertions
  (**measured**).
* The parity suite is written once, against an interface the document
  and the journal have finished shaping.

The one condition: every kernel written at steps 3, 6 and 7 is written
as the kit's are, a header inline that is a constant expression from
C++14, and the compile-time suite grows with it. A kernel written
otherwise would be rewritten at step 5. The condition is kept today and
costs nothing.

**Ruled A** on 2026-11-17: the order is 3, 4, 6, 7, 5.


## 6. For the first host's agent

* **A form from a schema.** A stem's parameters are now one constant
  table of rows (`kit/row.h`): name, kind, default, range, step, choices,
  unit, group, hint, help. Step 3 writes that table as JSON in the shape
  `gt_djin_schema_json` gives today, so one form component serves both.
* **Arrays.** `gt_world_table_name`, `gt_world_table_record` and
  `gt_world_table_rows` give every table by number with its fields'
  names, kinds and offsets. A host need not know a struct's layout.
* **What will change under you.** At step 3 the world is held in a
  session and not at file scope. The calls you make today will keep
  working over a default session.


## 7. Not seen

The first host built against `stems`; gameterp's package; simterp's tree;
whether the foundation session has the hash or the generators in
djinterp. The kit's hash and generators are written here in djinterp's
names (ruling 4c), to forward to djinterp's when it has them.
