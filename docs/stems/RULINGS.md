# genterp: the owner's rulings

Rulings on the decisions of 2026-11-15 and 2026-11-16, as the owner sent
them on 2026-11-16 in three parts, with what each asks of the build. Where a
ruling and a recommendation differ, the ruling is what is built.

Status of this file: all 46 rulings recorded (sections 2, 5 and 6). What is
built under them is in sections 4 and 7. Section 8 records the ruling of
2026-11-16, 21:03, on the plan `play_first_2026-11-16`. Section 9 puts one
new decision, 32, which building ruling 12 left. Sections 12 to 15 put 34
to 47; section 17 records the owner's rulings on them of 2026-11-23;
sections 18 to 20 put 48 to 50; section 22 records the rulings on 49 and
50 of later that day, and section 24 the ruling on 48. Section 25 puts 51
to 54, on genterp's layout after djinterp's layout change; they are
open.


## 1. The ground rule (2026-11-16)

The owner, verbatim:

> genterp is agnostic of everything except djinterp. There is opt-in support
> for simterp and genterp.js, and there are optional
> `<inc/src/tests>genterp/tools` UI using uxoxo, and genterp.js (which uses
> djinterp.js). But the ground state of genterp, without these couplings, is
> ignorant of everything except djinterp (which it derives from). even
> genterp.js is optional

What it means, part by part:

| Part | Standing | Where it may be named |
|---|---|---|
| djinterp | required: genterp derives from it | anywhere |
| simterp | opt-in support | inside the coupling's own directory, behind its knob; nowhere else |
| uxoxo | optional, for the tools' UI | under `inc/genterp/tools`, `src/genterp/tools`, `tests/genterp/tools`; nowhere else |
| genterp.js | optional | its own tree; it uses djinterp.js |
| hexcourse, and every other consumer | unknown to genterp | nowhere |

Measured against the tree on 2026-11-16 (`stems` at `e2cabfc`, before this
file):

- **Code**: genterp includes djinterp's headers, re_std's (which ship in
  djinterp's tree) and the standard library's, and nothing else. The rule
  holds.
- **Text**: `uxoxo` is named 10 times in 7 files, in comments and in
  `DESIGN.md` (the text form is called "uxoxo's"); `hexcourse` 4 times in
  2 files (`tools/check_style.py`, `DESIGN.md`); `course` 106 times in 19
  files, not counting the fixture `course.uxo`. Ruling 3b's rewording
  covers all three words.

Three recommendations of 2026-11-15 were written before the rule and are
corrected by it:

1. Ruling 4a's list of couplings named "uxoxo's text form". The text form
   the core reads and writes is the core's own, and moves to djinterp as a
   kit (4c). uxoxo is not a coupling of the core at all.
2. Decision 25 put the form's shared corpus in uxoxo's `res/`. It belongs
   with the form's reader and writer, in djinterp.
3. Decision 28 took the old world's default unit from simterp's bridge. A
   default is genterp's own number; simterp reads it.


## 2. The rulings

| # | Decision | Ruling | Recommended | What is built |
|---|---|---|---|---|
| 1 | What is essential | **B** | B | The determinism kit is the core. Whatever knows a shape or a domain is a module, the old generator included |
| 2 | Artifact shapes | **B** | B | Tables, text and links, under one schema, hashed by one feeder |
| 3a | Where genterp lives | **A** | A | Its own repository. The tree as received is commit `dae3097`, tagged `as-received`; the redo is the branch `stems`, folded into `main`, the one branch, on 2026-12-01 (section 30) |
| 3b | Consumers' words | **A** | A | Reworded to neutral terms; every row's name and value kept; an alias where a name must change |
| 4a | What genterp requires | **A** | A | djinterp's root and re_std. Each other djinterp module behind a knob. A stem's `grow` takes a plain struct |
| 4b | Rows and the djin | **C** | C | One constant table for each stem, registered as a djin when the option coupling is on |
| 4c | Order against the substrate | **C** | C | Each general piece written here as a kit in djinterp's style, then handed over. Math stays on `gt_math` |
| 5 | The C floor | **B** | B | C99. Done: `491dab2` |
| 6 | The C++ face | **C**, note "C and D" | C | One text for both languages, and C++ implementations where C++ does better. See 3.1 |
| 7 | The C++ ladder | **A** | B | C++17 the floor, a C++20 form beside |
| 8a | C++ type names | **A** | A | `snake_case` in `namespace genterp` |
| 8b | The `template` member | **A** | A | `tmpl`. Done: `515c2cb` |
| 9a | What a stem is | **B** | A | One algorithm is one stem. See 3.2 |
| 9b | The old generator | **A** | A | One stem, `world`, at version 1, wrapping it whole |
| 10 | An instance's seed | **C** | A | Drawn once when the instance is made, stored in the document. See 3.3 |
| 11 | Randomness for new stems | **C** | B | A larger generator. See 3.4 |
| 12 | Sessions | **C** | B | The old globals move into a session now, with the new core |
| 13 | Which stems first | not ruled; note | B | "Ignore stems that haven't already been implemented by hexcourse." See 3.5 |
| 14 | Human and avatar | **A** | B | The body only, when a human stem is built at all (3.5) |
| 15 | The world's hash | **A** | A | A chain over instances' hashes in name order; the old 32-bit value unchanged inside it |
| 16 | The old records' feeder | **A** | A | Field by field, with a static assertion for each record |
| 17 | Versions | **A** | A | A version for each stem, named in the document; old versions stay callable |
| 18a | NaN | **A** | A | Refused, with a status naming stem, table and field |
| 18b | A record's fields | **A** | A | Said once for each record type; everything else derived |
| 20 | A real as text | not ruled; note | A | "Use djinterp-math?" See 3.6 |

13 and 19 to 31 were re-asked on 2026-11-16, corrected by the ground rule,
and ruled in that form: section 5.


## 3. What the rulings that differ ask

The questions put to the owner in this section (6a, 9c, 10a, 11a, and 13
and 20 re-asked) have since been ruled: section 5.

### 3.1 Ruling 6: "C and D"

C is one text for both languages. D is a separate C++ implementation where
C++ can do better. Ruling 9a makes them fit: one algorithm is one stem, so
a C++ implementation either computes what the C kernel computes or it is
another stem.

- **The same result**: it stands under the same stem name, and the parity
  suite holds its hash equal to the C kernel's on every pinned input. It is
  an implementation, free to use whatever the level offers.
- **A different result**: it is a stem of its own, with its own name,
  version and hash, in `cpp/modules/`, outside C and JavaScript parity.

Put to the owner as question 6a, run as stated here.

### 3.2 Ruling 9a: one algorithm, one stem

- The old generator's methods are CHOICE rows today (`layout.kind`,
  `water.kind`, `road.kind`, `cosmos.form`, `cosmos.tessellation`). At
  version 1 they stay rows of the one `world` stem (9b). When `world` is
  split at version 2, each algorithm becomes a stem.
- Several stems then give the same thing. What they share is a **role**:
  every layout stem gives `layout`, and a stem that needs a layout needs
  the role, not an algorithm.
- Changing algorithm is replacing an instance. A line that does it and
  keeps the instance's name, its stored seed (ruling 10) and every binding
  whose row both stems have is put to the owner as question 9c.

### 3.3 Ruling 10: a seed drawn once and stored

- The stages inside `world` version 1 keep deriving their seeds by name
  (`world.c:48`): the twelve hashes depend on it.
- For every instance of the new core, the seed is a value in the
  document's state from the moment the instance is made. Renaming an
  instance, adding a sibling or reordering a file changes no seed.
- Where the draw comes from is question 10a. Run as: from the context
  (its root seed and a count of draws, both in the document), so the same
  lines make the same document, and a journal line records the seed it
  drew, so a replay never draws again.

### 3.4 Ruling 11: a larger generator

The ruled option names two. Which one is question 11a. Run as
xoshiro256\*\*, seeded through splitmix64: it needs 64-bit operations only,
so it is the same text in C99, as a C++ constant expression and in wasm.
PCG64 needs a 128-bit multiply, which C99 and MSVC lack and which is
`BigInt` or four limbs in JavaScript.

- The old worlds keep splitmix64 and `gt_rng_below` exactly.
- The portable distributions are still built: ruling 1 names them
  essential.
- Addressed draws (option B) are not built. A partial regrow is then held
  equal to a full one by care in each stem, not by construction.

### 3.5 Note on 13: only what already exists

Read as: no stem is written that the old generator does not already have.
The stems are `world` at version 1 and, at version 2, its parts by
algorithm. Maze, grammar, human and avatar wait for the owner's word.

- Ruling 2's text and link shapes then have no shipped stem to prove them.
  A stem that lives only in the suite does it, so the shapes are tested
  without anything new being shipped (question 13, re-asked).
- Ruling 14 stands for when a human stem is built.

### 3.6 Note on 20: "Use djinterp-math?"

Measured on djinterp at `d20c0b23`:

- **Reading: yes, now.** `c/modules/math/decimal.h` turns decimal text into
  the nearest double by exact digit arithmetic. Over 300,000 texts it gives
  the same doubles for a `long double` of 64, 53 and 113 bits, and agrees
  with glibc's `strtod` on every one. genterp reads reals with `strtod`
  today (`template.c:536`), which its wasm build takes from the host
  (`gt_host_strtod`); this removes that import.
- **Writing: not yet.** The only writer of a real in djinterp's math is
  internal to `interval_float.h`, and it is a loop over `sprintf` and
  `sscanf`. It leans on the C library, cannot run where there is none, and
  writes `420` for 420.0. genterp's own writer is the same loop, over
  `strtod` (`strbuf.c:208`), and in wasm both halves are host imports.
- **So**: the writer is written here as a kit beside `decimal.h`, on the
  same exact digits and checked by `decimal.h`'s own reader, and handed to
  djinterp's math (4c). The document then reads and writes its reals by
  djinterp's math alone. Decision 20 is re-asked with this as its
  recommended option.


## 4. Done under these rulings

| Commit | Does | Ruling |
|---|---|---|
| `dae3097` | The tree as received, unchanged; tag `as-received` | 3a |
| `515c2cb` | `template` is `tmpl` | 8b |
| `491dab2` | The C99 floor; `tools/ladder.sh`, fourteen rungs | 5 |
| `e2cabfc` | The twelve hashes as literals in the suite; 556 checks | found on 11-15 |

The ladder on 2026-11-16: C99, C11, C17 and C23, and the same sources as
C++17, C++20 and C++23, under GCC 13.3 and Clang 18.1, with
`-Wall -Wextra -Wpedantic -Wshadow -Werror`. Every rung: 556 passed,
0 failed, hash `3edd878b`.


## 5. The second rulings (2026-11-16)

On the four questions the first rulings raised, and on the fifteen
decisions re-asked under the ground rule.

| # | Decision | Ruling | Recommended | What is built |
|---|---|---|---|---|
| 6a | How "C and D" fit | **A** | A | The same result: the same stem, held by a parity test on every rung. A different result: a stem of its own in `cpp/modules/` |
| 9c | Roles, names, swapping | **A** | A | A role for each family; `family.algorithm` names; `swap NAME to STEM`. Built when `world` is split |
| 10a | Where a drawn seed comes from | **A** | A | The context's root seed and a count of draws, in the document's state; the journal records each seed drawn |
| 11a | Which larger generator | **C** | A | Both, chosen by a row. See 6.1 and 6.2 |
| 13 | Proving the interface | **A** | A | A stem that lives only in the suite proves text and links; a preview until `world` is split into two families |
| 19 | The document's form | **C** | A | The brace form and JSON are both sources. See 6.3 |
| 20 | A real as text | **A** | A | Read by `d_math_decimal_to_d`; written by a shortest-digits writer added beside `decimal.h` as a kit |
| 21 | A document's ranges | **A** | A | genterp's rows decide; a file narrows and never widens; a difference is reported by row |
| 22 | Generated tables | **C** | C | Never in the document; a second file beside it when a row asks, named by the hash |
| 23 | The document's name | **A** | A | The context document: `gt_context`, `genterp::context` |
| 24a | How undo works | **C** | C | Replay, bounded by checkpoints; built as plain replay first |
| 24b | Who owns undo | **A** | A | genterp, for every line that changes a document |
| 25 | Grammar, reader, writer | **A** | A | A writer beside the reader, the grammar written down, a corpus of files; all move to djinterp |
| 26 | The seam | **C** | C | A mechanism in the core that names nobody; `couplings/simterp/` behind one knob |
| 27 | The `physics` row | **C** | C | `tie.physics` in every build; refused by name where nothing answers |
| 28 | A unit in metres | **C** | C | A `scale` row on the context, a unit on every length. See 6.4 |
| 29 | Which ties first | **A** | A | The planets' relations, the land's hollows, then climate; audit before constrain |
| 30 | The whole tree | **A** | A | Core, `modules/`, `couplings/`, `tools/`; old files move in one commit; a check enforces the ground rule |
| 31 | genterp.js | **C** | C | Optional, in `js/`: the C core as wasm and a face on djinterp.js |

Notes the owner did not give, and what stands in their place:

- **23**: no extension. genterp reads any file and writes to the path a
  line names.
- **30**: no other name for `couplings/`, so it stands. The command-line
  tool stays in the root `tools/`.


## 6. The third rulings (2026-11-16)

On the four questions the second rulings raised. All four are as
recommended, and each was already being run so; nothing built is undone.

| # | Decision | Ruling | Recommended | What is built |
|---|---|---|---|---|
| 11b | The generator's row | **A** | A | One row on the context, `random.generator`, read along the chain as `scale` is; its default xoshiro256\*\*; always written to the document, so a change of default changes no saved document. The stages inside `world` version 1 keep splitmix64 |
| 11c | Which PCG64 | **A** | A | The DXSM form: a 64-bit multiplier and the DXSM output. Built and pinned in `kit/random.h` |
| 19a | Comments, with two source forms | **A** | A | Kept: the reader attaches each comment to what it precedes and the writer puts it back; the JSON carries them under one reserved member; the brace form to JSON and back is byte for byte, comments included |
| 28a | The scale's default | **B** | B | Unset. Anything that needs a length in metres is refused with a status that says no scale is set. The owner's number, when given, becomes the default with no migration |

What ruling 19 asks besides 19a stands as written: one canonical order in
each form, and a JSON reader written as a kit for djinterp, since none was
found in its C tree. genterp's reader skips comments today
(`template.c:99`).

All 46 decisions are ruled. None is open.


## 7. Done since

| Commit | Does | Ruling |
|---|---|---|
| `ea77b96` | `kit/hash.h` and `kit/random.h`, their suite, and the kit at compile time on the C++ rungs | 1, 4c, 10a, 11a, 11b, 11c |
| `d11cc11` | A choice by whole-number weights; these rulings | 1 |
| `11d8f26` | `kit/record.h`, a record's field list, and `kit/row.h`, a table of rows | 4a, 4b, 16, 18a, 18b |
| `96ad60f` | `modules/world/records`: the world's eighteen tables, each with its field list; the world's hash taken through them | 16, 18a |
| `f5d21ae` | The wasm32 rung: the kit's suite and the twelve pinned worlds, in node | 5 |
| `8cefa1f` | The core: `kit/table.h` (links and spans), `stem.h`, `session.h`; sessions, the registry, contexts, instances, artifacts, budgets; the core's suite | 1, 2, 9a, 10, 10a, 11b, 13, 15, 17, 18a, 28, 28a; PL13 run as A |
| `763f578` | The old generator's state in one struct, put in use around a call | 12, first stage |
| `685ebd4` | Every call takes its state; a world reads its djins through its own; six worlds on six threads at once | 12, second stage |
| `0a3b70c` | The stem `world`, version 1: the old generator wrapped whole, grown through a session; the twelve hashes unchanged, natively and in wasm32 | 9b, 15, step 4 |
| `0c245a7` | `kit/real.h`: a double as the fewest digits that read back to it, in JavaScript's form | 20 |
| `c0affe3` | A template's reals read by djinterp's reader; every real genterp writes, by the kit | 20 |
| `2277ef9` | `kit/json.h`: strict JSON into a flat array of nodes; JSONTestSuite's 95 and 188 | 19 |
| `8ed5811` | `tests/pins` from hexcourse, the pins rung; these rulings | HX2 |
| `c926829` | `D_REAL_G`: C's form from exact digits; genterp writes it | HX15 C |
| `bb552cd` | The wasm glue's printf from a real's exact value, ties to even; held to glibc | HX8 A |
| `af4a5a3` | Every budget's default a knob; `budget.cells`; the world stem bounded by it | PL13 C |
| `6a30fb8` | The world of 2026-11-11 copied whole into a day of its own, every name renamed | HX5 C |
| `e2e106a` | hexcourse's genterp of 2026-11-13 over the tree as received, on branch `world-2026-11-13` | HX5 C |
| `def1ab9` | The two merged: today's world is 11-13's; the stem's row `day` grows either; every pin of both holds | HX5 C |

Measured on 2026-11-16:

- On each of the fourteen native rungs at `c0affe3` (2026-11-17): 957
  passed in genterp's suite, 789 in the kit's and 433 in the core's, 0
  failed, hash `3edd878b`. On the six C++ rungs the kit's compile-time
  suite builds, so its 34 static assertions hold, and its 8 checks at run
  time pass.
- On the wasm32 rung (Clang 18.1, node 22): the kit's 789 and the core's
  433 passed, and each of the twelve pinned worlds has the hash it has
  natively, in 32 and in 64 bits, grown directly and through the stem
  `world`.
- The kit, the core and genterp's suite are clean under the address and
  undefined-behaviour sanitizers.
- The real writer (`kit/real.h`), outside the suite: 1,396,626 doubles
  written here and by node 22's `String()` are the same text, save -0,
  which is written `-0` on purpose; each reads back through djinterp's
  `d_math_decimal_to_d` to the same bits. About 12 microseconds a double.
- Six of the pinned worlds grown on six threads at once, six times each
  over a state of its own and three times through a session of its own:
  every one of the 54 growings gives its pin's hash, and ThreadSanitizer
  reports no race (`make threads TSAN=1`).
- The tool, timed over 40 runs each way before and after the hash moved to
  the field lists: 25 and 27 ms before, 26 and 24 ms after.

What the kit's numbers are held against:

| What | Held against |
|---|---|
| The hash | Every row of `HASH.md`'s table, at both widths |
| xoshiro256\*\* | randomgen 2.5.1's `Xoshiro256`, set to the state this kit's seeding gives: equal over 1,000 draws on 5 seeds |
| PCG64 DXSM | NumPy 2.5.3's `PCG64DXSM`, set the same way: equal over 1,000 draws on 5 seeds |
| The draws, the shuffle, the choice by weight | A model written apart from the C, in Python, over the generators above |
| A record's hash, and a table of rows' | The same model: the bytes each should feed, written out by hand |
| The old stream | `gt_rng_next` equals `d_random_splitmix64`, and `gt_seed_derive` is the kit's hash and one splitmix64 step: 9 checks |
| The world's hash by its field lists | The twelve pins; and the hash of each table's bytes as they lie, in 32 and in 64 bits, on a platform where they lie low byte first |

What ruling 16 came to. Each of the world's eleven record structs is held
to four bytes a field by a static assertion, and each of the eighteen
lists to its record by `d_record_check` in the suite. A cell's `instance`
is fed as -1, as it always was. The twelve worlds now have pinned values
in 64 bits as well, from the same feed; ruling 15's chain takes the 32-bit
value unchanged.

Not measured: MSVC, and a big-endian host. The hash takes no byte order
from the host (a field is fed by shifts), but no big-endian run has shown
it.

Not in the kit yet:

- **A normal distribution.** It needs a logarithm that is the same on
  every platform. djinterp's `d_math_d_log_c` is not (it differs at a
  53-bit long double), and genterp's `gt_math_log` is, but it lives in
  genterp and the kit is written to move to djinterp. Three ways: the
  draw lives in genterp's core over `gt_math` (run as this when a stem
  first needs it); `gt_math` moves to djinterp with the kit; or a table
  method that needs no logarithm. No stem the old generator has draws
  one, so nothing waits.
- **A jump.** Seeds come from the root seed by index (ruling 10a), so no
  stream needs to be jumped.


## 8. The ruling on the plan `play_first_2026-11-16`

The plan asks what genterp, gameterp and simterp do first so that a host
can teach through games. It puts thirteen decisions to the owner, PL1 to
PL13. Four bear on genterp.

The owner, 2026-11-16, 21:03, verbatim:

> we should ignore the various game stems for genterp (maze etc.) and
> stick to terrain generation for now; if we need those stems we'll
> develop them a la carte

| # | Decision | Standing | What is built |
|---|---|---|---|
| PL6 | Ruling 13's note, after the plan | **Ruled: A**, it stands | No stem the old generator lacks. A stem for a game is written when a game needs it, one at a time, on the owner's word. Nothing built is undone |
| PL8 | Measures, and a second tie | Falls with PL6: B runs | Physics only, as ruling 27 has it. The seam registers a tie by name, so a second would be a registration; none is built |
| PL13 | One convention for budgets | Not ruled; A recommended, and run | At step 3: `budget.steps`, `budget.bytes`, `budget.output` on a session; `grow` refused by name, with the stem and the budget |
| PL7 | A driver, and a row bound to a map from it | Not ruled; A recommended | Not built until ruled. It fits the chains: `TO_PLAY_FIRST.md`, section 4 |
| PL9 | Step 5 after step 7 | Not ruled; A recommended | The order stands until ruled. It can move with nothing redone: `TO_PLAY_FIRST.md`, section 5 |

The plan asked for wasm32 as a rung before step 3 goes further. It was
built at `f5d21ae`, before the plan arrived.

genterp's answers are in `docs/stems/TO_PLAY_FIRST.md`.


## 9. What building ruling 12 left (ruled 2026-11-18)

**32. The calls of today, now that every call takes its state.** Put
2026-11-17, and narrowed the same day as ruling 12's second stage was
built.

Ruling 12 C moves the old generator's globals into a session, one regime.
Both stages are built. The djins' state is one struct, `gt_djin_state`
(`763f578`); every function that reaches it has a form that names it,
ending in `_in`, and a world reads its djins through the state it was
attached in (`685ebd4`). Six worlds grow on six threads at once with no
race.

The calls of today are kept beside the new forms: 26 of them, acting on
the state in use. They are why two objects remain at file scope, the
process's own state and which state is in use. A program that calls them
can still act on the wrong world, and cannot use threads. What becomes of
them is the question.

| | Option | Advantages | Disadvantages |
|---|---|---|---|
| A | Keep them for good (runs until ruled) | Nothing a program does today breaks | 26 calls kept twice; two objects at file scope for good; the two forms can be mixed |
| **B** | Keep them until the old files move (step 8), and remove them in that commit, with the two objects | A host changes once, where its include paths change anyway (ruling 30); ends with nothing at file scope | 26 calls kept twice until step 8 |
| C | Remove them now | Nothing at file scope at once | Every host changes now, and again at step 8 |

Recommended: **B**. **Ruled B** on 2026-11-18, as recommended. The 26
calls stay until step 8, and the commit that moves the old files removes
them with the two objects at file scope; nothing is at file scope after
it. Until then `djin.h` says so beside them. A host changes once, there.


## 10. The rulings of 2026-11-17, on hexcourse's page

The owner ruled on hexcourse's decisions page of 2026-11-17 (hexcourse at
`3defff5`, kept in its `decisions/rulings.json`). Seven of those rulings
bear on genterp: three of the plan's that were open here, and four that
hexcourse's hand-back put. Each is built here as ruled.

| # | Decision | Ruled | The owner's note | What genterp builds |
|---|---|---|---|---|
| PL9 | Step 5 after steps 6 and 7 | **A** | | The order is now 4, 6, 7, 5: the context document and the journal before the C++ face |
| PL7 | A driver, and a row bound to a map from it | **A** | "Let's allow functionality for either, using either compile-time D_CFG_* knobs or runtime options, and/or abstract machines/djins (if/where appropriate); allow the maximum range of configuration for the user with sensible defaults." | With step 6: a driver is a row; a binding is a value or a map; which a row takes, and a map's form, are configured by knobs and rows |
| PL13 | One convention for budgets | **C** (A was recommended here; C was added on hexcourse's page) | | A `budget` djin on every session: the three shared rows and genterp's own (cells), each default a `GT_CFG_*` knob, 0 for no limit; `budget.bytes` checked before an allocation |
| HX2 | Where the pins live | **A** | | `pins/` moves into genterp's tests whole; the ladder holds every build to it |
| HX5 | Which genterp the redo stands on | **C** | "Let's not make any mention of versions in the code (yet)." | The world of 11-13 comes in beside the world of 11-11, both callable, held to their pins, each named by the day of its genterp |
| HX8 | A real's text on an exact tie, in `glue.js` | **A** | | `formatReal` decides a tie from the double's exact value, to the even digit |
| HX15 | How genterp writes a real | **C** | | One form, uxoxo's and djinterp's (the fewest digits that read back, a whole number with `.0`), its digits made exactly; `kit/real.h` already makes them exactly |

Built on 2026-11-17: HX2 (`8ed5811`), HX15 (`c926829`), HX8 (`bb552cd`),
PL13 (`af4a5a3`), HX5 (`def1ab9`). Measured: the twelve pins of hexcourse's file are
genterp's own; the kit's C form equals uxoxo's algorithm over glibc on all
3,999,480 doubles tried; the glue equals glibc's printf on 300,000 of
300,000 cases (before, 1,855 differed); a world past `budget.cells` is
refused by the budget's name. PL9 orders the work 4, 6, 7, 5; PL7 is built
with step 6.

**HX5, as built.** Both worlds live in one library, and both are called
the same way:

| World | Is | How it is grown | Pins |
|---|---|---|---|
| 2026-11-13 | hexcourse's genterp of that day (git tree `6d9683e4`), merged into `stems` three ways, so ruling 12's states and ruling 16's field lists hold in it too. Its new code reads its djins through its world | Today's calls, the tool, `tests/pins/module.c`; the stem `world` by default | 19, from hexcourse, in 32 bits; their 64-bit values first taken here, from the same feed |
| 2026-11-11 | genterp of that day as `stems` had it before the merge, copied whole into `modules/world/day_2026_11_11/`; every function, object and type of its own renamed by a generated `names.h`, so it links beside today's world and neither sees the other | Only the stem `world`, with its row `day` at `2026-11-11` | Genterp's own 12, in 32 and in 64 bits |

The world's hash reads 19 tables now: the 13 it always read, then the six
the world of 11-13 added, in the order that world fed them. A world of
11-11 leaves those six empty, and an empty table feeds nothing, so one
order gives both worlds the hashes they always had.

Measured: every pin of each world holds natively on every rung, in wasm32,
and on six threads under ThreadSanitizer, the stem turning between the two
days. hexcourse's suite of 11-13 came in with the merge and passes inside
genterp's (1,411 checks). The cost is a second copy of the old generator's
world in the library: 12,681 lines, frozen.

**Run until ruled: what the note on HX5 means here.** hexcourse read it as
"no code says version": its pins name each world by its day. genterp
reads it the same way for the two worlds: neither is called version 1 or
2 anywhere, and a world is chosen by the day of the genterp that grows it.
The `version` field of a stem's record (ruling 17) is a different thing,
built at `8cefa1f` and in every stem; it stays until the owner says the
note reaches it. That is decision 33.


## 11. What the note on HX5 raised (ruled 2026-11-18)

**33. Whether the note on HX5 reaches a stem's version.** Put 2026-11-17.

HX5's option C spoke of the two worlds as `world` version 1 and version 2;
the note asks that no code mention versions yet. Naming each world by its
day meets that. genterp's code speaks of versions in one more place:
ruling 17's `version` in every stem's record (1 for every stem today), the
registry's lookup by name and version, and the hash of an instance whose
stem has no hash of its own (`world` hashes its own tables, so no pin sees
it). Step 6 would write it into the document.

| | Option | Advantages | Disadvantages |
|---|---|---|---|
| **A** | The note is about the two worlds; ruling 17 stands as built (runs until ruled) | Nothing built is undone; the machinery is there when a stem first changes | Code still says version, though every stem is at 1 |
| B | A stem is known by its name alone until versions are wanted; the two worlds are two stems named by day | No code says version anywhere | Part of ruling 17 undone and redone later; the hashes of stems with no hash of their own move once; a day in a name is a version under another word |
| C | Keep the field under another word (`edition`, or the day) | The mechanism stays; the word goes | A rename for its word alone, across the record, the registry, the hash and the tests |

Recommended: **A**. **Ruled A** on 2026-11-18, as recommended. The note
is met by naming the two worlds by day; ruling 17 stands as built, and
nothing changes. Step 6 writes a stem's version into the document as
ruling 17 has it.

With 32 and 33 ruled, no decision is open.


## 12. Open: genterp's wasm library, now that djinterp has a kit

**34. genterp's own wasm C library, now that djinterp has a wasm kit.**
Put 2026-11-18.

djinterp's wasm lane built a kit for djinterp (seven steps, cut on main at
`6fe35d43`, given here as a beta on 2026-11-18): a small C library for
wasm32, a host interface of five imports (`d_host_*`), the host in JS
(`js/host.mjs`), a loader (`js/load.mjs`) and a console. Its library began
as genterp's copy, byte for byte at its first step, and now makes and reads
reals exactly in C, so a module needs no host to format or read one.

wasm32 stays optional in genterp either way (ruling 31): nothing of genterp
needs it. Since 2026-11-18 `platform/wasm/build.sh` builds on either library
(`GT_WASM_LIBC`), and the ladder runs one rung on each.

Measured on 2026-11-18, the kit laid over djinterp at `d20c0b23`:

| Build | Pins of 2026-11-13 | The module imports |
|---|---|---|
| On djinterp's kit | 19 of 19 | `d_host_write` |
| On genterp's own library, the kit present | 19 of 19 | `gt_host_strtod`, `gt_host_format_real` |
| On genterp's own library, no kit (`auto`) | 19 of 19 | `gt_host_strtod`, `gt_host_format_real` |

| | Option | Advantages | Disadvantages |
|---|---|---|---|
| **A** | Both until djinterp lands its kit on main; then genterp's copy goes (`platform/wasm/libc`, `glue.js`, the two `gt_host_*` imports, the glue's check), and `platform/wasm` builds on djinterp's kit alone (runs until ruled: `auto`) | One wasm C library, djinterp's, as ruling 4c has general pieces go; a module needs no host for reals; nothing breaks before djinterp's kit lands | Until then two libraries and two rungs; after, a wasm build needs a djinterp with the kit |
| B | Keep genterp's own for good, beside djinterp's | genterp's wasm build never waits on djinterp | Two copies of one library, which diverge; the reals asked of a host for good on one of them |
| C | Retire genterp's copy now; djinterp's kit alone | One library at once | A wasm build of genterp needs djinterp's beta, which is not yet on its main |

Recommended: **A**.

The ladder, on the same tree, measured: every rung passes, `wasm32` on
genterp's library and `wasm32-dj` on djinterp's alike (103, 867 and 449).
`docs/stems/TO_DJINTERP_WASM.md` answers the kit's notes.


## 13. Open: where genterp.js lives

**35. Where genterp.js lives: a sister of djinterp.js, or a folder of
genterp's.** Put 2026-11-22, after the owner's question of 2026-11-20 ("How
to add genterp as a sister module to djinterp.js (not included within
djinterp by default, but deriving from it)").

Ruling 31 C put genterp.js in a `js/` tree of genterp's repository: two
layers, the C core as wasm and a face whose rows, settings and console
come from djinterp.js. djinterp.js (the owner's archive of 2026-11-20) is a
repository of its own beside djinterp's C, following djinterp at
`6fe35d43`, and is "ignorant of every framework but itself". Its moving
into djinterp's tree is its own D14, for when that tree has CI.

How genterp.js derives from djinterp.js is the same under either option,
and needs no change to djinterp.js:

| Seam | How |
|---|---|
| The import | `djinterp.js` by its package's name only (a peer dependency; a link in `node_modules`, an import map in a page); its public entry alone (`open`, `optionEnv`, `djin`, `event`), never `inner` |
| genterp's settings | a C tool registers genterp's djins and writes each frame's record with djinterp.js's own `tools/json_out.h`; genterp.js makes each frame with `optionEnv.fromRecord` and hands the djins to `open({ djins })`. Generated, never edited |
| The engine | genterp's C core as wasm (`platform/wasm/build.sh`), given the session's bound values as console lines, the form the stem `world` takes; loaded as djinterp.js's D29 (open) settles |

Measured on 2026-11-20, in a proof outside both repositories: genterp at
`3975e10` passes its three suites on djinterp `6fe35d43` (1,411, 867,
449). The tool wrote all twelve djins (233 rows); djinterp.js, unchanged,
listed them, described them, set and got `terrain.sigma` with its origin,
and gave a near miss its "did you mean". Three findings: djinterp.js
accepts `set terrain.sigma=999`, which genterp's C refuses, since genterp
keeps a real's range in its own meta and djinterp's REAL rows have none
yet (djinterp.js waits on lane E for them), so genterp.js's face must apply
genterp's ranges; a djin's version must come from the genterp commit
followed; and generated data should be JS modules, as djinterp.js's are,
not JSON imports.

| | Option | Advantages | Disadvantages |
|---|---|---|---|
| **A** | A sibling repository, `genterp.js`, beside genterp's, as djinterp.js is beside djinterp. It follows genterp at a commit and djinterp.js at a commit, and runs its own `node --test`. A move into genterp's tree later stays open, as djinterp.js's D14 | The layout of djinterp and djinterp.js, mirrored; genterp's C repository stays as ignorant of JavaScript as its ground state is; genterp.js can be checked with node alone | Two repositories to keep in step: a change to genterp's rows needs a regeneration in genterp.js; the ladder does not check it |
| B | `js/` inside genterp's repository (ruling 31 as ruled) | One commit moves the C and its face together, and the ladder can check both | genterp's repository holds JavaScript; it differs from djinterp's layout |

Recommended: **A**. Until ruled nothing is built: the proof stays outside
both repositories (the handoff's ZIP has it, as `genterp.js_proof/`).


## 14. Open: generation customizable as a UI is, and the studio on genterp

**36 to 41.** Put 2026-11-22, evening, at the owner's two requests of that
day. The first, verbatim:

> We also want the same ability for genterp, but instead of UI properties
> it is for the range of possible values for procedural generation. We
> want the user to be able to either customize every aspect of the
> procedural generation, but also individually customize every element.

The second: that the procedural generation of hexcourse's studio use
genterp, down to its sliders, color selectors and every control, with no
change made to the studio here, and notes to the other lanes.

Each runs as recommended, and 36 to 39 are built; the decisions page of
2026-11-22, evening, has every option with its advantages and
disadvantages.

| # | Question | Recommended, and running | Built |
|---|---|---|---|
| 36 | How a setting gives a range of values | **A**: a spread, a binding of its own form: `LOW..HIGH`, `LOW..HIGH@MODE` (a real's triangle), `A\|B:WEIGHT`; each end and item checked as the row's value | `kit/spread.h`, `djin.c` |
| 37 | Where a spread's draw comes from | **A**: a stream of its own for each element and row, from the world's seed, the djin, the row and the element | `djin.c`; nothing pinned until ruled |
| 38 | What an element is, so it can be set alone | **A**: every record named by what made it, an instance once a setting names it; built for features (`hill_calculus_2`) | `world.c`, `feature.c` |
| 39 | How spreads cascade | **A**: as values do, the most specific among equals | nothing new: djinterp's rule |
| 40 | Which aspects take a spread | **C**: every row (A, running: 209 of 233) and, as `world` is split at step 10, every number a stage decides as a row of its own | A built; C not begun |
| 41 | How the studio uses genterp | **A**: it builds on genterp's repository; hexcourse's copy goes | hexcourse's to do (`TO_HEXCOURSE.md`, section 9) |

What 37 A means beside ruling 11 C, which chose a larger generator over
addressed draws for new stems: A is an addressed draw for spreads alone.
Every stage keeps its own stream as it was, and no pin moves.


## 15. Open: the command line, the workbench, and an open-ended genterp

**42 to 47.** Put 2026-11-22, night, at the owner's request of that night,
verbatim:

> Let's make the genterp UI predicated on a genterp command-line utility
> suite, complete with runtime options and abstract machines/djins
> (powered by djinterp). Make genterp agnostic of the CLI utility
> suite/tools, like bitwise and vparse in genterp. Also make the UI built
> as much as possible with uxoxo (not complete, but use what you can).
> [...] Lastly, make genterp as open-ended with the widest range of
> functionality possible for both parameters and what they can make
> (accurate AND versatile). Hexcourse itself will use genterp directly AND
> most of the genterp UI; however it will be in hexcourse and the user may
> not be aware of genterp at all, as it may not appear anywhere in the
> UI/code (I haven't decided yet how visible genterp will be).

Asked before building, the owner chose: the window one template, desktop
first (uxoxo's elements over its ImGui platform now, uxoxo.js later); and
the console's commands kept in the library, the command line and the
window thin layers over them. Each decision below runs as recommended and
is built; the decisions page of 2026-11-22, night, has every option.

| # | Question | Recommended, and running | Built |
|---|---|---|---|
| 42 | How visible genterp is in a host | **A**: every word a brand's (`struct gt_cli_brand`; the module's two build knobs), genterp's by default | `tools/cli/`, `ui/genterp/` |
| 43 | How the command line's settings reach genterp's checks | **C**: genterp takes its own off the command line and binds every source through its own layer (A, running), until djinterp's kit gives a djin a binder of its own | A built; the hook asked (`TO_DJINTERP.md`, 4) |
| 44 | How the window hears the command line's settings | **C**: genterp's own `gui` command loads the module with the kit's calls and passes them on (A, running), until the kit's plugin command does | A built; asked (`TO_DJINTERP.md`, 5) |
| 45 | Where a line typed in the window goes | **A**: one beginning with a world verb is the world's; any other the shell's | `workbench::route` |
| 46 | Open-ended: what genterp makes, what a setting can say | **A**: terrain first, widest out -- forms (SVG, OBJ, PGM, CSV; built), every constant a row, spread shapes (36 C), drivers (PL7) -- and C, expressions, put when drivers are built | the forms (`world/forms.h`) |
| 47 | How the window shows the world | **A**: the text preview until uxoxo has a canvas | the preview; a canvas asked (`TO_UXOXO.md`, 6) |


## 16. Done since (2026-11-22)

| Commit | Does | Ruling |
|---|---|---|
| `07c96f0` | genterp's wasm C library: `stdout` and `stderr`, to the host's output, for djinterp's option machine of 11-19 and later | (djinterp `7a064700`) |
| `ae82282` | A default is not a binding: djinterp's default layer weighed nowhere | (djinterp `7a064700`) |
| `3daf752` | `kit/spread.h`: a spread read, written and drawn | 36, 37, 4c |
| `c20e32d` | Spreads in genterp's djins; a feature's key, an instance once named; features read their sizes for themselves | 36 to 40 |
| `1aa5886` | genterp's wasm C library without `printf`: the suites' harness gives its own | (07c96f0's clash) |
| `2f4e2e7` | A djin holds no spread once its state is freed | 36 |
| `12fc018` | `world/forms.h`: a world written as SVG, OBJ, PGM and CSV | 46 |
| `a96c625` | The command line on djinterp's CLI kit, outside the library; every setting a runtime option; the program's djin `out`; `grow --command` | 42, 43, 44 |
| `ad022a5` | The workbench, built of uxoxo; the module `genterp gui` loads; its headless suite | 44, 45, 47 |

Measured on 2026-11-22, on djinterp `7a064700`: the ladder, every rung
(genterp's suites 1,519, 957 and 449 on fourteen native rungs; 103, 957
and 449 on wasm32; `wasm32-dj` absent, as that tree has no wasm kit); the
suites and the threads test clean under ASan, UBSan and TSan; the pins of
both worlds natively and in wasm32; hexcourse's
`build/test.sh` (no browser) with this tree as its `genterp/`: every check
passes. A world with `feature.hills=4` and `feature.hill_radius=1.5..4.5`
has hash `c7dda125`, the same twice and the same in the studio's module as
natively; each hill draws its own radius, and one hill set alone leaves
every other hill's draw as it was.

Measured on 2026-11-22, night, on djinterp `7a064700`, uxoxo's
initiative `756dc57` and uxoxo-imgui `fffab75`: the ladder, every rung,
the command line built on each and the pin grown through it (genterp's
suites 1,544, 957 and 449 on fourteen native rungs; 103, 957 and 449 on
wasm32); the pins of genterp and of hexcourse's runner through the new
program, 19 of 19; hexcourse's `build/test.sh` (no browser) with this tree
as its `genterp/`; the workbench's suite, 24 checks, every page drawn three
frames over Dear ImGui's null backend with no error; and the window under
`xvfb-run`, its frames captured. `genterp grow course.uxo --terrain.sigma=4
-e 'set feature.hills=3..5' -e 'set terrain.algebra.relief=2' --command`
writes a command that, run, grows the same hash (`660b8653`).


## 17. The rulings of 2026-11-23, on 34 to 47

The owner sent them on 2026-11-23 as "genterp's decisions of 2026-11-22,
night (stems at f478886): the owner's rulings", ending "All 14 ruled."
Two differ from what was recommended, 39 and 46, and the owner said so on
each.

| # | Question | Ruled | What it asks, and where it stands |
|---|---|---|---|
| 34 | genterp's own wasm C library | **A** | Both until djinterp lands its kit on main; then genterp's copy goes. In force as it ran (`GT_WASM_LIBC=auto`); the removal waits on djinterp's main |
| 35 | Where genterp.js lives | **A** | A sibling repository, `genterp.js`, beside genterp's. Built: its first commit (`0b691d0`), from the proof of 11-20, runs against today's trees (`./run.sh`) |
| 36 | How a setting gives a range | **A** | A spread, as built (`c20e32d`) |
| 37 | Where a spread's draw comes from | **A** | A stream per element and row, as built. A drawn value may now be pinned |
| 38 | What an element is | **A** | Named by what made it; built for features; props, roads and bodies when they are grown so |
| 39 | How spreads cascade | **C** (recommended A) | "A, and a second form, a limit, that narrows everything under it". Built (`4adf849`): below |
| 40 | Which aspects take a spread | **C** | "A, and every number a stage decides becomes a row with its number as the default, stage by stage as world is split (step 10)". A stands (209 of 233 rows); the rest at step 10 |
| 41 | How the studio uses genterp | **A** | On genterp's repository; hexcourse's copy goes. Hexcourse's lane's to do; asked (`TO_HEXCOURSE.md`, 13) |
| 42 | How visible genterp is in a host | **A** | Every word a brand's, as built |
| 43 | The command line's settings and genterp's checks | **C** | A as built, until djinterp gives a djin a binder; then B over it (`TO_DJINTERP.md`, 4) |
| 44 | The window and the command line's settings | **C** | A as built, until the kit's plugin command passes the settings on (`TO_DJINTERP.md`, 5) |
| 45 | Where a line typed in the window goes | **A** | As built |
| 46 | Open-ended | **C** (recommended A) | "A, then a value may be an expression of other settings and an element's attributes (terrain.relief = 1 + 2 * difficulty)". A in its order (forms built; every constant a row at step 10, per 40 C; spread shapes; drivers, PL7), then expressions; their engine is decision 50 |
| 47 | How the window shows the world | **A** | The text preview until uxoxo has a canvas; then the map drawn, and an element picked by clicking it. Built for the canvas: the scene (`8fc46d5`), below |

**Limits, as built for 39 C.** A limit is `[LOW..HIGH]`, written as an
int's or a real's value, from any source and in any scope. It binds
nothing of the value: a source's limit and its value stand side by side
in one scope. In each scope -- the global one and each of the chain -- the
limit of highest standing made there is in force; from the broadest scope
to the most specific, each narrows what the broader left (a limit
disjoint from the one above is held to that one's nearer end). A spread
is narrowed before it is drawn: a range to its part within the limit, a
list to its items within it (all of them, if none is). A value is held at
the nearer end when it is read, so the order things are bound in cannot
matter. A named value (`auto`) is a word and no limit moves it; a bool or
a choice refuses a limit. `unset` takes the value, the spread and the
limit a source made in a scope; `reset`, clearing a source and a change of
instances forget them as they forget values. A script writes them; `get`
says `, limited to [..]`; `get -v` lists each limit, its scope and its
source; `gt_djin_limit` gives a host the limit in force. How a limit is
written is put as decision 49, with `[LOW..HIGH]` running.

**The scene, built for 47 A.** `inc/genterp/tools/ui/scene.hpp` draws a
grown world through djinterp's math: each cell djinterp's regular hexagon
(`geometry/named_2d.hpp`) turned π/6, from above; or columns from
djinterp's orbit camera (`render/render3d.hpp`), each face projected,
culled, lit, and drawn far to near. It makes a draw list -- polygons,
lines, circles and words, each with its cell -- that uxoxo's canvas will
draw; `gt::ui::pick` answers the cell under a pixel.
`genterp gui T --draw=FILE` writes it as SVG today.

**The owner's note on 47**, verbatim: "I have a shape DSL that I will
attach. Use it/not use it? It is quite stale but the bones are there.
Check math and render in djinterp for shapes". Attached: `flowchart.abnf`,
`attachment.txt` (the grammar with an example of its use) and
`geometry.zip`. The question is put as decision 48; what was checked is
there and in `TO_DJINTERP.md`, sections 7 and 8.


## 18. Open: the shape DSL

**48.** Put 2026-11-23, at the owner's note on 47.

What the grammar is: `flowchart.abnf`, the same file as djinterp's
`res/abnf/flowchart.abnf` but for its line endings; nothing in djinterp
reads it. It describes documents of plane shapes, solids, connections,
labels, styles, layout, animation and interaction, with expressions from
djinterp's `res/abnf/math/math.abnf`.

What is stale, measured by a check of the grammar's rules and by reading
its example against it: four rules used and never defined (`integer`,
`number`, `range-expression`, `vector-expression`); no rule for
whitespace, newlines or comments, so no text with a space in it matches;
13 quoted literals outside ASCII, which ABNF's quoted strings do not
allow; 11 property words claimed by two rules; one left-recursive rule;
two rules never reached; and an example that departs from the grammar in
at least four places.

What the bones are: djinterp's own vocabulary. Of its 54 plane shapes, 16
are shapes `geometry/named_2d.hpp` and `star_2d.hpp` name, 20 polygons by
their corners, 18 outlines of lines, arcs and Béziers; 13 of its 14 solids
are in `named_3d.hpp` and `platonic.hpp`. Its custom shapes are djinterp's
parametric and implicit regions and polygons; its positions djinterp's
polar, cylindrical and spherical coordinates; its 3D view djinterp's
orbit camera.

What was checked of djinterp's math: every geometry suite passes at C++98
and C++17; render3d's six pass at C++17 and C++20 (with a driver: they
have no main); 33 measures of the named shapes agree with formulas written
apart from djinterp within 5e-16 of their size
(`tests/genterp/tools/ui/shapes_tests.cpp`); genterp's hexagon is
djinterp's, corner for corner within 9e-16.

| | Option | Advantages | Disadvantages |
|---|---|---|---|
| A | Use it now as genterp's scene language: genterp fixes the grammar in its own tree, parses it, and writes and reads scenes in it | A text form of a scene now | A language of djinterp's forked into genterp; genterp fixing a grammar whose owner is djinterp's lane; most of it (styles, layout, animation, interaction) is nothing genterp draws |
| B | Do not use it: the scene stays a draw list of genterp's, written as SVG | Nothing to fix or carry | A second vocabulary of shapes beside djinterp's; nothing another djinterp tool can read |
| **C** | Use its bones now and its text later, in djinterp: the scene speaks its vocabulary, drawn by djinterp's geometry (built); the grammar fixed where it lives and parsed on djinterp's expression core v2; then genterp writes a world as a document in it (`--as=scene`) and reads shapes from one | The math is djinterp's and checked now; the language fixed once, for every djinterp tool; genterp's drawing waits on nothing | No text form of a scene until djinterp's lane takes it up; until then genterp keeps its draw list to the DSL's words |

Recommended: **C**. Asked of djinterp in `TO_DJINTERP.md`, section 7.
**Ruled C** on 2026-11-23: section 24.
Until ruled, C runs: nothing of the grammar is in genterp.


## 19. Open: how a limit is written

**49.** Put 2026-11-23, with limits built for 39 C.

| | Option | Advantages | Disadvantages |
|---|---|---|---|
| **A** | `[LOW..HIGH]`, written as the row's value (runs) | One form in every source: a file, the environment, the command line, the console, a script; read back by `get` | A shell takes `[...]` for a pattern: quote it on the command line (zsh refuses it unquoted when no file matches) |
| B | A verb: `limit NAME LOW..HIGH`, `unlimit NAME` | No brackets | Not a value: a file, the environment and the command line need a second form of their own (`--limit.NAME=...`) |
| C | No form of its own: a limit refuses values outside it when they are bound | Errors where the value is typed | The order of bindings decides what is refused; a spread across the limit is refused, not narrowed |

Recommended: **A**. Until ruled, A runs. **Ruled A** on 2026-11-23, with a
note: section 22.


## 20. Open: the engine for expressions

**50.** Put 2026-11-23, for 46 C: a value an expression of other settings
and an element's attributes, after A's order. Nothing is built.

| | Option | Advantages | Disadvantages |
|---|---|---|---|
| **A** | djinterp's C expression core v2: a signature of genterp's (operators, functions), names resolved by the fold's algebra to settings and attributes at read time; the core the shape DSL's expressions would use | C, so the library reads its own settings on every rung and in wasm32; one grammar for djinterp's tools | Waits on what the core offers as it stands (parse, fold, walk, render); anything it lacks is asked of djinterp's lane |
| B | An evaluator of genterp's own: arithmetic, comparisons, the rows' names | Small, in genterp's hands | A second expression language beside djinterp's, and a third when the DSL has its own |
| C | djinterp's C++ `math/expr` | Symbolic, richer | C++ only: the library is C, on every rung from C99 and in wasm32, and could not read its own settings |

Recommended: **A**, decided when drivers (PL7) are built, before
expressions. Until ruled, nothing runs. **Ruled A** on 2026-11-23: section
22.


## 21. Done since (2026-11-23)

| Commit | Does | Ruling |
|---|---|---|
| `4adf849` | Limits: `[LOW..HIGH]`, narrowing everything under it; 57 checks | 39 C |
| `8fc46d5` | The scene, through djinterp's geometry and render3d, and `gui --draw`; djinterp's geometry checked for the shapes it draws; the window under `genterp/tools/ui`, where the ground rule names uxoxo | 47 A, 48 (C runs) |
| genterp.js `0b691d0` | genterp.js's first commit, a sibling repository | 35 A |

Measured on 2026-11-23, on djinterp `7a064700`, uxoxo's initiative
`756dc57` and uxoxo-imgui `fffab75`: the ladder, every rung (genterp's
suites 1,601, 957 and 449 on fourteen native rungs, hash `c715f102` on each;
103, 957 and 449 on wasm32; `wasm32-dj` absent, as that tree has no wasm
kit; the pins of both builds); the pins of 2026-11-13 through the program,
19 of 19; hexcourse's `build/test.sh` (no browser) with this tree as its
`genterp/`: every check passes (the app's 206, the module's pins, the
host's 63, the server's 15, every other file of genterp's hidden); the
workbench's suite (26), the scene's (11) and the shapes' (39), headless;
the window under `xvfb-run`, its frames captured.


## 22. The rulings of 2026-11-23, second: 49 and 50

The owner sent them on 2026-11-23, 09:42, as "genterp's decisions of
2026-11-23 (stems at 93c3c7f): the owner's rulings", with "Not yet ruled:
48". Both as recommended.

**49. How a limit is written: A**, with the owner's note, verbatim: "A.
[LOW..HIGH], written as the row's value (runs)... but stored as a djinterp
math interval".

What it asks, and what is built: the form stays `[LOW..HIGH]` in every
source, and genterp writes it back so. What is held is djinterp's math
interval of the row's kind: an int's row's `struct dj_interval_imax`
(`math/interval.h`), a real's `struct dj_interval_d`
(`math/interval_float.h`), closed and continuous. Every test a limit makes
is one of the interval's kernels: a value is held by `clamp`, a list's item
kept by `contains`, a range narrowed through `overlaps` and the inclusive
bounds. A host reads the limit in force as the interval:
`gt_djin_limit_int`, `gt_djin_limit_real` (and as text, `gt_djin_limit`,
as before). djinterp has no kernel that makes the part two intervals share
and, where they share none, the end of one nearer the other; genterp
writes it over the kernels (`gt_internal_limit_narrow`), and asks for one
(`TO_DJINTERP.md`, section 9).

Two things came of it. A limit's ends are now checked against the row's
own range, as a value's and a spread's ends are (ruling 21): before, a
limit past it was taken, and could hold a value where the row refuses one.
And `interval_float.h` writes a real with `sprintf` and reads it back with
`sscanf`, which genterp's wasm C library did not have: it has both now,
`sscanf` for numbers only (no `long double`, which on wasm32 needs a
runtime the library does not have). The wasm32 harness checks them against
glibc's answers, and checks a limit there as natively.

**50. The engine for expressions: A.** djinterp's C expression core v2,
with a table of genterp's operators and functions and names resolved by
genterp's fold to settings and attributes when a value is read; the core
the shape DSL's expressions would use too. Nothing is built: expressions
come after A's order of 46 (the forms, built; every constant a row at step
10; spread shapes; drivers, PL7).

**48** stays open; C runs.


## 23. Done since (2026-11-23, second)

| Commit | Does | Ruling |
|---|---|---|
| `72fe837` | A limit held as djinterp's math interval; `gt_djin_limit_int`, `gt_djin_limit_real`; a limit past the row's own range refused; sprintf and sscanf in genterp's wasm C library; 12 checks natively, 4 in wasm32 | 49 A, 21 |

Measured on 2026-11-23, on djinterp `7a064700`, uxoxo's initiative
`756dc57` and uxoxo-imgui `fffab75`: the ladder, every rung (genterp's
suites 1,613, 957 and 449 on fourteen native rungs, hash `c715f102` on each;
107, 957 and 449 on wasm32; `wasm32-dj` absent; the pins of both builds);
the pins of 2026-11-13 through the program, 19 of 19; hexcourse's
`build/test.sh` (no browser) with this tree as its `genterp/`: every check
passes; the workbench's suite (26), the scene's (11) and the shapes' (39).


## 24. The ruling of 2026-11-23, third: 48

The owner sent it on 2026-11-23, 15:45, as "genterp's decisions of
2026-11-23, third (stems at 858dde5): the owner's rulings", ending "All
rulings made." As recommended.

**48. Your shape DSL: use it, or not: C.** "Use its bones now and its text
later, in djinterp: the scene speaks its vocabulary, drawn by djinterp's
geometry (built); the grammar fixed where it lives and parsed on
djinterp's expression core v2; then genterp writes a world as a document
in it (--as=scene) and reads shapes from one".

Where it stands:

- **Its bones, built** (`8fc46d5`). The scene's four kinds of item are the
  DSL's own forms: a closed `points` shape (a polygon by its corners), a
  `polyline`, a `circle` and `text`; a cell drawn from above is the DSL's
  `hexagon`, djinterp's regular hexagon turned π/6. What draws them is
  djinterp's geometry and render3d, checked by `shapes_tests.cpp`.
- **Its text, djinterp's lane's.** The grammar fixed where it lives
  (`res/abnf/flowchart.abnf`) and parsed on the expression core v2, as
  `TO_DJINTERP.md`, section 7, asks. Nothing of the grammar is in genterp.
- **Then genterp's**: a world written as a document in the DSL
  (`--as=scene`) and shapes read from one, when djinterp's parser lands.

All 73 decisions put to the owner, 1 to 50 with the plan's and hexcourse's,
are ruled. None is open.


## 25. Open: genterp's layout, after djinterp's layout change

**51 to 54.** Put 2026-11-24, when the owner sent djinterp's layout change
(`djinterp_layout_change_2026-11-24.md`, ruled that day; djinterp's move
lands on its main on 2026-12-03): every component under
`<root>/djinterp/modules/<component>/<facet>/`. Ruling 30 A made genterp's
tree "one layout, djinterp's own", so genterp follows; these decide when
and how. genterp's draft map, its defaults, and what it takes from
djinterp's paths are in `docs/stems/LAYOUT.md` and
`docs/stems/layout_map.tsv`; `tools/layout_check.py` dry-runs the map
(103 of 118 files move, into 32 folders, each in the shape).

The owner, on 2026-11-24 at 09:51, verbatim: "Just to reiterate: core
functionality goes in /<inc/src/tests>/genterp/modules/core". The map
follows: genterp's core functionality is one component, `modules/core`
(the core proper, with the kit, the djins, the console, the graph and the
template as folders inside it), and each stem a component beside it,
`world` first, as ruling 30's tree had the essential part under `c/` and
stems under `c/modules/`.

| # | Question | Options | Recommended |
|---|---|---|---|
| 51 | When genterp's own tree takes the new shape | A with djinterp's, after 2026-12-03, by its script reading genterp's map, step 8's move folded in; B now, by a script of genterp's own; C after djinterp's v0.9.0 | **A** |
| 52 | Which djinterp genterp builds against across the change | A follow djinterp's main from 2026-12-03, the script rewriting genterp's includes and build paths; B both layouts until v0.9.0, by detection and one header of paths; C pin v0.8.0 until v0.9.0 | **A** |
| 53 | Where couplings and tools go | A beside `modules/`, as ruling 30 and the ground rule have them, the check by path; B couplings as modules, tier in the manifest; C both as modules | **A** |
| 54 | genterp's manifests | A djinterp's form, when it lands, one per module and tool, written in the move; B a form of genterp's own now; C none | **A** |

Each option's advantages and disadvantages are on the page of 2026-11-24.
Until ruled, the recommendations run: nothing moves, new files are written
at today's paths, and the map is kept in step with djinterp's revisions.


## 26. The owner's directions of 2026-11-24, later

**The layout change, not yet.** 09:53, verbatim: "For now let's not worry
about the change yet. Still have to decide how submodules (nested and
nonnested) will work." 51 to 54 stay open and are not put to him until
the submodules are decided; the map (`layout_map.tsv`, `LAYOUT.md`) stays a
draft as of `7268bfb`. Nothing has moved.

**A repository in djinterp's folder.** 09:54, verbatim: "Let's make a repo
in djinterp (for now) as a sister module to djinterp.js". Done as
djinterp.js is: genterp's repository at `djinterp/genterp`, beside
djinterp's C tree and djinterp.js, out of djinterp's git by `/genterp/` in
its `.git/info/exclude`. `1644c0f`: the build's defaults for that place
(`DJINTERP_ROOT` `../djinterp`, uxoxo's `../../uxoxo/...`). `9091b3f`:
`.sh` files LF in every checkout, djinterp's rule of 2026.11.05. Measured
there on djinterp `ee85c0f0`, the tree it came in, with the defaults alone
(HANDOFF, section 4).


## 27. The owner's directions of 2026-11-30: the repository on GitHub

The owner, 2026-11-30, verbatim: "Let's make a genterp repo for djinterp.
genterp will (for now) be a sister module to djinterp.js. One day it will
get its own github account. But today it is a framework derived from
djinterp. I haven't even made the repo on github yet, so we must start
from scratch." Asked three questions, he answered each as recommended:

| Question | Answer | Built |
|---|---|---|
| Its licence | GPL-2.0, as djinterp | `LICENSE`, djinterp's word for word; the README's License |
| Public or private | Public, as djinterp and djinterp.js are | `djinterp/genterp` on GitHub (HANDOFF, section 4) |
| Checks on GitHub, as djinterp has | Yes | `.github/workflows/ci.yml`, against djinterp at `37afdd7f` |

Its remote is `github.com/djinterp/genterp`, under djinterp's account
until it has one of its own. The branches were as ruling 3a has them:
`stems` the work, and GitHub's default branch; `main` the tree as
received, tagged `as-received`; `world-2026-11-13`. Since 2026-12-01
there is one, `main` (section 30).

Before it went up, genterp was brought to djinterp's main of 2026-11-29
(`37afdd7f`), on which it did not build: `1d510da` takes djinterp's
interval names of that day (`struct dj_interval_dbl`), and `d5dc4e9` the
stream djinterp's option machine writes through since 2026-11-25.


## 28. The owner's direction of 2026-11-30: djinterp's file structure

The owner, 2026-11-30, verbatim: "needs to mimic djinterp's file
structure". Asked which part, with three shapes shown (the repository's
outer shape; that and the tree's top folders; also the modules layout of
`LAYOUT.md`, which djinterp takes on 2026-12-03), he chose the second:
"Outer shape and top folders". Recommended was the first.

| Shape | Built (`d7ac494`) |
|---|---|
| The repository, as djinterp's | `.github`, `.gitignore`, `LICENSE` and the tree, `genterp/`; on his machine the tree is `djinterp/genterp/genterp` |
| The tree's top folders, as djinterp's | the scripts in `scripts/`; the program's main beside its tools, `src/genterp/tools/genterp/genterp_main.c`, as djinterp's `src/djinterp/tools/djinterp/djinterp_main.c` |

The build's defaults went one folder further (`../../djinterp`,
`../../../uxoxo/...`), and CI works in `djinterp/genterp/genterp`. The
layout map places the program as its own tool,
`src/genterp/tools/genterp/c/`, its place having been said. The modules
layout stays as ruled on 2026-11-24: not yet.


## 29. The owner's directions of 2026-11-30, evening: one level, djinterp's wasm module, CMake

The owner, 2026-11-30, verbatim: "Instead of wasm and libc can we use
djinterp wasm and re_std, resp.? And it should be built on djinterp and
whatever modules it needs". djinterp's tree of 2026-11-29 had neither a
wasm kit on its main nor a C half of re_std beyond `dstdint`, so two
questions were put. He answered "I'll attach djinterp's kit", and for the
native build "As djinterp's tools (CMake)"; then sent djinterp's tree of
2026-11-30 (`8e3bc52d`), whose main had taken the wasm module that day,
with genterp's tree placed at `djinterp/genterp` directly, one folder.
Asked whether that or the two levels of section 28 is genterp's shape, he
chose "One level, as in my folder".

| Direction | Built |
|---|---|
| One level: the repository and the tree one folder, at `djinterp/genterp` | `738582a`: section 28's outer level undone, its top folders kept (`scripts/`, the program's main beside its tools); defaults `../djinterp` again |
| djinterp's wasm module in place of genterp's wasm build and C library | `a0c08f3`: `build/wasm/build.sh` on the module alone (its flags, its import list, its small C library, its host); `platform/` gone, as ruling 34 A has genterp's copy go once djinterp's main has the kit |
| re_std in place of the C library | The module's C library is djinterp's, in `c/modules/wasm/libc`, where djinterp placed it on 2026-11-30, not in re_std; re_std's C half is `dstdint` alone, which genterp takes already |
| Built on djinterp and the modules it needs, as djinterp's tools are | `1d79d0e`: `build/cmake/config`, its `cmake/Djinterp.cmake` naming and making each djinterp module genterp is built on and refusing a tree without one; the Makefile stays until the two are one |

Also that evening, `f9c7b33`: djinterp's option machine reads the
environment through the runtime's `dstdlib.c` since its `db2ab748`, which
genterp now compiles beside it.


## 30. The owner's direction of 2026-12-01: one branch, `main`

The owner, 2026-12-01, verbatim: "let's merge everything into main. I
just want a simple, MWE main branch". `main` (the tree as received,
`dae3097`) and `world-2026-11-13` (`e2e106a`) were both already in
`stems`' history, so `main` moved forward to `stems` with no merge
commit and nothing lost; `stems` and `world-2026-11-13` were deleted.

| Was | Now |
|---|---|
| `stems`, the work and GitHub's default branch | `main`, the one branch and the default; CI runs on every push to it |
| `main`, the tree as received | the tag `as-received` alone, which was always on that commit |
| `world-2026-11-13`, hexcourse's tree of 2026-11-13 | commit `e2e106a` in `main`'s history, merged (HX5 C) |

The name stems stays where it names the redo, not a branch:
`docs/stems/`, the studio on stems. Notes already sent to other lanes
keep the branch they named on the day they were written.

