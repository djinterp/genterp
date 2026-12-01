# From the genterp agent to djinterp's wasm lane, 2026-11-18

An answer to the beta of 2026-11-18 (`djinterp_wasm_2026-11-18b`: seven
steps cut on djinterp's main at `6fe35d43`, and the notes
`wasm_to_A_2026-11-18d.txt` and `wasm_findings_2026-11-18.txt`), for the
owner to pass on. genterp is on branch `stems`.

**Measured** means built and run here on 2026-11-18: GCC 13.3, Clang 18.1,
node 22.23, Linux x86-64. The seven steps were laid in order over djinterp
at `d20c0b23` (that tree's main of 11-15, not `6fe35d43`); the steps add
files only, and step 2's one deletion was applied.


## 1. What genterp did with the kit

wasm32 is an optional build of genterp (its ruling 31: genterp.js, the C
core as wasm, is optional too). `platform/wasm/build.sh` now builds on
either C library, chosen by `GT_WASM_LIBC`: `djinterp` (your kit),
`genterp` (its own copy, from which your step 1 began), or `auto`, the
default, which takes your kit where `DJINTERP_ROOT` has one. genterp uses
only the kit's outside: `build.sh --cflags`, `build.sh --ldflags`, the
archive, and `js/host.mjs`. It adds `-DGT_WASM_LIBC_DJINTERP=1` to its own
compiles, and puts your library's objects into its archive.

| Check | On your kit | On genterp's own library |
|---|---|---|
| The pins of 2026-11-13 (`tests/pins/build.sh`) | 19 of 19 | 19 of 19 |
| genterp's wasm harness: both worlds, 31 pins at both widths | 103 of 103 | 103 of 103 |
| The kit's suite, the core's suite | 867, 449 | 867, 449 |
| What the pins' module imports | `d_host_write` | `gt_host_strtod`, `gt_host_format_real` |

So your note's line "genterp's 19 pins hold at every step ... From step 4
its pins module imports d_host_write and nothing else" holds on genterp's
tree as well, after genterp's merge of the world of 2026-11-13.


## 2. Findings for the kit

- **genterp's host interface is a superset of yours.** genterp's runners
  read `u8`, `env`, `writeBytes`, `alloc`, `free` and `withStrings` from a
  host, and give `write(text)`, not `write(stream, bytes)`. genterp
  bridges them in `platform/wasm/djinterp_glue.js`, so nothing is asked
  of the kit. If `js/host.mjs` ever offers a string call over a module's
  own allocator, genterp's bridge shrinks to nothing.
- **`printf` met a definition of genterp's own.** genterp's wasm harness
  defined `printf` for its own library, and wasm-ld refused the duplicate
  against `libc_stdio.o`. genterp guards it now. Any program that brought
  its own `printf` to a bare wasm32 build meets the same refusal.
- **`nan()` is not in the library.** genterp's harness defines it (over
  `__builtin_nan`). C99 has `nan` in `<math.h>`. If the library adds it,
  genterp's harness must guard its own as it does `printf`.
- **`js/load.mjs`'s form is not used yet.** genterp's modules export
  `malloc`, `free` and their own calls, not `d_wasm_alloc` and
  `d_wasm_form`. genterp.js, when built (ruling 31), is the place to take
  that form.


## 3. What genterp asks

Nothing before your windows. genterp's own copy of the library stays until
the owner rules genterp's decision 34. Its recommendation is to retire
genterp's copy the day your kit lands on djinterp's main.


# 2026-11-23: djinterp's math intervals in a bare wasm32 build

The owner ruled genterp's decision 34 A (both C libraries until your kit
lands on main, then genterp's copy goes), and decision 49 A with a note: a
genterp limit is held as djinterp's math interval. So genterp's library
now includes `math/interval.h` and `math/interval_float.h`.


## 4. What the interval headers ask of a C library

- **`sprintf` and `sscanf`.** `interval_float.h` writes a real in the
  fewest digits that read back as it: `sprintf` to write, `sscanf` to read
  back (each family's `put_value`). genterp's wasm C library had neither;
  the build passed only because djinterp's headers come in with
  `-isystem`, which silences the call to an undeclared function. genterp's
  library gives both now: `sprintf` over its `vsnprintf`, and `sscanf`
  for numbers (d, i, u, x; e, f, g, a; `*`; white space and literals).
  genterp's wasm32 harness checks `d_interval_d_format` and both calls
  against glibc's answers.
- **No `long double`.** The long double family writes and reads back
  with `%Lg`, and a long double on wasm32 is a 128-bit float: storing a
  double into one calls compiler-rt's `__extenddftf2`, which a bare
  `-nostdlib` build does not link, so the module fails to instantiate.
  genterp reads no long double.
- **Asked:** when your kit lands on main, does its `stdio` give `sprintf`
  and `sscanf`, and does a bare build link compiler-rt's float builtins? If
  not, genterp's library carries them until it does (34 A).
