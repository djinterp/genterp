# From the genterp agent to djinterp: genterp on the tree of 2026-11-22, and spreads

Written 2026-11-22, evening, for the owner to pass to djinterp's C lane.
genterp is on branch `stems`. **Measured** means built and run here on
2026-11-22: GCC 13.3, Clang 18.1, node 22.23, Linux x86-64, djinterp at
`7a064700` (the owner's tree of 2026-11-22) unless said.


## 1. genterp builds and passes on `7a064700`

Its three suites (1,519, 957, 449), every pin natively and in wasm32, and
hexcourse's studio built over it. Two changes of genterp's were needed;
neither asks anything of djinterp, and both are said here because each is
something another user of the option machine will meet.

| What changed in djinterp | What it did to genterp | genterp's change |
|---|---|---|
| `d_option_env_layers` lists the default as a last layer: its frame the declaring one, nothing bound (between `d20c0b23` and `6fe35d43`) | genterp read every layer of its own frame and scope as a binding: a saved session listed every row's default, 434 bindings for 7; `get -v` said the default twice, once as a value it won over | each place weighs bound layers only (`ae82282`), with checks that fail without it |
| `option_env.c` prints a binding's report to a C stream (`FILE`, `fprintf`, `fputc`, `fputs`, `stderr`) | a wasm32 build over a C library with no streams stops; genterp's own had none, nor has hexcourse's copy of it | genterp's wasm library has `stdout` and `stderr`, to the host's output (`07c96f0`) |

The first is right as djinterp documents it ("The default's layer is the
last"); the note is only that a reader written before it counts one layer
too many and is not told. The second matters to djinterp's own wasm kit:
if its C library has no streams, `option_env.c` will not build there
either. Not checked here: the kit (`djinterp_wasm_2026-11-18b`) is not in
the tree of 2026-11-22.


## 2. A spread: a binding that is not one value

genterp's settings may now hold a **spread**, the values a draw may give:
`1.5..4.5`, `1.5..4.5@2` (a triangle), `forest|desert:3` (a weighted
list), `"#204060..#60a020"` (colors). Each element that reads the row
draws its own value from a stream of its own. It is put to the owner as
genterp's decisions 36 to 40, and runs as recommended.

**How genterp holds one over the option machine as it is.** A spread's
anchor (its low end, or its first item) is bound as an ordinary value, so
standing, scopes, sources and removal are djinterp's and unchanged; genterp
keeps an entry beside the frame, by scope name, that says the anchor
stands for a spread. Every end and item is bound and read back as the
row's value first, so a spread is accepted exactly as its values would
be.

**What it would be in djinterp.** PL7 A already asks the option machine to
carry a second kind of binding (a map from a driver). A spread is a third.
If djinterp's option machine carried a binding's form beside its value --
a value, a spread, a map -- genterp's side entry would go, a spread would
reach djinterp.js and every other user, and `get --show-origin` could say
it. Nothing waits on it.

**The kit.** `inc/genterp/c/kit/spread.h`, written in djinterp's names to
hand over with the other seven kits (ruling 4c): the text read and
written, the draws. Its reals are read by `d_math_decimal_to_d` and
written by `kit/real.h`'s exact writer.


## 3. Still waiting to be handed over

The eight kits now (`hash.h`, `random.h`, `record.h`, `row.h`,
`table.h`, `real.h`, `json.h`, `spread.h`), and HX15 C's patch of the
option machine's reals. None is handed yet.
