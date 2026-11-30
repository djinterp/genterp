/*******************************************************************************
* genterp [c/modules/world]                                            records.c
*
*   The world's tables, each with its field list, and version 1's hash taken
* through them.
*
*
* path:      /src/genterp/c/modules/world/records.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.11.16
*******************************************************************************/

#include "../../../../../inc/genterp/c/modules/world/records.h"

// std
#include <stddef.h>  // offsetof


//==============================================================================
// 1.  THE FIELD LISTS
//==============================================================================
// Every record a world holds is of 4-byte fields: a list's size is four
// times its count, and each struct is held to that below.

// struct gt_cell
static const struct dj_field GT_INTERNAL_CELL_FIELDS[] =
{
    D_FIELD(struct gt_cell, q, D_FIELD_I32),
    D_FIELD(struct gt_cell, r, D_FIELD_I32),
    D_FIELD(struct gt_cell, x, D_FIELD_F32),
    D_FIELD(struct gt_cell, z, D_FIELD_F32),
    D_FIELD(struct gt_cell, height, D_FIELD_F32),
    D_FIELD(struct gt_cell, steep, D_FIELD_F32),
    D_FIELD(struct gt_cell, mastery, D_FIELD_F32),
    D_FIELD(struct gt_cell, difficulty, D_FIELD_F32),
    D_FIELD(struct gt_cell, place, D_FIELD_I32),
    D_FIELD(struct gt_cell, slot, D_FIELD_I32),
    D_FIELD(struct gt_cell, area, D_FIELD_I32),
    D_FIELD(struct gt_cell, biome, D_FIELD_I32),
    D_FIELD(struct gt_cell, instance, D_FIELD_I32),
    D_FIELD(struct gt_cell, flags, D_FIELD_U32),
    D_FIELD(struct gt_cell, color, D_FIELD_U32),
    D_FIELD(struct gt_cell, near, D_FIELD_I32)
};

D_RECORD_SIZE_IS(struct gt_cell, 64u);

// struct gt_place
static const struct dj_field GT_INTERNAL_PLACE_FIELDS[] =
{
    D_FIELD(struct gt_place, vertex, D_FIELD_I32),
    D_FIELD(struct gt_place, q, D_FIELD_I32),
    D_FIELD(struct gt_place, r, D_FIELD_I32),
    D_FIELD(struct gt_place, x, D_FIELD_F32),
    D_FIELD(struct gt_place, z, D_FIELD_F32),
    D_FIELD(struct gt_place, height, D_FIELD_F32),
    D_FIELD(struct gt_place, radius, D_FIELD_I32),
    D_FIELD(struct gt_place, area, D_FIELD_I32),
    D_FIELD(struct gt_place, rank, D_FIELD_I32),
    D_FIELD(struct gt_place, first_slot, D_FIELD_I32),
    D_FIELD(struct gt_place, slot_count, D_FIELD_I32),
    D_FIELD(struct gt_place, gate, D_FIELD_I32),
    D_FIELD(struct gt_place, mastery, D_FIELD_F32),
    D_FIELD(struct gt_place, difficulty, D_FIELD_F32),
    D_FIELD(struct gt_place, biome, D_FIELD_I32),
    D_FIELD(struct gt_place, pinned, D_FIELD_I32)
};

D_RECORD_SIZE_IS(struct gt_place, 64u);

// struct gt_prop
static const struct dj_field GT_INTERNAL_PROP_FIELDS[] =
{
    D_FIELD(struct gt_prop, type, D_FIELD_I32),
    D_FIELD(struct gt_prop, cell, D_FIELD_I32),
    D_FIELD(struct gt_prop, x, D_FIELD_F32),
    D_FIELD(struct gt_prop, y, D_FIELD_F32),
    D_FIELD(struct gt_prop, z, D_FIELD_F32),
    D_FIELD(struct gt_prop, scale, D_FIELD_F32),
    D_FIELD(struct gt_prop, rotation, D_FIELD_F32),
    D_FIELD(struct gt_prop, tint, D_FIELD_F32)
};

D_RECORD_SIZE_IS(struct gt_prop, 32u);

// struct gt_body
static const struct dj_field GT_INTERNAL_BODY_FIELDS[] =
{
    D_FIELD(struct gt_body, kind, D_FIELD_I32),
    D_FIELD(struct gt_body, type, D_FIELD_I32),
    D_FIELD(struct gt_body, parent, D_FIELD_I32),
    D_FIELD(struct gt_body, system, D_FIELD_I32),
    D_FIELD(struct gt_body, area, D_FIELD_I32),
    D_FIELD(struct gt_body, flags, D_FIELD_U32),
    D_FIELD(struct gt_body, tessellation, D_FIELD_I32),
    D_FIELD(struct gt_body, resolution, D_FIELD_I32),
    D_FIELD(struct gt_body, first_facet, D_FIELD_I32),
    D_FIELD(struct gt_body, facet_count, D_FIELD_I32),
    D_FIELD(struct gt_body, radius, D_FIELD_F32),
    D_FIELD(struct gt_body, orbit, D_FIELD_F32),
    D_FIELD(struct gt_body, eccentricity, D_FIELD_F32),
    D_FIELD(struct gt_body, inclination, D_FIELD_F32),
    D_FIELD(struct gt_body, node, D_FIELD_F32),
    D_FIELD(struct gt_body, phase, D_FIELD_F32),
    D_FIELD(struct gt_body, period, D_FIELD_F32),
    D_FIELD(struct gt_body, tilt, D_FIELD_F32),
    D_FIELD(struct gt_body, day, D_FIELD_F32),
    D_FIELD(struct gt_body, spin, D_FIELD_F32),
    D_FIELD(struct gt_body, relief, D_FIELD_F32),
    D_FIELD(struct gt_body, haze, D_FIELD_F32),
    D_FIELD(struct gt_body, color, D_FIELD_U32),
    D_FIELD(struct gt_body, color_alt, D_FIELD_U32),
    D_FIELD(struct gt_body, atmosphere, D_FIELD_U32),
    D_FIELD(struct gt_body, ring_inner, D_FIELD_F32),
    D_FIELD(struct gt_body, ring_outer, D_FIELD_F32),
    D_FIELD(struct gt_body, ring_color, D_FIELD_U32)
};

D_RECORD_SIZE_IS(struct gt_body, 112u);

// struct gt_facet
static const struct dj_field GT_INTERNAL_FACET_FIELDS[] =
{
    D_FIELD(struct gt_facet, x, D_FIELD_F32),
    D_FIELD(struct gt_facet, y, D_FIELD_F32),
    D_FIELD(struct gt_facet, z, D_FIELD_F32),
    D_FIELD(struct gt_facet, size, D_FIELD_F32),
    D_FIELD(struct gt_facet, height, D_FIELD_F32),
    D_FIELD(struct gt_facet, body, D_FIELD_I32),
    D_FIELD(struct gt_facet, cell, D_FIELD_I32),
    D_FIELD(struct gt_facet, place, D_FIELD_I32),
    D_FIELD(struct gt_facet, slot, D_FIELD_I32),
    D_FIELD(struct gt_facet, area, D_FIELD_I32),
    D_FIELD(struct gt_facet, biome, D_FIELD_I32),
    D_FIELD(struct gt_facet, flags, D_FIELD_U32),
    D_FIELD(struct gt_facet, color, D_FIELD_U32),
    D_FIELD(struct gt_facet, first_corner, D_FIELD_I32),
    D_FIELD(struct gt_facet, corner_count, D_FIELD_I32),
    D_FIELD(struct gt_facet, axis, D_FIELD_I32)
};

D_RECORD_SIZE_IS(struct gt_facet, 64u);

// struct gt_landing
static const struct dj_field GT_INTERNAL_LANDING_FIELDS[] =
{
    D_FIELD(struct gt_landing, place, D_FIELD_I32),
    D_FIELD(struct gt_landing, body, D_FIELD_I32),
    D_FIELD(struct gt_landing, facet, D_FIELD_I32),
    D_FIELD(struct gt_landing, first_slot, D_FIELD_I32),
    D_FIELD(struct gt_landing, slot_count, D_FIELD_I32),
    D_FIELD(struct gt_landing, orbit, D_FIELD_I32),
    D_FIELD(struct gt_landing, altitude, D_FIELD_F32),
    D_FIELD(struct gt_landing, phase, D_FIELD_F32)
};

D_RECORD_SIZE_IS(struct gt_landing, 32u);

// struct gt_lane
static const struct dj_field GT_INTERNAL_LANE_FIELDS[] =
{
    D_FIELD(struct gt_lane, edge, D_FIELD_I32),
    D_FIELD(struct gt_lane, from, D_FIELD_I32),
    D_FIELD(struct gt_lane, to, D_FIELD_I32),
    D_FIELD(struct gt_lane, from_body, D_FIELD_I32),
    D_FIELD(struct gt_lane, to_body, D_FIELD_I32),
    D_FIELD(struct gt_lane, first_point, D_FIELD_I32),
    D_FIELD(struct gt_lane, point_count, D_FIELD_I32),
    D_FIELD(struct gt_lane, alt, D_FIELD_I32)
};

D_RECORD_SIZE_IS(struct gt_lane, 32u);

// struct gt_asteroid
static const struct dj_field GT_INTERNAL_ASTEROID_FIELDS[] =
{
    D_FIELD(struct gt_asteroid, belt, D_FIELD_I32),
    D_FIELD(struct gt_asteroid, distance, D_FIELD_F32),
    D_FIELD(struct gt_asteroid, angle, D_FIELD_F32),
    D_FIELD(struct gt_asteroid, lift, D_FIELD_F32),
    D_FIELD(struct gt_asteroid, size, D_FIELD_F32),
    D_FIELD(struct gt_asteroid, spin, D_FIELD_F32),
    D_FIELD(struct gt_asteroid, shape, D_FIELD_U32),
    D_FIELD(struct gt_asteroid, color, D_FIELD_U32)
};

D_RECORD_SIZE_IS(struct gt_asteroid, 32u);

// struct gt_road
static const struct dj_field GT_INTERNAL_ROAD_FIELDS[] =
{
    D_FIELD(struct gt_road, edge, D_FIELD_I32),
    D_FIELD(struct gt_road, from, D_FIELD_I32),
    D_FIELD(struct gt_road, to, D_FIELD_I32),
    D_FIELD(struct gt_road, alt, D_FIELD_I32),
    D_FIELD(struct gt_road, first_point, D_FIELD_I32),
    D_FIELD(struct gt_road, point_count, D_FIELD_I32),
    D_FIELD(struct gt_road, kind, D_FIELD_I32),
    D_FIELD(struct gt_road, reserved, D_FIELD_I32)
};

D_RECORD_SIZE_IS(struct gt_road, 32u);

// struct gt_area
static const struct dj_field GT_INTERNAL_AREA_FIELDS[] =
{
    D_FIELD(struct gt_area, vertex, D_FIELD_I32),
    D_FIELD(struct gt_area, biome, D_FIELD_I32),
    D_FIELD(struct gt_area, tier, D_FIELD_F32),
    D_FIELD(struct gt_area, x, D_FIELD_F32),
    D_FIELD(struct gt_area, y, D_FIELD_F32),
    D_FIELD(struct gt_area, z, D_FIELD_F32),
    D_FIELD(struct gt_area, place_count, D_FIELD_I32),
    D_FIELD(struct gt_area, reserved, D_FIELD_I32)
};

D_RECORD_SIZE_IS(struct gt_area, 32u);

// struct gt_route
static const struct dj_field GT_INTERNAL_ROUTE_FIELDS[] =
{
    D_FIELD(struct gt_route, edge, D_FIELD_I32),
    D_FIELD(struct gt_route, from, D_FIELD_I32),
    D_FIELD(struct gt_route, to, D_FIELD_I32),
    D_FIELD(struct gt_route, line, D_FIELD_I32),
    D_FIELD(struct gt_route, first_point, D_FIELD_I32),
    D_FIELD(struct gt_route, point_count, D_FIELD_I32),
    D_FIELD(struct gt_route, alt, D_FIELD_I32),
    D_FIELD(struct gt_route, offset, D_FIELD_I32)
};

D_RECORD_SIZE_IS(struct gt_route, 32u);

// struct gt_trail
static const struct dj_field GT_INTERNAL_TRAIL_FIELDS[] =
{
    D_FIELD(struct gt_trail, from, D_FIELD_I32),
    D_FIELD(struct gt_trail, to, D_FIELD_I32),
    D_FIELD(struct gt_trail, edge, D_FIELD_I32),
    D_FIELD(struct gt_trail, kind, D_FIELD_I32),
    D_FIELD(struct gt_trail, first_hex, D_FIELD_I32),
    D_FIELD(struct gt_trail, hex_count, D_FIELD_I32),
    D_FIELD(struct gt_trail, from_q, D_FIELD_I32),
    D_FIELD(struct gt_trail, from_r, D_FIELD_I32),
    D_FIELD(struct gt_trail, to_q, D_FIELD_I32),
    D_FIELD(struct gt_trail, to_r, D_FIELD_I32)
};

D_RECORD_SIZE_IS(struct gt_trail, 40u);

// struct gt_feature
static const struct dj_field GT_INTERNAL_FEATURE_FIELDS[] =
{
    D_FIELD(struct gt_feature, kind, D_FIELD_I32),
    D_FIELD(struct gt_feature, cell, D_FIELD_I32),
    D_FIELD(struct gt_feature, end, D_FIELD_I32),
    D_FIELD(struct gt_feature, area, D_FIELD_I32),
    D_FIELD(struct gt_feature, first_cell, D_FIELD_I32),
    D_FIELD(struct gt_feature, cell_count, D_FIELD_I32),
    D_FIELD(struct gt_feature, x, D_FIELD_F32),
    D_FIELD(struct gt_feature, y, D_FIELD_F32),
    D_FIELD(struct gt_feature, z, D_FIELD_F32),
    D_FIELD(struct gt_feature, size, D_FIELD_F32),
    D_FIELD(struct gt_feature, level, D_FIELD_F32),
    D_FIELD(struct gt_feature, name, D_FIELD_U32)
};

D_RECORD_SIZE_IS(struct gt_feature, 48u);

// rows that have no struct
static const struct dj_field GT_INTERNAL_XYZ_FIELDS[] =
{
    D_FIELD_AT("x", D_FIELD_F32, 0u, 1u),
    D_FIELD_AT("y", D_FIELD_F32, 4u, 1u),
    D_FIELD_AT("z", D_FIELD_F32, 8u, 1u)
};

static const struct dj_field GT_INTERNAL_XZ_FIELDS[] =
{
    D_FIELD_AT("x", D_FIELD_F32, 0u, 1u),
    D_FIELD_AT("z", D_FIELD_F32, 4u, 1u)
};

static const struct dj_field GT_INTERNAL_LANE_POINT_FIELDS[] =
{
    D_FIELD_AT("x", D_FIELD_F32, 0u, 1u),
    D_FIELD_AT("y", D_FIELD_F32, 4u, 1u),
    D_FIELD_AT("z", D_FIELD_F32, 8u, 1u),
    D_FIELD_AT("height", D_FIELD_F32, 12u, 1u)
};

static const struct dj_field GT_INTERNAL_SLOT_FIELDS[] =
{
    D_FIELD_AT("cell", D_FIELD_I32, 0u, 1u)
};

static const struct dj_field GT_INTERNAL_LANDING_SLOT_FIELDS[] =
{
    D_FIELD_AT("facet", D_FIELD_I32, 0u, 1u)
};

static const struct dj_field GT_INTERNAL_QR_FIELDS[] =
{
    D_FIELD_AT("q", D_FIELD_I32, 0u, 1u),
    D_FIELD_AT("r", D_FIELD_I32, 4u, 1u)
};

static const struct dj_field GT_INTERNAL_LEVEL_FIELDS[] =
{
    D_FIELD_AT("level", D_FIELD_F32, 0u, 1u)
};

static const struct dj_field GT_INTERNAL_FEATURE_OF_FIELDS[] =
{
    D_FIELD_AT("feature", D_FIELD_I32, 0u, 1u)
};

static const struct dj_field GT_INTERNAL_CELL_OF_FIELDS[] =
{
    D_FIELD_AT("cell", D_FIELD_I32, 0u, 1u)
};


//==============================================================================
// 2.  THE TABLES
//==============================================================================

// one table: its name and its row's record type
struct gt_internal_table
{
    const char*      name;
    struct dj_record record;
};

// in the order of enum gt_world_table
static const struct gt_internal_table GT_INTERNAL_TABLES[] =
{
    { "cells",         D_RECORD("cell", struct gt_cell,
                                GT_INTERNAL_CELL_FIELDS) },
    { "places",        D_RECORD("place", struct gt_place,
                                GT_INTERNAL_PLACE_FIELDS) },
    { "points",        D_RECORD_OF("point", 12u, GT_INTERNAL_XYZ_FIELDS) },
    { "props",         D_RECORD("prop", struct gt_prop,
                                GT_INTERNAL_PROP_FIELDS) },
    { "route_points",  D_RECORD_OF("route_point", 8u,
                                   GT_INTERNAL_XZ_FIELDS) },
    { "bodies",        D_RECORD("body", struct gt_body,
                                GT_INTERNAL_BODY_FIELDS) },
    { "facets",        D_RECORD("facet", struct gt_facet,
                                GT_INTERNAL_FACET_FIELDS) },
    { "corners",       D_RECORD_OF("corner", 12u, GT_INTERNAL_XYZ_FIELDS) },
    { "landings",      D_RECORD("landing", struct gt_landing,
                                GT_INTERNAL_LANDING_FIELDS) },
    { "landing_slots", D_RECORD_OF("landing_slot", 4u,
                                   GT_INTERNAL_LANDING_SLOT_FIELDS) },
    { "lanes",         D_RECORD("lane", struct gt_lane,
                                GT_INTERNAL_LANE_FIELDS) },
    { "lane_points",   D_RECORD_OF("lane_point", 16u,
                                   GT_INTERNAL_LANE_POINT_FIELDS) },
    { "asteroids",     D_RECORD("asteroid", struct gt_asteroid,
                                GT_INTERNAL_ASTEROID_FIELDS) },
    { "slots",         D_RECORD_OF("slot", 4u, GT_INTERNAL_SLOT_FIELDS) },
    { "roads",         D_RECORD("road", struct gt_road,
                                GT_INTERNAL_ROAD_FIELDS) },
    { "areas",         D_RECORD("area", struct gt_area,
                                GT_INTERNAL_AREA_FIELDS) },
    { "routes",        D_RECORD("route", struct gt_route,
                                GT_INTERNAL_ROUTE_FIELDS) },
    { "stations",      D_RECORD_OF("station", 8u, GT_INTERNAL_XZ_FIELDS) },
    { "slot_hexes",    D_RECORD_OF("slot_hex", 8u, GT_INTERNAL_QR_FIELDS) },
    { "trails",        D_RECORD("trail", struct gt_trail,
                                GT_INTERNAL_TRAIL_FIELDS) },
    { "trail_hexes",   D_RECORD_OF("trail_hex", 8u, GT_INTERNAL_QR_FIELDS) },
    { "levels",        D_RECORD_OF("level", 4u, GT_INTERNAL_LEVEL_FIELDS) },
    { "cell_features", D_RECORD_OF("cell_feature", 4u,
                                   GT_INTERNAL_FEATURE_OF_FIELDS) },
    { "features",      D_RECORD("feature", struct gt_feature,
                                GT_INTERNAL_FEATURE_FIELDS) },
    { "feature_cells", D_RECORD_OF("feature_cell", 4u,
                                   GT_INTERNAL_CELL_OF_FIELDS) }
};

// the order the world's hash reads them in: as each world's own did
static const int32_t GT_INTERNAL_HASHED[GT_WORLD_TABLES_HASHED] =
{
    GT_WORLD_TABLE_CELLS, GT_WORLD_TABLE_PLACES, GT_WORLD_TABLE_POINTS,
    GT_WORLD_TABLE_PROPS, GT_WORLD_TABLE_ROUTE_POINTS, GT_WORLD_TABLE_BODIES,
    GT_WORLD_TABLE_FACETS, GT_WORLD_TABLE_CORNERS, GT_WORLD_TABLE_LANDINGS,
    GT_WORLD_TABLE_LANDING_SLOTS, GT_WORLD_TABLE_LANES,
    GT_WORLD_TABLE_LANE_POINTS, GT_WORLD_TABLE_ASTEROIDS,
    GT_WORLD_TABLE_TRAILS, GT_WORLD_TABLE_TRAIL_HEXES, GT_WORLD_TABLE_LEVELS,
    GT_WORLD_TABLE_CELL_FEATURES, GT_WORLD_TABLE_FEATURES,
    GT_WORLD_TABLE_FEATURE_CELLS
};

D_STATIC_ASSERT( (sizeof(GT_INTERNAL_TABLES) /
                  sizeof(GT_INTERNAL_TABLES[0])) == GT_WORLD_TABLE_COUNT,
                 "a record type for every table");

// what the stem `world` gives: a table for each, in the same order
const struct gt_gift GT_WORLD_GIFTS[GT_WORLD_TABLE_COUNT] =
{
    { "cells", GT_SHAPE_TABLE, &GT_INTERNAL_TABLES[0].record },
    { "places", GT_SHAPE_TABLE, &GT_INTERNAL_TABLES[1].record },
    { "points", GT_SHAPE_TABLE, &GT_INTERNAL_TABLES[2].record },
    { "props", GT_SHAPE_TABLE, &GT_INTERNAL_TABLES[3].record },
    { "route_points", GT_SHAPE_TABLE, &GT_INTERNAL_TABLES[4].record },
    { "bodies", GT_SHAPE_TABLE, &GT_INTERNAL_TABLES[5].record },
    { "facets", GT_SHAPE_TABLE, &GT_INTERNAL_TABLES[6].record },
    { "corners", GT_SHAPE_TABLE, &GT_INTERNAL_TABLES[7].record },
    { "landings", GT_SHAPE_TABLE, &GT_INTERNAL_TABLES[8].record },
    { "landing_slots", GT_SHAPE_TABLE, &GT_INTERNAL_TABLES[9].record },
    { "lanes", GT_SHAPE_TABLE, &GT_INTERNAL_TABLES[10].record },
    { "lane_points", GT_SHAPE_TABLE, &GT_INTERNAL_TABLES[11].record },
    { "asteroids", GT_SHAPE_TABLE, &GT_INTERNAL_TABLES[12].record },
    { "slots", GT_SHAPE_TABLE, &GT_INTERNAL_TABLES[13].record },
    { "roads", GT_SHAPE_TABLE, &GT_INTERNAL_TABLES[14].record },
    { "areas", GT_SHAPE_TABLE, &GT_INTERNAL_TABLES[15].record },
    { "routes", GT_SHAPE_TABLE, &GT_INTERNAL_TABLES[16].record },
    { "stations", GT_SHAPE_TABLE, &GT_INTERNAL_TABLES[17].record },
    { "slot_hexes", GT_SHAPE_TABLE, &GT_INTERNAL_TABLES[18].record },
    { "trails", GT_SHAPE_TABLE, &GT_INTERNAL_TABLES[19].record },
    { "trail_hexes", GT_SHAPE_TABLE, &GT_INTERNAL_TABLES[20].record },
    { "levels", GT_SHAPE_TABLE, &GT_INTERNAL_TABLES[21].record },
    { "cell_features", GT_SHAPE_TABLE, &GT_INTERNAL_TABLES[22].record },
    { "features", GT_SHAPE_TABLE, &GT_INTERNAL_TABLES[23].record },
    { "feature_cells", GT_SHAPE_TABLE, &GT_INTERNAL_TABLES[24].record },
};

int32_t
gt_world_table_hashed(int32_t _i)
{
    return ( (_i < 0) ||
             (_i >= (int32_t)GT_WORLD_TABLES_HASHED) )
               ? -1
               : GT_INTERNAL_HASHED[_i];
}

const char*
gt_world_table_name(int32_t _table)
{
    if ( (_table < 0) ||
         (_table >= (int32_t)GT_WORLD_TABLE_COUNT) )
    {
        return NULL;
    }

    return GT_INTERNAL_TABLES[_table].name;
}

const struct dj_record*
gt_world_table_record(int32_t _table)
{
    if ( (_table < 0) ||
         (_table >= (int32_t)GT_WORLD_TABLE_COUNT) )
    {
        return NULL;
    }

    return &GT_INTERNAL_TABLES[_table].record;
}

const struct gt_vec*
gt_world_table_rows(const struct gt_world* _world,
                    int32_t                _table)
{
    const struct gt_vec* rows = NULL;

    switch (_table)
    {
        case GT_WORLD_TABLE_CELLS:         rows = &_world->cells;         break;
        case GT_WORLD_TABLE_PLACES:        rows = &_world->places;        break;
        case GT_WORLD_TABLE_POINTS:        rows = &_world->points;        break;
        case GT_WORLD_TABLE_PROPS:         rows = &_world->props;         break;
        case GT_WORLD_TABLE_ROUTE_POINTS:  rows = &_world->route_points;  break;
        case GT_WORLD_TABLE_BODIES:        rows = &_world->bodies;        break;
        case GT_WORLD_TABLE_FACETS:        rows = &_world->facets;        break;
        case GT_WORLD_TABLE_CORNERS:       rows = &_world->corners;       break;
        case GT_WORLD_TABLE_LANDINGS:      rows = &_world->landings;      break;
        case GT_WORLD_TABLE_LANDING_SLOTS: rows = &_world->landing_slots; break;
        case GT_WORLD_TABLE_LANES:         rows = &_world->lanes;         break;
        case GT_WORLD_TABLE_LANE_POINTS:   rows = &_world->lane_points;   break;
        case GT_WORLD_TABLE_ASTEROIDS:     rows = &_world->asteroids;     break;
        case GT_WORLD_TABLE_SLOTS:         rows = &_world->slots;         break;
        case GT_WORLD_TABLE_ROADS:         rows = &_world->roads;         break;
        case GT_WORLD_TABLE_AREAS:         rows = &_world->areas;         break;
        case GT_WORLD_TABLE_ROUTES:        rows = &_world->routes;        break;
        case GT_WORLD_TABLE_STATIONS:      rows = &_world->stations;      break;
        case GT_WORLD_TABLE_SLOT_HEXES:    rows = &_world->slot_hexes;    break;
        case GT_WORLD_TABLE_TRAILS:        rows = &_world->trails;        break;
        case GT_WORLD_TABLE_TRAIL_HEXES:   rows = &_world->trail_hexes;   break;
        case GT_WORLD_TABLE_LEVELS:        rows = &_world->levels;        break;
        case GT_WORLD_TABLE_CELL_FEATURES: rows = &_world->cell_features; break;
        case GT_WORLD_TABLE_FEATURES:      rows = &_world->features;      break;
        case GT_WORLD_TABLE_FEATURE_CELLS: rows = &_world->feature_cells; break;
        default:                           rows = NULL;                   break;
    }

    return rows;
}

int32_t
gt_world_tables_check(int32_t*  _table,
                      uint32_t* _field)
{
    for (int32_t t = 0; t < (int32_t)GT_WORLD_TABLE_COUNT; ++t)
    {
        const enum dj_record_status status =
            d_record_check(&GT_INTERNAL_TABLES[t].record, _field);

        if (status != D_RECORD_OK)
        {
            if (_table != NULL)
            {
                *_table = t;
            }

            return (int32_t)status;
        }
    }

    return (int32_t)D_RECORD_OK;
}


//==============================================================================
// 3.  THE HASH
//==============================================================================

void
gt_world_as_tables(const struct gt_world* _world,
                   struct dj_table*       _tables,
                   struct dj_tables*      _set)
{
    for (int32_t t = 0; t < (int32_t)GT_WORLD_TABLE_COUNT; ++t)
    {
        const struct gt_vec* rows = gt_world_table_rows(_world, t);

        _tables[t].name   = GT_INTERNAL_TABLES[t].name;
        _tables[t].record = &GT_INTERNAL_TABLES[t].record;
        _tables[t].rows   = rows->data;
        _tables[t].count  = rows->count;
    }

    _set->tables      = _tables;
    _set->table_count = (uint32_t)GT_WORLD_TABLE_COUNT;
    _set->texts       = NULL;
    _set->text_count  = 0u;

    return;
}

void
gt_world_hash_tables(const struct dj_tables* _made,
                     struct dj_hash*         _state)
{
    for (int32_t h = 0; h < GT_WORLD_TABLES_HASHED; ++h)
    {
        const int32_t  t  = GT_INTERNAL_HASHED[h];
        const uint32_t at =
            d_tables_find_table(_made, GT_INTERNAL_TABLES[t].name);
        const struct dj_record* record = &GT_INTERNAL_TABLES[t].record;
        const unsigned char*    rows   = NULL;
        size_t                  count  = 0u;

        if (at < _made->table_count)
        {
            rows  = (const unsigned char*)_made->tables[at].rows;
            count = _made->tables[at].count;
        }

        if (t != GT_WORLD_TABLE_CELLS)
        {
            d_record_hash_rows(_state, record, rows, count);

            continue;
        }

        // a cell's instance is a name's place, not the land: fed as -1
        {
            const uint32_t instance = d_record_find(record, "instance");

            for (size_t i = 0u; i < count; ++i)
            {
                const void* row = rows + (i * record->size);

                for (uint32_t f = 0u; f < record->field_count; ++f)
                {
                    if (f == instance)
                    {
                        d_hash_i32(_state, -1);
                    }
                    else
                    {
                        d_field_hash(_state, &record->fields[f], row);
                    }
                }
            }
        }
    }

    return;
}

void
gt_world_hash_records(const struct gt_world* _world,
                       struct dj_hash*        _state)
{
    struct dj_table  tables[GT_WORLD_TABLE_COUNT];
    struct dj_tables set;

    gt_world_as_tables(_world, tables, &set);
    gt_world_hash_tables(&set, _state);

    return;
}

bool
gt_world_refusal(const struct gt_world* _world,
                 int32_t*               _table,
                 size_t*                _row,
                 uint32_t*              _field)
{
    for (int32_t h = 0; h < GT_WORLD_TABLES_HASHED; ++h)
    {
        const int32_t        t    = GT_INTERNAL_HASHED[h];
        const struct gt_vec* rows = gt_world_table_rows(_world, t);

        if (d_record_refusal(&GT_INTERNAL_TABLES[t].record, rows->data,
                             rows->count, _row, _field))
        {
            if (_table != NULL)
            {
                *_table = t;
            }

            return true;
        }
    }

    return false;
}
