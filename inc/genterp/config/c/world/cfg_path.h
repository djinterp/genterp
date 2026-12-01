/*******************************************************************************
* genterp [config]                                                    cfg_path.h
*
*   The path djin's defaults: how linear a course is. layout.kind=trail lays
* every place on trails of hexes, each hex beside the next, as a hand-drawn
* course map is; these say how the trail winds, where it forks into side
* paths, how the edges it does not follow cross it, and -- for any layout --
* how a site's own hexes lie.
*
*   targets:  world/world.h -> the djin `path`
*   requires: cfg_genterp.h
*
*
* path:      /inc/genterp/config/c/world/cfg_path.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.11.12
*                                                            revised: 2026.11.12
*******************************************************************************/

#ifndef GENTERP_CONFIG_C_WORLD_CFG_PATH_H
#define GENTERP_CONFIG_C_WORLD_CFG_PATH_H 1

/*
TABLE OF CONTENTS
=================
1.  THE TRAIL
    ---------
    1.  GT_CFG_PATH_SEED
    2.  GT_CFG_PATH_LINEARITY, GT_CFG_PATH_BRANCH
    3.  GT_CFG_PATH_GAP
    4.  GT_CFG_PATH_WINDING, GT_CFG_PATH_DRIFT, GT_CFG_PATH_FOLLOW
    5.  GT_CFG_PATH_CLEARANCE
2.  SIDE PATHS
    ----------
    1.  GT_CFG_PATH_SIDE, GT_CFG_PATH_FORK, GT_CFG_PATH_SIDE_REACH
3.  CROSS PATHS, LOOPS AND SPURS
    ----------------------------
    1.  GT_CFG_PATH_CROSS, GT_CFG_PATH_CROSSING
    2.  GT_CFG_PATH_SHORTCUTS, GT_CFG_PATH_SPURS, GT_CFG_PATH_SPUR_LENGTH
4.  A SITE'S OWN HEXES
    ------------------
    1.  GT_CFG_PATH_FOOTPRINT
*/

// genterp
#include "../../cfg_genterp.h"  // root


//==============================================================================
// 1.  THE TRAIL
//==============================================================================

// 1.1.1
// GT_CFG_PATH_SEED
//   brief: the trail's own seed; -1 draws from the world's.
#ifndef GT_CFG_PATH_SEED
    #define GT_CFG_PATH_SEED -1
#endif

// 1.1.2
// GT_CFG_PATH_LINEARITY
//   brief: the share of the course's forks the trail goes straight on
// through: 1 makes one chain, every place beside the next in course order;
// 0 sends every place whose latest prerequisite is not the last on the
// main way down a side path from that prerequisite. Unchecked: a real.
#ifndef GT_CFG_PATH_LINEARITY
    #define GT_CFG_PATH_LINEARITY 0.6
#endif

// 1.1.3
// GT_CFG_PATH_BRANCH
//   brief: a place's own choice (per vertex): 0 auto (linearity decides),
// 1 main (it stays on the main way), 2 side (it goes down a side path).
#ifndef GT_CFG_PATH_BRANCH
    #define GT_CFG_PATH_BRANCH 0
#endif

#if (GT_CFG_PATH_BRANCH < 0) || (GT_CFG_PATH_BRANCH > 2)
    #error "GT_CFG_PATH_BRANCH must be 0, 1 or 2"
#endif

// 1.1.4
// GT_CFG_PATH_GAP
//   brief: hexes of trail before a place, from the one it follows (per
// vertex); 0 lets their footprints touch.
#ifndef GT_CFG_PATH_GAP
    #define GT_CFG_PATH_GAP 2
#endif

#if (GT_CFG_PATH_GAP < 0) || (GT_CFG_PATH_GAP > 24)
    #error "GT_CFG_PATH_GAP must be between 0 and 24"
#endif

// 1.1.5
// GT_CFG_PATH_WINDING / _DRIFT / _FOLLOW
//   brief: how much a trail turns as it goes, 0 straight to 1 meandering
// (per vertex); how strongly it keeps to its way (the course's direction, a
// side path's own), 0 wandering anywhere; and how much its hexes follow the
// ground's own rise and fall, 0 an even climb from place to place.
// Unchecked: reals.
#ifndef GT_CFG_PATH_WINDING
    #define GT_CFG_PATH_WINDING 0.4
#endif
#ifndef GT_CFG_PATH_DRIFT
    #define GT_CFG_PATH_DRIFT 0.55
#endif
#ifndef GT_CFG_PATH_FOLLOW
    #define GT_CFG_PATH_FOLLOW 0.35
#endif

// 1.1.6
// GT_CFG_PATH_CLEARANCE
//   brief: empty hexes kept between trails and footprints that do not join.
#ifndef GT_CFG_PATH_CLEARANCE
    #define GT_CFG_PATH_CLEARANCE 1
#endif

#if (GT_CFG_PATH_CLEARANCE < 0) || (GT_CFG_PATH_CLEARANCE > 6)
    #error "GT_CFG_PATH_CLEARANCE must be between 0 and 6"
#endif


//==============================================================================
// 2.  SIDE PATHS
//==============================================================================

// 2.1.1
// GT_CFG_PATH_SIDE
//   brief: which way a side path leaves (per vertex): 0 alternate, 1 left,
// 2 right, 3 either, by chance.
#ifndef GT_CFG_PATH_SIDE
    #define GT_CFG_PATH_SIDE 0
#endif

#if (GT_CFG_PATH_SIDE < 0) || (GT_CFG_PATH_SIDE > 3)
    #error "GT_CFG_PATH_SIDE must be 0, 1, 2 or 3"
#endif

// 2.1.2
// GT_CFG_PATH_FORK
//   brief: the angle a side path leaves at: 0 forward (60 degrees), 1
// across (90), 2 back (120).
#ifndef GT_CFG_PATH_FORK
    #define GT_CFG_PATH_FORK 1
#endif

#if (GT_CFG_PATH_FORK < 0) || (GT_CFG_PATH_FORK > 2)
    #error "GT_CFG_PATH_FORK must be 0, 1 or 2"
#endif

// 2.1.3
// GT_CFG_PATH_SIDE_REACH
//   brief: hexes a side path runs before its first place, beyond its gap.
#ifndef GT_CFG_PATH_SIDE_REACH
    #define GT_CFG_PATH_SIDE_REACH 2
#endif

#if (GT_CFG_PATH_SIDE_REACH < 0) || (GT_CFG_PATH_SIDE_REACH > 24)
    #error "GT_CFG_PATH_SIDE_REACH must be between 0 and 24"
#endif


//==============================================================================
// 3.  CROSS PATHS, LOOPS AND SPURS
//==============================================================================

// 3.1.1
// GT_CFG_PATH_CROSS
//   brief: the edges the trail does not follow: 0 none, 1 road (the road
// stage finds their way over the land), 2 trail (each gets a trail of its
// own, crossing the others).
#ifndef GT_CFG_PATH_CROSS
    #define GT_CFG_PATH_CROSS 2
#endif

#if (GT_CFG_PATH_CROSS < 0) || (GT_CFG_PATH_CROSS > 2)
    #error "GT_CFG_PATH_CROSS must be 0, 1 or 2"
#endif

// 3.1.2
// GT_CFG_PATH_CROSSING
//   brief: where a cross path meets another trail: 0 junction (they share
// the hex, a crossroads), 1 around (it keeps clear when it can).
#ifndef GT_CFG_PATH_CROSSING
    #define GT_CFG_PATH_CROSSING 0
#endif

#if (GT_CFG_PATH_CROSSING < 0) || (GT_CFG_PATH_CROSSING > 1)
    #error "GT_CFG_PATH_CROSSING must be 0 or 1"
#endif

// 3.1.3
// GT_CFG_PATH_SHORTCUTS / _SPURS / _SPUR_LENGTH
//   brief: trails joining near places the course does not join, closing
// loops; dead ends off the trail, to lookouts; and how long a spur runs.
#ifndef GT_CFG_PATH_SHORTCUTS
    #define GT_CFG_PATH_SHORTCUTS 0
#endif
#ifndef GT_CFG_PATH_SPURS
    #define GT_CFG_PATH_SPURS 0
#endif
#ifndef GT_CFG_PATH_SPUR_LENGTH
    #define GT_CFG_PATH_SPUR_LENGTH 4
#endif

#if (GT_CFG_PATH_SHORTCUTS < 0) || (GT_CFG_PATH_SHORTCUTS > 32)
    #error "GT_CFG_PATH_SHORTCUTS must be between 0 and 32"
#endif
#if (GT_CFG_PATH_SPURS < 0) || (GT_CFG_PATH_SPURS > 64)
    #error "GT_CFG_PATH_SPURS must be between 0 and 64"
#endif
#if (GT_CFG_PATH_SPUR_LENGTH < 1) || (GT_CFG_PATH_SPUR_LENGTH > 16)
    #error "GT_CFG_PATH_SPUR_LENGTH must be between 1 and 16"
#endif


//==============================================================================
// 4.  A SITE'S OWN HEXES
//==============================================================================

// 4.1.1
// GT_CFG_PATH_FOOTPRINT
//   brief: how a site's own hexes lie, in any layout (per vertex): 0
// cluster (a hexagon, child k in spiral slot k), 1 coil (the same hexagon
// wound as one chain), 2 trail (a winding chain, each hex beside the next),
// 3 line (a straight chain), 4 branch (each hex beside the one it needs:
// the site's own edges make its forks and crossings).
#ifndef GT_CFG_PATH_FOOTPRINT
    #define GT_CFG_PATH_FOOTPRINT 0
#endif

#if (GT_CFG_PATH_FOOTPRINT < 0) || (GT_CFG_PATH_FOOTPRINT > 4)
    #error "GT_CFG_PATH_FOOTPRINT must be between 0 and 4"
#endif


#endif  // GENTERP_CONFIG_C_WORLD_CFG_PATH_H
