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


# 2026-11-22, night: genterp's command line on the CLI kit

genterp now has a command line on djinterp's CLI kit (`tools/cli`), as
bitwisedom and vparse do, and a window loaded as its `gui` module. The
library knows nothing of either. Built and run against `7a064700`: every
pin holds through the new program, every rung of genterp's ladder builds
the kit as C99 and the command line in the rung's language, C99 to C++23,
gcc and clang. Three things the kit could do that genterp did by hand.


## 4. A program's djins bound through the program's own layer

The kit binds `--NAME=VALUE`, the user's file and the environment straight
into the process registry. genterp's djins need their own binding: a
real's range (option_env holds none for a real), a spread
(`terrain.sigma=3..8`), and an instance a name makes the first time it is
named (`terrain.c4_m12.relief=2`). Registered in the kit's registry, each
would be taken unchecked, or refused as no setting.

So genterp keeps its djins out of the kit's registry and takes its own
settings off the command line before the kit parses it: `--NAME=VALUE`,
`--NAME`, `--no-NAME` and `--set NAME=VALUE` where NAME's first part names
one of its djins (`gt_cli_take_settings`); then it binds those, the
statements of the user's file that name its djins, and the environment
under its own prefix, through its own layer. Nothing of the kit's grammar
changes: `cli.unknown_settings`'s default says nothing of a djin the
program does not register, and every other setting still reaches the kit.

**Asked:** a hook on a djin, or on the registry, through which the kit
binds what names it: `d_cli_settings_take` and the file and environment
readers call it in place of `d_option_env_registry_take_option` for a
frame that has one. genterp would then register its djins in the kit's
registry and drop its own taking, with no change to its command line.


## 5. A module never sees the command line's settings

The kit takes the command line's settings before any command runs, and a
plugin's command passes the module only the arguments after its name. A
module has its own copy of the registry, which the kit does not start
(`d_cli_program_parse` starts settings only where there is no host). So
`bitwisedom --x.y=1 gui` binds `x.y` in the host and the window never
learns of it.

genterp's `gui` is therefore a command of its own: it finds and loads the
module with the kit's public calls (`d_cli_plugin_find_with`,
`d_cli_module_load`), makes the `dj_cli_plugin_host` as the kit does, and
passes the module the arguments after `gui` and then each setting it took,
as `--set NAME=VALUE`. The module takes those off again and reads the
user's file and the environment itself.

**Asked:** that `d_cli_program_add_plugin`'s command pass the settings it
took on to the module (after its arguments, as `--set NAME=VALUE`), and
that a module's program start its settings as a host's does, from the
same file and environment. genterp would then use the kit's plugin
command, and its `--version -v` would name the window's module.


## 6. Small things met

- A command can tell its options' values apart only by copying each
  `dj_pack_text` into a string of its own (they are not NUL-terminated);
  a `d_arg_option_value_cstr` would spare every command the copy.
- The kit's filesys sources need POSIX's declarations (`O_CLOEXEC`,
  `AT_FDCWD`) and do not ask for them: under plain `-std=c99` they fail to
  compile. genterp builds them with `-D_GNU_SOURCE`; the sources could
  define `_POSIX_C_SOURCE 200809L` themselves.
