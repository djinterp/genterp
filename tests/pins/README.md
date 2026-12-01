# The pins

Worlds genterp must go on growing, bit for bit (its D7: the same bits
everywhere). Each pin is

* a **variant**: the template, then console lines, in order, from every
  default -- so its settings and its seed;
* a **world**, named by the day of the genterp that grows it
  (`2026-11-11`, `2026-11-13`);
* the **hash** genterp's world has after them.

`pins.json` is the data; `run.mjs` checks a build against it, in node, with
no browser. The studio's page checks the same pins in a browser (`pins` in
its console).

It lives in genterp's tests since the owner ruled HX2 A (2026-11-17):
genterp checks every commit against every pin with no host present, and a
host reads this same file. It came from hexcourse at `3defff5`, written by
the session on hexcourse, and is kept here unchanged but for paths. It
takes nothing of genterp's but the template (`tests/data/course.uxo`),
genterp's tool and `build/wasm` (genterp on djinterp's wasm module).


## Checking a build

```
node tests/pins/run.mjs --tool out/genterp                  genterp's own tool
node tests/pins/run.mjs --wasm HOST.wasm                    a host's module (hc_* by default)
node tests/pins/run.mjs --app-tool HOST_TOOL                a host's native tool
```

Exit 0 when every pin of the world is reached, 1 on any difference, 2
when the build could not be run. `--world W` chooses the world by its day
(default: the file's `current`); `--world any` names the world the build
grows whole.

**From a genterp tree alone**, with nothing of hexcourse's but this
directory:

```
tests/pins/build.sh GENTERP_ROOT DJINTERP_ROOT OUT [WORLD]
```

builds genterp's tool natively and genterp alone as a wasm32 module
(`module.c`: 180 lines, the calls genterp's own tool makes and no others),
writes nothing into `GENTERP_ROOT`, and checks every pin on both. This is
the one command for a branch of genterp:

```
tests/pins/build.sh . ~/djinterp /tmp/pins 2026-11-11    a branch that must keep that world
```


## The two worlds

| World | Is | Pins | First pin |
|---|---|---|---|
| **2026-11-11** | genterp as of that day: 10 djins, 8 stages, its suite passing 494. What the redo began from | 12 | `3edd878b` |
| **2026-11-13** | hexcourse's copy as of that day: the `path` and `feature` djins, a ninth stage, the trail layout; its suite passing 628 | 19 | `c715f102` |

**Every pin of the world of 11-11 moved in the world of 11-13**, including the nine that set no
new row: the feature stage is on by default, the terrain stage changed, and
six more arrays are hashed. No setting of the newer grows a world of the older:
`set world.stages=-feature` gives `a2ae67ee`, not `3edd878b`, since a water
level and a feature for every cell are in every world's hash now.

A world is named here by the day of the genterp that grows it, and by
nothing else. The owner ruled HX5 C: both worlds are kept, both callable,
and no code speaks of a version. In genterp, today's calls, its tool and
`module.c` grow the world of 2026-11-13, so `build.sh` holds a branch to
that world's nineteen; the world of 2026-11-11 is grown by the stem
`world` with its row `day` at `2026-11-11`, and genterp's suites hold its
twelve that way, natively, in wasm32 and on threads.

The older world's twelve were taken on 2026-11-16 from the module of the page
published on 2026-11-11 (235,934 bytes, sha256 `c9e1fc6e…0e5327`), in node.
That module is kept here, `modules/hexcourse_2026-11-11.wasm`, as the one
thing in this tree that grows it:

```
node tests/pins/run.mjs --wasm tests/pins/modules/hexcourse_2026-11-11.wasm --world 2026-11-11
```

Its sources are not in this tree. The twelve are genterp's own as well:
the same variants and the same hashes are in `tests/genterp_tests.c`
(`PINS`), taken natively on genterp's tree, and `tests/pins/build.sh .
DJINTERP 2026-11-11` holds the branch `stems` to all twelve, natively and
in wasm32 (measured 2026-11-17). `scripts/ladder.sh` runs it last.

The newer world's nineteen were taken the same day in node (wasm32) and natively
(x86-64): the same nineteen.


## What "the thirteen" are

Other sessions' notes speak of "hexcourse's twelve" and a thirteenth,
`3edd878b` on `tests/data/course.uxo` at defaults. They are twelve in all:
that file is byte for byte hexcourse's template, so the thirteenth is the
first of the twelve (`defaults`).

And until now the twelve were not stored anywhere. `engine.test.mjs`
compared the module against the native tool on twelve variants, without
recording either hash; only the default's was written down. A change that
moved both the same way passed it. The pins are the first place the
hashes are data.


## Adding and changing

A pin never changes quietly.

```
node tests/pins/run.mjs --wasm MODULE --record W           writes what MODULE gives as world W's pins
```

A pin that exists and differs stops the write and prints both hashes;
`--force` rewrites it. Record a new variant on every engine you can reach
before trusting it. A variant some world cannot run (its lines name rows
that world lacks) simply has no pin there.

If a pin differs and nothing was meant to change it: stop, and report the
variant, both hashes, both trees and the engine.


## The file

```
form        "pins/1"
template    its size, its sha256, and where it is looked for
current     the world a check holds a build to by default
worlds      each world: its day, what it is, the tree and module it was taken from
variants    id, lines, and the seed in force after them
pins        variant, world, hash
```

What `run.mjs` asks of a module: `memory`, `malloc`, `free`, and seven
functions under a prefix (`hc_` by default, `pin_` for `module.c`): `init`,
`load(text, bytes)`, `run(line)`, `hash`, `reply`, `error`, `length`. Of a
tool: that it reads console lines from standard input, and that `world`
prints `hash` and eight hexadecimal digits.
