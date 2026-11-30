/*******************************************************************************
* genterp [c]                                                            djins.c
*
*   genterp's schema: the twelve djins every stage of generation reads, row by
* row. Each row's default is a GT_CFG_* knob (config/c/world/cfg_*.h), so a
* build sets it and a binding overrides it; each row's meta says how a form
* files and shows it, a real's range, and whether it reads per instance.
*   The tables are in the order of their row enums (world.h); a check below
* each table stops the build if the two disagree.
*
*
* path:      /src/genterp/c/world/djins.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.11.10
*                                                            revised: 2026.11.12
*******************************************************************************/

#include "../../../../inc/genterp/c/world/world.h"  // corresponding header

// std
#include <stdio.h>   // snprintf
#include <stdlib.h>  // calloc, free
#include <string.h>  // strlen, memcpy
// djinterp
#include <djinterp/c/option/option_env.h>  // D_OPTION_ENV_* rows
// genterp
#include "../../../../inc/genterp/c/djin/djin.h"                   // gt_djin
#include "../../../../inc/genterp/config/c/world/cfg_biome.h"      // knobs
#include "../../../../inc/genterp/config/c/world/cfg_cosmos.h"     // knobs
#include "../../../../inc/genterp/config/c/world/cfg_feature.h"    // knobs
#include "../../../../inc/genterp/config/c/world/cfg_layout.h"     // knobs
#include "../../../../inc/genterp/config/c/world/cfg_path.h"       // knobs
#include "../../../../inc/genterp/config/c/world/cfg_road.h"       // knobs
#include "../../../../inc/genterp/config/c/world/cfg_terrain.h"    // knobs
#include "../../../../inc/genterp/config/c/world/cfg_water.h"      // knobs
#include "../../../../inc/genterp/config/c/world/cfg_world.h"      // knobs


//==============================================================================
// 1.  SHARED NAMES
//==============================================================================

// a row of a choice with values ruled but not built
#define GT_INTERNAL_CHOICE_UNBUILT(name, names, unbuilt, unbuilt_count, knob,  \
                                   help)                                       \
    D_OPTION_ENV_ROW(D_OPTION_ENV_KIND_CHOICE, name, names,                    \
                     sizeof(names) / sizeof((names)[0]), unbuilt,              \
                     unbuilt_count, NULL, knob, INT64_MIN, INT64_MAX, 0.0,     \
                     NULL, #knob, help)

// a table's size must be its enum's: else a row and its id disagree
#define GT_INTERNAL_ROWS_CHECK(table, count)                                   \
    typedef char gt_internal_check_##table[                                    \
        ((sizeof(table) / sizeof((table)[0])) == (count)) ? 1 : -1]

static const struct dj_option_env_name GT_SEED_NAMES[] =
{
    { "world", -1 }
};

static const struct dj_option_env_name GT_AUTO_NAMES[] =
{
    { "auto", -1 }
};

static const struct dj_option_env_name GT_TIER_NAMES[] =
{
    { "template", -1 }
};

static const char* const GT_BIOME_NAMES[GT_BIOMES] =
{
    "plains", "forest", "desert", "foothills", "alpine", "tundra", "swamp",
    "savanna", "mesa", "volcanic"
};

static const int32_t GT_BIOME_BUILT[GT_BIOMES] =
{
    D_CFG_NORM(GT_CFG_BIOME_PLAINS),   D_CFG_NORM(GT_CFG_BIOME_FOREST),
    D_CFG_NORM(GT_CFG_BIOME_DESERT),   D_CFG_NORM(GT_CFG_BIOME_FOOTHILLS),
    D_CFG_NORM(GT_CFG_BIOME_ALPINE),   D_CFG_NORM(GT_CFG_BIOME_TUNDRA),
    D_CFG_NORM(GT_CFG_BIOME_SWAMP),    D_CFG_NORM(GT_CFG_BIOME_SAVANNA),
    D_CFG_NORM(GT_CFG_BIOME_MESA),     D_CFG_NORM(GT_CFG_BIOME_VOLCANIC)
};

// the biomes a stretch of land may be: "auto", then every built one
static const struct dj_option_env_name GT_BIOME_CHOICES[] =
{
    { "auto", -1 },
#if D_CFG_IS_ON(GT_CFG_BIOME_PLAINS)
    { "plains", GT_BIOME_PLAINS },
#endif
#if D_CFG_IS_ON(GT_CFG_BIOME_FOREST)
    { "forest", GT_BIOME_FOREST },
#endif
#if D_CFG_IS_ON(GT_CFG_BIOME_DESERT)
    { "desert", GT_BIOME_DESERT },
#endif
#if D_CFG_IS_ON(GT_CFG_BIOME_FOOTHILLS)
    { "foothills", GT_BIOME_FOOTHILLS },
#endif
#if D_CFG_IS_ON(GT_CFG_BIOME_ALPINE)
    { "alpine", GT_BIOME_ALPINE },
#endif
#if D_CFG_IS_ON(GT_CFG_BIOME_TUNDRA)
    { "tundra", GT_BIOME_TUNDRA },
#endif
#if D_CFG_IS_ON(GT_CFG_BIOME_SWAMP)
    { "swamp", GT_BIOME_SWAMP },
#endif
#if D_CFG_IS_ON(GT_CFG_BIOME_SAVANNA)
    { "savanna", GT_BIOME_SAVANNA },
#endif
#if D_CFG_IS_ON(GT_CFG_BIOME_MESA)
    { "mesa", GT_BIOME_MESA },
#endif
#if D_CFG_IS_ON(GT_CFG_BIOME_VOLCANIC)
    { "volcanic", GT_BIOME_VOLCANIC },
#endif
};

// the ruled ones a build left out; the last entry is a guard, not counted,
// since C has no empty array
static const struct dj_option_env_name GT_BIOME_UNBUILT[] =
{
#if D_CFG_IS_OFF(GT_CFG_BIOME_PLAINS)
    { "plains", GT_BIOME_PLAINS },
#endif
#if D_CFG_IS_OFF(GT_CFG_BIOME_FOREST)
    { "forest", GT_BIOME_FOREST },
#endif
#if D_CFG_IS_OFF(GT_CFG_BIOME_DESERT)
    { "desert", GT_BIOME_DESERT },
#endif
#if D_CFG_IS_OFF(GT_CFG_BIOME_FOOTHILLS)
    { "foothills", GT_BIOME_FOOTHILLS },
#endif
#if D_CFG_IS_OFF(GT_CFG_BIOME_ALPINE)
    { "alpine", GT_BIOME_ALPINE },
#endif
#if D_CFG_IS_OFF(GT_CFG_BIOME_TUNDRA)
    { "tundra", GT_BIOME_TUNDRA },
#endif
#if D_CFG_IS_OFF(GT_CFG_BIOME_SWAMP)
    { "swamp", GT_BIOME_SWAMP },
#endif
#if D_CFG_IS_OFF(GT_CFG_BIOME_SAVANNA)
    { "savanna", GT_BIOME_SAVANNA },
#endif
#if D_CFG_IS_OFF(GT_CFG_BIOME_MESA)
    { "mesa", GT_BIOME_MESA },
#endif
#if D_CFG_IS_OFF(GT_CFG_BIOME_VOLCANIC)
    { "volcanic", GT_BIOME_VOLCANIC },
#endif
    { "", -2 }
};

#define GT_INTERNAL_BIOME_UNBUILT_COUNT                                        \
    ((uint32_t)(sizeof(GT_BIOME_UNBUILT) / sizeof(GT_BIOME_UNBUILT[0])) - 1u)


//==============================================================================
// 2.  WORLD AND GRAPH
//==============================================================================

static const struct dj_option_env_name GT_STAGE_NAMES[] =
{
    { "layout",  GT_STAGE_LAYOUT_BIT  }, { "terrain", GT_STAGE_TERRAIN_BIT },
    { "water",   GT_STAGE_WATER_BIT   }, { "biome",   GT_STAGE_BIOME_BIT   },
    { "road",    GT_STAGE_ROAD_BIT    }, { "decor",   GT_STAGE_DECOR_BIT   },
    { "route",   GT_STAGE_ROUTE_BIT   }, { "cosmos",  GT_STAGE_COSMOS_BIT  },
    { "feature", GT_STAGE_FEATURE_BIT }, { "all",     511                  }
};

static const struct gt_djin_row GT_WORLD_TABLE[] =
{
    { D_OPTION_ENV_INT_RANGE_KNOB("seed", GT_CFG_WORLD_SEED, 0, 4294967295LL,
          "the seed every stage draws from, unless it has its own"),
      GT_META("World", GT_HINT_SEED) },
    { D_OPTION_ENV_FLAGS_KNOB("stages", GT_STAGE_NAMES, GT_CFG_WORLD_STAGES,
          "the stages that run; +name and -name edit the set"),
      GT_META("World", GT_HINT_NONE) },
    { D_OPTION_ENV_INT_RANGE_KNOB("cell_limit", GT_CFG_WORLD_CELL_LIMIT, 1,
          4294967295LL, "the most cells a stage may make: an unsigned "
          "32-bit count; memory decides in practice"),
      GT_META_FIXED("World", GT_HINT_NONE) }
};
GT_INTERNAL_ROWS_CHECK(GT_WORLD_TABLE, GT_WORLD_ROWS);

static const struct gt_djin_row GT_GRAPH_TABLE[] =
{
    { D_OPTION_ENV_TEXT_KNOB("area_types", GT_CFG_GRAPH_AREA_TYPES,
          "element types that are areas: a biome's stretch of land"),
      GT_META("Element types", GT_HINT_LIST) },
    { D_OPTION_ENV_TEXT_KNOB("site_types", GT_CFG_GRAPH_SITE_TYPES,
          "element types that are sites: a footprint of hexes"),
      GT_META("Element types", GT_HINT_LIST) },
    { D_OPTION_ENV_TEXT_KNOB("gate_types", GT_CFG_GRAPH_GATE_TYPES,
          "element types that are gates: where paths meet"),
      GT_META("Element types", GT_HINT_LIST) },
    { D_OPTION_ENV_TEXT_KNOB("edge_types", GT_CFG_GRAPH_EDGE_TYPES,
          "element types that are edges, from= to="),
      GT_META("Element types", GT_HINT_LIST) },
    { D_OPTION_ENV_TEXT_KNOB("name_attr", GT_CFG_GRAPH_NAME_ATTR,
          "the attribute that names a vertex"),
      GT_META("Attributes", GT_HINT_NONE) },
    { D_OPTION_ENV_TEXT_KNOB("title_attr", GT_CFG_GRAPH_TITLE_ATTR,
          "the attribute that titles a vertex"),
      GT_META("Attributes", GT_HINT_NONE) },
    { D_OPTION_ENV_TEXT_KNOB("from_attr", GT_CFG_GRAPH_FROM_ATTR,
          "the attribute that names an edge's start"),
      GT_META("Attributes", GT_HINT_NONE) },
    { D_OPTION_ENV_TEXT_KNOB("to_attr", GT_CFG_GRAPH_TO_ATTR,
          "the attribute that names an edge's end"),
      GT_META("Attributes", GT_HINT_NONE) },
    { D_OPTION_ENV_TEXT_KNOB("tier_attr", GT_CFG_GRAPH_TIER_ATTR,
          "the weight that says how high an area stands"),
      GT_META("Weights", GT_HINT_NONE) },
    { D_OPTION_ENV_TEXT_KNOB("roughness_attr", GT_CFG_GRAPH_ROUGHNESS_ATTR,
          "the weight that says how rugged a place's ground is"),
      GT_META("Weights", GT_HINT_NONE) },
    { D_OPTION_ENV_TEXT_KNOB("weight_attr", GT_CFG_GRAPH_WEIGHT_ATTR,
          "an edge's weight"),
      GT_META("Weights", GT_HINT_NONE) },
    { D_OPTION_ENV_TEXT_KNOB("need_attr", GT_CFG_GRAPH_NEED_ATTR,
          "says a vertex needs fewer than all its ways in: they become "
          "alternatives"),
      GT_META("Weights", GT_HINT_NONE) }
};
GT_INTERNAL_ROWS_CHECK(GT_GRAPH_TABLE, GT_GRAPH_ROWS);


//==============================================================================
// 3.  LAYOUT
//==============================================================================

static const struct dj_option_env_name GT_LAYOUT_KINDS[] =
{
    { "layered", GT_LAYOUT_LAYERED }, { "radial", GT_LAYOUT_RADIAL },
    { "spiral", GT_LAYOUT_SPIRAL }, { "grid", GT_LAYOUT_GRID },
    { "trail", GT_LAYOUT_TRAIL }
};

static const struct dj_option_env_name GT_LAYOUT_UNBUILT[] =
{
    { "force", 4 }
};

static const struct dj_option_env_name GT_DIRECTIONS[] =
{
    { "north", 0 }, { "east", 1 }, { "south", 2 }, { "west", 3 }
};

static const struct gt_djin_row GT_LAYOUT_TABLE[] =
{
    { GT_INTERNAL_CHOICE_UNBUILT("kind", GT_LAYOUT_KINDS, GT_LAYOUT_UNBUILT,
          1u, GT_CFG_LAYOUT_KIND,
          "layered: ranks in rows, regions side by side; radial: ranks as "
          "rings; spiral: one winding road; grid: straight rows; trail: "
          "every place on trails of hexes, each beside the next (see path)"),
      GT_META("Arrangement", GT_HINT_NONE) },
    { D_OPTION_ENV_INT_RANGE_KNOB_NAMED("seed", GT_CFG_LAYOUT_SEED, 0,
          4294967295LL, GT_SEED_NAMES,
          "the layout's own seed, or world"),
      GT_META("Arrangement", GT_HINT_SEED) },
    { D_OPTION_ENV_CHOICE_KNOB("direction", GT_DIRECTIONS,
          GT_CFG_LAYOUT_DIRECTION, "the way the course runs across the map"),
      GT_META("Arrangement", GT_HINT_NONE) },
    { GT_OPTION_ENV_REAL_KNOB("depth_step", GT_CFG_LAYOUT_DEPTH_STEP,
          "cells from one rank of prerequisites to the next"),
      GT_META_REAL("Spacing", 1.0, 40.0, 0.1, GT_HINT_NONE) },
    { GT_OPTION_ENV_REAL_KNOB("lateral_step", GT_CFG_LAYOUT_LATERAL_STEP,
          "cells between places of one region and one rank"),
      GT_META_REAL("Spacing", 1.0, 40.0, 0.1, GT_HINT_NONE) },
    { GT_OPTION_ENV_REAL_KNOB("area_gap", GT_CFG_LAYOUT_AREA_GAP,
          "cells between regions that share a tier"),
      GT_META_REAL("Spacing", 0.0, 120.0, 0.5, GT_HINT_NONE) },
    { D_OPTION_ENV_INT_RANGE_KNOB("site_gap", GT_CFG_LAYOUT_SITE_GAP, 0, 12,
          "empty cells kept between two footprints"),
      GT_META("Spacing", GT_HINT_NONE) },
    { GT_OPTION_ENV_REAL_KNOB("wander", GT_CFG_LAYOUT_WANDER,
          "how far the course sways sideways, in cells"),
      GT_META_REAL("Character", 0.0, 20.0, 0.1, GT_HINT_NONE) },
    { GT_OPTION_ENV_REAL_KNOB("wander_rate", GT_CFG_LAYOUT_WANDER_RATE,
          "how quickly the sway changes from rank to rank"),
      GT_META_REAL("Character", 0.0, 10.0, 0.05, GT_HINT_NONE) },
    { GT_OPTION_ENV_REAL_KNOB("jitter", GT_CFG_LAYOUT_JITTER,
          "how far each place is nudged at random, in cells"),
      GT_META_REAL("Character", 0.0, 10.0, 0.1, GT_HINT_NONE) },
    { D_OPTION_ENV_INT_RANGE_KNOB("relax", GT_CFG_LAYOUT_RELAX, 0, 1000,
          "passes that push overlapping places apart"),
      GT_META("Character", GT_HINT_NONE) },
    { D_OPTION_ENV_INT_RANGE_KNOB("gate_radius", GT_CFG_LAYOUT_GATE_RADIUS, 0,
          3, "a gate's footprint radius: 0 is one cell"),
      GT_META("Footprints", GT_HINT_NONE) },
    { D_OPTION_ENV_INT_RANGE_NAMED("radius", -1, 0, 6, GT_AUTO_NAMES,
          "a site's footprint radius, or auto: as many rings as its hexes "
          "need"),
      GT_META_ON("Footprints", GT_HINT_NONE, GT_ON_VERTEX) },
    { D_OPTION_ENV_TEXT("at", "",
          "pins a place to a cell, q,r; empty lets the layout place it"),
      GT_META_ON("Footprints", GT_HINT_PIN, GT_ON_VERTEX) }
};
GT_INTERNAL_ROWS_CHECK(GT_LAYOUT_TABLE, GT_LAYOUT_ROWS);


//==============================================================================
// 4.  TERRAIN AND WATER
//==============================================================================

static const struct gt_djin_row GT_TERRAIN_TABLE[] =
{
    { D_OPTION_ENV_INT_RANGE_KNOB_NAMED("seed", GT_CFG_TERRAIN_SEED, 0,
          4294967295LL, GT_SEED_NAMES, "the terrain's own seed, or world"),
      GT_META("Fields", GT_HINT_SEED) },
    { GT_OPTION_ENV_REAL_KNOB("sigma", GT_CFG_TERRAIN_SIGMA,
          "how far, in cells, a place's weights reach: larger is gentler"),
      GT_META_REAL("Fields", 0.5, 64.0, 0.1, GT_HINT_NONE) },
    { GT_OPTION_ENV_REAL_KNOB("base", GT_CFG_TERRAIN_BASE,
          "the height of the course's start"),
      GT_META_REAL("Height", -5.0, 20.0, 0.05, GT_HINT_NONE) },
    { GT_OPTION_ENV_REAL_KNOB("rise", GT_CFG_TERRAIN_RISE,
          "the height mastery adds from start to summit"),
      GT_META_REAL("Height", 0.0, 80.0, 0.1, GT_HINT_NONE) },
    { GT_OPTION_ENV_REAL_KNOB("curve", GT_CFG_TERRAIN_CURVE,
          "how steeply height grows with mastery: 1 straight, above 1 late"),
      GT_META_REAL("Height", 0.1, 5.0, 0.05, GT_HINT_NONE) },
    { GT_OPTION_ENV_REAL_KNOB("tier_span", GT_CFG_TERRAIN_TIER_SPAN,
          "how much of a tier a region's own depth climbs"),
      GT_META_REAL("Height", 0.0, 4.0, 0.05, GT_HINT_NONE) },
    { GT_OPTION_ENV_REAL_KNOB("step", GT_CFG_TERRAIN_STEP,
          "terraces: heights round to multiples of this; 0 is smooth"),
      GT_META_REAL("Height", 0.0, 4.0, 0.05, GT_HINT_NONE) },
    { GT_OPTION_ENV_REAL_KNOB("frequency", GT_CFG_TERRAIN_FREQUENCY,
          "the relief noise's scale, per world unit"),
      GT_META_REAL("Relief", 0.001, 2.0, 0.005, GT_HINT_NONE) },
    { D_OPTION_ENV_INT_RANGE_KNOB("octaves", GT_CFG_TERRAIN_OCTAVES, 1, 8,
          "layers of relief noise, each finer than the last"),
      GT_META("Relief", GT_HINT_NONE) },
    { GT_OPTION_ENV_REAL_KNOB("lacunarity", GT_CFG_TERRAIN_LACUNARITY,
          "how much finer each octave is"),
      GT_META_REAL("Relief", 1.0, 4.0, 0.01, GT_HINT_NONE) },
    { GT_OPTION_ENV_REAL_KNOB("gain", GT_CFG_TERRAIN_GAIN,
          "how much fainter each octave is"),
      GT_META_REAL("Relief", 0.0, 1.0, 0.01, GT_HINT_FRACTION) },
    { GT_OPTION_ENV_REAL_KNOB("relief", GT_CFG_TERRAIN_RELIEF,
          "relief's multiplier"),
      GT_META_REAL_ON("Relief", 0.0, 10.0, 0.05, GT_HINT_NONE,
                      GT_ON_VERTEX) },
    { GT_OPTION_ENV_REAL_KNOB("relief_base", GT_CFG_TERRAIN_RELIEF_BASE,
          "the relief every place has"),
      GT_META_REAL("Relief", 0.0, 5.0, 0.05, GT_HINT_NONE) },
    { GT_OPTION_ENV_REAL_KNOB("relief_difficulty",
          GT_CFG_TERRAIN_RELIEF_DIFFICULTY,
          "the relief difficulty adds: hard places stand among cliffs"),
      GT_META_REAL("Relief", 0.0, 10.0, 0.05, GT_HINT_NONE) },
    { GT_OPTION_ENV_REAL_KNOB("ridge", GT_CFG_TERRAIN_RIDGE,
          "ridged relief, where a biome's ridge asks for it"),
      GT_META_REAL("Relief", 0.0, 10.0, 0.05, GT_HINT_NONE) },
    { GT_OPTION_ENV_REAL_KNOB("ridge_frequency",
          GT_CFG_TERRAIN_RIDGE_FREQUENCY, "the ridges' scale"),
      GT_META_REAL("Relief", 0.001, 1.0, 0.005, GT_HINT_NONE) },
    { GT_OPTION_ENV_REAL_KNOB("plateau_blend", GT_CFG_TERRAIN_PLATEAU_BLEND,
          "cells over which a plateau's edge blends into the land"),
      GT_META_REAL("Places", 0.0, 12.0, 0.1, GT_HINT_NONE) },
    { GT_OPTION_ENV_REAL_KNOB("plateau_keep", GT_CFG_TERRAIN_PLATEAU_KEEP,
          "how much of the land's relief a plateau's height keeps"),
      GT_META_REAL("Places", 0.0, 1.0, 0.01, GT_HINT_FRACTION) },
    { GT_OPTION_ENV_REAL_KNOB("summit_rise", GT_CFG_TERRAIN_SUMMIT_RISE,
          "how fast the range beyond the last rank climbs, per cell"),
      GT_META_REAL("Places", 0.0, 5.0, 0.05, GT_HINT_NONE) },
    { GT_OPTION_ENV_REAL_KNOB("summit_reach", GT_CFG_TERRAIN_SUMMIT_REACH,
          "how many cells the range reaches past the last rank"),
      GT_META_REAL("Places", 0.0, 60.0, 0.5, GT_HINT_NONE) },
    { GT_OPTION_ENV_REAL_KNOB("lift", GT_CFG_TERRAIN_LIFT,
          "height added: a plateau, a cell"),
      GT_META_REAL_ON("Places", -20.0, 20.0, 0.25, GT_HINT_NONE,
                      GT_ON_VERTEX | GT_ON_CELL) },
    { GT_OPTION_ENV_REAL_KNOB("difficulty", GT_CFG_TERRAIN_DIFFICULTY,
          "a place's difficulty where the template gives none; a binding "
          "overrides the template"),
      GT_META_REAL_ON("Places", 0.0, 1.0, 0.01, GT_HINT_FRACTION,
                      GT_ON_VERTEX) },
    { D_OPTION_ENV_INT_RANGE_KNOB_NAMED("tier", GT_CFG_TERRAIN_TIER, 0, 64,
          GT_TIER_NAMES, "an area's tier, or template: the template's"),
      GT_META_ON("Places", GT_HINT_NONE, GT_ON_VERTEX) },
    { GT_INTERNAL_CHOICE_UNBUILT("biome", GT_BIOME_CHOICES, GT_BIOME_UNBUILT,
          GT_INTERNAL_BIOME_UNBUILT_COUNT, GT_CFG_TERRAIN_BIOME,
          "a stretch of land's biome, or auto: the ladder's for its tier"),
      GT_META_ON("Biomes", GT_HINT_NONE, GT_ON_VERTEX | GT_ON_CELL) },
    { D_OPTION_ENV_TEXT_KNOB("ladder", GT_CFG_TERRAIN_LADDER,
          "each tier's biome from tier 0 up; a|b alternate between regions"),
      GT_META("Biomes", GT_HINT_LIST) },
    { GT_OPTION_ENV_REAL_KNOB("warp", GT_CFG_TERRAIN_WARP,
          "how far biome borders wander, in world units"),
      GT_META_REAL("Biomes", 0.0, 30.0, 0.1, GT_HINT_NONE) },
    { GT_OPTION_ENV_REAL_KNOB("warp_frequency", GT_CFG_TERRAIN_WARP_FREQUENCY,
          "how finely biome borders wander"),
      GT_META_REAL("Biomes", 0.001, 1.0, 0.005, GT_HINT_NONE) },
    { GT_OPTION_ENV_REAL_KNOB("cliff", GT_CFG_TERRAIN_CLIFF,
          "the drop to a neighbour above which ground shows as cliff"),
      GT_META_REAL("Surface", 0.0, 10.0, 0.05, GT_HINT_NONE) },
    { GT_OPTION_ENV_REAL_KNOB("snow", GT_CFG_TERRAIN_SNOW,
          "a height added to every biome's snow line"),
      GT_META_REAL("Surface", -40.0, 40.0, 0.25, GT_HINT_NONE) },
    { GT_OPTION_ENV_REAL_KNOB("snow_jitter", GT_CFG_TERRAIN_SNOW_JITTER,
          "how much the snow line wanders"),
      GT_META_REAL("Surface", 0.0, 10.0, 0.1, GT_HINT_NONE) }
};
GT_INTERNAL_ROWS_CHECK(GT_TERRAIN_TABLE, GT_TERRAIN_ROWS);

static const struct dj_option_env_name GT_WATER_KINDS[] =
{
    { "island", 0 }, { "none", 1 }, { "lakes", 2 }
};

static const struct dj_option_env_name GT_WATER_STATES[] =
{
    { "auto", 0 }, { "land", 1 }, { "sea", 2 }
};

static const struct gt_djin_row GT_WATER_TABLE[] =
{
    { D_OPTION_ENV_CHOICE_KNOB("kind", GT_WATER_KINDS, GT_CFG_WATER_KIND,
          "island: sea all round; none: land to the edge; lakes: water in "
          "the hollows"),
      GT_META("Coast", GT_HINT_NONE) },
    { GT_OPTION_ENV_REAL_KNOB("margin", GT_CFG_WATER_MARGIN,
          "land kept beyond the outermost places, in cells"),
      GT_META_REAL("Coast", 0.0, 40.0, 0.1, GT_HINT_NONE) },
    { GT_OPTION_ENV_REAL_KNOB("warp", GT_CFG_WATER_WARP,
          "how far the coast wanders, in cells"),
      GT_META_REAL("Coast", 0.0, 20.0, 0.1, GT_HINT_NONE) },
    { GT_OPTION_ENV_REAL_KNOB("frequency", GT_CFG_WATER_FREQUENCY,
          "how finely the coast wanders"),
      GT_META_REAL("Coast", 0.001, 1.0, 0.005, GT_HINT_NONE) },
    { GT_OPTION_ENV_REAL_KNOB("depth", GT_CFG_WATER_DEPTH,
          "the sea's deepest"),
      GT_META_REAL("Sea", 0.0, 20.0, 0.1, GT_HINT_NONE) },
    { GT_OPTION_ENV_REAL_KNOB("shelf", GT_CFG_WATER_SHELF,
          "how fast the sea deepens from the coast, per cell"),
      GT_META_REAL("Sea", 0.0, 5.0, 0.05, GT_HINT_NONE) },
    { GT_OPTION_ENV_REAL_KNOB("beach", GT_CFG_WATER_BEACH,
          "ground by the water below this height is sand"),
      GT_META_REAL("Sea", -1.0, 10.0, 0.05, GT_HINT_NONE) },
    { GT_OPTION_ENV_REAL_KNOB("lake", GT_CFG_WATER_LAKE,
          "lakes: land below this height is water"),
      GT_META_REAL("Sea", -5.0, 20.0, 0.05, GT_HINT_NONE) },
    { D_OPTION_ENV_INT_RANGE_KNOB("extent", GT_CFG_WATER_EXTENT, 0, 40,
          "cells of sea kept beyond the coast"),
      GT_META("Sea", GT_HINT_NONE) },
    { D_OPTION_ENV_CHOICE_KNOB("state", GT_WATER_STATES, GT_CFG_WATER_STATE,
          "a cell's water: auto, land or sea"),
      GT_META_ON("Cells", GT_HINT_NONE, GT_ON_CELL) }
};
GT_INTERNAL_ROWS_CHECK(GT_WATER_TABLE, GT_WATER_ROWS);


//==============================================================================
// 5.  BIOMES
//==============================================================================

static const struct gt_djin_row GT_BIOME_TABLE[] =
{
    { D_OPTION_ENV_TEXT("ground", "#8fa070", "the ground's color"),
      GT_META("Colors", GT_HINT_COLOR) },
    { D_OPTION_ENV_TEXT("ground_alt", "#7f9062",
          "the ground's second color, mixed in by noise"),
      GT_META("Colors", GT_HINT_COLOR) },
    { D_OPTION_ENV_TEXT("ground_light", "#a3b083",
          "the ground's light color, scattered cell by cell"),
      GT_META("Colors", GT_HINT_COLOR) },
    { D_OPTION_ENV_TEXT("cliff", "#8a8478", "rock showing on steep ground"),
      GT_META("Colors", GT_HINT_COLOR) },
    { D_OPTION_ENV_REAL("roughness", 1.0,
          "relief's multiplier on this biome"),
      GT_META_REAL("Shape", 0.0, 10.0, 0.05, GT_HINT_NONE) },
    { D_OPTION_ENV_REAL("ridge", 0.0,
          "how much of its relief is ridged, 0 to 1"),
      GT_META_REAL("Shape", 0.0, 1.0, 0.01, GT_HINT_FRACTION) },
    { D_OPTION_ENV_REAL("snow_line", 14.5,
          "the height above which it is snow"),
      GT_META_REAL("Shape", -20.0, 100.0, 0.25, GT_HINT_NONE) },
    { D_OPTION_ENV_REAL("tree", 0.0, "the chance a cell grows a tree"),
      GT_META_REAL("Growth", 0.0, 1.0, 0.01, GT_HINT_FRACTION) },
    { D_OPTION_ENV_REAL("pine", 0.0, "the chance a cell grows a pine"),
      GT_META_REAL("Growth", 0.0, 1.0, 0.01, GT_HINT_FRACTION) },
    { D_OPTION_ENV_REAL("bush", 0.0, "the chance a cell grows a bush"),
      GT_META_REAL("Growth", 0.0, 1.0, 0.01, GT_HINT_FRACTION) },
    { D_OPTION_ENV_REAL("flower", 0.0,
          "the chance a cell grows flowers"),
      GT_META_REAL("Growth", 0.0, 1.0, 0.01, GT_HINT_FRACTION) },
    { D_OPTION_ENV_REAL("rock", 0.0, "the chance a cell has a rock"),
      GT_META_REAL("Growth", 0.0, 1.0, 0.01, GT_HINT_FRACTION) },
    { D_OPTION_ENV_REAL("cactus", 0.0,
          "the chance a cell grows a cactus"),
      GT_META_REAL("Growth", 0.0, 1.0, 0.01, GT_HINT_FRACTION) },
    { D_OPTION_ENV_REAL("reed", 0.0,
          "the chance a cell grows reeds; wet ground grows more"),
      GT_META_REAL("Growth", 0.0, 1.0, 0.01, GT_HINT_FRACTION) },
    { D_OPTION_ENV_TEXT("features", "",
          "the landforms its wilds grow, kind:weight by commas "
          "(lake:1,river:0.5): weight-many for each feature.scale cells"),
      GT_META("Features", GT_HINT_LIST) }
};
GT_INTERNAL_ROWS_CHECK(GT_BIOME_TABLE, GT_BIOME_ROWS);

static const char* const GT_BIOME_TABLES[GT_BIOMES] =
{
    GT_CFG_BIOME_PLAINS_TABLE,   GT_CFG_BIOME_FOREST_TABLE,
    GT_CFG_BIOME_DESERT_TABLE,   GT_CFG_BIOME_FOOTHILLS_TABLE,
    GT_CFG_BIOME_ALPINE_TABLE,   GT_CFG_BIOME_TUNDRA_TABLE,
    GT_CFG_BIOME_SWAMP_TABLE,    GT_CFG_BIOME_SAVANNA_TABLE,
    GT_CFG_BIOME_MESA_TABLE,     GT_CFG_BIOME_VOLCANIC_TABLE
};

#define GT_INTERNAL_BIOME_PROGRAM 8192u

// the biome djin's script, which lies with the djins it is bound to
static char* gt_internal_biome_text(struct gt_djin_state* _state);

/*
gt_internal_biome_program
  Each built biome's _TABLE knob, `key=value` pairs separated by spaces,
written as the frame's script: "forest.tree=0.72;". Anything but a number is
quoted: a color starts with '#', which a script reads as a comment, and a
feature list holds ':' and ','.
*/
static void
gt_internal_biome_program(struct gt_djin_state* _state)
{
    char*  program = gt_internal_biome_text(_state);
    size_t w       = 0u;

    program[0] = '\0';

    for (int32_t b = 0; b < GT_BIOMES; ++b)
    {
        const char* p = GT_BIOME_TABLES[b];

        if (!GT_BIOME_BUILT[b])
        {
            continue;
        }

        while (*p != '\0')
        {
            while (*p == ' ')
            {
                ++p;
            }

            const char* key = p;

            while ( (*p != '\0') &&
                    (*p != '=')  &&
                    (*p != ' ') )
            {
                ++p;
            }

            if (*p != '=')
            {
                continue;
            }

            const size_t key_size = (size_t)(p - key);
            const char*  value    = ++p;

            while ( (*p != '\0') &&
                    (*p != ' ') )
            {
                ++p;
            }

            const size_t value_size = (size_t)(p - value);
            const int    quote      = (value_size > 0u) &&
                                      !( ((value[0] >= '0') &&
                                          (value[0] <= '9')) ||
                                         (value[0] == '-') ||
                                         (value[0] == '.') );
            const int    made       = snprintf(program + w,
                                               GT_INTERNAL_BIOME_PROGRAM - w,
                                               "%s.%.*s=%s%.*s%s;",
                                               GT_BIOME_NAMES[b],
                                               (int)key_size, key,
                                               quote ? "\"" : "",
                                               (int)value_size, value,
                                               quote ? "\"" : "");

            if ( (made < 0) ||
                 ((size_t)made >= GT_INTERNAL_BIOME_PROGRAM - w) )
            {
                return;
            }

            w += (size_t)made;
        }
    }

    return;
}


//==============================================================================
// 6.  ROADS, DECOR AND ROUTES
//==============================================================================

static const struct dj_option_env_name GT_ROAD_KINDS[] =
{
    { "path", 0 }, { "straight", 1 }, { "none", 2 }
};

static const struct gt_djin_row GT_ROAD_TABLE[] =
{
    { D_OPTION_ENV_CHOICE_KNOB("kind", GT_ROAD_KINDS, GT_CFG_ROAD_KIND,
          "path: the cheapest way over the land; straight; none"),
      GT_META_ON("Roads", GT_HINT_NONE, GT_ON_EDGE) },
    { D_OPTION_ENV_BOOL_KNOB("alternatives", GT_CFG_ROAD_ALTERNATIVES,
          "lays roads for edges that are one way of several"),
      GT_META("Roads", GT_HINT_NONE) },
    { GT_OPTION_ENV_REAL_KNOB("slope_cost", GT_CFG_ROAD_SLOPE_COST,
          "what a path pays per unit of height it climbs"),
      GT_META_REAL("Costs", 0.0, 50.0, 0.1, GT_HINT_NONE) },
    { GT_OPTION_ENV_REAL_KNOB("water_cost", GT_CFG_ROAD_WATER_COST,
          "what a path pays per cell of water: a ford"),
      GT_META_REAL("Costs", 0.0, 500.0, 0.5, GT_HINT_NONE) },
    { GT_OPTION_ENV_REAL_KNOB("site_cost", GT_CFG_ROAD_SITE_COST,
          "what a path pays to cross another place's footprint"),
      GT_META_REAL("Costs", 0.0, 1000.0, 1.0, GT_HINT_NONE) },
    { GT_OPTION_ENV_REAL_KNOB("reuse", GT_CFG_ROAD_REUSE,
          "the share a path pays on a road already laid"),
      GT_META_REAL("Costs", 0.05, 1.0, 0.01, GT_HINT_FRACTION) },
    { GT_OPTION_ENV_REAL_KNOB("heuristic", GT_CFG_ROAD_HEURISTIC,
          "how strongly the search heads for its goal"),
      GT_META_REAL("Costs", 0.0, 2.0, 0.01, GT_HINT_NONE) },
    { GT_OPTION_ENV_REAL_KNOB("lift", GT_CFG_ROAD_LIFT,
          "how far above the ground a road runs"),
      GT_META_REAL("Roads", 0.0, 2.0, 0.01, GT_HINT_NONE) }
};
GT_INTERNAL_ROWS_CHECK(GT_ROAD_TABLE, GT_ROAD_ROWS);

static const struct gt_djin_row GT_DECOR_TABLE[] =
{
    { D_OPTION_ENV_INT_RANGE_KNOB_NAMED("seed", GT_CFG_DECOR_SEED, 0,
          4294967295LL, GT_SEED_NAMES, "the props' own seed, or world"),
      GT_META("Props", GT_HINT_SEED) },
    { GT_OPTION_ENV_REAL_KNOB("density", GT_CFG_DECOR_DENSITY,
          "a multiplier on every biome's growth"),
      GT_META_REAL_ON("Props", 0.0, 10.0, 0.05, GT_HINT_NONE,
                      GT_ON_CELL) },
    { GT_OPTION_ENV_REAL_KNOB("treeline", GT_CFG_DECOR_TREELINE,
          "the height above which trees thin out"),
      GT_META_REAL("Props", 0.0, 80.0, 0.25, GT_HINT_NONE) },
    { GT_OPTION_ENV_REAL_KNOB("scale_min", GT_CFG_DECOR_SCALE_MIN,
          "a prop's least size"),
      GT_META_REAL("Size", 0.05, 5.0, 0.05, GT_HINT_NONE) },
    { GT_OPTION_ENV_REAL_KNOB("scale_max", GT_CFG_DECOR_SCALE_MAX,
          "a prop's greatest size"),
      GT_META_REAL("Size", 0.05, 5.0, 0.05, GT_HINT_NONE) },
    { GT_OPTION_ENV_REAL_KNOB("spread", GT_CFG_DECOR_SPREAD,
          "how far from its cell's center a prop may stand"),
      GT_META_REAL("Size", 0.0, 1.0, 0.01, GT_HINT_FRACTION) },
    { GT_OPTION_ENV_REAL_KNOB("rock_difficulty", GT_CFG_DECOR_ROCK_DIFFICULTY,
          "rocks difficulty adds"),
      GT_META_REAL("Rocks", 0.0, 2.0, 0.01, GT_HINT_NONE) },
    { GT_OPTION_ENV_REAL_KNOB("rock_steep", GT_CFG_DECOR_ROCK_STEEP,
          "rocks steep ground adds"),
      GT_META_REAL("Rocks", 0.0, 2.0, 0.01, GT_HINT_NONE) },
    { GT_OPTION_ENV_REAL_KNOB("cluster", GT_CFG_DECOR_CLUSTER,
          "the chance a tree in thick woods has company"),
      GT_META_REAL("Props", 0.0, 1.0, 0.01, GT_HINT_FRACTION) },
    { D_OPTION_ENV_BOOL_KNOB("clear_roads", GT_CFG_DECOR_CLEAR_ROADS,
          "keeps roads clear of props"),
      GT_META("Props", GT_HINT_NONE) }
};
GT_INTERNAL_ROWS_CHECK(GT_DECOR_TABLE, GT_DECOR_ROWS);

static const struct dj_option_env_name GT_ROUTE_ANGLE_NAMES[] =
{
    { "octilinear", 0 }, { "orthogonal", 1 }, { "free", 2 }
};

static const struct dj_option_env_name GT_ROUTE_BEND_NAMES[] =
{
    { "early", 0 }, { "late", 1 }
};

static const struct gt_djin_row GT_ROUTE_TABLE[] =
{
    { GT_OPTION_ENV_REAL_KNOB("grid", GT_CFG_ROUTE_GRID,
          "the spacing, in cells, stations snap to"),
      GT_META_REAL("Lines", 0.5, 20.0, 0.25, GT_HINT_NONE) },
    { D_OPTION_ENV_CHOICE_KNOB("angles", GT_ROUTE_ANGLE_NAMES,
          GT_CFG_ROUTE_ANGLES,
          "octilinear: every 45 degrees; orthogonal: every 90; free"),
      GT_META("Lines", GT_HINT_NONE) },
    { D_OPTION_ENV_CHOICE_KNOB("bend", GT_ROUTE_BEND_NAMES, GT_CFG_ROUTE_BEND,
          "where a line turns: early or late"),
      GT_META("Lines", GT_HINT_NONE) },
    { GT_OPTION_ENV_REAL_KNOB("spread", GT_CFG_ROUTE_SPREAD,
          "how far apart lines sharing a stretch run, in cells"),
      GT_META_REAL("Lines", 0.0, 3.0, 0.05, GT_HINT_NONE) }
};
GT_INTERNAL_ROWS_CHECK(GT_ROUTE_TABLE, GT_ROUTE_ROWS);


//==============================================================================
// 6a. THE COSMOS
//==============================================================================

static const struct dj_option_env_name GT_COSMOS_FORMS[] =
{
    { "planet", 0 }, { "system", 1 }, { "systems", 2 }
};

static const struct dj_option_env_name GT_COSMOS_GROUPS[] =
{
    { "tier", 0 }, { "area", 1 }, { "count", 2 }
};

static const struct dj_option_env_name GT_COSMOS_HOLDERS[] =
{
    { "auto", 0 }, { "planet", 1 }, { "moon", 2 }
};

static const struct dj_option_env_name GT_COSMOS_TESSELLATIONS[] =
{
    { "hex", GT_TESS_HEX }, { "quad", GT_TESS_QUAD },
    { "voxel", GT_TESS_VOXEL }, { "points", GT_TESS_POINTS }
};

static const struct dj_option_env_name GT_COSMOS_STARS[] =
{
    { "auto", GT_STAR_AUTO }, { "red", GT_STAR_RED },
    { "orange", GT_STAR_ORANGE }, { "yellow", GT_STAR_YELLOW },
    { "white", GT_STAR_WHITE }, { "blue", GT_STAR_BLUE }
};

static const struct dj_option_env_name GT_COSMOS_GATE_PLACES[] =
{
    { "auto", 0 }, { "orbit", 1 }, { "surface", 2 }
};

static const struct dj_option_env_name GT_AUTO_ZERO_NAMES[] =
{
    { "auto", 0 }
};

static const struct gt_djin_row GT_COSMOS_TABLE[] =
{
    // form
    { D_OPTION_ENV_CHOICE_KNOB("form", GT_COSMOS_FORMS, GT_CFG_COSMOS_FORM,
          "planet: one world and its moons; system: one star, a world for "
          "each area; systems: many stars"),
      GT_META("Form", GT_HINT_NONE) },
    { D_OPTION_ENV_INT_RANGE_KNOB_NAMED("seed", GT_CFG_COSMOS_SEED, 0,
          4294967295LL, GT_SEED_NAMES, "the cosmos's own seed, or world"),
      GT_META("Form", GT_HINT_SEED) },
    { D_OPTION_ENV_CHOICE_KNOB("group", GT_COSMOS_GROUPS, GT_CFG_COSMOS_GROUP,
          "systems: areas of a tier share a system; an area each; or "
          "count systems in course order"),
      GT_META("Form", GT_HINT_NONE) },
    { D_OPTION_ENV_INT_RANGE_KNOB("systems", GT_CFG_COSMOS_SYSTEMS, 1, 64,
          "how many systems the count grouping makes"),
      GT_META("Form", GT_HINT_NONE) },
    { D_OPTION_ENV_INT_RANGE_KNOB_NAMED("system", GT_CFG_COSMOS_SYSTEM, 0, 63,
          GT_AUTO_NAMES, "the system an area's world joins, or auto"),
      GT_META_ON("Form", GT_HINT_NONE, GT_ON_VERTEX) },
    { GT_OPTION_ENV_REAL_KNOB("spread", GT_CFG_COSMOS_SPREAD,
          "the distance between neighbouring systems"),
      GT_META_REAL("Form", 200.0, 100000.0, 50.0, GT_HINT_NONE) },
    { D_OPTION_ENV_INT_RANGE_KNOB("arms", GT_CFG_COSMOS_ARMS, 0, 8,
          "the galaxy's spiral arms the systems lie along; 0 scatters them"),
      GT_META("Form", GT_HINT_NONE) },
    // the worlds that hold the course
    { D_OPTION_ENV_CHOICE_KNOB("holder", GT_COSMOS_HOLDERS,
          GT_CFG_COSMOS_HOLDER,
          "what holds an area's land: auto, a planet, or a moon"),
      GT_META_ON("Worlds", GT_HINT_NONE, GT_ON_VERTEX) },
    { GT_OPTION_ENV_REAL_KNOB("radius", GT_CFG_COSMOS_RADIUS,
          "a world's radius; a moon's is moon_size of it"),
      GT_META_REAL_ON("Worlds", 5.0, 2000.0, 1.0, GT_HINT_NONE,
                      GT_ON_VERTEX) },
    { GT_OPTION_ENV_REAL_KNOB("coverage", GT_CFG_COSMOS_COVERAGE,
          "how far round the sphere the land reaches from its center"),
      GT_META_REAL_ON("Worlds", 10.0, 180.0, 1.0, GT_HINT_ANGLE,
                      GT_ON_VERTEX) },
    { GT_OPTION_ENV_REAL_KNOB("latitude", GT_CFG_COSMOS_LATITUDE,
          "the latitude the land's center stands at"),
      GT_META_REAL_ON("Worlds", -90.0, 90.0, 1.0, GT_HINT_ANGLE,
                      GT_ON_VERTEX) },
    { D_OPTION_ENV_CHOICE_KNOB("tessellation", GT_COSMOS_TESSELLATIONS,
          GT_CFG_COSMOS_TESSELLATION,
          "hex: hexagons and twelve pentagons; quad: a cube-sphere; voxel: "
          "a shell of cubes; points: a Fibonacci sphere"),
      GT_META_ON("Worlds", GT_HINT_NONE, GT_ON_VERTEX) },
    { D_OPTION_ENV_INT_RANGE_KNOB_NAMED("resolution", GT_CFG_COSMOS_RESOLUTION,
          1, 512, GT_AUTO_ZERO_NAMES,
          "the tessellation's frequency, or auto: fitted to the land"),
      GT_META_ON("Worlds", GT_HINT_NONE, GT_ON_VERTEX) },
    { GT_OPTION_ENV_REAL_KNOB("detail", GT_CFG_COSMOS_DETAIL,
          "auto resolution: facets for each land cell"),
      GT_META_REAL_ON("Worlds", 0.1, 8.0, 0.05, GT_HINT_NONE,
                      GT_ON_VERTEX) },
    { GT_OPTION_ENV_REAL_KNOB("relief", GT_CFG_COSMOS_RELIEF,
          "a land height unit, as a share of the world's radius"),
      GT_META_REAL_ON("Worlds", 0.0, 0.1, 0.0005, GT_HINT_NONE,
                      GT_ON_VERTEX) },
    // the wilds
    { GT_OPTION_ENV_REAL_KNOB("ocean", GT_CFG_COSMOS_OCEAN,
          "the share of the wilds under sea"),
      GT_META_REAL_ON("Wilds", 0.0, 1.0, 0.01, GT_HINT_FRACTION,
                      GT_ON_VERTEX) },
    { GT_OPTION_ENV_REAL_KNOB("roughness", GT_CFG_COSMOS_ROUGHNESS,
          "the wilds' relief, in land height units"),
      GT_META_REAL_ON("Wilds", 0.0, 60.0, 0.25, GT_HINT_NONE,
                      GT_ON_VERTEX) },
    { GT_OPTION_ENV_REAL_KNOB("frequency", GT_CFG_COSMOS_FREQUENCY,
          "how finely the wilds vary round a world"),
      GT_META_REAL("Wilds", 0.1, 16.0, 0.05, GT_HINT_NONE) },
    { D_OPTION_ENV_INT_RANGE_KNOB("octaves", GT_CFG_COSMOS_OCTAVES, 1, 8,
          "layers of the wilds' noise"),
      GT_META("Wilds", GT_HINT_NONE) },
    { GT_OPTION_ENV_REAL_KNOB("ice", GT_CFG_COSMOS_ICE,
          "the latitude past which the wilds are ice"),
      GT_META_REAL_ON("Wilds", 0.0, 90.0, 1.0, GT_HINT_ANGLE,
                      GT_ON_VERTEX) },
    { GT_OPTION_ENV_REAL_KNOB("blend", GT_CFG_COSMOS_BLEND,
          "the degrees past the land's edge over which the wilds rise from "
          "the sea"),
      GT_META_REAL("Wilds", 0.0, 90.0, 0.5, GT_HINT_ANGLE) },
    { GT_OPTION_ENV_REAL_KNOB("craters", GT_CFG_COSMOS_CRATERS,
          "how cratered barren worlds are"),
      GT_META_REAL("Wilds", 0.0, 1.0, 0.01, GT_HINT_FRACTION) },
    // systems
    { D_OPTION_ENV_CHOICE_KNOB("star", GT_COSMOS_STARS, GT_CFG_COSMOS_STAR,
          "a system's star: auto draws it from the seed"),
      GT_META("Systems", GT_HINT_NONE) },
    { GT_OPTION_ENV_REAL_KNOB("star_radius", GT_CFG_COSMOS_STAR_RADIUS,
          "a yellow star's radius; the others are scaled from it"),
      GT_META_REAL("Systems", 2.0, 4000.0, 1.0, GT_HINT_NONE) },
    { GT_OPTION_ENV_REAL_KNOB("binary", GT_CFG_COSMOS_BINARY,
          "the chance a system's star is a pair"),
      GT_META_REAL("Systems", 0.0, 1.0, 0.01, GT_HINT_FRACTION) },
    { D_OPTION_ENV_INT_RANGE_KNOB("planets", GT_CFG_COSMOS_PLANETS, 0, 16,
          "scenery planets in each system, beside the course's worlds"),
      GT_META("Systems", GT_HINT_NONE) },
    { GT_OPTION_ENV_REAL_KNOB("giants", GT_CFG_COSMOS_GIANTS,
          "the share of scenery planets that are gas giants"),
      GT_META_REAL("Systems", 0.0, 1.0, 0.01, GT_HINT_FRACTION) },
    { GT_OPTION_ENV_REAL_KNOB("rings", GT_CFG_COSMOS_RINGS,
          "the chance a giant wears rings"),
      GT_META_REAL("Systems", 0.0, 1.0, 0.01, GT_HINT_FRACTION) },
    { D_OPTION_ENV_INT_RANGE_KNOB("moons", GT_CFG_COSMOS_MOONS, 0, 12,
          "moons about a world; scenery planets draw up to this many"),
      GT_META_ON("Systems", GT_HINT_NONE, GT_ON_VERTEX) },
    { GT_OPTION_ENV_REAL_KNOB("moon_size", GT_CFG_COSMOS_MOON_SIZE,
          "a moon's radius, as a share of its planet's"),
      GT_META_REAL("Systems", 0.05, 0.9, 0.01, GT_HINT_FRACTION) },
    { D_OPTION_ENV_INT_RANGE_KNOB("belts", GT_CFG_COSMOS_BELTS, 0, 4,
          "asteroid belts in each system"),
      GT_META("Systems", GT_HINT_NONE) },
    { D_OPTION_ENV_INT_RANGE_KNOB("asteroids", GT_CFG_COSMOS_ASTEROIDS, 0,
          20000, "asteroids in each belt"),
      GT_META("Systems", GT_HINT_NONE) },
    { D_OPTION_ENV_INT_RANGE_KNOB("comets", GT_CFG_COSMOS_COMETS, 0, 16,
          "comets in each system"),
      GT_META("Systems", GT_HINT_NONE) },
    { D_OPTION_ENV_INT_RANGE_KNOB("scenery", GT_CFG_COSMOS_SCENERY, 1, 64,
          "the frequency scenery worlds are tessellated at"),
      GT_META("Systems", GT_HINT_NONE) },
    // orbits
    { GT_OPTION_ENV_REAL_KNOB("first_orbit", GT_CFG_COSMOS_FIRST_ORBIT,
          "the innermost orbit's radius"),
      GT_META_REAL("Orbits", 20.0, 100000.0, 5.0, GT_HINT_NONE) },
    { GT_OPTION_ENV_REAL_KNOB("spacing", GT_CFG_COSMOS_SPACING,
          "each orbit this many times the last"),
      GT_META_REAL("Orbits", 1.05, 4.0, 0.01, GT_HINT_NONE) },
    { GT_OPTION_ENV_REAL_KNOB("eccentricity", GT_CFG_COSMOS_ECCENTRICITY,
          "the most eccentric an orbit may be"),
      GT_META_REAL("Orbits", 0.0, 0.7, 0.01, GT_HINT_NONE) },
    { GT_OPTION_ENV_REAL_KNOB("inclination", GT_CFG_COSMOS_INCLINATION,
          "the most an orbit may lean from its parent's plane"),
      GT_META_REAL("Orbits", 0.0, 60.0, 0.5, GT_HINT_ANGLE) },
    { GT_OPTION_ENV_REAL_KNOB("tilt", GT_CFG_COSMOS_TILT,
          "a world's axial tilt; scenery draws up to it"),
      GT_META_REAL_ON("Orbits", 0.0, 90.0, 0.5, GT_HINT_ANGLE,
                      GT_ON_VERTEX) },
    { GT_OPTION_ENV_REAL_KNOB("year", GT_CFG_COSMOS_YEAR,
          "seconds the course's first world takes round its star"),
      GT_META_REAL("Orbits", 1.0, 100000.0, 1.0, GT_HINT_NONE) },
    { GT_OPTION_ENV_REAL_KNOB("day", GT_CFG_COSMOS_DAY,
          "seconds a world takes to turn; 0 keeps one face to its parent"),
      GT_META_REAL_ON("Orbits", 0.0, 100000.0, 1.0, GT_HINT_NONE,
                      GT_ON_VERTEX) },
    // landing
    { D_OPTION_ENV_CHOICE_KNOB("gates", GT_COSMOS_GATE_PLACES,
          GT_CFG_COSMOS_GATES,
          "where gates stand: auto (ground on a planet, orbit otherwise), "
          "orbit, or surface"),
      GT_META("Landing", GT_HINT_NONE) },
    { GT_OPTION_ENV_REAL_KNOB("altitude", GT_CFG_COSMOS_ALTITUDE,
          "a station's height above its world, in radii"),
      GT_META_REAL_ON("Landing", 0.05, 4.0, 0.01, GT_HINT_NONE,
                      GT_ON_VERTEX) },
    { GT_OPTION_ENV_REAL_KNOB("lane_step", GT_CFG_COSMOS_LANE_STEP,
          "the most a lane over the ground turns between two points"),
      GT_META_REAL("Landing", 0.1, 20.0, 0.1, GT_HINT_ANGLE) }
};
GT_INTERNAL_ROWS_CHECK(GT_COSMOS_TABLE, GT_COSMOS_ROWS);


//==============================================================================
// 6b. PATHS
//==============================================================================

static const struct dj_option_env_name GT_PATH_BRANCHES[] =
{
    { "auto", 0 }, { "main", 1 }, { "side", 2 }
};

static const struct dj_option_env_name GT_PATH_SIDES[] =
{
    { "alternate", 0 }, { "left", 1 }, { "right", 2 }, { "either", 3 }
};

static const struct dj_option_env_name GT_PATH_FORKS[] =
{
    { "forward", 0 }, { "across", 1 }, { "back", 2 }
};

static const struct dj_option_env_name GT_PATH_CROSSES[] =
{
    { "none", 0 }, { "road", 1 }, { "trail", 2 }
};

static const struct dj_option_env_name GT_PATH_CROSSINGS[] =
{
    { "junction", 0 }, { "around", 1 }
};

static const struct dj_option_env_name GT_PATH_FOOTPRINTS[] =
{
    { "cluster", GT_FOOTPRINT_CLUSTER }, { "coil", GT_FOOTPRINT_COIL },
    { "trail", GT_FOOTPRINT_TRAIL }, { "line", GT_FOOTPRINT_LINE },
    { "branch", GT_FOOTPRINT_BRANCH }
};

static const struct gt_djin_row GT_PATH_TABLE[] =
{
    // the trail
    { D_OPTION_ENV_INT_RANGE_KNOB_NAMED("seed", GT_CFG_PATH_SEED, 0,
          4294967295LL, GT_SEED_NAMES, "the trail's own seed, or world"),
      GT_META("Trail", GT_HINT_SEED) },
    { GT_OPTION_ENV_REAL_KNOB("linearity", GT_CFG_PATH_LINEARITY,
          "the share of the course's forks the trail goes straight on "
          "through: 1 is one chain, every place beside the next; 0 sends "
          "each fork down a side path"),
      GT_META_REAL("Trail", 0.0, 1.0, 0.01, GT_HINT_FRACTION) },
    { D_OPTION_ENV_CHOICE_KNOB("branch", GT_PATH_BRANCHES, GT_CFG_PATH_BRANCH,
          "a place's own choice: auto (linearity decides), main (it stays "
          "on the main way) or side (it goes down a side path)"),
      GT_META_ON("Trail", GT_HINT_NONE, GT_ON_VERTEX) },
    { D_OPTION_ENV_INT_RANGE_KNOB("gap", GT_CFG_PATH_GAP, 0, 24,
          "hexes of trail before a place; 0 lets footprints touch"),
      GT_META_ON("Trail", GT_HINT_NONE, GT_ON_VERTEX) },
    { GT_OPTION_ENV_REAL_KNOB("winding", GT_CFG_PATH_WINDING,
          "how much a trail turns: 0 straight, 1 meandering"),
      GT_META_REAL_ON("Trail", 0.0, 1.0, 0.01, GT_HINT_FRACTION,
                      GT_ON_VERTEX) },
    { GT_OPTION_ENV_REAL_KNOB("drift", GT_CFG_PATH_DRIFT,
          "how strongly a trail keeps to its way: 0 wanders anywhere"),
      GT_META_REAL("Trail", 0.0, 1.0, 0.01, GT_HINT_FRACTION) },
    { GT_OPTION_ENV_REAL_KNOB("follow", GT_CFG_PATH_FOLLOW,
          "how much a trail's hexes follow the ground's rise and fall: 0 "
          "an even climb from place to place"),
      GT_META_REAL("Trail", 0.0, 1.0, 0.01, GT_HINT_FRACTION) },
    { D_OPTION_ENV_INT_RANGE_KNOB("clearance", GT_CFG_PATH_CLEARANCE, 0, 6,
          "empty hexes kept between trails and footprints that do not "
          "join"),
      GT_META("Trail", GT_HINT_NONE) },
    // side paths
    { D_OPTION_ENV_CHOICE_KNOB("side", GT_PATH_SIDES, GT_CFG_PATH_SIDE,
          "which way a side path leaves: alternate, left, right or either"),
      GT_META_ON("Side paths", GT_HINT_NONE, GT_ON_VERTEX) },
    { D_OPTION_ENV_CHOICE_KNOB("fork", GT_PATH_FORKS, GT_CFG_PATH_FORK,
          "the angle a side path leaves at: forward (60 degrees), across "
          "(90) or back (120)"),
      GT_META("Side paths", GT_HINT_NONE) },
    { D_OPTION_ENV_INT_RANGE_KNOB("side_reach", GT_CFG_PATH_SIDE_REACH, 0,
          24, "hexes a side path runs before its first place, beyond its "
          "gap"),
      GT_META("Side paths", GT_HINT_NONE) },
    // cross paths, loops and spurs
    { D_OPTION_ENV_CHOICE_KNOB("cross", GT_PATH_CROSSES, GT_CFG_PATH_CROSS,
          "the edges the trail does not follow: none; road (the road "
          "stage finds their way); trail (a trail of their own, crossing "
          "the others)"),
      GT_META("Cross paths", GT_HINT_NONE) },
    { D_OPTION_ENV_CHOICE_KNOB("crossing", GT_PATH_CROSSINGS,
          GT_CFG_PATH_CROSSING,
          "where a cross path meets a trail: junction (a crossroads) or "
          "around (it keeps clear when it can)"),
      GT_META("Cross paths", GT_HINT_NONE) },
    { D_OPTION_ENV_INT_RANGE_KNOB("shortcuts", GT_CFG_PATH_SHORTCUTS, 0, 32,
          "trails joining near places the course does not join: loops"),
      GT_META("Cross paths", GT_HINT_NONE) },
    { D_OPTION_ENV_INT_RANGE_KNOB("spurs", GT_CFG_PATH_SPURS, 0, 64,
          "dead ends off the trail, to lookouts"),
      GT_META("Cross paths", GT_HINT_NONE) },
    { D_OPTION_ENV_INT_RANGE_KNOB("spur_length", GT_CFG_PATH_SPUR_LENGTH, 1,
          16, "how many hexes a spur runs"),
      GT_META("Cross paths", GT_HINT_NONE) },
    // a site's own hexes
    { D_OPTION_ENV_CHOICE_KNOB("footprint", GT_PATH_FOOTPRINTS,
          GT_CFG_PATH_FOOTPRINT,
          "how a site's own hexes lie: cluster (a hexagon), coil (the "
          "hexagon as one chain), trail (a winding chain), line (straight) "
          "or branch (each hex beside the one it needs)"),
      GT_META_ON("Footprints", GT_HINT_NONE, GT_ON_VERTEX) }
};
GT_INTERNAL_ROWS_CHECK(GT_PATH_TABLE, GT_PATH_ROWS);


//==============================================================================
// 6c. FEATURES
//==============================================================================

static const char* const GT_FEATURE_KIND_NAMES[GT_FK_KINDS] =
{
    "valley", "ridge", "canyon", "mesa", "butte", "plateau", "hill", "peak",
    "volcano", "dunes", "crater", "lake", "pond", "marsh", "island",
    "glacier", "river"
};

static const struct dj_option_env_name GT_FEATURE_PLACES[] =
{
    { "none", -1 }, { "valley", GT_FK_VALLEY }, { "ridge", GT_FK_RIDGE },
    { "canyon", GT_FK_CANYON }, { "mesa", GT_FK_MESA },
    { "butte", GT_FK_BUTTE }, { "plateau", GT_FK_PLATEAU },
    { "hill", GT_FK_HILL }, { "peak", GT_FK_PEAK },
    { "volcano", GT_FK_VOLCANO }, { "dunes", GT_FK_DUNES },
    { "crater", GT_FK_CRATER }, { "lake", GT_FK_LAKE },
    { "pond", GT_FK_POND }, { "marsh", GT_FK_MARSH },
    { "island", GT_FK_ISLAND }, { "glacier", GT_FK_GLACIER },
    { "river", GT_FK_RIVER }
};

// a feature's count per area: auto, or how many
#define GT_INTERNAL_FEATURE_COUNT(name, knob, help, group)                     \
    { D_OPTION_ENV_INT_RANGE_KNOB_NAMED(name, knob, 0, 64, GT_AUTO_NAMES,     \
          help), GT_META_ON(group, GT_HINT_NONE, GT_ON_VERTEX) }
// a feature's size or strength, read at its area or its cell
#define GT_INTERNAL_FEATURE_REAL(name, knob, help, group, lo, hi, step)       \
    { GT_OPTION_ENV_REAL_KNOB(name, knob, help),                              \
      GT_META_REAL_ON(group, lo, hi, step, GT_HINT_NONE,                      \
                      GT_ON_VERTEX | GT_ON_CELL | GT_ON_FEATURE) }
#define GT_INTERNAL_FEATURE_LENGTH(name, knob, help, group, hi)                \
    { D_OPTION_ENV_INT_RANGE_KNOB(name, knob, 2, hi, help),                    \
      GT_META_ON(group, GT_HINT_NONE,                                         \
                 GT_ON_VERTEX | GT_ON_CELL | GT_ON_FEATURE) }

static const struct gt_djin_row GT_FEATURE_TABLE[] =
{
    // the wilds
    { D_OPTION_ENV_INT_RANGE_KNOB_NAMED("seed", GT_CFG_FEATURE_SEED, 0,
          4294967295LL, GT_SEED_NAMES, "the features' own seed, or world"),
      GT_META("Wilds", GT_HINT_SEED) },
    { GT_OPTION_ENV_REAL_KNOB("density", GT_CFG_FEATURE_DENSITY,
          "a multiplier on how many features an area's biome grows"),
      GT_META_REAL_ON("Wilds", 0.0, 20.0, 0.05, GT_HINT_NONE,
                      GT_ON_VERTEX) },
    { D_OPTION_ENV_INT_RANGE_KNOB("scale", GT_CFG_FEATURE_SCALE, 20, 1000000,
          "the cells of wild ground a biome's weight counts for"),
      GT_META("Wilds", GT_HINT_NONE) },
    { D_OPTION_ENV_INT_RANGE_KNOB("clearance", GT_CFG_FEATURE_CLEARANCE, 0,
          12, "cells kept between a feature and the course's own hexes"),
      GT_META("Wilds", GT_HINT_NONE) },
    { D_OPTION_ENV_CHOICE_KNOB("place", GT_FEATURE_PLACES,
          GT_CFG_FEATURE_PLACE,
          "puts a feature on this cell: its size and strength are read "
          "here"),
      GT_META_ON("Wilds", GT_HINT_NONE, GT_ON_CELL) },
    // lines
    GT_INTERNAL_FEATURE_COUNT("valleys", GT_CFG_FEATURE_VALLEYS,
        "valleys in an area, or auto", "Valleys"),
    GT_INTERNAL_FEATURE_REAL("valley_width", GT_CFG_FEATURE_VALLEY_WIDTH,
        "a valley's half-width, in cells", "Valleys", 0.5, 20.0, 0.1),
    GT_INTERNAL_FEATURE_REAL("valley_depth", GT_CFG_FEATURE_VALLEY_DEPTH,
        "how deep a valley sinks", "Valleys", 0.0, 30.0, 0.1),
    GT_INTERNAL_FEATURE_LENGTH("valley_length", GT_CFG_FEATURE_VALLEY_LENGTH,
        "a valley's length, in cells", "Valleys", 200),
    GT_INTERNAL_FEATURE_COUNT("ridges", GT_CFG_FEATURE_RIDGES,
        "ridges in an area, or auto", "Ridges"),
    GT_INTERNAL_FEATURE_REAL("ridge_width", GT_CFG_FEATURE_RIDGE_WIDTH,
        "a ridge's half-width, in cells", "Ridges", 0.5, 20.0, 0.1),
    GT_INTERNAL_FEATURE_REAL("ridge_height", GT_CFG_FEATURE_RIDGE_HEIGHT,
        "how high a ridge stands", "Ridges", 0.0, 40.0, 0.1),
    GT_INTERNAL_FEATURE_LENGTH("ridge_length", GT_CFG_FEATURE_RIDGE_LENGTH,
        "a ridge's length, in cells", "Ridges", 200),
    { D_OPTION_ENV_BOOL_KNOB("ridge_borders", GT_CFG_FEATURE_RIDGE_BORDERS,
          "raises a ridge where two areas meet"),
      GT_META("Ridges", GT_HINT_NONE) },
    GT_INTERNAL_FEATURE_COUNT("canyons", GT_CFG_FEATURE_CANYONS,
        "canyons in an area, or auto: a river runs along each",
        "Canyons"),
    GT_INTERNAL_FEATURE_REAL("canyon_width", GT_CFG_FEATURE_CANYON_WIDTH,
        "a canyon's half-width, in cells", "Canyons", 0.5, 10.0, 0.1),
    GT_INTERNAL_FEATURE_REAL("canyon_depth", GT_CFG_FEATURE_CANYON_DEPTH,
        "how deep a canyon cuts", "Canyons", 0.0, 40.0, 0.1),
    GT_INTERNAL_FEATURE_LENGTH("canyon_length", GT_CFG_FEATURE_CANYON_LENGTH,
        "a canyon's length, in cells", "Canyons", 200),
    // raised ground
    GT_INTERNAL_FEATURE_COUNT("mesas", GT_CFG_FEATURE_MESAS,
        "mesas in an area, or auto: flat tops, sheer sides", "Mesas"),
    GT_INTERNAL_FEATURE_REAL("mesa_radius", GT_CFG_FEATURE_MESA_RADIUS,
        "a mesa's radius, in cells", "Mesas", 0.5, 30.0, 0.1),
    GT_INTERNAL_FEATURE_REAL("mesa_height", GT_CFG_FEATURE_MESA_HEIGHT,
        "how high a mesa stands", "Mesas", 0.0, 40.0, 0.1),
    GT_INTERNAL_FEATURE_COUNT("buttes", GT_CFG_FEATURE_BUTTES,
        "buttes in an area, or auto: narrow, tall mesas", "Buttes"),
    GT_INTERNAL_FEATURE_REAL("butte_radius", GT_CFG_FEATURE_BUTTE_RADIUS,
        "a butte's radius, in cells", "Buttes", 0.5, 10.0, 0.1),
    GT_INTERNAL_FEATURE_REAL("butte_height", GT_CFG_FEATURE_BUTTE_HEIGHT,
        "how high a butte stands", "Buttes", 0.0, 40.0, 0.1),
    GT_INTERNAL_FEATURE_COUNT("plateaus", GT_CFG_FEATURE_PLATEAUS,
        "plateaus in an area, or auto: broad tablelands", "Plateaus"),
    GT_INTERNAL_FEATURE_REAL("plateau_radius", GT_CFG_FEATURE_PLATEAU_RADIUS,
        "a plateau's radius, in cells", "Plateaus", 1.0, 40.0, 0.1),
    GT_INTERNAL_FEATURE_REAL("plateau_height", GT_CFG_FEATURE_PLATEAU_HEIGHT,
        "how high a plateau stands", "Plateaus", 0.0, 30.0, 0.1),
    GT_INTERNAL_FEATURE_COUNT("hills", GT_CFG_FEATURE_HILLS,
        "hills in an area, or auto", "Hills"),
    GT_INTERNAL_FEATURE_REAL("hill_radius", GT_CFG_FEATURE_HILL_RADIUS,
        "a hill's radius, in cells", "Hills", 0.5, 20.0, 0.1),
    GT_INTERNAL_FEATURE_REAL("hill_height", GT_CFG_FEATURE_HILL_HEIGHT,
        "how high a hill rises", "Hills", 0.0, 20.0, 0.1),
    GT_INTERNAL_FEATURE_COUNT("peaks", GT_CFG_FEATURE_PEAKS,
        "peaks in an area, or auto: lone mountains", "Peaks"),
    GT_INTERNAL_FEATURE_REAL("peak_radius", GT_CFG_FEATURE_PEAK_RADIUS,
        "a peak's radius, in cells", "Peaks", 0.5, 30.0, 0.1),
    GT_INTERNAL_FEATURE_REAL("peak_height", GT_CFG_FEATURE_PEAK_HEIGHT,
        "how high a peak rises", "Peaks", 0.0, 60.0, 0.1),
    GT_INTERNAL_FEATURE_COUNT("volcanoes", GT_CFG_FEATURE_VOLCANOES,
        "volcanoes in an area, or auto", "Volcanoes"),
    GT_INTERNAL_FEATURE_REAL("volcano_radius", GT_CFG_FEATURE_VOLCANO_RADIUS,
        "a volcano's radius, in cells", "Volcanoes", 1.0, 30.0, 0.1),
    GT_INTERNAL_FEATURE_REAL("volcano_height", GT_CFG_FEATURE_VOLCANO_HEIGHT,
        "how high a volcano rises", "Volcanoes", 0.0, 60.0, 0.1),
    { D_OPTION_ENV_BOOL_KNOB("lava", GT_CFG_FEATURE_LAVA,
          "fills a volcano's crater with lava"),
      GT_META("Volcanoes", GT_HINT_NONE) },
    GT_INTERNAL_FEATURE_COUNT("dunes", GT_CFG_FEATURE_DUNES,
        "fields of dunes in an area, or auto", "Dunes"),
    GT_INTERNAL_FEATURE_REAL("dune_radius", GT_CFG_FEATURE_DUNE_RADIUS,
        "a dune field's radius, in cells", "Dunes", 1.0, 30.0, 0.1),
    GT_INTERNAL_FEATURE_REAL("dune_height", GT_CFG_FEATURE_DUNE_HEIGHT,
        "how high a dune rises", "Dunes", 0.0, 10.0, 0.05),
    GT_INTERNAL_FEATURE_REAL("dune_spacing", GT_CFG_FEATURE_DUNE_SPACING,
        "cells from one dune's crest to the next", "Dunes", 1.0, 12.0,
        0.1),
    // hollows
    GT_INTERNAL_FEATURE_COUNT("craters", GT_CFG_FEATURE_CRATERS,
        "craters in an area, or auto", "Craters"),
    GT_INTERNAL_FEATURE_REAL("crater_radius", GT_CFG_FEATURE_CRATER_RADIUS,
        "a crater's radius, in cells", "Craters", 0.5, 30.0, 0.1),
    GT_INTERNAL_FEATURE_REAL("crater_depth", GT_CFG_FEATURE_CRATER_DEPTH,
        "how deep a crater sinks", "Craters", 0.0, 30.0, 0.1),
    { GT_OPTION_ENV_REAL_KNOB("crater_lakes", GT_CFG_FEATURE_CRATER_LAKES,
          "the chance a crater holds a lake"),
      GT_META_REAL("Craters", 0.0, 1.0, 0.01, GT_HINT_FRACTION) },
    // water and ice
    GT_INTERNAL_FEATURE_COUNT("lakes", GT_CFG_FEATURE_LAKES,
        "lakes in an area, or auto", "Lakes"),
    GT_INTERNAL_FEATURE_REAL("lake_radius", GT_CFG_FEATURE_LAKE_RADIUS,
        "a lake's radius, in cells", "Lakes", 0.5, 30.0, 0.1),
    GT_INTERNAL_FEATURE_REAL("lake_depth", GT_CFG_FEATURE_LAKE_DEPTH,
        "how deep a lake's bed lies below its shore", "Lakes", 0.1, 20.0,
        0.05),
    GT_INTERNAL_FEATURE_COUNT("ponds", GT_CFG_FEATURE_PONDS,
        "ponds in an area, or auto", "Ponds"),
    GT_INTERNAL_FEATURE_REAL("pond_radius", GT_CFG_FEATURE_POND_RADIUS,
        "a pond's radius, in cells", "Ponds", 0.3, 6.0, 0.05),
    GT_INTERNAL_FEATURE_REAL("pond_depth", GT_CFG_FEATURE_POND_DEPTH,
        "how deep a pond is", "Ponds", 0.05, 6.0, 0.05),
    GT_INTERNAL_FEATURE_COUNT("marshes", GT_CFG_FEATURE_MARSHES,
        "marshes in an area, or auto: wet ground and reeds", "Marshes"),
    GT_INTERNAL_FEATURE_REAL("marsh_radius", GT_CFG_FEATURE_MARSH_RADIUS,
        "a marsh's radius, in cells", "Marshes", 0.5, 30.0, 0.1),
    { GT_OPTION_ENV_REAL_KNOB("marsh_wet", GT_CFG_FEATURE_MARSH_WET,
          "the share of a marsh standing in water"),
      GT_META_REAL("Marshes", 0.0, 1.0, 0.01, GT_HINT_FRACTION) },
    GT_INTERNAL_FEATURE_COUNT("islands", GT_CFG_FEATURE_ISLANDS,
        "islands off an area's coast, or auto", "Islands"),
    GT_INTERNAL_FEATURE_REAL("island_radius", GT_CFG_FEATURE_ISLAND_RADIUS,
        "an island's radius, in cells", "Islands", 0.5, 20.0, 0.1),
    GT_INTERNAL_FEATURE_COUNT("glaciers", GT_CFG_FEATURE_GLACIERS,
        "glaciers in an area, or auto: ice flowing from high ground",
        "Glaciers"),
    GT_INTERNAL_FEATURE_REAL("glacier_width", GT_CFG_FEATURE_GLACIER_WIDTH,
        "a glacier's half-width, in cells", "Glaciers", 0.5, 10.0, 0.1),
    GT_INTERNAL_FEATURE_LENGTH("glacier_length",
        GT_CFG_FEATURE_GLACIER_LENGTH,
        "how far a glacier flows, in cells", "Glaciers", 200),
    { D_OPTION_ENV_BOOL_KNOB("melt", GT_CFG_FEATURE_MELT,
          "a river leaves a glacier's foot"),
      GT_META("Glaciers", GT_HINT_NONE) },
    GT_INTERNAL_FEATURE_COUNT("rivers", GT_CFG_FEATURE_RIVERS,
        "rivers rising in an area, or auto", "Rivers"),
    GT_INTERNAL_FEATURE_LENGTH("river_length", GT_CFG_FEATURE_RIVER_LENGTH,
        "the most cells a river runs", "Rivers", 2000),
    GT_INTERNAL_FEATURE_REAL("river_depth", GT_CFG_FEATURE_RIVER_DEPTH,
        "how far a river's bed lies below its banks", "Rivers", 0.05, 5.0,
        0.05),
    { GT_OPTION_ENV_REAL_KNOB("meander", GT_CFG_FEATURE_MEANDER,
          "how much a river wanders from the steepest way down"),
      GT_META_REAL("Rivers", 0.0, 1.0, 0.01, GT_HINT_FRACTION) },
    { GT_OPTION_ENV_REAL_KNOB("falls", GT_CFG_FEATURE_FALLS,
          "the drop that makes a waterfall"),
      GT_META_REAL("Rivers", 0.1, 20.0, 0.05, GT_HINT_NONE) },
    { D_OPTION_ENV_BOOL_KNOB("river_lakes", GT_CFG_FEATURE_RIVER_LAKES,
          "a river ending in a hollow fills it as a lake"),
      GT_META("Rivers", GT_HINT_NONE) }
};
GT_INTERNAL_ROWS_CHECK(GT_FEATURE_TABLE, GT_FEATURE_ROWS);


//==============================================================================
// 7.  THE DJINS
//==============================================================================

// The twelve djins, what each is made over, and the biome djin's script: all
// that this file kept at file scope. It is one block for each state of the
// djins (djin.h, gt_djin_state), made when the djins are registered in it.
D_OPTION_ENV_DECLARE(gt_internal_world_storage, GT_CFG_DJIN_BINDINGS,
                     GT_WORLD_ROWS, GT_CFG_DJIN_TEXT);
D_OPTION_ENV_DECLARE(gt_internal_graph_storage, GT_CFG_DJIN_BINDINGS,
                     GT_GRAPH_ROWS, GT_CFG_DJIN_TEXT);
D_OPTION_ENV_DECLARE(gt_internal_layout_storage, GT_CFG_DJIN_BINDINGS,
                     GT_LAYOUT_ROWS, GT_CFG_DJIN_TEXT);
D_OPTION_ENV_DECLARE(gt_internal_terrain_storage, GT_CFG_DJIN_BINDINGS,
                     GT_TERRAIN_ROWS, GT_CFG_DJIN_TEXT);
D_OPTION_ENV_DECLARE(gt_internal_water_storage, GT_CFG_DJIN_BINDINGS,
                     GT_WATER_ROWS, GT_CFG_DJIN_TEXT);
D_OPTION_ENV_DECLARE(gt_internal_biome_storage, GT_CFG_DJIN_BINDINGS,
                     GT_BIOME_ROWS, GT_CFG_DJIN_TEXT);
D_OPTION_ENV_DECLARE(gt_internal_road_storage, GT_CFG_DJIN_BINDINGS,
                     GT_ROAD_ROWS, GT_CFG_DJIN_TEXT);
D_OPTION_ENV_DECLARE(gt_internal_decor_storage, GT_CFG_DJIN_BINDINGS,
                     GT_DECOR_ROWS, GT_CFG_DJIN_TEXT);
D_OPTION_ENV_DECLARE(gt_internal_route_storage, GT_CFG_DJIN_BINDINGS,
                     GT_ROUTE_ROWS, GT_CFG_DJIN_TEXT);
D_OPTION_ENV_DECLARE(gt_internal_cosmos_storage, GT_CFG_DJIN_BINDINGS,
                     GT_COSMOS_ROWS, GT_CFG_DJIN_TEXT);
D_OPTION_ENV_DECLARE(gt_internal_path_storage, GT_CFG_DJIN_BINDINGS,
                     GT_PATH_ROWS, GT_CFG_DJIN_TEXT);
D_OPTION_ENV_DECLARE(gt_internal_feature_storage, GT_CFG_DJIN_BINDINGS,
                     GT_FEATURE_ROWS, GT_CFG_DJIN_TEXT);

struct gt_internal_djins
{
    struct gt_internal_world_storage world;
    struct gt_internal_graph_storage graph;
    struct gt_internal_layout_storage layout;
    struct gt_internal_terrain_storage terrain;
    struct gt_internal_water_storage water;
    struct gt_internal_biome_storage biome;
    struct gt_internal_road_storage road;
    struct gt_internal_decor_storage decor;
    struct gt_internal_route_storage route;
    struct gt_internal_cosmos_storage cosmos;
    struct gt_internal_path_storage path;
    struct gt_internal_feature_storage feature;
    struct gt_djin djin[GT_DJINS];
    char           biome_program[GT_INTERNAL_BIOME_PROGRAM];
};

// gt_internal_djins_of
//   the block of a state; null before gt_register.
static struct gt_internal_djins*
gt_internal_djins_of(const struct gt_djin_state* _state)
{
    return (struct gt_internal_djins*)gt_djin_state_module_in(_state);
}

static char*
gt_internal_biome_text(struct gt_djin_state* _state)
{
    return gt_internal_djins_of(_state)->biome_program;
}

static void
gt_internal_djin_describe(struct gt_djin*           _djin,
                          const char*               _name,
                          const char*               _title,
                          const char*               _help,
                          const struct gt_djin_row* _rows,
                          uint32_t                  _count,
                          int32_t                   _stage,
                          int32_t                   _scoping)
{
    _djin->name        = _name;
    _djin->title       = _title;
    _djin->help        = _help;
    _djin->rows        = _rows;
    _djin->count       = _count;
    _djin->stage       = _stage;
    _djin->scoping     = _scoping;
    _djin->scope_names = NULL;
    _djin->scope_count = 0u;
    _djin->program     = NULL;
    _djin->viewed      = 0;

    return;
}

int32_t
gt_register_in(struct gt_djin_state*          _state,
               struct dj_option_env_registry* _registry,
               char*                          _message,
               size_t                         _capacity)
{
    struct gt_internal_djins* d = gt_internal_djins_of(_state);

    // the state's block, made once
    if (d == NULL)
    {
        d = (struct gt_internal_djins*)calloc(1u, sizeof(*d));

        if (d == NULL)
        {
            return GT_ERR_MEMORY;
        }

        gt_djin_state_set_module_in(_state, d, free);
    }

    // each frame over its storage, empty
    D_OPTION_ENV_VIEW(&d->djin[GT_DJIN_WORLD].frame, d->world);
    D_OPTION_ENV_VIEW(&d->djin[GT_DJIN_GRAPH].frame, d->graph);
    D_OPTION_ENV_VIEW(&d->djin[GT_DJIN_LAYOUT].frame, d->layout);
    D_OPTION_ENV_VIEW(&d->djin[GT_DJIN_TERRAIN].frame, d->terrain);
    D_OPTION_ENV_VIEW(&d->djin[GT_DJIN_WATER].frame, d->water);
    D_OPTION_ENV_VIEW(&d->djin[GT_DJIN_BIOME].frame, d->biome);
    D_OPTION_ENV_VIEW(&d->djin[GT_DJIN_ROAD].frame, d->road);
    D_OPTION_ENV_VIEW(&d->djin[GT_DJIN_DECOR].frame, d->decor);
    D_OPTION_ENV_VIEW(&d->djin[GT_DJIN_ROUTE].frame, d->route);
    D_OPTION_ENV_VIEW(&d->djin[GT_DJIN_COSMOS].frame, d->cosmos);
    D_OPTION_ENV_VIEW(&d->djin[GT_DJIN_PATH].frame, d->path);
    D_OPTION_ENV_VIEW(&d->djin[GT_DJIN_FEATURE].frame, d->feature);

    gt_internal_djin_describe(&d->djin[GT_DJIN_WORLD], "world", "World",
        "what runs, and the seed every stage draws from",
        GT_WORLD_TABLE, GT_WORLD_ROWS, GT_STAGE_WORLD, GT_SCOPING_NONE);
    gt_internal_djin_describe(&d->djin[GT_DJIN_GRAPH], "graph", "Graph",
        "how a template's elements and attributes make a graph",
        GT_GRAPH_TABLE, GT_GRAPH_ROWS, GT_STAGE_GRAPH, GT_SCOPING_NONE);
    gt_internal_djin_describe(&d->djin[GT_DJIN_LAYOUT], "layout", "Layout",
        "where every site and gate stands on the grid",
        GT_LAYOUT_TABLE, GT_LAYOUT_ROWS, GT_STAGE_WORLD,
        GT_SCOPING_INSTANCES);
    gt_internal_djin_describe(&d->djin[GT_DJIN_TERRAIN], "terrain", "Terrain",
        "the land: height from mastery, relief from difficulty, biomes",
        GT_TERRAIN_TABLE, GT_TERRAIN_ROWS, GT_STAGE_WORLD,
        GT_SCOPING_INSTANCES);
    gt_internal_djin_describe(&d->djin[GT_DJIN_WATER], "water", "Water",
        "where land meets sea",
        GT_WATER_TABLE, GT_WATER_ROWS, GT_STAGE_WORLD, GT_SCOPING_INSTANCES);
    gt_internal_djin_describe(&d->djin[GT_DJIN_BIOME], "biome", "Biomes",
        "each biome's colors, shape and growth; its scopes are the biomes",
        GT_BIOME_TABLE, GT_BIOME_ROWS, GT_STAGE_WORLD, GT_SCOPING_NAMED);
    gt_internal_djin_describe(&d->djin[GT_DJIN_ROAD], "road", "Roads",
        "paths between places along the graph's edges",
        GT_ROAD_TABLE, GT_ROAD_ROWS, GT_STAGE_WORLD, GT_SCOPING_INSTANCES);
    gt_internal_djin_describe(&d->djin[GT_DJIN_DECOR], "decor", "Decor",
        "trees, rocks, flowers and the rest",
        GT_DECOR_TABLE, GT_DECOR_ROWS, GT_STAGE_WORLD, GT_SCOPING_INSTANCES);
    gt_internal_djin_describe(&d->djin[GT_DJIN_ROUTE], "route", "Routes",
        "a schematic map's stations and lines",
        GT_ROUTE_TABLE, GT_ROUTE_ROWS, GT_STAGE_WORLD, GT_SCOPING_NONE);
    gt_internal_djin_describe(&d->djin[GT_DJIN_COSMOS], "cosmos", "Cosmos",
        "the land wrapped onto worlds: a planet and its moons, a star "
        "system, or many; orbits, scenery, landings",
        GT_COSMOS_TABLE, GT_COSMOS_ROWS, GT_STAGE_WORLD,
        GT_SCOPING_INSTANCES);
    gt_internal_djin_describe(&d->djin[GT_DJIN_PATH], "path", "Paths",
        "how linear the course is: trails where every hex borders the "
        "next, side paths, cross paths, and how a site's own hexes lie",
        GT_PATH_TABLE, GT_PATH_ROWS, GT_STAGE_WORLD, GT_SCOPING_INSTANCES);
    gt_internal_djin_describe(&d->djin[GT_DJIN_FEATURE], "feature", "Features",
        "the wilds' landforms: valleys, ridges, canyons, mesas, buttes, "
        "plateaus, hills, peaks, volcanoes, dunes, craters, lakes, ponds, "
        "marshes, islands, glaciers and rivers",
        GT_FEATURE_TABLE, GT_FEATURE_ROWS, GT_STAGE_WORLD,
        GT_SCOPING_INSTANCES);

    d->djin[GT_DJIN_BIOME].scope_names = GT_BIOME_NAMES;
    d->djin[GT_DJIN_BIOME].scope_count = GT_BIOMES;
    gt_internal_biome_program(_state);
    d->djin[GT_DJIN_BIOME].program     = d->biome_program;

    for (int32_t i = 0; i < GT_DJINS; ++i)
    {
        const int32_t status = gt_djin_register_in(_state, &d->djin[i],
                                                   _registry, _message,
                                                   _capacity);

        if (status != GT_OK)
        {
            return status;
        }
    }

    return GT_OK;
}

struct gt_djin*
gt_genterp_djin_in(const struct gt_djin_state* _state,
                   int32_t                     _id)
{
    struct gt_internal_djins* d = gt_internal_djins_of(_state);

    return ( (d == NULL) ||
             (_id < 0)   ||
             (_id >= GT_DJINS) ) ? NULL : &d->djin[_id];
}

int32_t
gt_register(struct dj_option_env_registry* _registry,
            char*                          _message,
            size_t                         _capacity)
{
    return gt_register_in(gt_djin_state_current(), _registry, _message,
                          _capacity);
}

struct gt_djin*
gt_genterp_djin(int32_t _id)
{
    return gt_genterp_djin_in(gt_djin_state_current(), _id);
}

const char*
gt_biome_name(int32_t _biome)
{
    return ( (_biome < 0) ||
             (_biome >= GT_BIOMES) ) ? NULL : GT_BIOME_NAMES[_biome];
}

int32_t
gt_biome_built(int32_t _biome)
{
    return ( (_biome < 0) ||
             (_biome >= GT_BIOMES) ) ? 0 : GT_BIOME_BUILT[_biome];
}

const char*
gt_feature_kind_name(int32_t _kind)
{
    return ( (_kind < 0) ||
             (_kind >= GT_FK_KINDS) ) ? NULL : GT_FEATURE_KIND_NAMES[_kind];
}
