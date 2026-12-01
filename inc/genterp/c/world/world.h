/*******************************************************************************
* genterp [c]                                                            world.h
*
*   A world: what genterp generates from a template and the settings in
* force, as plain arrays any renderer can draw -- three.js through typed
* arrays over a wasm module's memory, a terminal, a file. Every record is
* made of 4-byte fields only, so a host reads it with one stride.
*
*   THE STAGES, each a djin of its own (world/djins.c has their rows):
*     layout   places every site and gate on the hex grid
*     terrain  the land: fields from the places' weights, noise, plateaus,
*              the range beyond the last rank, and each cell's biome
*     water    where land meets sea
*     biome    the biome table the terrain colors and the decor grow from
*     road     paths between places, along the graph's edges
*     decor    props: trees, rocks, flowers
*     route    a schematic map's stations and lines, for views that draw no
*              land
*     cosmos   the land wrapped onto worlds in space: a planet and its moons,
*              a star system, or many; their orbits, facets and landings
*     feature  the wilds' landforms: valleys, ridges, canyons, mesas, buttes,
*              plateaus, hills, peaks, volcanoes, craters, dunes, lakes,
*              ponds, marshes, islands, glaciers and rivers
*   and the djins `world` (seed, stages, size), `graph` (how a template
* maps to a graph) and `path` (how linear the course is: trails where every
* hex borders the next, side paths, cross paths, and a site's own hexes).
*
*   ONE WORLD. Djins are a program's, so a program generates one world at a
* time from one set of settings: gt_world_attach makes a world the one that
* settings naming cells ("terrain.c4_m12.lift=2") make instances in.
*
*
* path:      /inc/genterp/c/world/world.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.11.10
*                                                            revised: 2026.11.12
*******************************************************************************/

#ifndef GENTERP_C_WORLD_H
#define GENTERP_C_WORLD_H 1

/*
TABLE OF CONTENTS
=================
1.  THE DJINS
    ---------
    1.  gt_djin_id
    2.  Rows
    3.  Registering
2.  RECORDS
    -------
    1.  gt_cell
    2.  gt_place
    3.  gt_road
    4.  gt_prop
    5.  gt_area
    6.  gt_route
    7.  The cosmos: gt_body, gt_facet, gt_landing, gt_lane, gt_asteroid
    8.  Trails: gt_trail
    9.  Features: gt_feature
3.  THE WORLD
    ---------
    1.  gt_world
    2.  Lifecycle
    3.  Generating
    4.  Instances and chains
    5.  Describing
*/

// std
#include <stddef.h>  // size_t
// djinterp
#include <djinterp/c/option/option_env_registry.h>  // the djin registry
// genterp
#include "../genterp.h"            // framework root
#include "../core/arena.h"         // gt_arena, gt_vec
#include "../core/hex.h"           // gt_hex_map
#include "../core/strbuf.h"        // gt_strbuf
#include "../djin/djin.h"          // gt_djin
#include "../graph/graph.h"        // gt_graph
#include "../template/template.h"  // gt_template
// re_std
#include <re_std/c/cstdint/dstdint.h>  // int32_t, uint32_t


D_EXTERN_C_BEGIN


//==============================================================================
// 1.  THE DJINS
//==============================================================================


// 1.1    gt_djin_id
//------------------------------------------------------------------------------
// 1.1.1
// gt_djin_id
//   enum: genterp's own djins.
enum gt_djin_id
{
    GT_DJIN_WORLD   = 0,
    GT_DJIN_GRAPH   = 1,
    GT_DJIN_LAYOUT  = 2,
    GT_DJIN_TERRAIN = 3,
    GT_DJIN_WATER   = 4,
    GT_DJIN_BIOME   = 5,
    GT_DJIN_ROAD    = 6,
    GT_DJIN_DECOR   = 7,
    GT_DJIN_ROUTE   = 8,
    GT_DJIN_COSMOS  = 9,
    GT_DJIN_PATH    = 10,
    GT_DJIN_FEATURE = 11,
    GT_DJINS        = 12
};

// 1.2    Rows
//------------------------------------------------------------------------------
//   Each djin's rows, in table order: a stage reads row GT_TERRAIN_SIGMA of
// the terrain djin.

enum gt_world_row
{
    GT_WORLD_SEED, GT_WORLD_STAGES, GT_WORLD_CELL_LIMIT, GT_WORLD_ROWS
};

enum gt_graph_row
{
    GT_GRAPH_AREA_TYPES, GT_GRAPH_SITE_TYPES, GT_GRAPH_GATE_TYPES,
    GT_GRAPH_EDGE_TYPES, GT_GRAPH_NAME_ATTR, GT_GRAPH_TITLE_ATTR,
    GT_GRAPH_FROM_ATTR, GT_GRAPH_TO_ATTR, GT_GRAPH_TIER_ATTR,
    GT_GRAPH_ROUGHNESS_ATTR, GT_GRAPH_WEIGHT_ATTR, GT_GRAPH_NEED_ATTR,
    GT_GRAPH_ROWS
};

enum gt_layout_row
{
    GT_LAYOUT_KIND, GT_LAYOUT_SEED, GT_LAYOUT_DIRECTION, GT_LAYOUT_DEPTH_STEP,
    GT_LAYOUT_LATERAL_STEP, GT_LAYOUT_AREA_GAP, GT_LAYOUT_SITE_GAP,
    GT_LAYOUT_WANDER, GT_LAYOUT_WANDER_RATE, GT_LAYOUT_JITTER,
    GT_LAYOUT_RELAX, GT_LAYOUT_GATE_RADIUS, GT_LAYOUT_RADIUS, GT_LAYOUT_AT,
    GT_LAYOUT_ROWS
};

enum gt_terrain_row
{
    GT_TERRAIN_SEED, GT_TERRAIN_SIGMA, GT_TERRAIN_BASE, GT_TERRAIN_RISE,
    GT_TERRAIN_CURVE, GT_TERRAIN_TIER_SPAN, GT_TERRAIN_STEP,
    GT_TERRAIN_FREQUENCY, GT_TERRAIN_OCTAVES, GT_TERRAIN_LACUNARITY,
    GT_TERRAIN_GAIN, GT_TERRAIN_RELIEF, GT_TERRAIN_RELIEF_BASE,
    GT_TERRAIN_RELIEF_DIFFICULTY, GT_TERRAIN_RIDGE,
    GT_TERRAIN_RIDGE_FREQUENCY, GT_TERRAIN_PLATEAU_BLEND,
    GT_TERRAIN_PLATEAU_KEEP, GT_TERRAIN_SUMMIT_RISE, GT_TERRAIN_SUMMIT_REACH,
    GT_TERRAIN_LIFT, GT_TERRAIN_DIFFICULTY, GT_TERRAIN_TIER, GT_TERRAIN_BIOME,
    GT_TERRAIN_LADDER, GT_TERRAIN_WARP, GT_TERRAIN_WARP_FREQUENCY,
    GT_TERRAIN_CLIFF, GT_TERRAIN_SNOW, GT_TERRAIN_SNOW_JITTER,
    GT_TERRAIN_ROWS
};

enum gt_water_row
{
    GT_WATER_KIND, GT_WATER_MARGIN, GT_WATER_WARP, GT_WATER_FREQUENCY,
    GT_WATER_DEPTH, GT_WATER_SHELF, GT_WATER_BEACH, GT_WATER_LAKE,
    GT_WATER_EXTENT, GT_WATER_STATE, GT_WATER_ROWS
};

enum gt_biome_row
{
    GT_BIOME_GROUND, GT_BIOME_GROUND_ALT, GT_BIOME_GROUND_LIGHT,
    GT_BIOME_CLIFF, GT_BIOME_ROUGHNESS, GT_BIOME_RIDGE, GT_BIOME_SNOW_LINE,
    GT_BIOME_TREE, GT_BIOME_PINE, GT_BIOME_BUSH, GT_BIOME_FLOWER,
    GT_BIOME_ROCK, GT_BIOME_CACTUS, GT_BIOME_REED, GT_BIOME_FEATURES,
    GT_BIOME_ROWS
};

enum gt_road_row
{
    GT_ROAD_KIND, GT_ROAD_ALTERNATIVES, GT_ROAD_SLOPE_COST,
    GT_ROAD_WATER_COST, GT_ROAD_SITE_COST, GT_ROAD_REUSE,
    GT_ROAD_HEURISTIC, GT_ROAD_LIFT, GT_ROAD_ROWS
};

enum gt_decor_row
{
    GT_DECOR_SEED, GT_DECOR_DENSITY, GT_DECOR_TREELINE, GT_DECOR_SCALE_MIN,
    GT_DECOR_SCALE_MAX, GT_DECOR_SPREAD, GT_DECOR_ROCK_DIFFICULTY,
    GT_DECOR_ROCK_STEEP, GT_DECOR_CLUSTER, GT_DECOR_CLEAR_ROADS,
    GT_DECOR_ROWS
};

enum gt_route_row
{
    GT_ROUTE_GRID, GT_ROUTE_ANGLES, GT_ROUTE_BEND, GT_ROUTE_SPREAD,
    GT_ROUTE_ROWS
};

enum gt_cosmos_row
{
    // form
    GT_COSMOS_FORM, GT_COSMOS_SEED, GT_COSMOS_GROUP, GT_COSMOS_SYSTEMS,
    GT_COSMOS_SYSTEM, GT_COSMOS_SPREAD, GT_COSMOS_ARMS,
    // the worlds that hold the course
    GT_COSMOS_HOLDER, GT_COSMOS_RADIUS, GT_COSMOS_COVERAGE,
    GT_COSMOS_LATITUDE, GT_COSMOS_TESSELLATION, GT_COSMOS_RESOLUTION,
    GT_COSMOS_DETAIL, GT_COSMOS_RELIEF,
    // the wilds
    GT_COSMOS_OCEAN, GT_COSMOS_ROUGHNESS, GT_COSMOS_FREQUENCY,
    GT_COSMOS_OCTAVES, GT_COSMOS_ICE, GT_COSMOS_BLEND, GT_COSMOS_CRATERS,
    // systems
    GT_COSMOS_STAR, GT_COSMOS_STAR_RADIUS, GT_COSMOS_BINARY,
    GT_COSMOS_PLANETS, GT_COSMOS_GIANTS, GT_COSMOS_RINGS, GT_COSMOS_MOONS,
    GT_COSMOS_MOON_SIZE, GT_COSMOS_BELTS, GT_COSMOS_ASTEROIDS,
    GT_COSMOS_COMETS, GT_COSMOS_SCENERY,
    // orbits
    GT_COSMOS_FIRST_ORBIT, GT_COSMOS_SPACING, GT_COSMOS_ECCENTRICITY,
    GT_COSMOS_INCLINATION, GT_COSMOS_TILT, GT_COSMOS_YEAR, GT_COSMOS_DAY,
    // landing
    GT_COSMOS_GATES, GT_COSMOS_ALTITUDE, GT_COSMOS_LANE_STEP,
    GT_COSMOS_ROWS
};

enum gt_path_row
{
    // the trail
    GT_PATH_SEED, GT_PATH_LINEARITY, GT_PATH_BRANCH, GT_PATH_GAP,
    GT_PATH_WINDING, GT_PATH_DRIFT, GT_PATH_FOLLOW, GT_PATH_CLEARANCE,
    // side paths
    GT_PATH_SIDE, GT_PATH_FORK, GT_PATH_SIDE_REACH,
    // cross paths, loops and spurs
    GT_PATH_CROSS, GT_PATH_CROSSING, GT_PATH_SHORTCUTS, GT_PATH_SPURS,
    GT_PATH_SPUR_LENGTH,
    // a site's own hexes
    GT_PATH_FOOTPRINT,
    GT_PATH_ROWS
};

enum gt_feature_row
{
    // the wilds
    GT_FEATURE_SEED, GT_FEATURE_DENSITY, GT_FEATURE_SCALE,
    GT_FEATURE_CLEARANCE, GT_FEATURE_PLACE,
    // lines
    GT_FEATURE_VALLEYS, GT_FEATURE_VALLEY_WIDTH, GT_FEATURE_VALLEY_DEPTH,
    GT_FEATURE_VALLEY_LENGTH,
    GT_FEATURE_RIDGES, GT_FEATURE_RIDGE_WIDTH, GT_FEATURE_RIDGE_HEIGHT,
    GT_FEATURE_RIDGE_LENGTH, GT_FEATURE_RIDGE_BORDERS,
    GT_FEATURE_CANYONS, GT_FEATURE_CANYON_WIDTH, GT_FEATURE_CANYON_DEPTH,
    GT_FEATURE_CANYON_LENGTH,
    // raised ground
    GT_FEATURE_MESAS, GT_FEATURE_MESA_RADIUS, GT_FEATURE_MESA_HEIGHT,
    GT_FEATURE_BUTTES, GT_FEATURE_BUTTE_RADIUS, GT_FEATURE_BUTTE_HEIGHT,
    GT_FEATURE_PLATEAUS, GT_FEATURE_PLATEAU_RADIUS,
    GT_FEATURE_PLATEAU_HEIGHT,
    GT_FEATURE_HILLS, GT_FEATURE_HILL_RADIUS, GT_FEATURE_HILL_HEIGHT,
    GT_FEATURE_PEAKS, GT_FEATURE_PEAK_RADIUS, GT_FEATURE_PEAK_HEIGHT,
    GT_FEATURE_VOLCANOES, GT_FEATURE_VOLCANO_RADIUS,
    GT_FEATURE_VOLCANO_HEIGHT, GT_FEATURE_LAVA,
    GT_FEATURE_DUNES, GT_FEATURE_DUNE_RADIUS, GT_FEATURE_DUNE_HEIGHT,
    GT_FEATURE_DUNE_SPACING,
    // hollows
    GT_FEATURE_CRATERS, GT_FEATURE_CRATER_RADIUS, GT_FEATURE_CRATER_DEPTH,
    GT_FEATURE_CRATER_LAKES,
    // water and ice
    GT_FEATURE_LAKES, GT_FEATURE_LAKE_RADIUS, GT_FEATURE_LAKE_DEPTH,
    GT_FEATURE_PONDS, GT_FEATURE_POND_RADIUS, GT_FEATURE_POND_DEPTH,
    GT_FEATURE_MARSHES, GT_FEATURE_MARSH_RADIUS, GT_FEATURE_MARSH_WET,
    GT_FEATURE_ISLANDS, GT_FEATURE_ISLAND_RADIUS,
    GT_FEATURE_GLACIERS, GT_FEATURE_GLACIER_WIDTH,
    GT_FEATURE_GLACIER_LENGTH, GT_FEATURE_MELT,
    GT_FEATURE_RIVERS, GT_FEATURE_RIVER_LENGTH, GT_FEATURE_RIVER_DEPTH,
    GT_FEATURE_MEANDER, GT_FEATURE_FALLS, GT_FEATURE_RIVER_LAKES,
    GT_FEATURE_ROWS
};

// 1.2.1
// gt_biome
//   enum: the biomes, in the biome table's scope order.
enum gt_biome
{
    GT_BIOME_PLAINS, GT_BIOME_FOREST, GT_BIOME_DESERT, GT_BIOME_FOOTHILLS,
    GT_BIOME_ALPINE, GT_BIOME_TUNDRA, GT_BIOME_SWAMP, GT_BIOME_SAVANNA,
    GT_BIOME_MESA, GT_BIOME_VOLCANIC, GT_BIOMES
};

// 1.2.2
// GT_STAGE_LAYOUT_BIT .. GT_STAGE_FEATURE_BIT
//   constant: world.stages' bits.
#define GT_STAGE_LAYOUT_BIT  1
#define GT_STAGE_TERRAIN_BIT 2
#define GT_STAGE_WATER_BIT   4
#define GT_STAGE_BIOME_BIT   8
#define GT_STAGE_ROAD_BIT    16
#define GT_STAGE_DECOR_BIT   32
#define GT_STAGE_ROUTE_BIT   64
#define GT_STAGE_COSMOS_BIT  128
#define GT_STAGE_FEATURE_BIT 256

// 1.2.3
// gt_layout_kind
//   enum: layout.kind's values.
enum gt_layout_kind
{
    GT_LAYOUT_LAYERED, GT_LAYOUT_RADIAL, GT_LAYOUT_SPIRAL, GT_LAYOUT_GRID,
    GT_LAYOUT_FORCE,   // ruled, not built
    GT_LAYOUT_TRAIL,   // every place on a trail of hexes, each beside the next
    GT_LAYOUT_KIND_COUNT
};

// 1.2.4
// gt_footprint
//   enum: path.footprint's values: how a site's own hexes lie.
enum gt_footprint
{
    GT_FOOTPRINT_CLUSTER,  // a hexagon, child k in spiral slot k
    GT_FOOTPRINT_COIL,     // the same hexagon wound as one chain
    GT_FOOTPRINT_TRAIL,    // a winding chain, each hex beside the next
    GT_FOOTPRINT_LINE,     // a straight chain
    GT_FOOTPRINT_BRANCH,   // each hex beside the one it needs: forks, crosses
    GT_FOOTPRINTS
};

// 1.2.5
// gt_feature_kind
//   enum: what a feature is (GT_FK_: a feature's kind, apart from the
// feature djin's rows). A host names them by gt_feature_kind_name.
enum gt_feature_kind
{
    GT_FK_VALLEY, GT_FK_RIDGE, GT_FK_CANYON, GT_FK_MESA, GT_FK_BUTTE,
    GT_FK_PLATEAU, GT_FK_HILL, GT_FK_PEAK, GT_FK_VOLCANO, GT_FK_DUNES,
    GT_FK_CRATER, GT_FK_LAKE, GT_FK_POND, GT_FK_MARSH, GT_FK_ISLAND,
    GT_FK_GLACIER, GT_FK_RIVER, GT_FK_KINDS
};

// 1.3    Registering
//------------------------------------------------------------------------------

/**
 * @brief Registers genterp's twelve djins in a registry.
 *
 * @param[in,out] _registry  the registry; its room for djins
 *                           (D_CFG_OPTION_ENV_REGISTRY_DJINS) must hold them
 *                           and a program's own.
 * @param[out]    _message   why it failed; may be null.
 * @param[in]     _capacity  its room.
 * @return GT_OK, or as gt_djin_register.
 */
int32_t                gt_register(struct dj_option_env_registry* _registry,
                                   char*                          _message,
                                   size_t                         _capacity);
// one of genterp's djins
struct gt_djin*        gt_genterp_djin(int32_t _id);
// the same, of a named state: the state registered in, and the djin of a
// state (djin.h, gt_djin_state)
int32_t                gt_register_in(struct gt_djin_state*          _state,
                                      struct dj_option_env_registry* _registry,
                                      char*                          _message,
                                      size_t                         _capacity);
struct gt_djin*        gt_genterp_djin_in(const struct gt_djin_state* _state,
                                          int32_t                     _id);
// a biome's name, or null
const char*            gt_biome_name(int32_t _biome);
// whether a biome is built
int32_t                gt_biome_built(int32_t _biome);
// a feature kind's name ("lake"), or null
const char*            gt_feature_kind_name(int32_t _kind);


//==============================================================================
// 2.  RECORDS
//==============================================================================


// 2.1    gt_cell
//------------------------------------------------------------------------------
// 2.1.1
// GT_CELL_WATER .. GT_CELL_EDITED
//   constant: a cell's flags.
#define GT_CELL_WATER   1u
#define GT_CELL_SAND    2u
#define GT_CELL_SNOW    4u
#define GT_CELL_ROAD    8u
#define GT_CELL_CLIFF   16u
#define GT_CELL_PLAZA   32u
#define GT_CELL_GATE    64u
#define GT_CELL_EDITED  128u
#define GT_CELL_TRAIL     256u    // a trail's hex: the way between places
#define GT_CELL_JUNCTION  512u    // where trails meet or cross
#define GT_CELL_BRIDGE    1024u   // a way over running water: its height is
                                  // the deck's, its level the water's
#define GT_CELL_RIVER     2048u   // running water
#define GT_CELL_LAKE      4096u   // standing water above the sea
#define GT_CELL_FALLS     8192u   // a river drops from it: a waterfall
#define GT_CELL_ICE       16384u  // a glacier
#define GT_CELL_MARSH     32768u  // wet ground
#define GT_CELL_LAVA      65536u  // a volcano's fire; its level the lava's

// 2.1.2
// gt_cell
//   struct: one cell of the world: 16 fields of 4 bytes.
struct gt_cell
{
    int32_t  q;
    int32_t  r;
    float    x;           // its center
    float    z;
    float    height;      // its top; a water cell's is its floor's (the
                          // sea's below 0); a bridge's is its deck's
    float    steep;       // the most it stands above a neighbour
    float    mastery;     // the mastery field: 0 at the start, 1 the summit
    float    difficulty;  // the difficulty field
    int32_t  place;       // the place whose footprint it is in, or -1
    int32_t  slot;        // its place in that footprint, or -1
    int32_t  area;        // the area it belongs to (index into areas), or -1
    int32_t  biome;       // enum gt_biome
    int32_t  instance;    // its own instance, when settings named it; or -1
    uint32_t flags;       // GT_CELL_*
    uint32_t color;       // 0xRRGGBB: its ground, before a view tints it
    int32_t  near;        // the nearest place
};

// 2.2    gt_place
//------------------------------------------------------------------------------
// 2.2.1
// gt_place
//   struct: a site or a gate, placed: 16 fields of 4 bytes.
struct gt_place
{
    int32_t vertex;
    int32_t q;
    int32_t r;
    float   x;
    float   z;
    float   height;      // its plateau's
    int32_t radius;      // its footprint's
    int32_t area;        // index into areas, or -1
    int32_t rank;        // its layout rank: prerequisites deep
    int32_t first_slot;  // into slots: its footprint's cells, center first
    int32_t slot_count;
    int32_t gate;        // 1 for a gate
    float   mastery;
    float   difficulty;
    int32_t biome;
    int32_t pinned;      // 1 when layout.<instance>.at placed it
};

// 2.3    gt_road
//------------------------------------------------------------------------------
// 2.3.1
// gt_road
//   struct: a road along one edge, from place to place: a run of points.
struct gt_road
{
    int32_t edge;
    int32_t from;         // place
    int32_t to;           // place
    int32_t alt;          // 1 when the edge is one way of several
    int32_t first_point;  // into points: x, y, z each
    int32_t point_count;
    int32_t kind;         // 0 path, 1 straight
    int32_t reserved;
};

// 2.4    gt_prop
//------------------------------------------------------------------------------
// 2.4.1
// gt_prop_type
//   enum: what a prop is.
enum gt_prop_type
{
    GT_PROP_TREE, GT_PROP_PINE, GT_PROP_BUSH, GT_PROP_FLOWER, GT_PROP_ROCK,
    GT_PROP_CACTUS, GT_PROP_REED, GT_PROP_TYPES
};

// 2.4.2
// gt_prop
//   struct: one prop.
struct gt_prop
{
    int32_t type;      // enum gt_prop_type
    int32_t cell;
    float   x;
    float   y;
    float   z;
    float   scale;
    float   rotation;  // radians
    float   tint;      // [0, 1): a view's pick among its colors
};

// 2.5    gt_area
//------------------------------------------------------------------------------
// 2.5.1
// gt_area
//   struct: an area: its biome, its tier, where its label goes.
struct gt_area
{
    int32_t vertex;
    int32_t biome;
    float   tier;
    float   x;
    float   y;
    float   z;
    int32_t place_count;
    int32_t reserved;
};

// 2.6    gt_route
//------------------------------------------------------------------------------
// 2.6.1
// gt_route
//   struct: a schematic line along one edge: a run of route points, x and z
// each, between two stations.
struct gt_route
{
    int32_t edge;
    int32_t from;         // place
    int32_t to;           // place
    int32_t line;         // the area it belongs to, or -1
    int32_t first_point;  // into route_points
    int32_t point_count;
    int32_t alt;
    int32_t offset;       // its place among lines sharing a stretch
};

// 2.7    The cosmos
//------------------------------------------------------------------------------
//   What the cosmos stage makes. A body's position is not kept: it is an
// orbit, which a renderer turns into a position at any time t (seconds):
// the mean anomaly is phase + 2 pi t / period; Kepler's equation gives the
// eccentric anomaly; the point on the ellipse in the orbit's plane is turned
// by the inclination about the line of nodes, which stands at `node` from
// +x in the parent's plane (x, z), and added to the parent's position. A
// body spins about its axis, tilted by `tilt` toward +x, by spin + 2 pi t /
// day radians; a locked body (day 0) keeps one face to its parent.
//   A facet's x, y, z are a unit vector in its body's frame (+y its axis); it
// stands at radius + height * relief from the body's center.

// 2.7.1
// gt_body_kind
//   enum: what a body is.
enum gt_body_kind
{
    GT_BODY_CORE,     // a system's center: what its stars and planets circle
    GT_BODY_STAR,
    GT_BODY_PLANET,   // a rocky world, tessellated
    GT_BODY_GIANT,    // a gas giant, drawn smooth; maybe ringed
    GT_BODY_MOON,     // a rocky world circling a planet or a giant
    GT_BODY_BELT,     // asteroids on a band about its parent
    GT_BODY_COMET,
    GT_BODY_KINDS
};

// 2.7.2
// gt_surface
//   enum: what a rocky world's wilds are like: its sea, its ground, its sky.
enum gt_surface
{
    GT_SURFACE_TERRAN, GT_SURFACE_OCEAN, GT_SURFACE_DESERT, GT_SURFACE_ICE,
    GT_SURFACE_LAVA, GT_SURFACE_BARREN, GT_SURFACES
};

// 2.7.3
// gt_star_class
//   enum: a star's color and size; a body's type when it is a star.
enum gt_star_class
{
    GT_STAR_AUTO, GT_STAR_RED, GT_STAR_ORANGE, GT_STAR_YELLOW, GT_STAR_WHITE,
    GT_STAR_BLUE, GT_STAR_CLASSES
};

// 2.7.4
// gt_tessellation
//   enum: what a world is made of; -1 for a body drawn smooth.
enum gt_tessellation
{
    GT_TESS_HEX, GT_TESS_QUAD, GT_TESS_VOXEL, GT_TESS_POINTS, GT_TESSELLATIONS
};

// 2.7.5
// GT_BODY_COURSE .. GT_BODY_LOCKED
//   constant: a body's flags.
#define GT_BODY_COURSE  1u  // it holds course land
#define GT_BODY_HOME    2u  // the planet form's world
#define GT_BODY_LOCKED  4u  // it keeps one face to its parent

// 2.7.6
// GT_FACET_*
//   constant: a facet's flags. The first seven are its cell's (GT_CELL_*).
#define GT_FACET_WATER   1u
#define GT_FACET_SAND    2u
#define GT_FACET_SNOW    4u
#define GT_FACET_ROAD    8u
#define GT_FACET_CLIFF   16u
#define GT_FACET_PLAZA   32u
#define GT_FACET_GATE    64u
#define GT_FACET_LAND    256u    // it shows the land's terrain
#define GT_FACET_COURSE  512u    // ... and the course: its cell is the body's
#define GT_FACET_ICE     1024u
#define GT_FACET_LAVA    2048u
#define GT_FACET_CRATER  4096u
#define GT_FACET_SITE    8192u   // a place stands on it
#define GT_FACET_TILE    16384u  // a place's footprint slot is it
#define GT_FACET_TRAIL   32768u  // its cell is a trail's
#define GT_FACET_POOL    65536u  // water above the sea: a lake, a river;
                                 // its height is the water's

// 2.7.7
// gt_body
//   struct: a star, a world, a moon, a belt, a comet: 28 fields of 4 bytes.
struct gt_body
{
    int32_t  kind;          // enum gt_body_kind
    int32_t  type;          // gt_surface; a star's gt_star_class; a giant's
                            // palette (0 banded, 1 ice, 2 golden)
    int32_t  parent;        // the body it circles, or -1
    int32_t  system;        // its system: its core's place among the cores
    int32_t  area;          // the area whose land it holds, or -1 (the home
                            // holds every area no moon holds)
    uint32_t flags;         // GT_BODY_*
    int32_t  tessellation;  // enum gt_tessellation, or -1: smooth
    int32_t  resolution;    // its tessellation's frequency
    int32_t  first_facet;   // into facets
    int32_t  facet_count;
    float    radius;        // world units; a belt's half-width
    float    orbit;         // the semi-major axis about its parent
    float    eccentricity;
    float    inclination;   // radians
    float    node;          // radians
    float    phase;         // the mean anomaly at time 0, radians
    float    period;        // seconds round its parent; 0: it stands still
    float    tilt;          // radians
    float    day;           // seconds to turn once; 0: locked
    float    spin;          // its turn at time 0, radians
    float    relief;        // world units for a land height unit
    float    haze;          // its atmosphere's depth, in radii; 0: none
    uint32_t color;         // 0xRRGGBB: a star's light, a giant's bands,
                            // a world's sea
    uint32_t color_alt;     // a giant's other bands; a world's deep sea
    uint32_t atmosphere;    // 0xRRGGBB
    float    ring_inner;    // its rings, in radii; 0: none
    float    ring_outer;
    uint32_t ring_color;
};

// 2.7.8
// gt_facet
//   struct: one piece of a world's surface: 16 fields of 4 bytes.
struct gt_facet
{
    float    x;             // its center: a unit vector in its body's frame
    float    y;
    float    z;
    float    size;          // its angular radius, radians
    float    height;        // in land height units above the sea; water's
                            // is its floor's
    int32_t  body;
    int32_t  cell;          // the land cell whose course it carries, or -1
    int32_t  place;         // that cell's place, slot and area; or -1
    int32_t  slot;
    int32_t  area;
    int32_t  biome;         // enum gt_biome, or -1: sea, or bare rock
    uint32_t flags;         // GT_FACET_*
    uint32_t color;         // 0xRRGGBB: its ground, before a view tints it
    int32_t  first_corner;  // into corners, or -1
    int32_t  corner_count;  // 5 or 6 (hex), 4 (quad), 0 (voxel, points)
    int32_t  axis;          // a voxel's face, 0..5 (+x -x +y -y +z -z); or -1
};

// 2.7.9
// gt_landing
//   struct: where a place stands in space, one for each place, in places'
// order: on a facet of its world, or on an orbit about it.
struct gt_landing
{
    int32_t place;
    int32_t body;
    int32_t facet;          // the facet it stands on, or -1 in orbit
    int32_t first_slot;     // into landing_slots: a facet for each of its
    int32_t slot_count;     // footprint's slots (-1 in orbit)
    int32_t orbit;          // 1 for a station circling its body
    float   altitude;       // a station's height above the ground, in radii
    float   phase;          // a station's angle along its orbit, radians
};

// 2.7.10
// gt_lane
//   struct: an edge between two places: over the ground of one world, as a
// run of lane points (x, y, z on the body, then a height), or through space.
struct gt_lane
{
    int32_t edge;
    int32_t from;           // place
    int32_t to;             // place
    int32_t from_body;
    int32_t to_body;
    int32_t first_point;    // into lane_points
    int32_t point_count;    // 0 through space
    int32_t alt;
};

// 2.7.11
// gt_asteroid
//   struct: one asteroid of a belt.
struct gt_asteroid
{
    int32_t  belt;          // its belt: a body
    float    distance;      // from the belt's parent
    float    angle;         // along the belt at time 0, radians
    float    lift;          // above or below the belt's plane
    float    size;
    float    spin;          // radians a second
    uint32_t shape;         // a seed for its shape
    uint32_t color;
};

// 2.8    Trails
//------------------------------------------------------------------------------
//   The layout's plan of the ways between places, made before there is any
// land: layout.kind=trail lays every place on trails of hexes, each beside
// the next; the terrain stage then raises them, and the road stage lays an
// edge's road along its trail.

// 2.8.1
// gt_trail_kind
//   enum: the part a trail plays.
enum gt_trail_kind
{
    GT_TRAIL_TRUNK,     // the main way, in course order
    GT_TRAIL_SIDE,      // a side path: off the main way to a place
    GT_TRAIL_CROSS,     // an edge the trail does not follow, laid on its own
    GT_TRAIL_SHORTCUT,  // a loop: joins two near places the course does not
    GT_TRAIL_SPUR,      // a dead end, to a lookout
    GT_TRAIL_THROUGH,   // an edge between two places one of which is on the
                        // other's way: it follows the way laid, through the
                        // places between
    GT_TRAIL_KINDS
};

// 2.8.2
// gt_trail
//   struct: one trail: the hexes between two footprints, in order from the
// one it leaves. Two footprints that touch have a trail of no hexes.
struct gt_trail
{
    int32_t from;       // place
    int32_t to;         // place; -1 for a spur
    int32_t edge;       // the graph edge it serves, or -1
    int32_t kind;       // enum gt_trail_kind
    int32_t first_hex;  // into trail_hexes: q, r each
    int32_t hex_count;
    int32_t from_q;     // the footprint's hex it leaves
    int32_t from_r;
    int32_t to_q;       // the footprint's hex it reaches (a spur's last)
    int32_t to_r;
};

// 2.9    Features
//------------------------------------------------------------------------------
//   The wilds' landforms, made by the feature stage within the terrain: it
// shapes ground the course does not stand on. A cell's water stands at its
// level (levels: one a cell), and cell_features names the feature it is part
// of.

// 2.9.1
// gt_feature
//   struct: one feature: 12 fields of 4 bytes.
struct gt_feature
{
    int32_t  kind;        // enum gt_feature_kind: GT_FK_*
    int32_t  cell;        // its center; a line's start; a river's source
    int32_t  end;         // a line's end, a river's mouth; else its center
    int32_t  area;        // the area it lies in, or -1
    int32_t  first_cell;  // into feature_cells
    int32_t  cell_count;
    float    x;           // where its label goes
    float    y;
    float    z;
    float    size;        // its radius, or its length, in cells
    float    level;       // a water body's surface; else its highest
    uint32_t name;        // the seed its name is made from
};


//==============================================================================
// 3.  THE WORLD
//==============================================================================


// 3.1    gt_world
//------------------------------------------------------------------------------
// 3.1.1
// gt_world
//   struct: the template, its graph, the instances settings can name, and
// what was generated.
struct gt_world
{
    // the djins' state it reads its settings from: the state in use when
    // it was attached (gt_world_attach), so that what it does never
    // reaches another world's
    struct gt_djin_state* djins;

    // what it is generated from
    struct gt_template tmpl;
    struct gt_graph    graph;
    char*              text;           // the template's text, kept
    int32_t            loaded;         // 1 once a template read and built

    // the instances: the graph's, then cells settings have named
    struct gt_vec      instances;      // const char*
    struct gt_arena    instance_text;
    struct gt_hex_map  cell_instances; // cell -> instance index
    uint32_t           graph_instances;

    // what was generated
    struct gt_vec      cells;          // struct gt_cell
    struct gt_vec      places;         // struct gt_place
    struct gt_vec      slots;          // int32_t: a footprint's cells
    struct gt_vec      roads;          // struct gt_road
    struct gt_vec      points;         // float x, y, z
    struct gt_vec      props;          // struct gt_prop
    struct gt_vec      areas;          // struct gt_area
    struct gt_vec      routes;         // struct gt_route
    struct gt_vec      route_points;   // float x, z
    struct gt_vec      stations;       // float x, z: one per place
    struct gt_vec      bodies;         // struct gt_body
    struct gt_vec      facets;         // struct gt_facet
    struct gt_vec      corners;        // float x, y, z: facets' corners
    struct gt_vec      landings;       // struct gt_landing: one per place
    struct gt_vec      landing_slots;  // int32_t: a facet, or -1
    struct gt_vec      lanes;          // struct gt_lane
    struct gt_vec      lane_points;    // float x, y, z, height
    struct gt_vec      asteroids;      // struct gt_asteroid
    struct gt_vec      slot_hexes;     // int32_t q, r: each footprint's hexes,
                                       // by slot, as the layout planned them
    struct gt_vec      trails;         // struct gt_trail
    struct gt_vec      trail_hexes;    // int32_t q, r
    struct gt_vec      levels;         // float: a cell's water surface; its
                                       // height where it is dry
    struct gt_vec      cell_features;  // int32_t: a cell's feature, or -1
    struct gt_vec      features;       // struct gt_feature
    struct gt_vec      feature_cells;  // int32_t: a feature's cells
    struct gt_vec      feature_keys;   // int32_t: a feature's place among
                                       // those its area plans of its kind,
                                       // from 1; 0 for one that follows
                                       // from another; -1 for a cell's own.
                                       // Not hashed: what names it
                                       // (gt_world_feature_key)
    uint32_t           cosmos_seed;    // the cosmos's names are made from it
    int32_t            home;           // the body the course starts on, or -1
    struct gt_hex_map  index;          // cell coordinates -> cell
    int32_t*           place_of;       // vertex -> place, or -1
    uint32_t           place_of_count;

    // its extent
    float              min_x;
    float              max_x;
    float              min_z;
    float              max_z;
    float              max_height;
    uint32_t           hash;           // of everything generated
    uint32_t           generation;     // how many times it was generated

    int32_t            status;
    char               error[256];
};

// 3.2    Lifecycle
//------------------------------------------------------------------------------

// an empty world
void    gt_world_init(struct gt_world* _world);
// gives a world's memory back
void    gt_world_free(struct gt_world* _world);
// makes it the world settings naming cells make instances in
void    gt_world_attach(struct gt_world* _world);
// the same, in a named state (djin.h, gt_djin_state)
void    gt_world_attach_in(struct gt_world*      _world,
                           struct gt_djin_state* _state);
// the djins' state a world reads: the one it was attached in, or, before
// it is attached, the state in use
struct gt_djin_state* gt_world_djins(const struct gt_world* _world);
// one of genterp's djins, as a world reads it
struct gt_djin*       gt_world_djin(const struct gt_world* _world,
                                    int32_t                _id);

/**
 * @brief Reads a template and builds its graph, by the graph djin's mapping.
 *        The instances become the graph's (cells named before are named
 *        again when a setting names them).
 *
 * @return GT_OK; GT_ERR_PARSE or GT_ERR_GRAPH with error set; GT_ERR_MEMORY.
 */
int32_t gt_world_load(struct gt_world* _world,
                      const char*      _text,
                      size_t           _size);
// builds the graph again from the kept template: after the graph djin
// changed
int32_t gt_world_rebuild(struct gt_world* _world);

// 3.3    Generating
//------------------------------------------------------------------------------

/**
 * @brief Generates the world from the graph and the settings in force,
 *        running the stages world.stages names.
 *
 * @return GT_OK; GT_ERR_EMPTY with nothing loaded; GT_ERR_CAPACITY past
 *         world.cell_limit; GT_ERR_MEMORY. error says why.
 */
int32_t gt_world_generate(struct gt_world* _world);

// 3.4    Instances and chains
//------------------------------------------------------------------------------

// the instance of cell (q, r), made when _make is 1; or -1
int32_t     gt_world_cell_instance(struct gt_world* _world,
                                   int32_t          _q,
                                   int32_t          _r,
                                   int32_t          _make);
// an instance's name
const char* gt_world_instance(const struct gt_world* _world,
                              int32_t                _index);
// how many instances
uint32_t    gt_world_instance_count(const struct gt_world* _world);
// a vertex's chain: itself, then its containers out to the outermost;
// how many were written
uint32_t    gt_world_vertex_chain(const struct gt_world* _world,
                                  int32_t                _vertex,
                                  int32_t*               _chain,
                                  uint32_t               _capacity);
// a cell's chain: its own instance, then its tile's or its area's chain
uint32_t    gt_world_cell_chain(const struct gt_world* _world,
                                int32_t                _cell,
                                int32_t*               _chain,
                                uint32_t               _capacity);
// an edge's chain: its own instance, then its target's chain
uint32_t    gt_world_edge_chain(const struct gt_world* _world,
                                int32_t                _edge,
                                int32_t*               _chain,
                                uint32_t               _capacity);
// a cell by coordinates, or -1
int32_t     gt_world_cell_at(const struct gt_world* _world,
                             int32_t                _q,
                             int32_t                _r);
// a body's name: its area's title, the course's for the home, or one made
// from the seed for scenery ("Varo", "Varo c", "Varo c II"); how long it is
size_t      gt_world_body_name(const struct gt_world* _world,
                               int32_t                _body,
                               char*                  _out,
                               size_t                 _capacity);
// a feature's name, made from its seed and kind ("Lake Ilo", "Varo Falls",
// "Mount Teshu"); how long it is
size_t      gt_world_feature_name(const struct gt_world* _world,
                                  int32_t                _feature,
                                  char*                  _out,
                                  size_t                 _capacity);
// a feature's key: what a setting names it by, and what it draws a spread
// for -- its kind, its area's instance and its place among those the area
// plans of that kind, "volcano_algebra_2"; the cell's name for one a cell's
// own setting placed, "c3_m12"; "" for one that follows from another, a
// river from a canyon or a crater's lake, which reads its area's. A key is
// made an instance when a setting first names it, as a cell's name is:
// "feature.volcano_algebra_2.volcano_height=9". How long it is
size_t      gt_world_feature_key(const struct gt_world* _world,
                                 int32_t                _feature,
                                 char*                  _out,
                                 size_t                 _capacity);
// the instance of a name, or -1
int32_t     gt_world_find_instance(const struct gt_world* _world,
                                   const char*            _name);

// 3.5    Describing
//------------------------------------------------------------------------------

// a few lines: counts, extent, hash
void gt_world_summary(const struct gt_world* _world,
                      struct gt_strbuf*      _out);
// the graph as JSON: vertices with their attributes, edges, instances
void gt_world_graph_json(const struct gt_world* _world,
                         struct gt_strbuf*      _out);
// everything generated as JSON, for a host that cannot read the arrays
// themselves: a server, a file, another language
void gt_world_json(const struct gt_world* _world,
                   struct gt_strbuf*      _out);


D_EXTERN_C_END


#endif  // GENTERP_C_WORLD_H
