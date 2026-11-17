/*******************************************************************************
* genterp [config]                                                    cfg_road.h
*
*   The road, decor and route djins' defaults: paths between places over the
* land, the props that grow on it, and the schematic lines a map draws
* instead of land.
*
*   targets:  world/road.h -> the djins `road`, `decor` and `route`
*   requires: cfg_genterp.h
*
*
* path:      /inc/genterp/c/modules/world/day_2026_11_11/config/cfg_road.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.11.10
*                                                            revised: 2026.11.10
*******************************************************************************/

#ifndef GENTERP_C_MODULES_WORLD_DAY_2026_11_11_CONFIG_CFG_ROAD_H
#define GENTERP_C_MODULES_WORLD_DAY_2026_11_11_CONFIG_CFG_ROAD_H 1

#include "../names.h"  // the day's names, apart from today's

/*
TABLE OF CONTENTS
=================
1.  ROADS
    -----
    1.  GT_CFG_ROAD_KIND .. GT_CFG_ROAD_LIFT
2.  DECOR
    -----
    1.  GT_CFG_DECOR_SEED .. GT_CFG_DECOR_CLEAR_ROADS
3.  ROUTES
    ------
    1.  GT_CFG_ROUTE_GRID .. GT_CFG_ROUTE_SPREAD
*/

// genterp
#include "../../../../../config/cfg_genterp.h"  // root


//==============================================================================
// 1.  ROADS
//==============================================================================

// 1.1.1
// GT_CFG_ROAD_KIND
//   brief: how a road finds its way (per edge): 0 path (the cheapest over
// the land, by A*), 1 straight, 2 none.
#ifndef GT_CFG_ROAD_KIND
    #define GT_CFG_ROAD_KIND 0
#endif

#if (GT_CFG_ROAD_KIND < 0) || (GT_CFG_ROAD_KIND > 2)
    #error "GT_CFG_ROAD_KIND must be 0, 1 or 2"
#endif

// 1.1.2
// GT_CFG_ROAD_ALTERNATIVES
//   brief: 1 lays a road for an edge that is one way of several too; 0 lays
// the required ones only.
#ifndef GT_CFG_ROAD_ALTERNATIVES
    #define GT_CFG_ROAD_ALTERNATIVES 1
#endif

#if !D_CFG_IS_ON(GT_CFG_ROAD_ALTERNATIVES) && \
    !D_CFG_IS_OFF(GT_CFG_ROAD_ALTERNATIVES)
    #error "GT_CFG_ROAD_ALTERNATIVES must be 0 or 1"
#endif

// 1.1.3
// GT_CFG_ROAD_SLOPE_COST / _WATER_COST / _SITE_COST / _REUSE / _HEURISTIC
//   brief: what a path pays: per unit of height climbed, per cell of water,
// per cell of another place's footprint; the share it pays on a road
// already laid; and how strongly the search heads for its goal.
#ifndef GT_CFG_ROAD_SLOPE_COST
    #define GT_CFG_ROAD_SLOPE_COST 2.6
#endif
#ifndef GT_CFG_ROAD_WATER_COST
    #define GT_CFG_ROAD_WATER_COST 14.0
#endif
#ifndef GT_CFG_ROAD_SITE_COST
    #define GT_CFG_ROAD_SITE_COST 80.0
#endif
#ifndef GT_CFG_ROAD_REUSE
    #define GT_CFG_ROAD_REUSE 0.5
#endif
#ifndef GT_CFG_ROAD_HEURISTIC
    #define GT_CFG_ROAD_HEURISTIC 0.9
#endif

// 1.1.4
// GT_CFG_ROAD_LIFT
//   brief: how far above the ground a road's points sit.
#ifndef GT_CFG_ROAD_LIFT
    #define GT_CFG_ROAD_LIFT 0.07
#endif


//==============================================================================
// 2.  DECOR
//==============================================================================

// 2.1.1
// GT_CFG_DECOR_SEED
//   brief: the props' own seed; -1 draws from the world's.
#ifndef GT_CFG_DECOR_SEED
    #define GT_CFG_DECOR_SEED -1
#endif

// 2.1.2
// GT_CFG_DECOR_DENSITY
//   brief: a multiplier on every biome's densities (per instance).
#ifndef GT_CFG_DECOR_DENSITY
    #define GT_CFG_DECOR_DENSITY 1.0
#endif

// 2.1.3
// GT_CFG_DECOR_TREELINE
//   brief: the height above which trees and bushes thin out.
#ifndef GT_CFG_DECOR_TREELINE
    #define GT_CFG_DECOR_TREELINE 12.0
#endif

// 2.1.4
// GT_CFG_DECOR_SCALE_MIN / _SCALE_MAX / _SPREAD
//   brief: a prop's least and greatest size, and how far from its cell's
// center it may stand, as a share of the cell.
#ifndef GT_CFG_DECOR_SCALE_MIN
    #define GT_CFG_DECOR_SCALE_MIN 0.7
#endif
#ifndef GT_CFG_DECOR_SCALE_MAX
    #define GT_CFG_DECOR_SCALE_MAX 1.3
#endif
#ifndef GT_CFG_DECOR_SPREAD
    #define GT_CFG_DECOR_SPREAD 0.55
#endif

// 2.1.5
// GT_CFG_DECOR_ROCK_DIFFICULTY / _ROCK_STEEP / _CLUSTER
//   brief: rocks added by difficulty and on steep ground; and the chance a
// tree in thick woods has company.
#ifndef GT_CFG_DECOR_ROCK_DIFFICULTY
    #define GT_CFG_DECOR_ROCK_DIFFICULTY 0.22
#endif
#ifndef GT_CFG_DECOR_ROCK_STEEP
    #define GT_CFG_DECOR_ROCK_STEEP 0.22
#endif
#ifndef GT_CFG_DECOR_CLUSTER
    #define GT_CFG_DECOR_CLUSTER 0.6
#endif

// 2.1.6
// GT_CFG_DECOR_CLEAR_ROADS
//   brief: 1 keeps roads clear of props.
#ifndef GT_CFG_DECOR_CLEAR_ROADS
    #define GT_CFG_DECOR_CLEAR_ROADS 1
#endif

#if !D_CFG_IS_ON(GT_CFG_DECOR_CLEAR_ROADS) && \
    !D_CFG_IS_OFF(GT_CFG_DECOR_CLEAR_ROADS)
    #error "GT_CFG_DECOR_CLEAR_ROADS must be 0 or 1"
#endif


//==============================================================================
// 3.  ROUTES
//==============================================================================

// 3.1.1
// GT_CFG_ROUTE_GRID
//   brief: the spacing, in cells, that a schematic map's stations snap to.
#ifndef GT_CFG_ROUTE_GRID
    #define GT_CFG_ROUTE_GRID 3.0
#endif

// 3.1.2
// GT_CFG_ROUTE_ANGLES
//   brief: the angles a line may take: 0 octilinear (every 45 degrees), 1
// orthogonal (every 90), 2 free.
#ifndef GT_CFG_ROUTE_ANGLES
    #define GT_CFG_ROUTE_ANGLES 0
#endif

#if (GT_CFG_ROUTE_ANGLES < 0) || (GT_CFG_ROUTE_ANGLES > 2)
    #error "GT_CFG_ROUTE_ANGLES must be 0, 1 or 2"
#endif

// 3.1.3
// GT_CFG_ROUTE_BEND
//   brief: where a line turns: 0 early (the diagonal first), 1 late.
#ifndef GT_CFG_ROUTE_BEND
    #define GT_CFG_ROUTE_BEND 0
#endif

#if (GT_CFG_ROUTE_BEND < 0) || (GT_CFG_ROUTE_BEND > 1)
    #error "GT_CFG_ROUTE_BEND must be 0 or 1"
#endif

// 3.1.4
// GT_CFG_ROUTE_SPREAD
//   brief: how far apart, in cells, lines that share a stretch are drawn.
#ifndef GT_CFG_ROUTE_SPREAD
    #define GT_CFG_ROUTE_SPREAD 0.35
#endif


#endif  // GENTERP_C_MODULES_WORLD_DAY_2026_11_11_CONFIG_CFG_ROAD_H
