/*******************************************************************************
* genterp [c/modules/world]                                               stem.h
*
*   The old generator as one stem of the core: `world`, wrapped whole
* (ruling 9b). It needs a template's text, and may be given settings as
* console lines (`set terrain.sigma=4`, one a line); it gives the world's
* tables (records.h). Its hash is the world's own (gt_world_hash_tables),
* so a context of one `world` instance has the hash the world has always
* had (ruling 15), and every pinned world keeps its value.
*   ITS DAYS. One row, `day`, says which world it grows, each named by the
* day of the genterp that grew it (HX5 C): `2026-11-13`, the default, is
* the world genterp grows today, with hexcourse's trails and features; and
* `2026-11-11` is the world the redo began from, kept whole beside it
* (modules/world/day_2026_11_11). The first gives all of records.h's
* tables; the second gives the first eighteen, and its hash is the one it
* always had.
*   Each growing makes its own djins' state, registry and world, and gives
* them back before it returns: the stem keeps nothing between two calls,
* and two instances grow apart, on threads or not.
*   ITS SEED. Version 1's stages derive their seeds by name from the
* setting `world.seed`, as they always have (ruling 10). The seed the
* context draws for the instance is not read. A document keeps both.
*
*
* path:      /inc/genterp/c/modules/world/stem.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.11.17
*******************************************************************************/

#ifndef GENTERP_C_MODULES_WORLD_STEM_H
#define GENTERP_C_MODULES_WORLD_STEM_H 1

/*
TABLE OF CONTENTS
=================
1.  THE STEM
    --------
    1.  gt_world_stem_detail
    2.  gt_world_day, gt_world_stem_rows
    3.  gt_world_stem
*/

// genterp
#include "../../stem.h"  // gt_stem


//==============================================================================
// 1.  THE STEM
//==============================================================================


// 1.1    gt_world_stem_detail
//------------------------------------------------------------------------------

// gt_world_stem_detail
//   enum: why `world` refuses to grow, as its report's detail (GT_ERR_STEM).
// The report's `what` names the step, and its amount is the old
// generator's own status, or the settings line refused (from 1).
enum gt_world_stem_detail
{
    GT_WORLD_STEM_REGISTER = 1,  // its djins would not register
    GT_WORLD_STEM_TEMPLATE = 2,  // the template would not load
    GT_WORLD_STEM_SETTING  = 3,  // a settings line was refused
    GT_WORLD_STEM_GROW     = 4   // the old generator refused to grow
};

// 1.2    gt_world_day, gt_world_stem_rows
//------------------------------------------------------------------------------

// gt_world_day
//   enum: the row `day`'s values: which world the stem grows.
enum gt_world_day
{
    GT_WORLD_DAY_2026_11_13 = 0,  // today's: trails, features (the default)
    GT_WORLD_DAY_2026_11_11 = 1   // the world the redo began from
};

// gt_world_stem_rows
//   struct: the stem's rows, as their plain struct.
struct gt_world_stem_rows
{
    int32_t day;  // `day`: enum gt_world_day
};

// 1.3    gt_world_stem
//------------------------------------------------------------------------------

/**
 * The stem `world`: one row, `day`; needs `template` (text) and
 * `settings` (text, optional); gives the tables of records.h.
 */
const struct gt_stem* gt_world_stem(void);


#endif  // GENTERP_C_MODULES_WORLD_STEM_H
