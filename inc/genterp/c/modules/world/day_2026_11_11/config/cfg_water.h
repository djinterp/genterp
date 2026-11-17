/*******************************************************************************
* genterp [config]                                                   cfg_water.h
*
*   The water djin's defaults: where land meets sea.
*
*   targets:  world/terrain.h -> the djin `water`
*   requires: cfg_genterp.h
*
*
* path:      /inc/genterp/c/modules/world/day_2026_11_11/config/cfg_water.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.11.10
*                                                            revised: 2026.11.10
*******************************************************************************/

#ifndef GENTERP_C_MODULES_WORLD_DAY_2026_11_11_CONFIG_CFG_WATER_H
#define GENTERP_C_MODULES_WORLD_DAY_2026_11_11_CONFIG_CFG_WATER_H 1

#include "../names.h"  // the day's names, apart from today's

/*
TABLE OF CONTENTS
=================
1.  WATER
    -----
    1.  GT_CFG_WATER_KIND
    2.  GT_CFG_WATER_MARGIN .. GT_CFG_WATER_STATE
*/

// genterp
#include "../../../../../config/cfg_genterp.h"  // root


//==============================================================================
// 1.  WATER
//==============================================================================

// 1.1.1
// GT_CFG_WATER_KIND
//   brief: 0 island (sea all round), 1 none (land to the edge of the
// world), 2 lakes (land, with water in its lowest hollows).
#ifndef GT_CFG_WATER_KIND
    #define GT_CFG_WATER_KIND 0
#endif

#if (GT_CFG_WATER_KIND < 0) || (GT_CFG_WATER_KIND > 2)
    #error "GT_CFG_WATER_KIND must be 0, 1 or 2"
#endif

// 1.1.2
// GT_CFG_WATER_MARGIN / _WARP / _FREQUENCY
//   brief: the land kept beyond the outermost footprints, in cells, and how
// far and how finely the coast wanders.
#ifndef GT_CFG_WATER_MARGIN
    #define GT_CFG_WATER_MARGIN 4.6
#endif
#ifndef GT_CFG_WATER_WARP
    #define GT_CFG_WATER_WARP 3.4
#endif
#ifndef GT_CFG_WATER_FREQUENCY
    #define GT_CFG_WATER_FREQUENCY 0.06
#endif

// 1.1.3
// GT_CFG_WATER_DEPTH / _SHELF / _BEACH / _LAKE
//   brief: the sea's deepest, how fast it deepens per cell from the coast,
// the height under which ground by water is sand, and the height under
// which "lakes" fills a hollow.
#ifndef GT_CFG_WATER_DEPTH
    #define GT_CFG_WATER_DEPTH 2.2
#endif
#ifndef GT_CFG_WATER_SHELF
    #define GT_CFG_WATER_SHELF 0.4
#endif
#ifndef GT_CFG_WATER_BEACH
    #define GT_CFG_WATER_BEACH 0.75
#endif
#ifndef GT_CFG_WATER_LAKE
    #define GT_CFG_WATER_LAKE 1.0
#endif

// 1.1.4
// GT_CFG_WATER_EXTENT
//   brief: cells of sea kept beyond the coast; past them, a view's ocean.
#ifndef GT_CFG_WATER_EXTENT
    #define GT_CFG_WATER_EXTENT 5
#endif

#if (GT_CFG_WATER_EXTENT < 0) || (GT_CFG_WATER_EXTENT > 40)
    #error "GT_CFG_WATER_EXTENT must be between 0 and 40"
#endif

// 1.1.5
// GT_CFG_WATER_STATE
//   brief: a cell's water (per instance): 0 auto, 1 land, 2 sea.
#ifndef GT_CFG_WATER_STATE
    #define GT_CFG_WATER_STATE 0
#endif

#if (GT_CFG_WATER_STATE < 0) || (GT_CFG_WATER_STATE > 2)
    #error "GT_CFG_WATER_STATE must be 0, 1 or 2"
#endif


#endif  // GENTERP_C_MODULES_WORLD_DAY_2026_11_11_CONFIG_CFG_WATER_H
