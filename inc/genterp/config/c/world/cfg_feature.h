/*******************************************************************************
* genterp [config]                                                 cfg_feature.h
*
*   The feature djin's defaults: the wilds' landforms. The feature stage runs
* within the terrain, after the course's own ground is set, and shapes only
* the ground the course does not stand on: valleys, ridges and canyons along
* lines; mesas, buttes, plateaus, hills, peaks, volcanoes and dunes raised;
* craters sunk; lakes, ponds, marshes and islands; glaciers and rivers that
* run downhill, falling where the ground drops and passing under a trail on
* a bridge.
*   How many of each an area holds is its own setting, or, on auto, its
* biome's weight for the kind (biome.<b>.features) times feature.density,
* for every feature.scale cells of wild ground it has. A feature's size and
* strength are read at its area, or at the cell a setting put it on
* (feature.c4_m2.place=lake).
*
*   targets:  world/world.h -> the djin `feature`
*   requires: cfg_genterp.h
*
*
* path:      /inc/genterp/config/c/world/cfg_feature.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.11.12
*                                                            revised: 2026.11.12
*******************************************************************************/

#ifndef GENTERP_CONFIG_C_WORLD_CFG_FEATURE_H
#define GENTERP_CONFIG_C_WORLD_CFG_FEATURE_H 1

/*
TABLE OF CONTENTS
=================
1.  THE WILDS
    ---------
    1.  GT_CFG_FEATURE_SEED, _DENSITY, _SCALE, _CLEARANCE, _PLACE
2.  LINES
    -----
    1.  GT_CFG_FEATURE_VALLEY*, _RIDGE*, _CANYON*
3.  RAISED GROUND
    -------------
    1.  GT_CFG_FEATURE_MESA*, _BUTTE*, _PLATEAU*, _HILL*, _PEAK*,
        _VOLCANO*, _LAVA, _DUNE*
4.  HOLLOWS
    -------
    1.  GT_CFG_FEATURE_CRATER*
5.  WATER AND ICE
    -------------
    1.  GT_CFG_FEATURE_LAKE*, _POND*, _MARSH*, _ISLAND*, _GLACIER*, _MELT,
        _RIVER*, _MEANDER, _FALLS
*/

// genterp
#include "../../cfg_genterp.h"  // root

// a count's range: -1 is auto (the biome's weight decides)
#define GT_INTERNAL_CFG_FEATURE_COUNT_OK(n) (((n) >= -1) && ((n) <= 64))


//==============================================================================
// 1.  THE WILDS
//==============================================================================

// 1.1.1
// GT_CFG_FEATURE_SEED
//   brief: the features' own seed; -1 draws from the world's.
#ifndef GT_CFG_FEATURE_SEED
    #define GT_CFG_FEATURE_SEED -1
#endif

// 1.1.2
// GT_CFG_FEATURE_DENSITY
//   brief: a multiplier on how many features an area's biome grows (per
// vertex: an area). Unchecked: a real.
#ifndef GT_CFG_FEATURE_DENSITY
    #define GT_CFG_FEATURE_DENSITY 1.0
#endif

// 1.1.3
// GT_CFG_FEATURE_SCALE
//   brief: the cells of wild ground a biome's weight counts for: an area
// with this many holds weight-many of a kind.
#ifndef GT_CFG_FEATURE_SCALE
    #define GT_CFG_FEATURE_SCALE 450
#endif

#if (GT_CFG_FEATURE_SCALE < 20) || (GT_CFG_FEATURE_SCALE > 1000000)
    #error "GT_CFG_FEATURE_SCALE must be between 20 and 1000000"
#endif

// 1.1.4
// GT_CFG_FEATURE_CLEARANCE
//   brief: cells kept between a feature and the course's own hexes: its
// footprints and trails. Ground nearer fades back to the course's.
#ifndef GT_CFG_FEATURE_CLEARANCE
    #define GT_CFG_FEATURE_CLEARANCE 2
#endif

#if (GT_CFG_FEATURE_CLEARANCE < 0) || (GT_CFG_FEATURE_CLEARANCE > 12)
    #error "GT_CFG_FEATURE_CLEARANCE must be between 0 and 12"
#endif

// 1.1.5
// GT_CFG_FEATURE_PLACE
//   brief: a feature a cell holds (per cell): -1 none, else a
// gt_feature_kind (0 valley .. 16 river).
#ifndef GT_CFG_FEATURE_PLACE
    #define GT_CFG_FEATURE_PLACE -1
#endif

#if (GT_CFG_FEATURE_PLACE < -1) || (GT_CFG_FEATURE_PLACE > 16)
    #error "GT_CFG_FEATURE_PLACE must be between -1 and 16"
#endif


//==============================================================================
// 2.  LINES
//==============================================================================

// 2.1.1
// GT_CFG_FEATURE_VALLEYS .. GT_CFG_FEATURE_CANYON_LENGTH
//   brief: each line's count (-1 auto), width and length in cells, and how
// deep or high; ridge_borders raises a ridge where two areas meet.
// Widths, depths and heights are unchecked reals.
#ifndef GT_CFG_FEATURE_VALLEYS
    #define GT_CFG_FEATURE_VALLEYS -1
#endif
#ifndef GT_CFG_FEATURE_VALLEY_WIDTH
    #define GT_CFG_FEATURE_VALLEY_WIDTH 2.5
#endif
#ifndef GT_CFG_FEATURE_VALLEY_DEPTH
    #define GT_CFG_FEATURE_VALLEY_DEPTH 2.0
#endif
#ifndef GT_CFG_FEATURE_VALLEY_LENGTH
    #define GT_CFG_FEATURE_VALLEY_LENGTH 14
#endif
#ifndef GT_CFG_FEATURE_RIDGES
    #define GT_CFG_FEATURE_RIDGES -1
#endif
#ifndef GT_CFG_FEATURE_RIDGE_WIDTH
    #define GT_CFG_FEATURE_RIDGE_WIDTH 2.0
#endif
#ifndef GT_CFG_FEATURE_RIDGE_HEIGHT
    #define GT_CFG_FEATURE_RIDGE_HEIGHT 2.5
#endif
#ifndef GT_CFG_FEATURE_RIDGE_LENGTH
    #define GT_CFG_FEATURE_RIDGE_LENGTH 14
#endif
#ifndef GT_CFG_FEATURE_RIDGE_BORDERS
    #define GT_CFG_FEATURE_RIDGE_BORDERS 0
#endif
#ifndef GT_CFG_FEATURE_CANYONS
    #define GT_CFG_FEATURE_CANYONS -1
#endif
#ifndef GT_CFG_FEATURE_CANYON_WIDTH
    #define GT_CFG_FEATURE_CANYON_WIDTH 1.4
#endif
#ifndef GT_CFG_FEATURE_CANYON_DEPTH
    #define GT_CFG_FEATURE_CANYON_DEPTH 3.5
#endif
#ifndef GT_CFG_FEATURE_CANYON_LENGTH
    #define GT_CFG_FEATURE_CANYON_LENGTH 16
#endif

#if !GT_INTERNAL_CFG_FEATURE_COUNT_OK(GT_CFG_FEATURE_VALLEYS) || \
    !GT_INTERNAL_CFG_FEATURE_COUNT_OK(GT_CFG_FEATURE_RIDGES)  || \
    !GT_INTERNAL_CFG_FEATURE_COUNT_OK(GT_CFG_FEATURE_CANYONS)
    #error "a GT_CFG_FEATURE_ count must be between -1 and 64"
#endif
#if (GT_CFG_FEATURE_VALLEY_LENGTH < 2) || \
    (GT_CFG_FEATURE_VALLEY_LENGTH > 200) || \
    (GT_CFG_FEATURE_RIDGE_LENGTH < 2)   || \
    (GT_CFG_FEATURE_RIDGE_LENGTH > 200)  || \
    (GT_CFG_FEATURE_CANYON_LENGTH < 2)  || \
    (GT_CFG_FEATURE_CANYON_LENGTH > 200)
    #error "a GT_CFG_FEATURE_ length must be between 2 and 200"
#endif
#if !D_CFG_IS_ON(GT_CFG_FEATURE_RIDGE_BORDERS) && \
    !D_CFG_IS_OFF(GT_CFG_FEATURE_RIDGE_BORDERS)
    #error "GT_CFG_FEATURE_RIDGE_BORDERS must be 0 or 1"
#endif


//==============================================================================
// 3.  RAISED GROUND
//==============================================================================

// 3.1.1
// GT_CFG_FEATURE_MESAS .. GT_CFG_FEATURE_DUNE_SPACING
//   brief: each landform's count (-1 auto), radius in cells and height;
// lava fills a volcano's crater; dunes run dune_spacing cells apart.
// Radii and heights are unchecked reals.
#ifndef GT_CFG_FEATURE_MESAS
    #define GT_CFG_FEATURE_MESAS -1
#endif
#ifndef GT_CFG_FEATURE_MESA_RADIUS
    #define GT_CFG_FEATURE_MESA_RADIUS 3.5
#endif
#ifndef GT_CFG_FEATURE_MESA_HEIGHT
    #define GT_CFG_FEATURE_MESA_HEIGHT 3.5
#endif
#ifndef GT_CFG_FEATURE_BUTTES
    #define GT_CFG_FEATURE_BUTTES -1
#endif
#ifndef GT_CFG_FEATURE_BUTTE_RADIUS
    #define GT_CFG_FEATURE_BUTTE_RADIUS 1.3
#endif
#ifndef GT_CFG_FEATURE_BUTTE_HEIGHT
    #define GT_CFG_FEATURE_BUTTE_HEIGHT 4.5
#endif
#ifndef GT_CFG_FEATURE_PLATEAUS
    #define GT_CFG_FEATURE_PLATEAUS -1
#endif
#ifndef GT_CFG_FEATURE_PLATEAU_RADIUS
    #define GT_CFG_FEATURE_PLATEAU_RADIUS 6.0
#endif
#ifndef GT_CFG_FEATURE_PLATEAU_HEIGHT
    #define GT_CFG_FEATURE_PLATEAU_HEIGHT 2.0
#endif
#ifndef GT_CFG_FEATURE_HILLS
    #define GT_CFG_FEATURE_HILLS -1
#endif
#ifndef GT_CFG_FEATURE_HILL_RADIUS
    #define GT_CFG_FEATURE_HILL_RADIUS 2.8
#endif
#ifndef GT_CFG_FEATURE_HILL_HEIGHT
    #define GT_CFG_FEATURE_HILL_HEIGHT 1.6
#endif
#ifndef GT_CFG_FEATURE_PEAKS
    #define GT_CFG_FEATURE_PEAKS -1
#endif
#ifndef GT_CFG_FEATURE_PEAK_RADIUS
    #define GT_CFG_FEATURE_PEAK_RADIUS 4.0
#endif
#ifndef GT_CFG_FEATURE_PEAK_HEIGHT
    #define GT_CFG_FEATURE_PEAK_HEIGHT 6.5
#endif
#ifndef GT_CFG_FEATURE_VOLCANOES
    #define GT_CFG_FEATURE_VOLCANOES -1
#endif
#ifndef GT_CFG_FEATURE_VOLCANO_RADIUS
    #define GT_CFG_FEATURE_VOLCANO_RADIUS 5.0
#endif
#ifndef GT_CFG_FEATURE_VOLCANO_HEIGHT
    #define GT_CFG_FEATURE_VOLCANO_HEIGHT 7.5
#endif
#ifndef GT_CFG_FEATURE_LAVA
    #define GT_CFG_FEATURE_LAVA 1
#endif
#ifndef GT_CFG_FEATURE_DUNES
    #define GT_CFG_FEATURE_DUNES -1
#endif
#ifndef GT_CFG_FEATURE_DUNE_RADIUS
    #define GT_CFG_FEATURE_DUNE_RADIUS 5.0
#endif
#ifndef GT_CFG_FEATURE_DUNE_HEIGHT
    #define GT_CFG_FEATURE_DUNE_HEIGHT 0.8
#endif
#ifndef GT_CFG_FEATURE_DUNE_SPACING
    #define GT_CFG_FEATURE_DUNE_SPACING 2.6
#endif

#if !GT_INTERNAL_CFG_FEATURE_COUNT_OK(GT_CFG_FEATURE_MESAS)     || \
    !GT_INTERNAL_CFG_FEATURE_COUNT_OK(GT_CFG_FEATURE_BUTTES)    || \
    !GT_INTERNAL_CFG_FEATURE_COUNT_OK(GT_CFG_FEATURE_PLATEAUS)  || \
    !GT_INTERNAL_CFG_FEATURE_COUNT_OK(GT_CFG_FEATURE_HILLS)     || \
    !GT_INTERNAL_CFG_FEATURE_COUNT_OK(GT_CFG_FEATURE_PEAKS)     || \
    !GT_INTERNAL_CFG_FEATURE_COUNT_OK(GT_CFG_FEATURE_VOLCANOES) || \
    !GT_INTERNAL_CFG_FEATURE_COUNT_OK(GT_CFG_FEATURE_DUNES)
    #error "a GT_CFG_FEATURE_ count must be between -1 and 64"
#endif
#if !D_CFG_IS_ON(GT_CFG_FEATURE_LAVA) && !D_CFG_IS_OFF(GT_CFG_FEATURE_LAVA)
    #error "GT_CFG_FEATURE_LAVA must be 0 or 1"
#endif


//==============================================================================
// 4.  HOLLOWS
//==============================================================================

// 4.1.1
// GT_CFG_FEATURE_CRATERS .. GT_CFG_FEATURE_CRATER_LAKES
//   brief: craters' count (-1 auto), radius and depth, and the chance one
// holds a lake. Unchecked reals but the count.
#ifndef GT_CFG_FEATURE_CRATERS
    #define GT_CFG_FEATURE_CRATERS -1
#endif
#ifndef GT_CFG_FEATURE_CRATER_RADIUS
    #define GT_CFG_FEATURE_CRATER_RADIUS 3.2
#endif
#ifndef GT_CFG_FEATURE_CRATER_DEPTH
    #define GT_CFG_FEATURE_CRATER_DEPTH 2.2
#endif
#ifndef GT_CFG_FEATURE_CRATER_LAKES
    #define GT_CFG_FEATURE_CRATER_LAKES 0.35
#endif

#if !GT_INTERNAL_CFG_FEATURE_COUNT_OK(GT_CFG_FEATURE_CRATERS)
    #error "GT_CFG_FEATURE_CRATERS must be between -1 and 64"
#endif


//==============================================================================
// 5.  WATER AND ICE
//==============================================================================

// 5.1.1
// GT_CFG_FEATURE_LAKES .. GT_CFG_FEATURE_ISLAND_RADIUS
//   brief: lakes', ponds' and marshes' counts (-1 auto), radii and depths;
// the share of a marsh standing in water; islands' count and radius (in
// the sea, near the coast). Unchecked reals but the counts.
#ifndef GT_CFG_FEATURE_LAKES
    #define GT_CFG_FEATURE_LAKES -1
#endif
#ifndef GT_CFG_FEATURE_LAKE_RADIUS
    #define GT_CFG_FEATURE_LAKE_RADIUS 3.2
#endif
#ifndef GT_CFG_FEATURE_LAKE_DEPTH
    #define GT_CFG_FEATURE_LAKE_DEPTH 1.4
#endif
#ifndef GT_CFG_FEATURE_PONDS
    #define GT_CFG_FEATURE_PONDS -1
#endif
#ifndef GT_CFG_FEATURE_POND_RADIUS
    #define GT_CFG_FEATURE_POND_RADIUS 1.2
#endif
#ifndef GT_CFG_FEATURE_POND_DEPTH
    #define GT_CFG_FEATURE_POND_DEPTH 0.6
#endif
#ifndef GT_CFG_FEATURE_MARSHES
    #define GT_CFG_FEATURE_MARSHES -1
#endif
#ifndef GT_CFG_FEATURE_MARSH_RADIUS
    #define GT_CFG_FEATURE_MARSH_RADIUS 3.0
#endif
#ifndef GT_CFG_FEATURE_MARSH_WET
    #define GT_CFG_FEATURE_MARSH_WET 0.35
#endif
#ifndef GT_CFG_FEATURE_ISLANDS
    #define GT_CFG_FEATURE_ISLANDS -1
#endif
#ifndef GT_CFG_FEATURE_ISLAND_RADIUS
    #define GT_CFG_FEATURE_ISLAND_RADIUS 1.8
#endif

// 5.1.2
// GT_CFG_FEATURE_GLACIERS .. GT_CFG_FEATURE_MELT
//   brief: glaciers' count (-1 auto), width and length in cells, and
// whether a river leaves a glacier's foot.
#ifndef GT_CFG_FEATURE_GLACIERS
    #define GT_CFG_FEATURE_GLACIERS -1
#endif
#ifndef GT_CFG_FEATURE_GLACIER_WIDTH
    #define GT_CFG_FEATURE_GLACIER_WIDTH 1.6
#endif
#ifndef GT_CFG_FEATURE_GLACIER_LENGTH
    #define GT_CFG_FEATURE_GLACIER_LENGTH 12
#endif
#ifndef GT_CFG_FEATURE_MELT
    #define GT_CFG_FEATURE_MELT 1
#endif

// 5.1.3
// GT_CFG_FEATURE_RIVERS .. GT_CFG_FEATURE_RIVER_LAKES
//   brief: rivers' count (-1 auto), the most cells one runs, how far its
// bed lies below its banks, how much it meanders, the drop that makes a
// waterfall, and whether a river ending in a hollow fills it as a lake.
#ifndef GT_CFG_FEATURE_RIVERS
    #define GT_CFG_FEATURE_RIVERS -1
#endif
#ifndef GT_CFG_FEATURE_RIVER_LENGTH
    #define GT_CFG_FEATURE_RIVER_LENGTH 60
#endif
#ifndef GT_CFG_FEATURE_RIVER_DEPTH
    #define GT_CFG_FEATURE_RIVER_DEPTH 0.35
#endif
#ifndef GT_CFG_FEATURE_MEANDER
    #define GT_CFG_FEATURE_MEANDER 0.35
#endif
#ifndef GT_CFG_FEATURE_FALLS
    #define GT_CFG_FEATURE_FALLS 0.9
#endif
#ifndef GT_CFG_FEATURE_RIVER_LAKES
    #define GT_CFG_FEATURE_RIVER_LAKES 1
#endif

#if !GT_INTERNAL_CFG_FEATURE_COUNT_OK(GT_CFG_FEATURE_LAKES)    || \
    !GT_INTERNAL_CFG_FEATURE_COUNT_OK(GT_CFG_FEATURE_PONDS)    || \
    !GT_INTERNAL_CFG_FEATURE_COUNT_OK(GT_CFG_FEATURE_MARSHES)  || \
    !GT_INTERNAL_CFG_FEATURE_COUNT_OK(GT_CFG_FEATURE_ISLANDS)  || \
    !GT_INTERNAL_CFG_FEATURE_COUNT_OK(GT_CFG_FEATURE_GLACIERS) || \
    !GT_INTERNAL_CFG_FEATURE_COUNT_OK(GT_CFG_FEATURE_RIVERS)
    #error "a GT_CFG_FEATURE_ count must be between -1 and 64"
#endif
#if (GT_CFG_FEATURE_GLACIER_LENGTH < 2) || \
    (GT_CFG_FEATURE_GLACIER_LENGTH > 200)
    #error "GT_CFG_FEATURE_GLACIER_LENGTH must be between 2 and 200"
#endif
#if (GT_CFG_FEATURE_RIVER_LENGTH < 2) || (GT_CFG_FEATURE_RIVER_LENGTH > 2000)
    #error "GT_CFG_FEATURE_RIVER_LENGTH must be between 2 and 2000"
#endif
#if !D_CFG_IS_ON(GT_CFG_FEATURE_MELT) && !D_CFG_IS_OFF(GT_CFG_FEATURE_MELT)
    #error "GT_CFG_FEATURE_MELT must be 0 or 1"
#endif
#if !D_CFG_IS_ON(GT_CFG_FEATURE_RIVER_LAKES) && \
    !D_CFG_IS_OFF(GT_CFG_FEATURE_RIVER_LAKES)
    #error "GT_CFG_FEATURE_RIVER_LAKES must be 0 or 1"
#endif


#endif  // GENTERP_CONFIG_C_WORLD_CFG_FEATURE_H
