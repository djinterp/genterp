/*******************************************************************************
* genterp [config]                                                  cfg_layout.h
*
*   The layout djin's defaults: how sites and gates are placed on the grid.
* Distances are in cells, one cell being the space between two neighbours'
* centers.
*
*   targets:  world/layout.h -> the djin `layout`
*   requires: cfg_genterp.h
*
*
* path:      /inc/genterp/config/c/world/cfg_layout.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.11.10
*                                                            revised: 2026.11.10
*******************************************************************************/

#ifndef GENTERP_CONFIG_C_WORLD_CFG_LAYOUT_H
#define GENTERP_CONFIG_C_WORLD_CFG_LAYOUT_H 1

/*
TABLE OF CONTENTS
=================
1.  WHAT IS BUILT
    -------------
    1.  GT_CFG_LAYOUT_FORCE
2.  DEFAULTS
    --------
    1.  GT_CFG_LAYOUT_KIND
    2.  GT_CFG_LAYOUT_SEED
    3.  GT_CFG_LAYOUT_DIRECTION
    4.  GT_CFG_LAYOUT_DEPTH_STEP .. GT_CFG_LAYOUT_GATE_RADIUS
*/

// genterp
#include "../../cfg_genterp.h"  // root


//==============================================================================
// 1.  WHAT IS BUILT
//==============================================================================

// 1.1.1
// GT_CFG_LAYOUT_FORCE
//   brief: a force-directed layout, ruled and not yet built: 0 lists
// "force" among layout.kind's unbuilt values, so choosing it is refused by
// name rather than accepted and ignored. 1 is refused until it is written.
#ifndef GT_CFG_LAYOUT_FORCE
    #define GT_CFG_LAYOUT_FORCE 0
#endif

#if !D_CFG_IS_OFF(GT_CFG_LAYOUT_FORCE)
    #error "GT_CFG_LAYOUT_FORCE: the force-directed layout is not built yet"
#endif


//==============================================================================
// 2.  DEFAULTS
//==============================================================================

// 2.1.1
// GT_CFG_LAYOUT_KIND
//   brief: how places are arranged: 0 layered (ranks of prerequisites in
// rows, regions side by side), 1 radial (ranks as rings), 2 spiral (one
// winding road in course order), 3 grid (ranks as straight rows), 5 trail
// (every place on trails of hexes, each beside the next: the path djin
// says how linear). 4, force, is ruled but not built.
#ifndef GT_CFG_LAYOUT_KIND
    #define GT_CFG_LAYOUT_KIND 0
#endif

#if (GT_CFG_LAYOUT_KIND < 0) || (GT_CFG_LAYOUT_KIND > 5) || \
    (GT_CFG_LAYOUT_KIND == 4)
    #error "GT_CFG_LAYOUT_KIND must be 0, 1, 2, 3 or 5"
#endif

// 2.1.2
// GT_CFG_LAYOUT_SEED
//   brief: the layout's own seed; -1 draws from the world's.
#ifndef GT_CFG_LAYOUT_SEED
    #define GT_CFG_LAYOUT_SEED -1
#endif

// 2.1.3
// GT_CFG_LAYOUT_DIRECTION
//   brief: the way a course runs across the map: 0 north, 1 east, 2 south,
// 3 west.
#ifndef GT_CFG_LAYOUT_DIRECTION
    #define GT_CFG_LAYOUT_DIRECTION 0
#endif

#if (GT_CFG_LAYOUT_DIRECTION < 0) || (GT_CFG_LAYOUT_DIRECTION > 3)
    #error "GT_CFG_LAYOUT_DIRECTION must be 0, 1, 2 or 3"
#endif

// 2.1.4
// GT_CFG_LAYOUT_DEPTH_STEP
//   brief: cells between one rank of prerequisites and the next.
#ifndef GT_CFG_LAYOUT_DEPTH_STEP
    #define GT_CFG_LAYOUT_DEPTH_STEP 6.2
#endif

// 2.1.5
// GT_CFG_LAYOUT_LATERAL_STEP
//   brief: cells between two places of one region and one rank.
#ifndef GT_CFG_LAYOUT_LATERAL_STEP
    #define GT_CFG_LAYOUT_LATERAL_STEP 7.0
#endif

// 2.1.6
// GT_CFG_LAYOUT_AREA_GAP
//   brief: cells between the centers of regions that share a tier.
#ifndef GT_CFG_LAYOUT_AREA_GAP
    #define GT_CFG_LAYOUT_AREA_GAP 19.0
#endif

// 2.1.7
// GT_CFG_LAYOUT_SITE_GAP
//   brief: empty cells kept between two footprints, at least.
#ifndef GT_CFG_LAYOUT_SITE_GAP
    #define GT_CFG_LAYOUT_SITE_GAP 2
#endif

#if (GT_CFG_LAYOUT_SITE_GAP < 0) || (GT_CFG_LAYOUT_SITE_GAP > 12)
    #error "GT_CFG_LAYOUT_SITE_GAP must be between 0 and 12"
#endif

// 2.1.8
// GT_CFG_LAYOUT_WANDER / _WANDER_RATE
//   brief: how far, in cells, the course sways sideways from rank to rank,
// and how quickly.
#ifndef GT_CFG_LAYOUT_WANDER
    #define GT_CFG_LAYOUT_WANDER 2.2
#endif
#ifndef GT_CFG_LAYOUT_WANDER_RATE
    #define GT_CFG_LAYOUT_WANDER_RATE 1.7
#endif

// 2.1.9
// GT_CFG_LAYOUT_JITTER
//   brief: how far, in cells, each place is nudged at random before it
// settles.
#ifndef GT_CFG_LAYOUT_JITTER
    #define GT_CFG_LAYOUT_JITTER 1.6
#endif

// 2.1.10
// GT_CFG_LAYOUT_RELAX
//   brief: passes that push overlapping places apart before they snap to
// cells.
#ifndef GT_CFG_LAYOUT_RELAX
    #define GT_CFG_LAYOUT_RELAX 80
#endif

#if (GT_CFG_LAYOUT_RELAX < 0) || (GT_CFG_LAYOUT_RELAX > 1000)
    #error "GT_CFG_LAYOUT_RELAX must be between 0 and 1000"
#endif

// 2.1.11
// GT_CFG_LAYOUT_GATE_RADIUS
//   brief: a gate's footprint: 0 is one cell, 1 seven.
#ifndef GT_CFG_LAYOUT_GATE_RADIUS
    #define GT_CFG_LAYOUT_GATE_RADIUS 0
#endif

#if (GT_CFG_LAYOUT_GATE_RADIUS < 0) || (GT_CFG_LAYOUT_GATE_RADIUS > 3)
    #error "GT_CFG_LAYOUT_GATE_RADIUS must be between 0 and 3"
#endif


#endif  // GENTERP_CONFIG_C_WORLD_CFG_LAYOUT_H
