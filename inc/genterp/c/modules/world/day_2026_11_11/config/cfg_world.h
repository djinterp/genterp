/*******************************************************************************
* genterp [config]                                                   cfg_world.h
*
*   The world djin's defaults and the graph djin's: which stages run, the
* seed every stage draws from unless it has its own, how large a world may
* grow, and how a template's elements and attributes map to a graph.
*
*   targets:  world/world.h -> the djins `world` and `graph`
*   requires: cfg_genterp.h
*
*
* path:      /inc/genterp/c/modules/world/day_2026_11_11/config/cfg_world.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.11.10
*                                                            revised: 2026.11.10
*******************************************************************************/

#ifndef GENTERP_C_MODULES_WORLD_DAY_2026_11_11_CONFIG_CFG_WORLD_H
#define GENTERP_C_MODULES_WORLD_DAY_2026_11_11_CONFIG_CFG_WORLD_H 1

#include "../names.h"  // the day's names, apart from today's

/*
TABLE OF CONTENTS
=================
1.  WORLD
    -----
    1.  GT_CFG_WORLD_SEED
    2.  GT_CFG_WORLD_STAGES
    3.  GT_CFG_WORLD_CELL_LIMIT
2.  GRAPH
    -----
    1.  GT_CFG_GRAPH_*_TYPES
    2.  GT_CFG_GRAPH_*_ATTR
*/

// genterp
#include "../../../../../config/cfg_genterp.h"  // root


//==============================================================================
// 1.  WORLD
//==============================================================================

// 1.1.1
// GT_CFG_WORLD_SEED
//   brief: the world's seed: every stage whose own seed is "world" draws from
// a stream derived from this one and the stage's name.
#ifndef GT_CFG_WORLD_SEED
    #define GT_CFG_WORLD_SEED 1729
#endif

#if (GT_CFG_WORLD_SEED < 0) || (GT_CFG_WORLD_SEED > 4294967295)
    #error "GT_CFG_WORLD_SEED must be between 0 and 4294967295"
#endif

// 1.1.2
// GT_CFG_WORLD_STAGES
//   brief: the stages that run, as bits: layout 1, terrain 2, water 4,
// biome 8, road 16, decor 32, route 64, cosmos 128. A view that draws no
// land can leave terrain out, one that draws no space the cosmos; the
// default runs them all.
#ifndef GT_CFG_WORLD_STAGES
    #define GT_CFG_WORLD_STAGES 255
#endif

#if (GT_CFG_WORLD_STAGES < 0) || (GT_CFG_WORLD_STAGES > 255)
    #error "GT_CFG_WORLD_STAGES must be bits within 255"
#endif

// 1.1.3
// GT_CFG_WORLD_CELL_LIMIT
//   brief: the most cells a stage may make -- the land's cells, and the
// cosmos's facets, each counted on their own. A generation that would need
// more stops and says so, rather than run out of memory in a browser.
//   It is an unsigned 32-bit count, so 4294967295 in theory; memory decides
// in practice (a cell is 64 bytes, a facet 64 more and its corners). 65536
// is an arbitrary default, with room for any course in this tree.
#ifndef GT_CFG_WORLD_CELL_LIMIT
    #define GT_CFG_WORLD_CELL_LIMIT 65536
#endif

#if (GT_CFG_WORLD_CELL_LIMIT < 1) || (GT_CFG_WORLD_CELL_LIMIT > 4294967295)
    #error "GT_CFG_WORLD_CELL_LIMIT must be an unsigned 32-bit count above 0"
#endif


//==============================================================================
// 2.  GRAPH
//==============================================================================
//   Element types are lists of names, separated by spaces or commas.

// 2.1.1
// GT_CFG_GRAPH_AREA_TYPES / _SITE_TYPES / _GATE_TYPES / _EDGE_TYPES
//   brief: the element types that are areas (a biome's stretch of land),
// sites (a footprint of hexes), gates (a meeting of paths) and edges.
#ifndef GT_CFG_GRAPH_AREA_TYPES
    #define GT_CFG_GRAPH_AREA_TYPES "region"
#endif
#ifndef GT_CFG_GRAPH_SITE_TYPES
    #define GT_CFG_GRAPH_SITE_TYPES "unit"
#endif
#ifndef GT_CFG_GRAPH_GATE_TYPES
    #define GT_CFG_GRAPH_GATE_TYPES "gate"
#endif
#ifndef GT_CFG_GRAPH_EDGE_TYPES
    #define GT_CFG_GRAPH_EDGE_TYPES "edge"
#endif

// 2.2.1
// GT_CFG_GRAPH_NAME_ATTR / _TITLE_ATTR / _FROM_ATTR / _TO_ATTR
//   brief: the attributes that name a vertex, title it, and give an edge
// its ends.
#ifndef GT_CFG_GRAPH_NAME_ATTR
    #define GT_CFG_GRAPH_NAME_ATTR "name"
#endif
#ifndef GT_CFG_GRAPH_TITLE_ATTR
    #define GT_CFG_GRAPH_TITLE_ATTR "title"
#endif
#ifndef GT_CFG_GRAPH_FROM_ATTR
    #define GT_CFG_GRAPH_FROM_ATTR "from"
#endif
#ifndef GT_CFG_GRAPH_TO_ATTR
    #define GT_CFG_GRAPH_TO_ATTR "to"
#endif

// 2.2.2
// GT_CFG_GRAPH_TIER_ATTR / _ROUGHNESS_ATTR / _WEIGHT_ATTR / _NEED_ATTR
//   brief: the weights a world is shaped by -- a vertex's tier (how high it
// stands), its roughness (how rugged its ground), an edge's weight -- and the
// attribute that says a vertex needs fewer than all of its ways in.
#ifndef GT_CFG_GRAPH_TIER_ATTR
    #define GT_CFG_GRAPH_TIER_ATTR "tier"
#endif
#ifndef GT_CFG_GRAPH_ROUGHNESS_ATTR
    #define GT_CFG_GRAPH_ROUGHNESS_ATTR "difficulty"
#endif
#ifndef GT_CFG_GRAPH_WEIGHT_ATTR
    #define GT_CFG_GRAPH_WEIGHT_ATTR "weight"
#endif
#ifndef GT_CFG_GRAPH_NEED_ATTR
    #define GT_CFG_GRAPH_NEED_ATTR "need"
#endif


#endif  // GENTERP_C_MODULES_WORLD_DAY_2026_11_11_CONFIG_CFG_WORLD_H
