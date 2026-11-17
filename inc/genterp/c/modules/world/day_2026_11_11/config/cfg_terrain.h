/*******************************************************************************
* genterp [config]                                                 cfg_terrain.h
*
*   The terrain djin's defaults: the fields land is shaped from, the noise
* that roughens it, the plateaus sites stand on, the range beyond the last
* rank, and which biome each stretch of land is.
*
*   HOW THE LAND READS. Height follows mastery: a place's tier and its depth
* within its region give it a mastery between 0 (the first place) and 1 (the
* last), and the base height is base + rise * mastery^curve. Relief follows
* difficulty: noise of amplitude (relief_base + difficulty *
* relief_difficulty) * the biome's roughness * relief. Both are blended
* between places over `sigma` cells.
*
*   targets:  world/terrain.h -> the djin `terrain`
*   requires: cfg_genterp.h
*
*
* path:      /inc/genterp/c/modules/world/day_2026_11_11/config/cfg_terrain.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.11.10
*                                                            revised: 2026.11.10
*******************************************************************************/

#ifndef GENTERP_C_MODULES_WORLD_DAY_2026_11_11_CONFIG_CFG_TERRAIN_H
#define GENTERP_C_MODULES_WORLD_DAY_2026_11_11_CONFIG_CFG_TERRAIN_H 1

#include "../names.h"  // the day's names, apart from today's

/*
TABLE OF CONTENTS
=================
1.  FIELDS
    ------
    1.  GT_CFG_TERRAIN_SEED
    2.  GT_CFG_TERRAIN_SIGMA .. GT_CFG_TERRAIN_STEP
2.  RELIEF
    ------
    1.  GT_CFG_TERRAIN_FREQUENCY .. GT_CFG_TERRAIN_RIDGE_FREQUENCY
3.  PLACES
    ------
    1.  GT_CFG_TERRAIN_PLATEAU_BLEND .. GT_CFG_TERRAIN_TIER
4.  BIOMES
    ------
    1.  GT_CFG_TERRAIN_BIOME .. GT_CFG_TERRAIN_SNOW_JITTER
*/

// genterp
#include "../../../../../config/cfg_genterp.h"  // root


//==============================================================================
// 1.  FIELDS
//==============================================================================

// 1.1.1
// GT_CFG_TERRAIN_SEED
//   brief: the terrain's own seed; -1 draws from the world's.
#ifndef GT_CFG_TERRAIN_SEED
    #define GT_CFG_TERRAIN_SEED -1
#endif

// 1.1.2
// GT_CFG_TERRAIN_SIGMA
//   brief: how far, in cells, a place's weights reach when they are blended
// into the fields: larger is gentler land between places.
#ifndef GT_CFG_TERRAIN_SIGMA
    #define GT_CFG_TERRAIN_SIGMA 6.0
#endif

// 1.1.3
// GT_CFG_TERRAIN_BASE / _RISE / _CURVE / _TIER_SPAN
//   brief: the height of mastery 0; what mastery 1 adds; how steeply height
// grows with mastery (1 straight, above 1 late, below 1 early); and how much
// of a tier a region's own depth spans.
#ifndef GT_CFG_TERRAIN_BASE
    #define GT_CFG_TERRAIN_BASE 0.6
#endif
#ifndef GT_CFG_TERRAIN_RISE
    #define GT_CFG_TERRAIN_RISE 8.5
#endif
#ifndef GT_CFG_TERRAIN_CURVE
    #define GT_CFG_TERRAIN_CURVE 1.45
#endif
#ifndef GT_CFG_TERRAIN_TIER_SPAN
    #define GT_CFG_TERRAIN_TIER_SPAN 0.85
#endif

// 1.1.4
// GT_CFG_TERRAIN_STEP
//   brief: terraces: heights are rounded to multiples of this; 0 is smooth.
#ifndef GT_CFG_TERRAIN_STEP
    #define GT_CFG_TERRAIN_STEP 0.25
#endif


//==============================================================================
// 2.  RELIEF
//==============================================================================

// 2.1.1
// GT_CFG_TERRAIN_FREQUENCY / _OCTAVES / _LACUNARITY / _GAIN
//   brief: the relief noise: its scale (per world unit), how many octaves,
// each how much finer and how much fainter than the last.
#ifndef GT_CFG_TERRAIN_FREQUENCY
    #define GT_CFG_TERRAIN_FREQUENCY 0.11
#endif
#ifndef GT_CFG_TERRAIN_OCTAVES
    #define GT_CFG_TERRAIN_OCTAVES 4
#endif

#if (GT_CFG_TERRAIN_OCTAVES < 1) || (GT_CFG_TERRAIN_OCTAVES > 8)
    #error "GT_CFG_TERRAIN_OCTAVES must be between 1 and 8"
#endif

#ifndef GT_CFG_TERRAIN_LACUNARITY
    #define GT_CFG_TERRAIN_LACUNARITY 2.03
#endif
#ifndef GT_CFG_TERRAIN_GAIN
    #define GT_CFG_TERRAIN_GAIN 0.5
#endif

// 2.1.2
// GT_CFG_TERRAIN_RELIEF / _RELIEF_BASE / _RELIEF_DIFFICULTY
//   brief: relief's overall multiplier (per instance), the amplitude every
// place has, and the amplitude difficulty adds.
#ifndef GT_CFG_TERRAIN_RELIEF
    #define GT_CFG_TERRAIN_RELIEF 1.0
#endif
#ifndef GT_CFG_TERRAIN_RELIEF_BASE
    #define GT_CFG_TERRAIN_RELIEF_BASE 0.25
#endif
#ifndef GT_CFG_TERRAIN_RELIEF_DIFFICULTY
    #define GT_CFG_TERRAIN_RELIEF_DIFFICULTY 1.35
#endif

// 2.1.3
// GT_CFG_TERRAIN_RIDGE / _RIDGE_FREQUENCY
//   brief: ridged noise where a biome asks for it (its `ridge`): its
// amplitude and scale.
#ifndef GT_CFG_TERRAIN_RIDGE
    #define GT_CFG_TERRAIN_RIDGE 2.2
#endif
#ifndef GT_CFG_TERRAIN_RIDGE_FREQUENCY
    #define GT_CFG_TERRAIN_RIDGE_FREQUENCY 0.055
#endif


//==============================================================================
// 3.  PLACES
//==============================================================================

// 3.1.1
// GT_CFG_TERRAIN_PLATEAU_BLEND / _PLATEAU_KEEP
//   brief: the cells over which a plateau's flat top blends into the land,
// and how much of the land's own relief a plateau keeps at its height.
#ifndef GT_CFG_TERRAIN_PLATEAU_BLEND
    #define GT_CFG_TERRAIN_PLATEAU_BLEND 3.2
#endif
#ifndef GT_CFG_TERRAIN_PLATEAU_KEEP
    #define GT_CFG_TERRAIN_PLATEAU_KEEP 0.45
#endif

// 3.1.2
// GT_CFG_TERRAIN_SUMMIT_RISE / _SUMMIT_REACH
//   brief: the range beyond the last rank: how much it climbs per cell, and
// how many cells it reaches.
#ifndef GT_CFG_TERRAIN_SUMMIT_RISE
    #define GT_CFG_TERRAIN_SUMMIT_RISE 0.85
#endif
#ifndef GT_CFG_TERRAIN_SUMMIT_REACH
    #define GT_CFG_TERRAIN_SUMMIT_REACH 13.0
#endif

// 3.1.3
// GT_CFG_TERRAIN_LIFT
//   brief: height added (per instance): a site's plateau, a cell.
#ifndef GT_CFG_TERRAIN_LIFT
    #define GT_CFG_TERRAIN_LIFT 0.0
#endif

// 3.1.4
// GT_CFG_TERRAIN_DIFFICULTY
//   brief: a place's difficulty where the template gives none; a binding
// (per instance) overrides the template's.
#ifndef GT_CFG_TERRAIN_DIFFICULTY
    #define GT_CFG_TERRAIN_DIFFICULTY 0.3
#endif

// 3.1.5
// GT_CFG_TERRAIN_TIER
//   brief: an area's tier; -1 ("template") takes the template's, or the
// order of first appearance where it gives none.
#ifndef GT_CFG_TERRAIN_TIER
    #define GT_CFG_TERRAIN_TIER -1
#endif

#if (GT_CFG_TERRAIN_TIER < -1) || (GT_CFG_TERRAIN_TIER > 64)
    #error "GT_CFG_TERRAIN_TIER must be between -1 and 64"
#endif


//==============================================================================
// 4.  BIOMES
//==============================================================================

// 4.1.1
// GT_CFG_TERRAIN_BIOME
//   brief: a stretch of land's biome (per instance); -1 ("auto") takes the
// ladder's by tier.
#ifndef GT_CFG_TERRAIN_BIOME
    #define GT_CFG_TERRAIN_BIOME -1
#endif

// 4.1.2
// GT_CFG_TERRAIN_LADDER
//   brief: the biome of each tier, from tier 0 up; '|' gives alternatives
// that the regions of one tier take in turn.
#ifndef GT_CFG_TERRAIN_LADDER
    #define GT_CFG_TERRAIN_LADDER "plains forest|desert foothills alpine"
#endif

// 4.1.3
// GT_CFG_TERRAIN_WARP / _WARP_FREQUENCY
//   brief: how far, in world units, biome borders wander, and how finely.
#ifndef GT_CFG_TERRAIN_WARP
    #define GT_CFG_TERRAIN_WARP 5.5
#endif
#ifndef GT_CFG_TERRAIN_WARP_FREQUENCY
    #define GT_CFG_TERRAIN_WARP_FREQUENCY 0.08
#endif

// 4.1.4
// GT_CFG_TERRAIN_CLIFF / _SNOW / _SNOW_JITTER
//   brief: the drop to a neighbour above which ground shows as cliff; a
// height added to every biome's snow line; and how much the line wanders.
#ifndef GT_CFG_TERRAIN_CLIFF
    #define GT_CFG_TERRAIN_CLIFF 1.0
#endif
#ifndef GT_CFG_TERRAIN_SNOW
    #define GT_CFG_TERRAIN_SNOW 0.0
#endif
#ifndef GT_CFG_TERRAIN_SNOW_JITTER
    #define GT_CFG_TERRAIN_SNOW_JITTER 1.6
#endif


#endif  // GENTERP_C_MODULES_WORLD_DAY_2026_11_11_CONFIG_CFG_TERRAIN_H
