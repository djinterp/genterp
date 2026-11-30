/*******************************************************************************
* genterp [config]                                                 cfg_genterp.h
*
*   Root of genterp's configuration: every genterp cfg_*.h includes it first.
* It brings djinterp's configuration root -- the D_CFG_* helpers, the user's
* cfg_custom.h, the testing preset -- and adds the knobs every genterp module
* reads. genterp follows djinterp's dconfig rules to the letter, with its own
* prefix: GT_CFG_* knobs a user sets, GT_INTERNAL_* values derived from them,
* one canonical default per knob, each #ifndef-guarded so -D, a prefix
* header or cfg_custom.h wins.
*
*   THE KNOB-AND-OPTION PATTERN. Almost every knob below this root is the
* compile-time default of a run-time option: a row of one of genterp's djins
* (option_env), declared with the knob as its default, so a build sets the
* default and a file, the environment, the command line or the console
* overrides it, and `get -v` names the knob the default came from. Knobs that
* size storage or remove code are compile-time only.
*
*   REAL KNOBS. The preprocessor cannot compare reals, so a real knob is not
* validated here: its djin checks it against the row's range when it
* registers, and refuses to register out of range (genterp's DESIGN, D6).
*
*   targets:  every genterp module, through its own cfg_*.h
*   requires: djinterp's config/cfg_common.h
*
*
* path:      /inc/genterp/config/cfg_genterp.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.11.10
*                                                            revised: 2026.11.10
*******************************************************************************/

#ifndef GENTERP_CONFIG_CFG_GENTERP_H
#define GENTERP_CONFIG_CFG_GENTERP_H 1

/*
TABLE OF CONTENTS
=================
1.  ROOT
    ----
    1.  djinterp's configuration
    2.  GT_CFG_MATH_PORTABLE
    3.  GT_CFG_REGISTRY_NAME
    4.  GT_CFG_ENV_PREFIX
*/

// djinterp
#include <djinterp/config/cfg_common.h>  // D_CFG_IS_ON, D_CFG_TESTING, custom


//==============================================================================
// 1.  ROOT
//==============================================================================


// 1.1    djinterp's configuration
//------------------------------------------------------------------------------
// 1.1.1
// D_CFG_* (djinterp)
//   genterp reads djinterp's switches as they are: a build that sets
// D_TESTING tests both.

// 1.2    Portable math
//------------------------------------------------------------------------------
// 1.2.1
// GT_CFG_MATH_PORTABLE
//   brief: 1 computes exp, log, pow, sin and cos with genterp's own
// routines, from IEEE 754's exact operations only, so a world is the same
// bit for bit on every platform -- native, wasm32, any compiler. 0 takes the
// C library's, which are faster and differ in the last place from one
// library to the next. A wasm32 build has no C library, so it requires 1.
#ifndef GT_CFG_MATH_PORTABLE
    #define GT_CFG_MATH_PORTABLE 1
#endif

#if !D_CFG_IS_ON(GT_CFG_MATH_PORTABLE) && !D_CFG_IS_OFF(GT_CFG_MATH_PORTABLE)
    #error "GT_CFG_MATH_PORTABLE must be 0 or 1"
#endif

#if D_CFG_IS_OFF(GT_CFG_MATH_PORTABLE) && defined(__wasm__)
    #error "GT_CFG_MATH_PORTABLE=0 needs a C library's libm; wasm has none"
#endif

// 1.3    The registry
//------------------------------------------------------------------------------
// 1.3.1
// GT_CFG_REGISTRY_NAME
//   brief: the root name of the registry genterp's tools make for
// themselves -- `genterp`, so the environment prefix is GENTERP_. A program
// that registers genterp's djins in its own registry names its own.
#ifndef GT_CFG_REGISTRY_NAME
    #define GT_CFG_REGISTRY_NAME "genterp"
#endif

// 1.3.2
// GT_CFG_ENV_PREFIX
//   brief: the environment prefix genterp's tools import settings under:
// GENTERP_TERRAIN_SIGMA=4 binds terrain.sigma.
#ifndef GT_CFG_ENV_PREFIX
    #define GT_CFG_ENV_PREFIX "GENTERP_"
#endif


#endif  // GENTERP_CONFIG_CFG_GENTERP_H
