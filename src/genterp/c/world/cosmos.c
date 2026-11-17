/*******************************************************************************
* genterp [c]                                                           cosmos.c
*
*   The cosmos stage: the land wrapped onto worlds in space. It plans the
* systems -- a core, a star or a pair, the worlds that hold the course,
* scenery planets and giants, moons, belts and comets -- and puts each on an
* orbit; it tessellates every rocky world (hexagons, squares, cubes or
* points); it wraps each world's land onto it, by an azimuthal equidistant
* projection about the land's center, and generates the rest -- the wilds --
* from noise, by the world's surface; and it lands every place on a facet
* or on an orbit, and every edge on the ground or through space.
*
*
* path:      /src/genterp/c/world/cosmos.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.11.11
*                                                            revised: 2026.11.11
*******************************************************************************/

#include "./world_internal.h"  // the stages

// std
#include <stdio.h>   // snprintf
#include <stdlib.h>  // malloc, calloc, free
#include <string.h>  // memset, strlen
// genterp
#include "../../../../inc/genterp/c/core/gt_math.h"  // gt_math_*
#include "../../../../inc/genterp/c/core/hex.h"      // gt_hex_from_world
#include "../../../../inc/genterp/c/core/random.h"   // gt_rng, gt_noise
#include "../../../../inc/genterp/c/graph/graph.h"   // gt_graph_vertex


//==============================================================================
// 1.  VECTORS AND COLORS
//==============================================================================

struct gt_v3
{
    double x;
    double y;
    double z;
};

static struct gt_v3
gt_v3_make(double _x,
           double _y,
           double _z)
{
    struct gt_v3 v;

    v.x = _x;
    v.y = _y;
    v.z = _z;

    return v;
}

static struct gt_v3
gt_v3_add(struct gt_v3 _a,
          struct gt_v3 _b)
{
    return gt_v3_make(_a.x + _b.x, _a.y + _b.y, _a.z + _b.z);
}

static struct gt_v3
gt_v3_scale(struct gt_v3 _a,
            double       _s)
{
    return gt_v3_make(_a.x * _s, _a.y * _s, _a.z * _s);
}

static double
gt_v3_dot(struct gt_v3 _a,
          struct gt_v3 _b)
{
    return _a.x * _b.x + _a.y * _b.y + _a.z * _b.z;
}

static struct gt_v3
gt_v3_cross(struct gt_v3 _a,
            struct gt_v3 _b)
{
    return gt_v3_make(_a.y * _b.z - _a.z * _b.y,
                      _a.z * _b.x - _a.x * _b.z,
                      _a.x * _b.y - _a.y * _b.x);
}

static struct gt_v3
gt_v3_unit(struct gt_v3 _a)
{
    const double length = gt_math_sqrt(gt_v3_dot(_a, _a));

    return (length > 0.0) ? gt_v3_scale(_a, 1.0 / length)
                          : gt_v3_make(0.0, 1.0, 0.0);
}

// 0xRRGGBB, a share _t of the way from _a to _b
static uint32_t
gt_internal_rgb_mix(uint32_t _a,
                    uint32_t _b,
                    double   _t)
{
    const double t   = gt_math_clamp01(_t);
    uint32_t     out = 0u;

    for (int shift = 16; shift >= 0; shift -= 8)
    {
        const double a = (double)((_a >> shift) & 255u);
        const double b = (double)((_b >> shift) & 255u);
        const int    v = gt_math_round(a + (b - a) * t);

        out |= (uint32_t)((v < 0) ? 0 : (v > 255) ? 255 : v) << shift;
    }

    return out;
}

// each surface's sea, its deep, its sky and the sky's depth
static const uint32_t GT_SURFACE_SEA[GT_SURFACES] =
{
    0x2f78b7u, 0x2a86c4u, 0x3d8fa8u, 0xc4e4f2u, 0xff6a1fu, 0x7a7a7du
};

static const uint32_t GT_SURFACE_DEEP[GT_SURFACES] =
{
    0x123e6eu, 0x0e3563u, 0x1d5466u, 0x86b9d6u, 0xb3260bu, 0x58585bu
};

static const uint32_t GT_SURFACE_AIR[GT_SURFACES] =
{
    0x8cc8ffu, 0x9fd6ffu, 0xf0c890u, 0xd8f0ffu, 0xff9a6au, 0x000000u
};

static const double GT_SURFACE_HAZE[GT_SURFACES] =
{
    0.07, 0.08, 0.05, 0.04, 0.05, 0.0
};

// a star's light and its size against a yellow star's
static const uint32_t GT_STAR_LIGHT[GT_STAR_CLASSES] =
{
    0xfff0c2u, 0xff8a5cu, 0xffb46bu, 0xfff0c2u, 0xf2f5ffu, 0xa9c8ffu
};

static const double GT_STAR_SIZE[GT_STAR_CLASSES] =
{
    1.0, 0.55, 0.8, 1.0, 1.3, 1.75
};

// a giant's palettes: its bands, its other bands, its sky; and its rings
static const uint32_t GT_GIANT_BANDS[3][3] =
{
    { 0xd9b38cu, 0xa8754fu, 0xf0d8b8u },
    { 0x7fc4e0u, 0x4d8fb8u, 0xa8e0ffu },
    { 0xe8d29au, 0xc4a464u, 0xf8e8c0u }
};

static const uint32_t GT_GIANT_RINGS[3] =
{
    0xc9b89au, 0x9fb8c8u, 0xe0d0a8u
};

#define GT_INTERNAL_SNOW   0xf2f6fau
#define GT_INTERNAL_ICE    0xdcebf2u
#define GT_INTERNAL_SAND   0xd9c48fu
#define GT_INTERNAL_ROCK   0x5d5d60u
#define GT_INTERNAL_DUST   0xa3a3a6u
#define GT_INTERNAL_DEG    (GT_MATH_PI / 180.0)
#define GT_INTERNAL_PHI    1.61803398874989490253
#define GT_INTERNAL_GOLDEN 2.39996322972865332223


//==============================================================================
// 2.  WHAT THE STAGE READS
//==============================================================================

// what an area asks of the cosmos
struct gt_internal_cosmos_area
{
    int32_t  chain[GT_INTERNAL_CHAIN];
    uint32_t count;
    int32_t  holder;   // 0 auto, 1 planet, 2 moon
    int32_t  system;   // its system
    int32_t  body;     // the body that holds its land
};

// a world that holds land, and how its land is wrapped onto it
struct gt_internal_land
{
    int32_t      body;
    double       cx;      // the land's center on the flat world
    double       cz;
    double       reach;   // the flat distance the cap's rim stands at
    double       cover;   // the cap's angular radius
    struct gt_v3 p;       // the land's center on the sphere
    struct gt_v3 a1;      // the flat world's +x there
    struct gt_v3 a2;      // ... and its +z
    uint32_t     cells;   // land cells within reach
};

struct gt_internal_cosmos
{
    struct gt_world*                world;
    const struct gt_djin*           D;
    struct gt_rng                   rng;
    struct gt_noise                 noise;
    uint32_t                        seed32;
    uint32_t                        limit;
    // form
    int32_t                         form;
    int32_t                         group;
    int32_t                         systems;
    int32_t                         arms;
    double                          spread;
    // the wilds
    double                          frequency;
    int32_t                         octaves;
    double                          blend;
    double                          craters;
    // systems
    int32_t                         star;
    double                          star_radius;
    double                          binary;
    int32_t                         planets;
    double                          giants;
    double                          rings;
    int32_t                         moons;
    double                          moon_size;
    int32_t                         belts;
    int32_t                         asteroids;
    int32_t                         comets;
    int32_t                         scenery;
    // orbits
    double                          first_orbit;
    double                          spacing;
    double                          eccentricity;
    double                          inclination;
    double                          year;
    // landing
    int32_t                         gates;
    double                          lane_step;
    // the course's root: the home's chain, and scenery's
    int32_t                         root[GT_INTERNAL_CHAIN];
    uint32_t                        root_count;
    // areas, in the world's order; the course order
    uint32_t                        area_count;
    struct gt_internal_cosmos_area* areas;
    int32_t*                        order;
    // the worlds that hold land
    struct gt_internal_land*        lands;
    uint32_t                        land_count;
    int32_t                         home;
    // the biomes' colors
    uint32_t                        ground[GT_BIOMES];
    uint32_t                        ground_alt[GT_BIOMES];
    uint32_t                        ground_light[GT_BIOMES];
};

#define GT_INTERNAL_BODY(c, i)                                                 \
    ((struct gt_body*)gt_vec_at(&(c)->world->bodies, (uint32_t)(i)))
#define GT_INTERNAL_FACET(c, i)                                                \
    ((struct gt_facet*)gt_vec_at(&(c)->world->facets, (uint32_t)(i)))

// the chain a body's rows are read with: its area's, or the root's
static const int32_t*
gt_internal_chain_of(const struct gt_internal_cosmos* _c,
                     int32_t                          _area,
                     uint32_t*                        _count)
{
    if ( (_area >= 0) &&
         ((uint32_t)_area < _c->area_count) )
    {
        *_count = _c->areas[_area].count;

        return _c->areas[_area].chain;
    }

    *_count = _c->root_count;

    return _c->root;
}

static double
gt_internal_read(const struct gt_internal_cosmos* _c,
                 uint32_t                         _row,
                 int32_t                          _area)
{
    uint32_t       count = 0u;
    const int32_t* chain = gt_internal_chain_of(_c, _area, &count);

    return gt_djin_real(_c->D, _row, chain, count);
}

static int32_t
gt_internal_read_int(const struct gt_internal_cosmos* _c,
                     uint32_t                         _row,
                     int32_t                          _area)
{
    uint32_t       count = 0u;
    const int32_t* chain = gt_internal_chain_of(_c, _area, &count);

    return (int32_t)gt_djin_int(_c->D, _row, chain, count);
}

static double
gt_internal_draw(struct gt_internal_cosmos* _c,
                 double                     _lo,
                 double                     _hi)
{
    return gt_rng_range(&_c->rng, _lo, _hi);
}


//==============================================================================
// 3.  BODIES
//==============================================================================

static int32_t
gt_internal_body_new(struct gt_internal_cosmos* _c,
                     int32_t                    _kind,
                     int32_t                    _parent,
                     int32_t                    _system)
{
    struct gt_body* b = (struct gt_body*)gt_vec_push(&_c->world->bodies);

    if (!b)
    {
        return -1;
    }

    b->kind         = _kind;
    b->parent       = _parent;
    b->system       = _system;
    b->area         = -1;
    b->tessellation = -1;

    return (int32_t)_c->world->bodies.count - 1;
}

// a rocky world's sea, deep and sky, by its surface
static void
gt_internal_body_surface(struct gt_body* _b,
                         int32_t         _surface,
                         double          _radius)
{
    _b->type       = _surface;
    _b->radius     = (float)_radius;
    _b->color      = GT_SURFACE_SEA[_surface];
    _b->color_alt  = GT_SURFACE_DEEP[_surface];
    _b->atmosphere = GT_SURFACE_AIR[_surface];
    _b->haze       = (float)GT_SURFACE_HAZE[_surface];

    return;
}

static int32_t
gt_internal_surface_of_biome(int32_t _biome)
{
    switch (_biome)
    {
        case GT_BIOME_DESERT:
        case GT_BIOME_MESA:
            return GT_SURFACE_DESERT;
        case GT_BIOME_ALPINE:
        case GT_BIOME_TUNDRA:
            return GT_SURFACE_ICE;
        case GT_BIOME_VOLCANIC:
            return GT_SURFACE_LAVA;
        case GT_BIOME_SWAMP:
            return GT_SURFACE_OCEAN;
        default:
            return GT_SURFACE_TERRAN;
    }
}

// a world that holds course land: an area's, or the home's (-1)
static int32_t
gt_internal_course_body(struct gt_internal_cosmos* _c,
                        int32_t                    _kind,
                        int32_t                    _parent,
                        int32_t                    _system,
                        int32_t                    _area)
{
    const int32_t i = gt_internal_body_new(_c, _kind, _parent, _system);

    if (i < 0)
    {
        return -1;
    }

    double radius = gt_internal_read(_c, GT_COSMOS_RADIUS, _area);

    if (_kind == GT_BODY_MOON)
    {
        radius *= _c->moon_size;
    }

    int32_t surface = GT_SURFACE_TERRAN;

    if (_area >= 0)
    {
        const struct gt_area* a = (const struct gt_area*)gt_vec_at(
                                      &_c->world->areas, (uint32_t)_area);

        surface = gt_internal_surface_of_biome(a->biome);
        _c->areas[_area].body = i;
    }

    struct gt_body* b = GT_INTERNAL_BODY(_c, i);

    gt_internal_body_surface(b, surface, radius);
    b->area         = _area;
    b->flags        = GT_BODY_COURSE | ((_area < 0) ? GT_BODY_HOME : 0u);
    b->tessellation = gt_internal_read_int(_c, GT_COSMOS_TESSELLATION, _area);
    b->resolution   = gt_internal_read_int(_c, GT_COSMOS_RESOLUTION, _area);
    b->relief       = (float)(radius *
                              gt_internal_read(_c, GT_COSMOS_RELIEF, _area));
    b->tilt         = (float)(gt_internal_read(_c, GT_COSMOS_TILT, _area) *
                              GT_INTERNAL_DEG);
    b->day          = (float)gt_internal_read(_c, GT_COSMOS_DAY, _area);
    b->flags       |= (b->day <= 0.0f) ? GT_BODY_LOCKED : 0u;
    b->spin         = (float)gt_internal_draw(_c, 0.0, GT_MATH_TAU);

    return i;
}

// a rocky world of the scenery
static int32_t
gt_internal_scenery_body(struct gt_internal_cosmos* _c,
                         int32_t                    _kind,
                         int32_t                    _parent,
                         int32_t                    _system,
                         int32_t                    _surface,
                         double                     _radius)
{
    const int32_t i = gt_internal_body_new(_c, _kind, _parent, _system);

    if (i < 0)
    {
        return -1;
    }

    const double tilt = gt_internal_read(_c, GT_COSMOS_TILT, -1);
    const double day  = gt_internal_read(_c, GT_COSMOS_DAY, -1);
    const double draw = gt_internal_draw(_c, 0.0, 1.0);
    const double turn = gt_internal_draw(_c, 0.5, 2.0);

    struct gt_body* b = GT_INTERNAL_BODY(_c, i);

    gt_internal_body_surface(b, _surface, _radius);
    b->tessellation = gt_internal_read_int(_c, GT_COSMOS_TESSELLATION, -1);
    b->resolution   = _c->scenery;
    b->relief       = (float)(_radius *
                              gt_internal_read(_c, GT_COSMOS_RELIEF, -1));
    b->tilt         = (float)(draw * tilt * GT_INTERNAL_DEG);
    b->day          = (_kind == GT_BODY_MOON) ? 0.0f : (float)(day * turn);
    b->flags        = (b->day <= 0.0f) ? GT_BODY_LOCKED : 0u;
    b->spin         = (float)gt_internal_draw(_c, 0.0, GT_MATH_TAU);

    return i;
}

static int32_t
gt_internal_giant(struct gt_internal_cosmos* _c,
                  int32_t                    _parent,
                  int32_t                    _system,
                  double                     _radius)
{
    const int32_t i = gt_internal_body_new(_c, GT_BODY_GIANT, _parent,
                                           _system);

    if (i < 0)
    {
        return -1;
    }

    const uint32_t palette = gt_rng_below(&_c->rng, 3u);
    const double   tilt    = gt_internal_read(_c, GT_COSMOS_TILT, -1);
    const double   day     = gt_internal_read(_c, GT_COSMOS_DAY, -1);
    double         draws[5];

    // drawn one by one: an initializer list's order is unspecified, and
    // every platform must draw alike
    draws[0] = gt_internal_draw(_c, 0.0, 1.0);
    draws[1] = gt_internal_draw(_c, 0.25, 0.5);
    draws[2] = gt_internal_draw(_c, 0.0, GT_MATH_TAU);
    draws[3] = gt_internal_draw(_c, 0.0, 1.0);
    draws[4] = gt_internal_draw(_c, 1.3, 1.6);

    const double   outer   = gt_internal_draw(_c, 0.5, 1.1);

    struct gt_body* b = GT_INTERNAL_BODY(_c, i);

    b->type       = (int32_t)palette;
    b->radius     = (float)_radius;
    b->color      = GT_GIANT_BANDS[palette][0];
    b->color_alt  = GT_GIANT_BANDS[palette][1];
    b->atmosphere = GT_GIANT_BANDS[palette][2];
    b->haze       = 0.03f;
    b->tilt       = (float)(draws[0] * tilt * GT_INTERNAL_DEG);
    b->day        = (float)(day * draws[1]);
    b->spin       = (float)draws[2];

    if (draws[3] < _c->rings)
    {
        b->ring_inner = (float)draws[4];
        b->ring_outer = (float)(draws[4] + outer);
        b->ring_color = GT_GIANT_RINGS[palette];
    }

    return i;
}

// how far a planet's moons and rings reach from its center
static double
gt_internal_extent(const struct gt_internal_cosmos* _c,
                   int32_t                          _planet)
{
    const struct gt_body* p      = GT_INTERNAL_BODY(_c, _planet);
    double                extent = (double)p->radius *
                                   gt_math_max(1.0, (double)p->ring_outer);

    for (uint32_t i = (uint32_t)_planet + 1u;
         i < _c->world->bodies.count;
         ++i)
    {
        const struct gt_body* m = GT_INTERNAL_BODY(_c, i);

        if (m->parent == _planet)
        {
            extent = gt_math_max(extent, (double)(m->orbit + m->radius));
        }
    }

    return extent;
}

/*
gt_internal_moons
  A planet's moons: the areas a moon holds, nearest, then the scenery's.
Each orbit clears the last; a moon's period is Kepler's from a twentieth of
a year at three planet radii.
*/
static int32_t
gt_internal_moons(struct gt_internal_cosmos* _c,
                  int32_t                    _planet,
                  const int32_t*             _areas,
                  uint32_t                   _area_count,
                  uint32_t                   _scenery)
{
    const int32_t system = GT_INTERNAL_BODY(_c, _planet)->system;
    const int32_t giant  = GT_INTERNAL_BODY(_c, _planet)->kind ==
                           GT_BODY_GIANT;
    const double  pr     = (double)GT_INTERNAL_BODY(_c, _planet)->radius;
    double        cursor = pr * gt_math_max(1.5, (double)GT_INTERNAL_BODY(
                                   _c, _planet)->ring_outer + 0.2);

    for (uint32_t k = 0u; k < _area_count + _scenery; ++k)
    {
        int32_t m = -1;

        if (k < _area_count)
        {
            m = gt_internal_course_body(_c, GT_BODY_MOON, _planet, system,
                                        _areas[k]);
        }
        else
        {
            const double size    = gt_internal_draw(_c, 0.4, 1.0);
            const int32_t surface = (gt_internal_draw(_c, 0.0, 1.0) < 0.3)
                                        ? GT_SURFACE_ICE : GT_SURFACE_BARREN;

            m = gt_internal_scenery_body(_c, GT_BODY_MOON, _planet, system,
                                         surface,
                                         pr * _c->moon_size * size *
                                         (giant ? 0.45 : 1.0));
        }

        if (m < 0)
        {
            return GT_ERR_MEMORY;
        }

        const double e     = gt_internal_draw(_c, 0.0, 1.0);
        const double i     = gt_internal_draw(_c, -1.0, 1.0);
        const double node  = gt_internal_draw(_c, 0.0, GT_MATH_TAU);
        const double phase = gt_internal_draw(_c, 0.0, GT_MATH_TAU);

        struct gt_body* moon = GT_INTERNAL_BODY(_c, m);

        cursor            += (double)moon->radius * 1.6 + pr * 0.5;
        moon->orbit        = (float)cursor;
        cursor            += (double)moon->radius * 1.6;
        moon->eccentricity = (float)(e * _c->eccentricity * 0.5);
        moon->inclination  = (float)(i * _c->inclination * GT_INTERNAL_DEG *
                                     0.6);
        moon->node         = (float)node;
        moon->phase        = (float)phase;
        moon->period       = (float)(_c->year * 0.05 *
                                     gt_math_pow((double)moon->orbit /
                                                 (pr * 3.0), 1.5));
    }

    return GT_OK;
}


//==============================================================================
// 4.  SYSTEMS
//==============================================================================

enum gt_internal_slot_kind
{
    GT_INTERNAL_SLOT_COURSE,   // an area's own planet, or the home
    GT_INTERNAL_SLOT_SCENERY,
    GT_INTERNAL_SLOT_BELT
};

struct gt_internal_slot
{
    int32_t kind;
    int32_t area;  // the area, or -1 for the home
    int32_t body;
};

static int32_t
gt_internal_star_class(struct gt_internal_cosmos* _c)
{
    if (_c->star != GT_STAR_AUTO)
    {
        return _c->star;
    }

    // red and orange dwarfs are common, blue stars rare
    const double r = gt_internal_draw(_c, 0.0, 1.0);

    return (r < 0.25) ? GT_STAR_RED    : (r < 0.5)  ? GT_STAR_ORANGE
         : (r < 0.8)  ? GT_STAR_YELLOW : (r < 0.93) ? GT_STAR_WHITE
                                                    : GT_STAR_BLUE;
}

// a scenery planet's surface, by how far out it circles
static int32_t
gt_internal_scenery_surface(struct gt_internal_cosmos* _c,
                            double                     _out)
{
    const double r = gt_internal_draw(_c, 0.0, 1.0);

    if (_out < 0.34)
    {
        return (r < 0.45) ? GT_SURFACE_LAVA
             : (r < 0.8)  ? GT_SURFACE_BARREN : GT_SURFACE_DESERT;
    }

    if (_out < 0.67)
    {
        return (r < 0.4) ? GT_SURFACE_TERRAN
             : (r < 0.7) ? GT_SURFACE_OCEAN : GT_SURFACE_DESERT;
    }

    return (r < 0.6) ? GT_SURFACE_ICE : GT_SURFACE_BARREN;
}

static int32_t
gt_internal_asteroids(struct gt_internal_cosmos* _c,
                      int32_t                    _belt)
{
    const double orbit = (double)GT_INTERNAL_BODY(_c, _belt)->orbit;
    const double width = (double)GT_INTERNAL_BODY(_c, _belt)->radius;
    const double scale = _c->star_radius / 70.0;

    for (int32_t k = 0; k < _c->asteroids; ++k)
    {
        struct gt_asteroid* a = (struct gt_asteroid*)gt_vec_push(
                                    &_c->world->asteroids);

        if (!a)
        {
            return GT_ERR_MEMORY;
        }

        // a bell from three draws: most near the belt's middle
        const double bell = (gt_rng_real(&_c->rng) + gt_rng_real(&_c->rng) +
                             gt_rng_real(&_c->rng) - 1.5) / 1.5;
        const double lift = (gt_rng_real(&_c->rng) + gt_rng_real(&_c->rng) -
                             1.0);
        const double size = gt_rng_real(&_c->rng);
        const double tone = gt_rng_real(&_c->rng);

        a->belt     = _belt;
        a->distance = (float)(orbit + bell * width);
        a->angle    = (float)(gt_rng_real(&_c->rng) * GT_MATH_TAU);
        a->lift     = (float)(lift * width * 0.12);
        a->size     = (float)((0.6 + 5.0 * size * size * size) * scale);
        a->spin     = (float)(gt_rng_range(&_c->rng, -1.0, 1.0) * 0.8);
        a->shape    = (uint32_t)gt_rng_next(&_c->rng);
        a->color    = (tone < 0.3) ? 0x4a4642u
                    : gt_internal_rgb_mix(0x6d655du, 0xa59a8cu, tone);
    }

    return GT_OK;
}

/*
gt_internal_cosmos_system
  One system: its core (placed along the galaxy's arms when there are many),
its star or pair, its slots -- the worlds that hold the course, belts, the
scenery -- with their moons, their orbits outward, and its comets.
*/
static int32_t
gt_internal_cosmos_system(struct gt_internal_cosmos* _c,
                          int32_t                    _s,
                          int32_t                    _systems)
{
    const int32_t core = gt_internal_body_new(_c, GT_BODY_CORE, -1, _s);

    if (core < 0)
    {
        return GT_ERR_MEMORY;
    }

    // the galaxy: the systems outward along its arms, in course order
    if (_systems > 1)
    {
        double r     = 0.0;
        double angle = 0.0;

        if (_c->arms > 0)
        {
            const int32_t arm = _s % _c->arms;
            const int32_t k   = _s / _c->arms;

            r     = _c->spread * (0.45 + 0.75 * (double)k +
                                  0.25 * (double)arm / (double)_c->arms);
            angle = GT_MATH_TAU * (double)arm / (double)_c->arms +
                    1.1 * r / _c->spread;
        }
        else
        {
            r     = _c->spread * 0.9 * gt_math_sqrt((double)_s + 0.6);
            angle = (double)_s * GT_INTERNAL_GOLDEN;
        }

        const double lean = gt_internal_draw(_c, -0.06, 0.06);
        const double node = gt_internal_draw(_c, 0.0, GT_MATH_TAU);

        GT_INTERNAL_BODY(_c, core)->orbit       = (float)r;
        GT_INTERNAL_BODY(_c, core)->phase       = (float)angle;
        GT_INTERNAL_BODY(_c, core)->inclination = (float)lean;
        GT_INTERNAL_BODY(_c, core)->node        = (float)node;
    }

    // the star, or a pair circling the core
    const int32_t first = gt_internal_star_class(_c);
    const int32_t pair  = gt_internal_draw(_c, 0.0, 1.0) < _c->binary;
    int32_t       stars[2];
    double        biggest = 0.0;

    for (int32_t k = 0; k <= pair; ++k)
    {
        int32_t cls = first;

        if (k > 0)
        {
            cls -= (int32_t)gt_rng_below(&_c->rng, 2u);
            cls  = (cls < GT_STAR_RED) ? GT_STAR_RED : cls;
        }

        stars[k] = gt_internal_body_new(_c, GT_BODY_STAR, core, _s);

        if (stars[k] < 0)
        {
            return GT_ERR_MEMORY;
        }

        const double day  = gt_internal_draw(_c, 480.0, 720.0);
        const double spin = gt_internal_draw(_c, 0.0, GT_MATH_TAU);

        struct gt_body* st = GT_INTERNAL_BODY(_c, stars[k]);

        st->type   = cls;
        st->radius = (float)(_c->star_radius * GT_STAR_SIZE[cls]);
        st->color  = GT_STAR_LIGHT[cls];
        st->haze   = 0.35f;
        st->day    = (float)day;
        st->spin   = (float)spin;
        biggest    = gt_math_max(biggest, (double)st->radius);
    }

    double star_extent = biggest;

    if (pair)
    {
        const double separation = biggest * 2.4;

        for (int32_t k = 0; k < 2; ++k)
        {
            struct gt_body* st = GT_INTERNAL_BODY(_c, stars[k]);

            st->orbit  = (float)separation;
            st->phase  = (float)(GT_MATH_PI * (double)k);
            st->period = (float)(_c->year * 0.06);
        }

        star_extent = separation + biggest;
    }

    // the slots, inside out
    const uint32_t room  = _c->area_count + (uint32_t)_c->planets +
                           (uint32_t)_c->belts + 1u;
    struct gt_internal_slot* slots = (struct gt_internal_slot*)calloc(
                                         room, sizeof(*slots));
    int32_t* moon_areas = (int32_t*)calloc(_c->area_count + 1u,
                                           sizeof(int32_t));
    int32_t* moon_slot  = (int32_t*)calloc(_c->area_count + 1u,
                                           sizeof(int32_t));
    uint32_t count      = 0u;
    uint32_t moons      = 0u;
    int32_t  status     = GT_OK;

    if ( (!slots) ||
         (!moon_areas) ||
         (!moon_slot) )
    {
        free(slots);
        free(moon_areas);
        free(moon_slot);

        return GT_ERR_MEMORY;
    }

    if (_c->form == 0)
    {
        // the planet: scenery within, the home, belts, scenery beyond
        const int32_t inner = _c->planets / 3;

        for (int32_t k = 0; k < inner; ++k)
        {
            slots[count++].kind = GT_INTERNAL_SLOT_SCENERY;
        }

        slots[count].kind   = GT_INTERNAL_SLOT_COURSE;
        slots[count++].area = -1;

        for (uint32_t k = 0u; k < _c->area_count; ++k)
        {
            const int32_t a = _c->order[k];

            if (_c->areas[a].holder == 2)
            {
                moon_areas[moons] = a;
                moon_slot[moons++] = (int32_t)count - 1;
            }
        }

        for (int32_t k = 0; k < _c->belts; ++k)
        {
            slots[count++].kind = GT_INTERNAL_SLOT_BELT;
        }

        for (int32_t k = inner; k < _c->planets; ++k)
        {
            slots[count++].kind = GT_INTERNAL_SLOT_SCENERY;
        }
    }
    else
    {
        // a planet for each area of this system, or a moon of the last
        int32_t last = -1;

        for (uint32_t k = 0u; k < _c->area_count; ++k)
        {
            const int32_t a = _c->order[k];

            if (_c->areas[a].system != _s)
            {
                continue;
            }

            if ( (_c->areas[a].holder == 2) &&
                 (last >= 0) )
            {
                moon_areas[moons] = a;
                moon_slot[moons++] = last;

                continue;
            }

            slots[count].kind   = GT_INTERNAL_SLOT_COURSE;
            slots[count++].area = a;
            last                = (int32_t)count - 1;
        }

        // a course with no areas still needs a world to stand on
        if ( (_s == 0) &&
             (_c->area_count == 0u) )
        {
            slots[count].kind   = GT_INTERNAL_SLOT_COURSE;
            slots[count++].area = -1;
        }

        for (int32_t k = 0; k < _c->belts; ++k)
        {
            slots[count++].kind = GT_INTERNAL_SLOT_BELT;
        }

        for (int32_t k = 0; k < _c->planets; ++k)
        {
            slots[count++].kind = GT_INTERNAL_SLOT_SCENERY;
        }
    }

    // the slots' bodies, and their moons
    const double home_radius = gt_internal_read(_c, GT_COSMOS_RADIUS, -1);

    for (uint32_t k = 0u; (k < count) && (status == GT_OK); ++k)
    {
        struct gt_internal_slot* slot  = &slots[k];
        const double             out   = (count > 1u)
                                             ? (double)k / (double)(count - 1u)
                                             : 0.5;
        uint32_t                 extra = 0u;

        if (slot->kind == GT_INTERNAL_SLOT_COURSE)
        {
            slot->body = gt_internal_course_body(_c, GT_BODY_PLANET, core, _s,
                                                 slot->area);
            extra      = (uint32_t)gt_internal_read_int(_c, GT_COSMOS_MOONS,
                                                        slot->area);

            if ( (slot->body >= 0) &&
                 (slot->area < 0) )
            {
                _c->home = (_c->home < 0) ? slot->body : _c->home;
            }
        }
        else if (slot->kind == GT_INTERNAL_SLOT_BELT)
        {
            slot->body = gt_internal_body_new(_c, GT_BODY_BELT, core, _s);
        }
        else if (gt_internal_draw(_c, 0.0, 1.0) < _c->giants)
        {
            const double size = gt_internal_draw(_c, 2.0, 3.4);

            slot->body = gt_internal_giant(_c, core, _s, home_radius * size);
            extra      = (_c->moons > 0)
                             ? gt_rng_below(&_c->rng, (uint32_t)_c->moons + 2u)
                             : 0u;
        }
        else
        {
            const int32_t surface = gt_internal_scenery_surface(_c, out);
            const double  size    = gt_internal_draw(_c, 0.35, 0.9);

            slot->body = gt_internal_scenery_body(_c, GT_BODY_PLANET, core, _s,
                                                  surface, home_radius * size);
            extra      = (_c->moons > 0)
                             ? gt_rng_below(&_c->rng,
                                            (uint32_t)_c->moons / 2u + 2u)
                             : 0u;
        }

        if (slot->body < 0)
        {
            status = GT_ERR_MEMORY;

            break;
        }

        if (slot->kind == GT_INTERNAL_SLOT_BELT)
        {
            continue;
        }

        // the areas this world's moons hold
        uint32_t held = 0u;

        for (uint32_t m = 0u; m < moons; ++m)
        {
            if (moon_slot[m] == (int32_t)k)
            {
                moon_areas[held] = moon_areas[m];
                moon_slot[held]  = -1;
                ++held;
            }
        }

        status = gt_internal_moons(_c, slot->body, moon_areas, held, extra);

        // the moon lists, less those just made
        for (uint32_t m = 0u, kept = 0u; m < moons; ++m)
        {
            if (moon_slot[m] >= 0)
            {
                moon_areas[kept] = moon_areas[m];
                moon_slot[kept]  = moon_slot[m];
                ++kept;
            }
        }

        moons -= held;
    }

    // orbits outward: each clears the last and its moons
    double last_orbit  = 0.0;
    double last_extent = star_extent * 1.6;

    for (uint32_t k = 0u; (k < count) && (status == GT_OK); ++k)
    {
        const int32_t  b       = slots[k].body;
        const int32_t  belt    = slots[k].kind == GT_INTERNAL_SLOT_BELT;
        const double   nominal = _c->first_orbit *
                                 gt_math_pow(_c->spacing, (double)k);
        const double   extent  = belt ? nominal * 0.07
                                      : gt_internal_extent(_c, b);
        const double   orbit   = gt_math_max(nominal,
                                             last_orbit + last_extent +
                                             extent +
                                             _c->first_orbit * 0.12);
        const double   e       = gt_internal_draw(_c, 0.0, 1.0);
        const double   i       = gt_internal_draw(_c, -1.0, 1.0);
        const double   node    = gt_internal_draw(_c, 0.0, GT_MATH_TAU);
        const double   phase   = gt_internal_draw(_c, 0.0, GT_MATH_TAU);
        struct gt_body* body   = GT_INTERNAL_BODY(_c, b);

        body->orbit = (float)orbit;
        body->node  = (float)node;
        body->phase = (float)phase;

        if (belt)
        {
            body->radius      = (float)(orbit * 0.07);
            body->inclination = (float)(i * _c->inclination *
                                        GT_INTERNAL_DEG * 0.3);
            status            = gt_internal_asteroids(_c, b);
        }
        else
        {
            body->eccentricity = (float)(e * _c->eccentricity);
            body->inclination  = (float)(i * _c->inclination *
                                         GT_INTERNAL_DEG);
        }

        last_orbit  = orbit;
        last_extent = extent;
    }

    // comets, on long ellipses across the system
    for (int32_t k = 0; (k < _c->comets) && (status == GT_OK); ++k)
    {
        const int32_t b = gt_internal_body_new(_c, GT_BODY_COMET, core, _s);

        if (b < 0)
        {
            status = GT_ERR_MEMORY;

            break;
        }

        const double reach = gt_math_max(last_orbit, _c->first_orbit);
        double       draws[6];

        draws[0] = gt_internal_draw(_c, 0.5, 1.1);
        draws[1] = gt_internal_draw(_c, 0.72, 0.94);
        draws[2] = gt_internal_draw(_c, -1.0, 1.0);
        draws[3] = gt_internal_draw(_c, 0.0, GT_MATH_TAU);
        draws[4] = gt_internal_draw(_c, 0.0, GT_MATH_TAU);
        draws[5] = gt_internal_draw(_c, 3.0, 7.0);

        struct gt_body* comet = GT_INTERNAL_BODY(_c, b);

        comet->orbit        = (float)(reach * draws[0]);
        comet->eccentricity = (float)draws[1];
        comet->inclination  = (float)(draws[2] * 50.0 * GT_INTERNAL_DEG);
        comet->node         = (float)draws[3];
        comet->phase        = (float)draws[4];
        comet->radius       = (float)(draws[5] * _c->star_radius / 70.0);
        comet->color        = 0xcfe8ffu;
        comet->atmosphere   = 0x9fd0ffu;
        comet->haze         = 1.5f;
    }

    free(slots);
    free(moon_areas);
    free(moon_slot);

    return status;
}


//==============================================================================
// 5.  TESSELLATIONS
//==============================================================================

static int32_t
gt_internal_facet_new(struct gt_internal_cosmos* _c,
                      int32_t                    _body,
                      struct gt_v3               _v,
                      double                     _size,
                      const struct gt_v3*        _corners,
                      int32_t                    _count,
                      int32_t                    _axis)
{
    struct gt_world* w = _c->world;
    struct gt_facet* f = (struct gt_facet*)gt_vec_push(&w->facets);

    if (!f)
    {
        return GT_ERR_MEMORY;
    }

    f->x            = (float)_v.x;
    f->y            = (float)_v.y;
    f->z            = (float)_v.z;
    f->size         = (float)_size;
    f->body         = _body;
    f->cell         = -1;
    f->place        = -1;
    f->slot         = -1;
    f->area         = -1;
    f->biome        = -1;
    f->first_corner = (_count > 0) ? (int32_t)w->corners.count : -1;
    f->corner_count = _count;
    f->axis         = _axis;

    for (int32_t k = 0; k < _count; ++k)
    {
        float* q = (float*)gt_vec_push(&w->corners);

        if (!q)
        {
            return GT_ERR_MEMORY;
        }

        q[0] = (float)_corners[k].x;
        q[1] = (float)_corners[k].y;
        q[2] = (float)_corners[k].z;
    }

    return GT_OK;
}

// the mean angle from a center to its corners
static double
gt_internal_facet_size(struct gt_v3        _v,
                       const struct gt_v3* _corners,
                       int32_t             _count)
{
    double sum = 0.0;

    for (int32_t k = 0; k < _count; ++k)
    {
        sum += gt_math_acos(gt_v3_dot(_v, _corners[k]));
    }

    return (_count > 0) ? sum / (double)_count : 0.0;
}

// a tangent frame at _v: (u, w, v) right-handed, so angles about _v run
// counter-clockwise seen from outside
static void
gt_internal_tangent(struct gt_v3  _v,
                    struct gt_v3* _u,
                    struct gt_v3* _w)
{
    const struct gt_v3 ref = (gt_math_abs(_v.y) < 0.9)
                                 ? gt_v3_make(0.0, 1.0, 0.0)
                                 : gt_v3_make(1.0, 0.0, 0.0);

    *_u = gt_v3_unit(gt_v3_cross(ref, _v));
    *_w = gt_v3_cross(_v, *_u);

    return;
}

// 5.1    Hexagons: a Goldberg sphere, the dual of a subdivided icosahedron
//------------------------------------------------------------------------------

static const double GT_ICO_V[12][3] =
{
    { -1.0,  GT_INTERNAL_PHI,  0.0 }, {  1.0,  GT_INTERNAL_PHI,  0.0 },
    { -1.0, -GT_INTERNAL_PHI,  0.0 }, {  1.0, -GT_INTERNAL_PHI,  0.0 },
    {  0.0, -1.0,  GT_INTERNAL_PHI }, {  0.0,  1.0,  GT_INTERNAL_PHI },
    {  0.0, -1.0, -GT_INTERNAL_PHI }, {  0.0,  1.0, -GT_INTERNAL_PHI },
    {  GT_INTERNAL_PHI,  0.0, -1.0 }, {  GT_INTERNAL_PHI,  0.0,  1.0 },
    { -GT_INTERNAL_PHI,  0.0, -1.0 }, { -GT_INTERNAL_PHI,  0.0,  1.0 }
};

static const int32_t GT_ICO_F[20][3] =
{
    { 0, 11, 5 }, { 0, 5, 1 }, { 0, 1, 7 }, { 0, 7, 10 }, { 0, 10, 11 },
    { 1, 5, 9 }, { 5, 11, 4 }, { 11, 10, 2 }, { 10, 7, 6 }, { 7, 1, 8 },
    { 3, 9, 4 }, { 3, 4, 2 }, { 3, 2, 6 }, { 3, 6, 8 }, { 3, 8, 9 },
    { 4, 9, 5 }, { 2, 4, 11 }, { 6, 2, 10 }, { 8, 6, 7 }, { 9, 8, 1 }
};

struct gt_internal_ico
{
    int32_t n;
    int32_t edge_count;
    int32_t edges[30][2];      // corners, the lower first
    int32_t face_edge[20][3];  // each face's AB, AC, BC
};

static int32_t
gt_internal_ico_edge(struct gt_internal_ico* _ico,
                     int32_t                 _a,
                     int32_t                 _b)
{
    const int32_t lo = (_a < _b) ? _a : _b;
    const int32_t hi = (_a < _b) ? _b : _a;

    for (int32_t e = 0; e < _ico->edge_count; ++e)
    {
        if ( (_ico->edges[e][0] == lo) &&
             (_ico->edges[e][1] == hi) )
        {
            return e;
        }
    }

    _ico->edges[_ico->edge_count][0] = lo;
    _ico->edges[_ico->edge_count][1] = hi;

    return _ico->edge_count++;
}

/*
gt_internal_ico_index
  The vertex at (_i, _j) of face _f's grid, A + (B - A) i/n + (C - A) j/n:
the twelve corners first, then each edge's n - 1 inner vertices, then each
face's (n - 1)(n - 2)/2 inner ones -- 10 n^2 + 2 in all, each once.
*/
static uint32_t
gt_internal_ico_index(const struct gt_internal_ico* _ico,
                      int32_t                       _f,
                      int32_t                       _i,
                      int32_t                       _j)
{
    const int32_t  n = _ico->n;
    const int32_t* F = GT_ICO_F[_f];
    int32_t        e = -1;
    int32_t        from = 0;
    int32_t        step = 0;

    if ( (_i == 0) && (_j == 0) )
    {
        return (uint32_t)F[0];
    }

    if ( (_i == n) && (_j == 0) )
    {
        return (uint32_t)F[1];
    }

    if ( (_i == 0) && (_j == n) )
    {
        return (uint32_t)F[2];
    }

    if (_j == 0)
    {
        e    = _ico->face_edge[_f][0];
        from = F[0];
        step = _i;
    }
    else if (_i == 0)
    {
        e    = _ico->face_edge[_f][1];
        from = F[0];
        step = _j;
    }
    else if (_i + _j == n)
    {
        e    = _ico->face_edge[_f][2];
        from = F[1];
        step = _j;
    }

    if (e >= 0)
    {
        const int32_t k = (_ico->edges[e][0] == from) ? step : n - step;

        return 12u + (uint32_t)e * (uint32_t)(n - 1) + (uint32_t)(k - 1);
    }

    return 12u + 30u * (uint32_t)(n - 1) +
           (uint32_t)_f * (uint32_t)((n - 1) * (n - 2) / 2) +
           (uint32_t)((_i - 1) * (n - 1) - (_i - 1) * _i / 2 + (_j - 1));
}

static int32_t
gt_internal_tess_hex(struct gt_internal_cosmos* _c,
                     int32_t                    _body,
                     int32_t                    _n)
{
    struct gt_internal_ico ico;

    memset(&ico, 0, sizeof(ico));
    ico.n = _n;

    for (int32_t f = 0; f < 20; ++f)
    {
        ico.face_edge[f][0] = gt_internal_ico_edge(&ico, GT_ICO_F[f][0],
                                                   GT_ICO_F[f][1]);
        ico.face_edge[f][1] = gt_internal_ico_edge(&ico, GT_ICO_F[f][0],
                                                   GT_ICO_F[f][2]);
        ico.face_edge[f][2] = gt_internal_ico_edge(&ico, GT_ICO_F[f][1],
                                                   GT_ICO_F[f][2]);
    }

    const uint32_t n      = (uint32_t)_n;
    const uint32_t V      = 10u * n * n + 2u;
    const uint32_t T      = 20u * n * n;
    struct gt_v3*  pos    = (struct gt_v3*)calloc(V, sizeof(*pos));
    uint8_t*       seen   = (uint8_t*)calloc(V, 1u);
    uint32_t*      tri    = (uint32_t*)malloc((size_t)T * 3u *
                                              sizeof(uint32_t));
    uint32_t*      start  = (uint32_t*)calloc(V + 1u, sizeof(uint32_t));
    uint32_t*      cursor = (uint32_t*)calloc(V + 1u, sizeof(uint32_t));
    uint32_t*      inc    = (uint32_t*)malloc((size_t)T * 3u *
                                              sizeof(uint32_t));
    int32_t        status = GT_OK;

    if ( (!pos) || (!seen) || (!tri) || (!start) || (!cursor) || (!inc) )
    {
        status = GT_ERR_MEMORY;
    }

    // the grid of each face, and its triangles
    uint32_t t = 0u;

    for (int32_t f = 0; (f < 20) && (status == GT_OK); ++f)
    {
        const struct gt_v3 A = gt_v3_make(GT_ICO_V[GT_ICO_F[f][0]][0],
                                          GT_ICO_V[GT_ICO_F[f][0]][1],
                                          GT_ICO_V[GT_ICO_F[f][0]][2]);
        const struct gt_v3 B = gt_v3_make(GT_ICO_V[GT_ICO_F[f][1]][0],
                                          GT_ICO_V[GT_ICO_F[f][1]][1],
                                          GT_ICO_V[GT_ICO_F[f][1]][2]);
        const struct gt_v3 C = gt_v3_make(GT_ICO_V[GT_ICO_F[f][2]][0],
                                          GT_ICO_V[GT_ICO_F[f][2]][1],
                                          GT_ICO_V[GT_ICO_F[f][2]][2]);

        for (int32_t i = 0; i <= _n; ++i)
        {
            for (int32_t j = 0; j <= _n - i; ++j)
            {
                const uint32_t idx = gt_internal_ico_index(&ico, f, i, j);

                if (!seen[idx])
                {
                    const double u = (double)i / (double)_n;
                    const double v = (double)j / (double)_n;

                    pos[idx]  = gt_v3_unit(gt_v3_add(
                                    gt_v3_scale(A, 1.0 - u - v),
                                    gt_v3_add(gt_v3_scale(B, u),
                                              gt_v3_scale(C, v))));
                    seen[idx] = 1u;
                }
            }
        }

        for (int32_t i = 0; i < _n; ++i)
        {
            for (int32_t j = 0; j < _n - i; ++j)
            {
                tri[3u * t]      = gt_internal_ico_index(&ico, f, i, j);
                tri[3u * t + 1u] = gt_internal_ico_index(&ico, f, i + 1, j);
                tri[3u * t + 2u] = gt_internal_ico_index(&ico, f, i, j + 1);
                ++t;

                if (i + j < _n - 1)
                {
                    tri[3u * t]      = gt_internal_ico_index(&ico, f, i + 1,
                                                             j);
                    tri[3u * t + 1u] = gt_internal_ico_index(&ico, f, i + 1,
                                                             j + 1);
                    tri[3u * t + 2u] = gt_internal_ico_index(&ico, f, i,
                                                             j + 1);
                    ++t;
                }
            }
        }
    }

    // each vertex's triangles
    if (status == GT_OK)
    {
        for (uint32_t k = 0u; k < 3u * T; ++k)
        {
            ++start[tri[k] + 1u];
        }

        for (uint32_t v = 0u; v < V; ++v)
        {
            start[v + 1u] += start[v];
            cursor[v]      = start[v];
        }

        for (uint32_t k = 0u; k < T; ++k)
        {
            for (uint32_t m = 0u; m < 3u; ++m)
            {
                inc[cursor[tri[3u * k + m]]++] = k;
            }
        }
    }

    // each vertex a facet: its triangles' centers its corners, in turn
    for (uint32_t v = 0u; (v < V) && (status == GT_OK); ++v)
    {
        struct gt_v3 corners[6];
        double       angles[6];
        int32_t      count = 0;
        struct gt_v3 u;
        struct gt_v3 w;

        gt_internal_tangent(pos[v], &u, &w);

        for (uint32_t k = start[v]; (k < start[v + 1u]) && (count < 6); ++k)
        {
            const uint32_t     tk = inc[k];
            const struct gt_v3 c  = gt_v3_unit(gt_v3_add(
                                        pos[tri[3u * tk]],
                                        gt_v3_add(pos[tri[3u * tk + 1u]],
                                                  pos[tri[3u * tk + 2u]])));
            const double       a  = gt_math_atan2(gt_v3_dot(c, w),
                                                  gt_v3_dot(c, u));
            int32_t            at = count++;

            // insertion, by angle
            while ( (at > 0) &&
                    (angles[at - 1] > a) )
            {
                angles[at]  = angles[at - 1];
                corners[at] = corners[at - 1];
                --at;
            }

            angles[at]  = a;
            corners[at] = c;
        }

        status = gt_internal_facet_new(_c, _body, pos[v],
                                       gt_internal_facet_size(pos[v],
                                                              corners, count),
                                       corners, count, -1);
    }

    free(pos);
    free(seen);
    free(tri);
    free(start);
    free(cursor);
    free(inc);

    return status;
}

// 5.2    Squares: a cube-sphere, equal-angle
//------------------------------------------------------------------------------

// each face's normal, then its u and v, u x v the normal
static const double GT_CUBE[6][3][3] =
{
    { {  1.0, 0.0, 0.0 }, { 0.0, 0.0, -1.0 }, { 0.0, 1.0,  0.0 } },
    { { -1.0, 0.0, 0.0 }, { 0.0, 0.0,  1.0 }, { 0.0, 1.0,  0.0 } },
    { { 0.0,  1.0, 0.0 }, { 1.0, 0.0,  0.0 }, { 0.0, 0.0, -1.0 } },
    { { 0.0, -1.0, 0.0 }, { 1.0, 0.0,  0.0 }, { 0.0, 0.0,  1.0 } },
    { { 0.0, 0.0,  1.0 }, {  1.0, 0.0, 0.0 }, { 0.0, 1.0,  0.0 } },
    { { 0.0, 0.0, -1.0 }, { -1.0, 0.0, 0.0 }, { 0.0, 1.0,  0.0 } }
};

static struct gt_v3
gt_internal_cube_point(int32_t _f,
                       double  _a,
                       double  _b)
{
    const double qa = _a * GT_MATH_PI / 4.0;
    const double qb = _b * GT_MATH_PI / 4.0;
    const double ta = gt_math_sin(qa) / gt_math_cos(qa);
    const double tb = gt_math_sin(qb) / gt_math_cos(qb);

    return gt_v3_unit(gt_v3_make(
        GT_CUBE[_f][0][0] + ta * GT_CUBE[_f][1][0] + tb * GT_CUBE[_f][2][0],
        GT_CUBE[_f][0][1] + ta * GT_CUBE[_f][1][1] + tb * GT_CUBE[_f][2][1],
        GT_CUBE[_f][0][2] + ta * GT_CUBE[_f][1][2] + tb * GT_CUBE[_f][2][2]));
}

static int32_t
gt_internal_tess_quad(struct gt_internal_cosmos* _c,
                      int32_t                    _body,
                      int32_t                    _n)
{
    for (int32_t f = 0; f < 6; ++f)
    {
        for (int32_t j = 0; j < _n; ++j)
        {
            for (int32_t i = 0; i < _n; ++i)
            {
                const double a0 = -1.0 + 2.0 * (double)i / (double)_n;
                const double a1 = -1.0 + 2.0 * (double)(i + 1) / (double)_n;
                const double b0 = -1.0 + 2.0 * (double)j / (double)_n;
                const double b1 = -1.0 + 2.0 * (double)(j + 1) / (double)_n;
                struct gt_v3 corners[4];

                corners[0] = gt_internal_cube_point(f, a0, b0);
                corners[1] = gt_internal_cube_point(f, a1, b0);
                corners[2] = gt_internal_cube_point(f, a1, b1);
                corners[3] = gt_internal_cube_point(f, a0, b1);

                const struct gt_v3 v = gt_internal_cube_point(
                                           f, (a0 + a1) * 0.5,
                                           (b0 + b1) * 0.5);
                const int32_t status = gt_internal_facet_new(
                    _c, _body, v, gt_internal_facet_size(v, corners, 4),
                    corners, 4, -1);

                if (status != GT_OK)
                {
                    return status;
                }
            }
        }
    }

    return GT_OK;
}

// 5.3    Cubes: the shell of a voxel sphere
//------------------------------------------------------------------------------

// the deepest |k| inside the sphere in column (i, j), or -1
static int32_t
gt_internal_voxel_reach(int32_t _i,
                        int32_t _j,
                        double  _r2)
{
    const double left = _r2 - (double)_i * (double)_i -
                        (double)_j * (double)_j;

    return (left < 0.0) ? -1 : (int32_t)gt_math_floor(gt_math_sqrt(left));
}

/*
gt_internal_tess_voxel
  The voxels inside a sphere of radius n + 1/2 with a face to the outside,
column by column: in column (i, j) those beyond the shortest neighbouring
column, and its ends. A voxel's x, y, z are its grid point over n, so cubes
of edge radius / n stand on a grid. With _c null it only counts them.
*/
static int32_t
gt_internal_tess_voxel(struct gt_internal_cosmos* _c,
                       int32_t                    _body,
                       int32_t                    _n,
                       uint64_t*                  _count)
{
    const double r2    = ((double)_n + 0.5) * ((double)_n + 0.5);
    uint64_t     count = 0u;

    for (int32_t i = -_n - 1; i <= _n + 1; ++i)
    {
        for (int32_t j = -_n - 1; j <= _n + 1; ++j)
        {
            const int32_t K = gt_internal_voxel_reach(i, j, r2);

            if (K < 0)
            {
                continue;
            }

            int32_t m = gt_internal_voxel_reach(i + 1, j, r2);
            int32_t o = gt_internal_voxel_reach(i - 1, j, r2);

            m = (o < m) ? o : m;
            o = gt_internal_voxel_reach(i, j + 1, r2);
            m = (o < m) ? o : m;
            o = gt_internal_voxel_reach(i, j - 1, r2);
            m = (o < m) ? o : m;
            m = (m < K) ? m : K - 1;

            const uint64_t here = (m < 0) ? (uint64_t)(2 * K + 1)
                                          : (uint64_t)(2 * (K - m));

            count += here;

            if (!_c)
            {
                continue;
            }

            for (int32_t k = -K; k <= K; ++k)
            {
                if ( (m >= 0) &&
                     (k >= -m) &&
                     (k <= m) )
                {
                    k = m;

                    continue;
                }

                const int32_t ai   = (i < 0) ? -i : i;
                const int32_t aj   = (j < 0) ? -j : j;
                const int32_t ak   = (k < 0) ? -k : k;
                const int32_t axis = ( (ai >= aj) && (ai >= ak) )
                                         ? ((i >= 0) ? 0 : 1)
                                         : (aj >= ak) ? ((j >= 0) ? 2 : 3)
                                                      : ((k >= 0) ? 4 : 5);
                const double  length = gt_math_sqrt((double)i * i +
                                                    (double)j * j +
                                                    (double)k * k);
                const int32_t status = gt_internal_facet_new(
                    _c, _body,
                    gt_v3_make((double)i / (double)_n,
                               (double)j / (double)_n,
                               (double)k / (double)_n),
                    0.5 / length, NULL, 0, axis);

                if (status != GT_OK)
                {
                    return status;
                }
            }
        }
    }

    if (_count)
    {
        *_count = count;
    }

    return GT_OK;
}

// 5.4    Points: a Fibonacci sphere
//------------------------------------------------------------------------------

static int32_t
gt_internal_tess_points(struct gt_internal_cosmos* _c,
                        int32_t                    _body,
                        int32_t                    _n)
{
    const uint32_t N    = 10u * (uint32_t)_n * (uint32_t)_n + 2u;
    const double   size = 2.0 / gt_math_sqrt((double)N);

    for (uint32_t i = 0u; i < N; ++i)
    {
        const double y   = 1.0 - (2.0 * (double)i + 1.0) / (double)N;
        const double r   = gt_math_sqrt(gt_math_max(0.0, 1.0 - y * y));
        double       th  = (double)i * GT_INTERNAL_GOLDEN;

        th -= GT_MATH_TAU * gt_math_floor(th / GT_MATH_TAU);

        const int32_t status = gt_internal_facet_new(
            _c, _body,
            gt_v3_make(gt_math_cos(th) * r, y, gt_math_sin(th) * r),
            size, NULL, 0, -1);

        if (status != GT_OK)
        {
            return status;
        }
    }

    return GT_OK;
}

// how many facets a tessellation of frequency _n makes
static uint64_t
gt_internal_tess_count(int32_t _tess,
                       int32_t _n)
{
    const uint64_t n     = (uint64_t)_n;
    uint64_t       count = 0u;

    switch (_tess)
    {
        case GT_TESS_QUAD:
            return 6u * n * n;
        case GT_TESS_VOXEL:
            (void)gt_internal_tess_voxel(NULL, -1, _n, &count);

            return count;
        default:
            return 10u * n * n + 2u;
    }
}

// the least frequency whose facets reach _target
static int32_t
gt_internal_tess_fit(int32_t _tess,
                     double  _target)
{
    int32_t n = 2;

    switch (_tess)
    {
        case GT_TESS_QUAD:
            n = (int32_t)gt_math_ceil(gt_math_sqrt(_target / 6.0));
            break;
        case GT_TESS_VOXEL:
            n = (int32_t)gt_math_ceil(gt_math_sqrt(_target /
                                                   (5.0 * GT_MATH_PI)));
            break;
        default:
            n = (int32_t)gt_math_ceil(gt_math_sqrt(
                    gt_math_max(_target - 2.0, 10.0) / 10.0));
            break;
    }

    n = (n < 2) ? 2 : (n > 256) ? 256 : n;

    // a voxel shell's count is found, not figured
    while ( (_tess == GT_TESS_VOXEL) &&
            (n > 2) &&
            ((double)gt_internal_tess_count(_tess, n - 1) >= _target) )
    {
        --n;
    }

    while ( (_tess == GT_TESS_VOXEL) &&
            (n < 256) &&
            ((double)gt_internal_tess_count(_tess, n) < _target) )
    {
        ++n;
    }

    return n;
}


//==============================================================================
// 6.  LANDS: THE FLAT WORLD ON A SPHERE
//==============================================================================

static const struct gt_internal_land*
gt_internal_land_of(const struct gt_internal_cosmos* _c,
                    int32_t                          _body)
{
    for (uint32_t k = 0u; k < _c->land_count; ++k)
    {
        if (_c->lands[k].body == _body)
        {
            return &_c->lands[k];
        }
    }

    return NULL;
}

// a point of the flat world on a land's sphere
static struct gt_v3
gt_internal_land_sphere(const struct gt_internal_land* _l,
                        double                         _x,
                        double                         _z)
{
    const double dx = _x - _l->cx;
    const double dz = _z - _l->cz;
    const double d  = gt_math_sqrt(dx * dx + dz * dz);

    if (d < 1e-9)
    {
        return _l->p;
    }

    const double phi = gt_math_min(d / _l->reach * _l->cover, GT_MATH_PI);

    return gt_v3_unit(gt_v3_add(
        gt_v3_scale(_l->p, gt_math_cos(phi)),
        gt_v3_scale(gt_v3_add(gt_v3_scale(_l->a1, dx / d),
                              gt_v3_scale(_l->a2, dz / d)),
                    gt_math_sin(phi))));
}

// a point of a land's sphere on the flat world; its angle from the center
static double
gt_internal_land_flat(const struct gt_internal_land* _l,
                      struct gt_v3                   _v,
                      double*                        _x,
                      double*                        _z)
{
    const double phi = gt_math_acos(gt_v3_dot(_v, _l->p));
    const double s1  = gt_v3_dot(_v, _l->a1);
    const double s2  = gt_v3_dot(_v, _l->a2);
    const double s   = gt_math_sqrt(s1 * s1 + s2 * s2);
    const double d   = phi / _l->cover * _l->reach;

    *_x = (s < 1e-12) ? _l->cx : _l->cx + d * s1 / s;
    *_z = (s < 1e-12) ? _l->cz : _l->cz + d * s2 / s;

    return phi;
}

/*
gt_internal_cosmos_lands
  Each world that holds land: its land's center and reach on the flat world
-- the home's, all of it; an area's own world's, the area's cells, with two
cells to spare -- and the cap it is wrapped onto, at its latitude.
*/
static int32_t
gt_internal_cosmos_lands(struct gt_internal_cosmos* _c)
{
    struct gt_world* w = _c->world;
    double           ox = 0.0;
    double           oz = 0.0;
    double           sx = 0.0;
    double           sz = 0.0;

    gt_hex_to_world(0, 0, &ox, &oz);
    gt_hex_to_world(1, 0, &sx, &sz);

    const double step = gt_math_sqrt((sx - ox) * (sx - ox) +
                                     (sz - oz) * (sz - oz));

    _c->lands = (struct gt_internal_land*)calloc(w->bodies.count + 1u,
                                                 sizeof(*_c->lands));

    if (!_c->lands)
    {
        return GT_ERR_MEMORY;
    }

    for (uint32_t b = 0u; b < w->bodies.count; ++b)
    {
        const struct gt_body* body = GT_INTERNAL_BODY(_c, b);

        if (!(body->flags & GT_BODY_COURSE))
        {
            continue;
        }

        struct gt_internal_land* L    = &_c->lands[_c->land_count++];
        const int32_t            area = body->area;
        const int32_t            all  = area < 0;
        double                   lo_x = 0.0;
        double                   hi_x = 0.0;
        double                   lo_z = 0.0;
        double                   hi_z = 0.0;
        double                   sum_x = 0.0;
        double                   sum_z = 0.0;
        uint32_t                 n     = 0u;

        L->body = (int32_t)b;

        // the land: every cell, or the area's; else its places
        for (int pass = 0; (pass < 2) && (n == 0u); ++pass)
        {
            const uint32_t total = (pass == 0) ? w->cells.count
                                               : w->places.count;

            for (uint32_t i = 0u; i < total; ++i)
            {
                double  x = 0.0;
                double  z = 0.0;
                int32_t a = -1;

                if (pass == 0)
                {
                    const struct gt_cell* c = (const struct gt_cell*)
                                              gt_vec_at(&w->cells, i);

                    x = (double)c->x;
                    z = (double)c->z;
                    a = c->area;
                }
                else
                {
                    const struct gt_place* p = (const struct gt_place*)
                                               gt_vec_at(&w->places, i);

                    x = (double)p->x;
                    z = (double)p->z;
                    a = p->area;
                }

                if ( (!all) &&
                     (a != area) )
                {
                    continue;
                }

                lo_x   = (n == 0u) ? x : gt_math_min(lo_x, x);
                hi_x   = (n == 0u) ? x : gt_math_max(hi_x, x);
                lo_z   = (n == 0u) ? z : gt_math_min(lo_z, z);
                hi_z   = (n == 0u) ? z : gt_math_max(hi_z, z);
                sum_x += x;
                sum_z += z;
                ++n;
            }
        }

        if (n == 0u)
        {
            const struct gt_area* a = ( (area >= 0) &&
                                        ((uint32_t)area < w->areas.count) )
                                      ? (const struct gt_area*)gt_vec_at(
                                            &w->areas, (uint32_t)area)
                                      : NULL;

            L->cx = a ? (double)a->x : 0.0;
            L->cz = a ? (double)a->z : 0.0;
        }
        else if (all)
        {
            L->cx = (lo_x + hi_x) * 0.5;
            L->cz = (lo_z + hi_z) * 0.5;
        }
        else
        {
            L->cx = sum_x / (double)n;
            L->cz = sum_z / (double)n;
        }

        // its reach: the farthest of its own, and a margin
        double reach = 0.0;

        for (uint32_t i = 0u; i < w->cells.count; ++i)
        {
            const struct gt_cell* c = (const struct gt_cell*)gt_vec_at(
                                          &w->cells, i);

            if ( all ||
                 (c->area == area) )
            {
                const double dx = (double)c->x - L->cx;
                const double dz = (double)c->z - L->cz;

                reach = gt_math_max(reach, gt_math_sqrt(dx * dx + dz * dz));
            }
        }

        for (uint32_t i = 0u; i < w->places.count; ++i)
        {
            const struct gt_place* p = (const struct gt_place*)gt_vec_at(
                                           &w->places, i);

            if ( all ||
                 (p->area == area) )
            {
                const double dx = (double)p->x - L->cx;
                const double dz = (double)p->z - L->cz;

                reach = gt_math_max(reach, gt_math_sqrt(dx * dx + dz * dz) +
                                           4.0 * step);
            }
        }

        L->reach = gt_math_max(reach + (all ? 1.0 : 2.0) * step, 4.0 * step);

        for (uint32_t i = 0u; i < w->cells.count; ++i)
        {
            const struct gt_cell* c  = (const struct gt_cell*)gt_vec_at(
                                           &w->cells, i);
            const double          dx = (double)c->x - L->cx;
            const double          dz = (double)c->z - L->cz;

            L->cells += (dx * dx + dz * dz <= L->reach * L->reach) ? 1u : 0u;
        }

        const double cover    = gt_internal_read(_c, GT_COSMOS_COVERAGE, area);
        const double latitude = gt_internal_read(_c, GT_COSMOS_LATITUDE,
                                                 area) * GT_INTERNAL_DEG;

        L->cover = gt_math_clamp(cover, 10.0, 180.0) * GT_INTERNAL_DEG;
        L->p     = gt_v3_make(0.0, gt_math_sin(latitude),
                              gt_math_cos(latitude));
        L->a1    = gt_v3_make(1.0, 0.0, 0.0);
        L->a2    = gt_v3_make(0.0, -gt_math_cos(latitude),
                              gt_math_sin(latitude));
    }

    return GT_OK;
}


//==============================================================================
// 7.  SURFACES
//==============================================================================

struct gt_internal_crater
{
    struct gt_v3 c;
    double       r;
};

// the share _share of the wilds' noise lies below: the pure wilds' when
// there are any, else every wild facet's
static double
gt_internal_quantile(const double* _raw,
                     const double* _t,
                     uint32_t      _count,
                     double        _share)
{
    uint32_t hist[1024];
    double   lo   = 0.0;
    double   hi   = 0.0;
    uint32_t n    = 0u;
    double   need = 1.0;

    for (int pass = 0; (pass < 2) && (n == 0u); ++pass)
    {
        need = (pass == 0) ? 1.0 : 0.0;

        for (uint32_t k = 0u; k < _count; ++k)
        {
            if (_t[k] >= need)
            {
                lo = (n == 0u) ? _raw[k] : gt_math_min(lo, _raw[k]);
                hi = (n == 0u) ? _raw[k] : gt_math_max(hi, _raw[k]);
                ++n;
            }
        }
    }

    if (n == 0u)
    {
        return 0.0;
    }

    if ( (_share <= 0.0) ||
         (hi <= lo) )
    {
        return lo - 1e-9;
    }

    if (_share >= 1.0)
    {
        return hi + 1e-9;
    }

    memset(hist, 0, sizeof(hist));

    for (uint32_t k = 0u; k < _count; ++k)
    {
        if (_t[k] >= need)
        {
            const int32_t bin = (int32_t)((_raw[k] - lo) / (hi - lo) *
                                          1023.999);

            ++hist[(bin < 0) ? 0 : (bin > 1023) ? 1023 : bin];
        }
    }

    const double target = _share * (double)n;
    double       below  = 0.0;

    for (int32_t b = 0; b < 1024; ++b)
    {
        if (below + (double)hist[b] >= target)
        {
            const double into = (hist[b] > 0u)
                                    ? (target - below) / (double)hist[b]
                                    : 0.0;

            return lo + ((double)b + into) / 1024.0 * (hi - lo);
        }

        below += (double)hist[b];
    }

    return hi;
}

// the wilds' noise at a point: the world's own field, and its craters
static double
gt_internal_wild_raw(const struct gt_internal_cosmos*  _c,
                     int32_t                           _body,
                     struct gt_v3                      _v,
                     const struct gt_internal_crater*  _craters,
                     uint32_t                          _crater_count,
                     uint8_t*                          _crater)
{
    const double f   = _c->frequency;
    const double off = (double)_body * 31.7;
    double       e   = gt_noise_fbm3(&_c->noise, _v.x * f + off,
                                     _v.y * f - off * 0.5, _v.z * f + 7.3,
                                     _c->octaves, 2.0, 0.5);

    *_crater = 0u;

    for (uint32_t k = 0u; k < _crater_count; ++k)
    {
        const double d = gt_math_acos(gt_v3_dot(_v, _craters[k].c)) /
                         _craters[k].r;

        if (d < 1.0)
        {
            e        -= (1.0 - d * d) * 0.35;
            *_crater  = 1u;
        }
        else if (d < 1.35)
        {
            e += (1.0 - (d - 1.0) / 0.35) * 0.08;
        }
    }

    return e;
}

static void
gt_internal_facet_from_cell(struct gt_internal_cosmos* _c,
                            struct gt_facet*           _f,
                            int32_t                    _cell,
                            int32_t                    _body)
{
    const struct gt_cell* cell = (const struct gt_cell*)gt_vec_at(
                                     &_c->world->cells, (uint32_t)_cell);
    const int32_t holder = ( (cell->area >= 0) &&
                             ((uint32_t)cell->area < _c->area_count) )
                           ? _c->areas[cell->area].body : _c->home;

    _f->height = cell->height;
    _f->biome  = cell->biome;
    _f->color  = cell->color;
    _f->flags  = (cell->flags & 127u) | GT_FACET_LAND;

    // the features: a trail, ice, lava; water above the sea stands at its
    // level, blue
    if (cell->flags & (GT_CELL_TRAIL | GT_CELL_BRIDGE))
    {
        _f->flags |= GT_FACET_TRAIL;
    }

    if (cell->flags & GT_CELL_ICE)
    {
        _f->flags |= GT_FACET_ICE;
    }

    if (cell->flags & GT_CELL_LAVA)
    {
        _f->flags |= GT_FACET_LAVA;
    }

    if ( (cell->flags & (GT_CELL_LAKE | GT_CELL_RIVER)) &&
         (cell->flags & GT_CELL_WATER) &&
         ((uint32_t)_cell < _c->world->levels.count) )
    {
        _f->height = ((const float*)_c->world->levels.data)[_cell];
        _f->color  = (cell->flags & GT_CELL_RIVER) ? 0x3f7fb8u : 0x4a86c0u;
        _f->flags |= GT_FACET_POOL;
    }

    // the course, if this world holds the cell's area; else land alone
    if (holder == _body)
    {
        _f->cell   = _cell;
        _f->place  = cell->place;
        _f->slot   = cell->slot;
        _f->area   = cell->area;
        _f->flags |= GT_FACET_COURSE;
    }
    else
    {
        _f->flags &= ~(GT_FACET_PLAZA | GT_FACET_ROAD | GT_FACET_GATE);
    }

    return;
}

/*
gt_internal_wild
  A wild facet's sea or ground, by its world's surface: water below the
sea's level (lava on a lava world, ice on an ice world or past the ice
latitude), and above it a biome from latitude, height and a moisture field,
colored as the biome djin colors the land.
*/
static void
gt_internal_wild(const struct gt_internal_cosmos* _c,
                 const struct gt_body*            _b,
                 struct gt_facet*                 _f,
                 struct gt_v3                     _v,
                 double                           _h,
                 double                           _roughness,
                 double                           _ice,
                 uint8_t                          _crater,
                 uint32_t                         _index)
{
    const int32_t s     = _b->type;
    const double  r     = gt_math_max(_roughness, 0.5);
    const double  lat   = gt_math_atan2(gt_math_abs(_v.y),
                                        gt_math_sqrt(_v.x * _v.x +
                                                     _v.z * _v.z));
    const double  tone  = gt_hash01((int32_t)_index, _f->body, _c->seed32);
    const double  jit   = (gt_hash01((int32_t)_index, 7, _c->seed32) - 0.5) *
                          0.12;
    const int32_t polar = lat > _ice + jit;
    const double  f     = _c->frequency * 1.7;
    const double  m     = gt_math_clamp01(0.5 + 1.1 * gt_noise_fbm3(
                              &_c->noise, _v.x * f + 37.1, _v.y * f - 11.3,
                              _v.z * f + 5.9, 3, 2.0, 0.5));

    _f->height = (float)_h;
    _f->flags  = _crater ? GT_FACET_CRATER : 0u;

    // the sea
    if ( (_h < 0.0) &&
         (s != GT_SURFACE_BARREN) )
    {
        const double depth = gt_math_clamp01(-_h / (r * 0.8));

        _f->flags |= GT_FACET_WATER;
        _f->biome  = -1;

        if (s == GT_SURFACE_LAVA)
        {
            _f->flags |= GT_FACET_LAVA;
            _f->color  = gt_internal_rgb_mix(_b->color, _b->color_alt, depth);
        }
        else if ( (s == GT_SURFACE_ICE) ||
                  polar )
        {
            _f->flags |= GT_FACET_ICE;
            _f->color  = gt_internal_rgb_mix(GT_INTERNAL_ICE,
                                             GT_SURFACE_SEA[GT_SURFACE_ICE],
                                             depth * 0.6 + tone * 0.2);
        }
        else
        {
            _f->color = gt_internal_rgb_mix(_b->color, _b->color_alt, depth);
        }

        return;
    }

    // the ground
    const double temperature = 1.0 - lat / (GT_MATH_PI * 0.5) -
                               gt_math_max(_h, 0.0) / (r * 3.0) +
                               (m - 0.5) * 0.1;
    int32_t      biome       = GT_BIOME_PLAINS;
    int32_t      snow        = 0;

    switch (s)
    {
        case GT_SURFACE_BARREN:
            _f->biome = -1;
            _f->color = gt_internal_rgb_mix(GT_INTERNAL_ROCK, GT_INTERNAL_DUST,
                                            gt_math_clamp01(_h / (r * 2.5)) *
                                            0.8 + tone * 0.2);
            _f->color = _crater ? gt_internal_rgb_mix(_f->color, 0x3e3e40u,
                                                      0.35)
                                : _f->color;

            return;
        case GT_SURFACE_LAVA:
            biome = GT_BIOME_VOLCANIC;
            break;
        case GT_SURFACE_ICE:
            biome = (_h > r * 0.8) ? GT_BIOME_ALPINE : GT_BIOME_TUNDRA;
            snow  = polar || (tone < 0.7);
            break;
        case GT_SURFACE_DESERT:
            biome = (_h > r) ? GT_BIOME_MESA
                  : (m > 0.62) ? GT_BIOME_SAVANNA : GT_BIOME_DESERT;
            snow  = polar;
            break;
        default:
            if (polar)
            {
                biome = GT_BIOME_TUNDRA;
                snow  = 1;
            }
            else if (temperature < 0.2)
            {
                biome = GT_BIOME_TUNDRA;
            }
            else if (_h > r * 1.1)
            {
                biome = GT_BIOME_ALPINE;
                snow  = _h > r * 1.5;
            }
            else if (_h > r * 0.65)
            {
                biome = GT_BIOME_FOOTHILLS;
            }
            else if ( (temperature > 0.6) &&
                      (m < 0.35) )
            {
                biome = GT_BIOME_DESERT;
            }
            else if ( (temperature > 0.5) &&
                      (m < 0.48) )
            {
                biome = GT_BIOME_SAVANNA;
            }
            else if ( (m > 0.7) &&
                      (_h < r * 0.12) )
            {
                biome = GT_BIOME_SWAMP;
            }
            else if (m > 0.46)
            {
                biome = GT_BIOME_FOREST;
            }
            break;
    }

    uint32_t color = gt_internal_rgb_mix(_c->ground[biome],
                                         _c->ground_alt[biome], tone);

    color = gt_internal_rgb_mix(color, _c->ground_light[biome],
                                gt_math_clamp01(_h / (r * 2.0)) * 0.35);

    if (snow)
    {
        _f->flags |= GT_FACET_SNOW | (polar ? GT_FACET_ICE : 0u);
        color      = gt_internal_rgb_mix(GT_INTERNAL_SNOW, color, 0.15);
    }
    else if ( (_h < r * 0.04) &&
              (s != GT_SURFACE_LAVA) &&
              (s != GT_SURFACE_ICE) )
    {
        _f->flags |= GT_FACET_SAND;
        color      = gt_internal_rgb_mix(GT_INTERNAL_SAND, color, 0.2);
    }

    _f->biome = biome;
    _f->color = color;

    return;
}

/*
gt_internal_cosmos_surface
  A world's facets: within its land's cap, the land cell beneath each, or
sea where the flat world ends; beyond the cap, the wilds, rising from the
sea over `blend` degrees. The wilds' sea level is the noise's quantile at
the world's ocean share, so `ocean` is the share of the wilds under sea.
*/
static int32_t
gt_internal_cosmos_surface(struct gt_internal_cosmos* _c,
                           int32_t                    _b)
{
    struct gt_world*               w    = _c->world;
    const struct gt_body           body = *GT_INTERNAL_BODY(_c, _b);
    const struct gt_internal_land* land = gt_internal_land_of(_c, _b);
    const uint32_t                 n    = (uint32_t)body.facet_count;

    if (n == 0u)
    {
        return GT_OK;
    }

    const double roughness = gt_internal_read(_c, GT_COSMOS_ROUGHNESS,
                                              body.area);
    const double ice       = gt_internal_read(_c, GT_COSMOS_ICE, body.area) *
                             GT_INTERNAL_DEG;
    const double blend     = _c->blend * GT_INTERNAL_DEG;
    double       ocean     = gt_internal_read(_c, GT_COSMOS_OCEAN, body.area);

    ocean = (body.type == GT_SURFACE_OCEAN)  ? 0.6 + 0.4 * ocean
          : (body.type == GT_SURFACE_DESERT) ? 0.2 * ocean
          : (body.type == GT_SURFACE_LAVA)   ? 0.5 * ocean
          : (body.type == GT_SURFACE_BARREN) ? 0.0
                                             : ocean;

    // craters, on barren worlds
    uint32_t crater_count = 0u;

    if ( (body.type == GT_SURFACE_BARREN) &&
         (_c->craters > 0.0) )
    {
        crater_count = (uint32_t)gt_math_round(_c->craters * 48.0) + 4u;
    }

    struct gt_internal_crater* craters = (struct gt_internal_crater*)calloc(
                                             crater_count + 1u,
                                             sizeof(*craters));
    double*  raw   = (double*)calloc(n, sizeof(double));
    double*  t     = (double*)calloc(n, sizeof(double));
    uint8_t* holes = (uint8_t*)calloc(n, 1u);

    if ( (!craters) || (!raw) || (!t) || (!holes) )
    {
        free(craters);
        free(raw);
        free(t);
        free(holes);

        return GT_ERR_MEMORY;
    }

    for (uint32_t k = 0u; k < crater_count; ++k)
    {
        const double x    = gt_internal_draw(_c, -1.0, 1.0);
        const double y    = gt_internal_draw(_c, -1.0, 1.0);
        const double z    = gt_internal_draw(_c, -1.0, 1.0);
        const double size = gt_internal_draw(_c, 0.0, 1.0);

        craters[k].c = gt_v3_unit(gt_v3_make(x, y, z + 1e-6));
        craters[k].r = 0.05 + 0.3 * size * size * size;
    }

    // the land, and the wilds' noise
    for (uint32_t k = 0u; k < n; ++k)
    {
        struct gt_facet*   f  = GT_INTERNAL_FACET(_c, (uint32_t)
                                                  body.first_facet + k);
        const struct gt_v3 v  = gt_v3_unit(gt_v3_make(f->x, f->y, f->z));
        double             tt = 1.0;

        if (land)
        {
            double       fx  = 0.0;
            double       fz  = 0.0;
            const double phi = gt_internal_land_flat(land, v, &fx, &fz);

            if (phi <= land->cover)
            {
                const struct gt_hex hex  = gt_hex_from_world(fx, fz);
                const int32_t       cell = gt_world_cell_at(w, hex.q, hex.r);

                if (cell >= 0)
                {
                    gt_internal_facet_from_cell(_c, f, cell, _b);
                    t[k] = -1.0;

                    continue;
                }

                tt = 0.0;
            }
            else
            {
                tt = (blend > 0.0) ? (phi - land->cover) / blend : 1.0;
            }
        }

        t[k]   = gt_math_min(tt, 1.0);
        raw[k] = gt_internal_wild_raw(_c, _b, v, craters, crater_count,
                                      &holes[k]);
    }

    // the sea's level, then each wild facet's height and ground
    const double level = gt_internal_quantile(raw, t, n, ocean);
    const double scale = roughness / 0.3;
    const double floor = -(roughness * 0.5 + 1.0);

    for (uint32_t k = 0u; k < n; ++k)
    {
        if (t[k] < 0.0)
        {
            continue;
        }

        struct gt_facet*   f = GT_INTERNAL_FACET(_c, (uint32_t)
                                                 body.first_facet + k);
        const struct gt_v3 v = gt_v3_unit(gt_v3_make(f->x, f->y, f->z));
        double             h = (raw[k] - level) * scale;

        if (t[k] < 1.0)
        {
            h = gt_math_lerp(floor, h, gt_math_smoothstep(0.0, 1.0, t[k]));
        }

        gt_internal_wild(_c, &body, f, v, h, roughness, ice, holes[k],
                         (uint32_t)body.first_facet + k);
    }

    free(craters);
    free(raw);
    free(t);
    free(holes);

    return GT_OK;
}


//==============================================================================
// 8.  LANDINGS AND LANES
//==============================================================================

// the facet of a world nearest a direction; with _free, the nearest no
// place's footprint has claimed yet
static int32_t
gt_internal_nearest(const struct gt_internal_cosmos* _c,
                    int32_t                          _body,
                    struct gt_v3                     _v,
                    int32_t                          _free)
{
    const struct gt_body* b      = GT_INTERNAL_BODY(_c, _body);
    int32_t               best   = -1;
    double                best_d = -2.0;

    for (int32_t i = b->first_facet; i < b->first_facet + b->facet_count; ++i)
    {
        const struct gt_facet* f = GT_INTERNAL_FACET(_c, i);
        const double           d = gt_v3_dot(_v, gt_v3_unit(gt_v3_make(
                                       f->x, f->y, f->z)));

        if ( (d > best_d) &&
             ( (!_free) || !(f->flags & GT_FACET_TILE) ) )
        {
            best   = i;
            best_d = d;
        }
    }

    return best;
}

// the area a place belongs to: its own, or its nearest neighbour's
static int32_t
gt_internal_place_area(const struct gt_world* _w,
                       const struct gt_place* _p)
{
    int32_t best   = _p->area;
    double  best_d = -1.0;

    for (uint32_t i = 0u; (_p->area < 0) && (i < _w->places.count); ++i)
    {
        const struct gt_place* o  = (const struct gt_place*)gt_vec_at(
                                        &_w->places, i);
        const double           dx = (double)(o->x - _p->x);
        const double           dz = (double)(o->z - _p->z);
        const double           d  = dx * dx + dz * dz;

        if ( (o->area >= 0) &&
             ( (best_d < 0.0) || (d < best_d) ) )
        {
            best   = o->area;
            best_d = d;
        }
    }

    return best;
}

/*
gt_internal_cosmos_landings
  Every place, landed: a gate in orbit as a station when gates are; any
other place on the facet nearest its center, and each slot of its
footprint on its own facet, the nearest no footprint has claimed -- so
every tile has a facet of its own however coarse the world.
*/
static int32_t
gt_internal_cosmos_landings(struct gt_internal_cosmos* _c)
{
    struct gt_world* w           = _c->world;
    const int32_t    orbit_gates = (_c->gates == 1) ||
                                   ( (_c->gates == 0) && (_c->form != 0) );
    int32_t          status      = GT_OK;

    for (uint32_t p = 0u; (p < w->places.count) && (status == GT_OK); ++p)
    {
        const struct gt_place pl   = *(const struct gt_place*)gt_vec_at(
                                         &w->places, p);
        const int32_t         area = gt_internal_place_area(w, &pl);
        int32_t               body = ( (area >= 0) &&
                                       ((uint32_t)area < _c->area_count) )
                                     ? _c->areas[area].body : _c->home;
        struct gt_landing*    l    = (struct gt_landing*)gt_vec_push(
                                         &w->landings);

        body = (body < 0) ? _c->home : body;

        if (!l)
        {
            status = GT_ERR_MEMORY;

            break;
        }

        l->place      = (int32_t)p;
        l->body       = body;
        l->facet      = -1;
        l->first_slot = (int32_t)w->landing_slots.count;
        l->slot_count = pl.slot_count;

        const struct gt_internal_land* land = gt_internal_land_of(_c, body);

        // a station, on its orbit
        if ( (pl.gate && orbit_gates) ||
             (!land) )
        {
            int32_t        chain[GT_INTERNAL_CHAIN];
            const uint32_t count = gt_world_vertex_chain(w, pl.vertex, chain,
                                                         GT_INTERNAL_CHAIN);

            l->orbit    = 1;
            l->altitude = (float)gt_djin_real(_c->D, GT_COSMOS_ALTITUDE,
                                              chain, count);
            l->phase    = (float)(gt_hash01((int32_t)p, 3, _c->seed32) *
                                  GT_MATH_TAU);

            for (int32_t k = 0; (k < pl.slot_count) && (status == GT_OK); ++k)
            {
                int32_t* s = (int32_t*)gt_vec_push(&w->landing_slots);

                status = s ? GT_OK : GT_ERR_MEMORY;

                if (s)
                {
                    *s = -1;
                }
            }

            continue;
        }

        // the footprint: a facet for each slot, none claimed twice
        int32_t center = -1;

        for (int32_t k = 0; (k < pl.slot_count) && (status == GT_OK); ++k)
        {
            const int32_t         cell = *(const int32_t*)gt_vec_at(
                                             &w->slots,
                                             (uint32_t)(pl.first_slot + k));
            const struct gt_cell* c    = (const struct gt_cell*)gt_vec_at(
                                             &w->cells, (uint32_t)cell);
            const int32_t         f    = gt_internal_nearest(
                                             _c, body,
                                             gt_internal_land_sphere(
                                                 land, (double)c->x,
                                                 (double)c->z),
                                             1);
            int32_t*              s    = (int32_t*)gt_vec_push(
                                             &w->landing_slots);

            if (!s)
            {
                status = GT_ERR_MEMORY;

                break;
            }

            *s = f;

            if (f >= 0)
            {
                struct gt_facet* facet = GT_INTERNAL_FACET(_c, f);

                facet->flags |= GT_FACET_TILE | GT_FACET_COURSE |
                                GT_FACET_LAND;
                facet->place  = (int32_t)p;
                facet->slot   = k;
                facet->cell   = cell;
                facet->area   = pl.area;
                center        = (center < 0) ? f : center;
            }
        }

        l->facet = (center >= 0) ? center
                                 : gt_internal_nearest(
                                       _c, body,
                                       gt_internal_land_sphere(land,
                                                               (double)pl.x,
                                                               (double)pl.z),
                                       0);

        if (l->facet >= 0)
        {
            GT_INTERNAL_FACET(_c, l->facet)->flags |= GT_FACET_SITE;
        }
    }

    return status;
}

static int32_t
gt_internal_lane_point(struct gt_world* _w,
                       struct gt_v3     _v,
                       double           _h)
{
    float* q = (float*)gt_vec_push(&_w->lane_points);

    if (!q)
    {
        return GT_ERR_MEMORY;
    }

    q[0] = (float)_v.x;
    q[1] = (float)_v.y;
    q[2] = (float)_v.z;
    q[3] = (float)_h;

    return GT_OK;
}

/*
gt_internal_cosmos_lanes
  Every edge between places: over the ground when both ends stand on one
world -- its road's points wrapped onto the sphere, or the straight way
between its places, no step turning more than lane_step -- else through
space, from one world to the other, for a renderer to arc.
*/
static int32_t
gt_internal_cosmos_lanes(struct gt_internal_cosmos* _c)
{
    struct gt_world* w     = _c->world;
    const int32_t    roads = w->roads.count > 0u;
    const uint32_t   count = roads ? w->roads.count : w->routes.count;
    const double     step  = gt_math_max(_c->lane_step, 0.05) *
                             GT_INTERNAL_DEG;
    int32_t          status = GT_OK;

    for (uint32_t i = 0u; (i < count) && (status == GT_OK); ++i)
    {
        int32_t edge  = 0;
        int32_t from  = 0;
        int32_t to    = 0;
        int32_t alt   = 0;
        int32_t first = 0;
        int32_t run   = 0;

        if (roads)
        {
            const struct gt_road* r = (const struct gt_road*)gt_vec_at(
                                          &w->roads, i);

            edge  = r->edge;
            from  = r->from;
            to    = r->to;
            alt   = r->alt;
            first = r->first_point;
            run   = r->point_count;
        }
        else
        {
            const struct gt_route* r = (const struct gt_route*)gt_vec_at(
                                           &w->routes, i);

            edge = r->edge;
            from = r->from;
            to   = r->to;
            alt  = r->alt;
        }

        if ( (from < 0) || (to < 0) ||
             ((uint32_t)from >= w->landings.count) ||
             ((uint32_t)to >= w->landings.count) )
        {
            continue;
        }

        const struct gt_landing lf = *(const struct gt_landing*)gt_vec_at(
                                         &w->landings, (uint32_t)from);
        const struct gt_landing lt = *(const struct gt_landing*)gt_vec_at(
                                         &w->landings, (uint32_t)to);
        struct gt_lane*         lane = (struct gt_lane*)gt_vec_push(
                                           &w->lanes);

        if (!lane)
        {
            return GT_ERR_MEMORY;
        }

        lane->edge        = edge;
        lane->from        = from;
        lane->to          = to;
        lane->alt         = alt;
        lane->from_body   = lf.body;
        lane->to_body     = lt.body;
        lane->first_point = (int32_t)w->lane_points.count;

        const struct gt_internal_land* land = gt_internal_land_of(_c,
                                                                  lf.body);

        if ( (lf.body != lt.body) || lf.orbit || lt.orbit || (!land) )
        {
            continue;
        }

        // the run on the flat world: the road's points, or the two places
        const struct gt_place* pa = (const struct gt_place*)gt_vec_at(
                                        &w->places, (uint32_t)from);
        const struct gt_place* pb = (const struct gt_place*)gt_vec_at(
                                        &w->places, (uint32_t)to);
        const int32_t          points = (run > 1) ? run : 2;
        struct gt_v3           prev   = gt_v3_make(0.0, 0.0, 0.0);
        double                 prev_h = 0.0;

        for (int32_t k = 0; (k < points) && (status == GT_OK); ++k)
        {
            double x = 0.0;
            double h = 0.0;
            double z = 0.0;

            if (run > 1)
            {
                const float* pt = (const float*)gt_vec_at(
                                      &w->points, (uint32_t)(first + k));

                x = (double)pt[0];
                h = (double)pt[1];
                z = (double)pt[2];
            }
            else
            {
                const struct gt_place* q = (k == 0) ? pa : pb;

                x = (double)q->x;
                h = (double)q->height;
                z = (double)q->z;
            }

            const struct gt_v3 v = gt_internal_land_sphere(land, x, z);

            if (k > 0)
            {
                const double  angle = gt_math_acos(gt_v3_dot(prev, v));
                const int32_t steps = (int32_t)gt_math_ceil(angle / step);

                for (int32_t j = 1; (j < steps) && (status == GT_OK); ++j)
                {
                    const double u = (double)j / (double)steps;

                    status = gt_internal_lane_point(
                        w, gt_v3_unit(gt_v3_add(gt_v3_scale(prev, 1.0 - u),
                                                gt_v3_scale(v, u))),
                        gt_math_lerp(prev_h, h, u));
                }
            }

            status = (status == GT_OK) ? gt_internal_lane_point(w, v, h)
                                       : status;
            prev   = v;
            prev_h = h;
        }

        lane->point_count = (int32_t)w->lane_points.count - lane->first_point;
    }

    return status;
}


//==============================================================================
// 9.  NAMES
//==============================================================================

static const char* const GT_SYLLABLES[32] =
{
    "ka", "ve", "ro", "ly", "sa", "to", "mi", "ra", "ne", "shu", "dor", "al",
    "tir", "ven", "os", "qua", "zel", "pho", "ri", "an", "eth", "lu", "mar",
    "cor", "ix", "be", "no", "ul", "sel", "vi", "dra", "e"
};

static const char* const GT_ROMAN[12] =
{
    "I", "II", "III", "IV", "V", "VI", "VII", "VIII", "IX", "X", "XI", "XII"
};

// a name of two or three syllables, from a seed and two numbers
void
gt_internal_made_name(uint32_t _seed,
                      int32_t  _a,
                      int32_t  _b,
                      char*    _out,
                      size_t   _capacity)
{
    const uint32_t h      = gt_hash3(_a, _b, _seed);
    const uint32_t count  = 2u + (h & 1u);
    size_t         length = 0u;

    _out[0] = '\0';

    for (uint32_t k = 0u; k < count; ++k)
    {
        const char*  part = GT_SYLLABLES[(h >> (1u + 5u * k)) & 31u];
        const size_t n    = strlen(part);

        if (length + n + 1u > _capacity)
        {
            break;
        }

        memcpy(_out + length, part, n);
        length         += n;
        _out[length]    = '\0';
    }

    if ( (_out[0] >= 'a') &&
         (_out[0] <= 'z') )
    {
        _out[0] = (char)(_out[0] - 'a' + 'A');
    }

    return;
}

// the course: the root's one child (the template's outermost element), or
// the root itself when it has several
static int32_t
gt_internal_root(const struct gt_world* _world)
{
    const uint32_t count = gt_graph_vertex_count(&_world->graph);

    for (uint32_t v = 0u; v < count; ++v)
    {
        const struct gt_vertex* root = gt_graph_vertex(&_world->graph,
                                                       (int32_t)v);

        if (root->parent < 0)
        {
            return ( (root->child_count == 1) &&
                     (root->first_child >= 0) ) ? root->first_child
                                                : (int32_t)v;
        }
    }

    return -1;
}

size_t
gt_world_body_name(const struct gt_world* _world,
                   int32_t                _body,
                   char*                  _out,
                   size_t                 _capacity)
{
    if ( (!_world) || (!_out) || (_capacity == 0u) )
    {
        return 0u;
    }

    _out[0] = '\0';

    if ( (_body < 0) ||
         ((uint32_t)_body >= _world->bodies.count) )
    {
        return 0u;
    }

    const struct gt_body* b = (const struct gt_body*)gt_vec_at(
                                  &_world->bodies, (uint32_t)_body);
    char                  system[48];
    int32_t               index = 0;

    gt_internal_made_name(_world->cosmos_seed, b->system, 0, system,
                          sizeof(system));

    // the worlds that hold the course take its titles
    if ( (b->area >= 0) &&
         ((uint32_t)b->area < _world->areas.count) )
    {
        const struct gt_area*   a = (const struct gt_area*)gt_vec_at(
                                        &_world->areas, (uint32_t)b->area);
        const struct gt_vertex* v = gt_graph_vertex(&_world->graph,
                                                    a->vertex);

        (void)snprintf(_out, _capacity, "%s", v ? v->title : "?");

        return strlen(_out);
    }

    if (b->flags & GT_BODY_HOME)
    {
        const int32_t           root = gt_internal_root(_world);
        const struct gt_vertex* v    = (root >= 0)
                                           ? gt_graph_vertex(&_world->graph,
                                                             root)
                                           : NULL;

        (void)snprintf(_out, _capacity, "%s", v ? v->title : system);

        return strlen(_out);
    }

    // its place among its kind about the same parent
    for (int32_t i = 0; i < _body; ++i)
    {
        const struct gt_body* o = (const struct gt_body*)gt_vec_at(
                                      &_world->bodies, (uint32_t)i);
        const int32_t planet    = (o->kind == GT_BODY_PLANET) ||
                                  (o->kind == GT_BODY_GIANT);
        const int32_t mine      = (b->kind == GT_BODY_PLANET) ||
                                  (b->kind == GT_BODY_GIANT);

        if ( (o->parent == b->parent) &&
             ( (o->kind == b->kind) || (planet && mine) ) )
        {
            ++index;
        }
    }

    switch (b->kind)
    {
        case GT_BODY_STAR:
        {
            int32_t pair = 0;

            for (uint32_t i = 0u; i < _world->bodies.count; ++i)
            {
                const struct gt_body* o = (const struct gt_body*)gt_vec_at(
                                              &_world->bodies, i);

                pair += ( (o->kind == GT_BODY_STAR) &&
                          (o->parent == b->parent) ) ? 1 : 0;
            }

            if (pair > 1)
            {
                (void)snprintf(_out, _capacity, "%s %c", system,
                               (char)('A' + index));
            }
            else
            {
                (void)snprintf(_out, _capacity, "%s", system);
            }

            break;
        }
        case GT_BODY_PLANET:
        case GT_BODY_GIANT:
            (void)snprintf(_out, _capacity, "%s %c", system,
                           (char)('b' + index % 25));
            break;
        case GT_BODY_MOON:
        {
            char parent[96];

            (void)gt_world_body_name(_world, b->parent, parent,
                                     sizeof(parent));
            (void)snprintf(_out, _capacity, "%s %s", parent,
                           GT_ROMAN[index % 12]);
            break;
        }
        case GT_BODY_BELT:
            (void)snprintf(_out, _capacity, (index > 0) ? "%s belt %s"
                                                        : "%s belt%s",
                           system, (index > 0) ? GT_ROMAN[index % 12] : "");
            break;
        case GT_BODY_COMET:
        {
            char made[48];

            gt_internal_made_name(_world->cosmos_seed, 1000 + _body, 7, made,
                                  sizeof(made));
            (void)snprintf(_out, _capacity, "Comet %s", made);
            break;
        }
        default:
            (void)snprintf(_out, _capacity, "%s", system);
            break;
    }

    return strlen(_out);
}


//==============================================================================
// 10. THE STAGE
//==============================================================================

// the areas in course order: by tier, then as the world has them
static void
gt_internal_cosmos_order(struct gt_internal_cosmos* _c)
{
    for (uint32_t k = 0u; k < _c->area_count; ++k)
    {
        const struct gt_area* a    = (const struct gt_area*)gt_vec_at(
                                         &_c->world->areas, k);
        const double          tier = (double)a->tier;
        int32_t               at   = (int32_t)k;

        while (at > 0)
        {
            const struct gt_area* o = (const struct gt_area*)gt_vec_at(
                                          &_c->world->areas,
                                          (uint32_t)_c->order[at - 1]);

            if ((double)o->tier <= tier)
            {
                break;
            }

            _c->order[at] = _c->order[at - 1];
            --at;
        }

        _c->order[at] = (int32_t)k;
    }

    return;
}

// which system each area's world joins; how many systems there are
static int32_t
gt_internal_cosmos_groups(struct gt_internal_cosmos* _c)
{
    int32_t systems = 1;
    int32_t tier_at = -1;
    double  last    = 0.0;

    for (uint32_t k = 0u; k < _c->area_count; ++k)
    {
        const int32_t         a     = _c->order[k];
        const struct gt_area* area  = (const struct gt_area*)gt_vec_at(
                                          &_c->world->areas, (uint32_t)a);
        int32_t               group = 0;

        if ( (k == 0u) ||
             ((double)area->tier != last) )
        {
            ++tier_at;
            last = (double)area->tier;
        }

        if (_c->form == 2)
        {
            group = (_c->group == 0) ? tier_at
                  : (_c->group == 1) ? (int32_t)k
                  : (int32_t)((uint64_t)k * (uint64_t)_c->systems /
                              (uint64_t)_c->area_count);
            group = (_c->areas[a].system >= 0) ? _c->areas[a].system : group;
        }

        _c->areas[a].system = group;
        systems             = (group + 1 > systems) ? group + 1 : systems;
    }

    if ( (_c->form == 2) &&
         (_c->group == 2) )
    {
        systems = (_c->systems > systems) ? _c->systems : systems;
    }

    return systems;
}

int32_t
gt_internal_cosmos(struct gt_world* _world,
                   uint64_t         _seed)
{
    struct gt_internal_cosmos c;
    char                      message[160];

    memset(&c, 0, sizeof(c));
    c.world = _world;
    c.D     = gt_world_djin(_world, GT_DJIN_COSMOS);
    c.home  = -1;

    const struct gt_djin* D    = c.D;
    const uint64_t        seed = gt_internal_stage_seed(D, GT_COSMOS_SEED,
                                                        _seed, "cosmos");

    gt_rng_seed(&c.rng, seed);
    gt_noise_init(&c.noise, seed);
    c.seed32            = (uint32_t)(seed ^ (seed >> 32));
    _world->cosmos_seed = c.seed32;
    _world->home        = -1;
    c.limit             = (uint32_t)gt_djin_int(
                              gt_world_djin(_world, GT_DJIN_WORLD),
                              GT_WORLD_CELL_LIMIT, NULL, 0u);

    // what is read once for the whole cosmos
    c.form         = (int32_t)gt_djin_int(D, GT_COSMOS_FORM, NULL, 0u);
    c.group        = (int32_t)gt_djin_int(D, GT_COSMOS_GROUP, NULL, 0u);
    c.systems      = (int32_t)gt_djin_int(D, GT_COSMOS_SYSTEMS, NULL, 0u);
    c.arms         = (int32_t)gt_djin_int(D, GT_COSMOS_ARMS, NULL, 0u);
    c.spread       = gt_djin_real(D, GT_COSMOS_SPREAD, NULL, 0u);
    c.frequency    = gt_djin_real(D, GT_COSMOS_FREQUENCY, NULL, 0u);
    c.octaves      = (int32_t)gt_djin_int(D, GT_COSMOS_OCTAVES, NULL, 0u);
    c.blend        = gt_djin_real(D, GT_COSMOS_BLEND, NULL, 0u);
    c.craters      = gt_djin_real(D, GT_COSMOS_CRATERS, NULL, 0u);
    c.star         = (int32_t)gt_djin_int(D, GT_COSMOS_STAR, NULL, 0u);
    c.star_radius  = gt_djin_real(D, GT_COSMOS_STAR_RADIUS, NULL, 0u);
    c.binary       = gt_djin_real(D, GT_COSMOS_BINARY, NULL, 0u);
    c.planets      = (int32_t)gt_djin_int(D, GT_COSMOS_PLANETS, NULL, 0u);
    c.giants       = gt_djin_real(D, GT_COSMOS_GIANTS, NULL, 0u);
    c.rings        = gt_djin_real(D, GT_COSMOS_RINGS, NULL, 0u);
    c.moon_size    = gt_djin_real(D, GT_COSMOS_MOON_SIZE, NULL, 0u);
    c.belts        = (int32_t)gt_djin_int(D, GT_COSMOS_BELTS, NULL, 0u);
    c.asteroids    = (int32_t)gt_djin_int(D, GT_COSMOS_ASTEROIDS, NULL, 0u);
    c.comets       = (int32_t)gt_djin_int(D, GT_COSMOS_COMETS, NULL, 0u);
    c.scenery      = (int32_t)gt_djin_int(D, GT_COSMOS_SCENERY, NULL, 0u);
    c.first_orbit  = gt_djin_real(D, GT_COSMOS_FIRST_ORBIT, NULL, 0u);
    c.spacing      = gt_djin_real(D, GT_COSMOS_SPACING, NULL, 0u);
    c.eccentricity = gt_djin_real(D, GT_COSMOS_ECCENTRICITY, NULL, 0u);
    c.inclination  = gt_djin_real(D, GT_COSMOS_INCLINATION, NULL, 0u);
    c.year         = gt_djin_real(D, GT_COSMOS_YEAR, NULL, 0u);
    c.gates        = (int32_t)gt_djin_int(D, GT_COSMOS_GATES, NULL, 0u);
    c.lane_step    = gt_djin_real(D, GT_COSMOS_LANE_STEP, NULL, 0u);

    // the biomes' colors, for the wilds
    const struct gt_djin* B = gt_world_djin(_world, GT_DJIN_BIOME);

    for (int32_t b = 0; b < GT_BIOMES; ++b)
    {
        c.ground[b]       = gt_internal_color(gt_djin_named_text(
                                B, GT_BIOME_GROUND, (uint32_t)b), 0x8fa070u);
        c.ground_alt[b]   = gt_internal_color(gt_djin_named_text(
                                B, GT_BIOME_GROUND_ALT, (uint32_t)b),
                                c.ground[b]);
        c.ground_light[b] = gt_internal_color(gt_djin_named_text(
                                B, GT_BIOME_GROUND_LIGHT, (uint32_t)b),
                                c.ground[b]);
    }

    // the root's chain, and each area's
    const int32_t root = gt_internal_root(_world);

    c.root_count = (root >= 0) ? gt_world_vertex_chain(_world, root, c.root,
                                                       GT_INTERNAL_CHAIN)
                               : 0u;
    c.moons      = gt_internal_read_int(&c, GT_COSMOS_MOONS, -1);
    c.area_count = _world->areas.count;
    c.areas      = (struct gt_internal_cosmos_area*)calloc(
                       c.area_count + 1u, sizeof(*c.areas));
    c.order      = (int32_t*)calloc(c.area_count + 1u, sizeof(int32_t));

    int32_t status = ( (c.areas) && (c.order) ) ? GT_OK : GT_ERR_MEMORY;

    for (uint32_t a = 0u; (a < c.area_count) && (status == GT_OK); ++a)
    {
        const struct gt_area* area = (const struct gt_area*)gt_vec_at(
                                         &_world->areas, a);

        c.areas[a].count  = gt_world_vertex_chain(_world, area->vertex,
                                                  c.areas[a].chain,
                                                  GT_INTERNAL_CHAIN);
        c.areas[a].holder = gt_internal_read_int(&c, GT_COSMOS_HOLDER,
                                                 (int32_t)a);
        c.areas[a].system = gt_internal_read_int(&c, GT_COSMOS_SYSTEM,
                                                 (int32_t)a);
        c.areas[a].body   = -1;
    }

    // the systems, and in them every body
    if (status == GT_OK)
    {
        gt_internal_cosmos_order(&c);

        const int32_t systems = gt_internal_cosmos_groups(&c);

        for (int32_t s = 0; (s < systems) && (status == GT_OK); ++s)
        {
            status = gt_internal_cosmos_system(&c, s, systems);
        }
    }

    // the home: the planet's world, else the course's first
    for (uint32_t b = 0u; (b < _world->bodies.count) && (c.home < 0); ++b)
    {
        c.home = (GT_INTERNAL_BODY(&c, b)->flags & GT_BODY_COURSE)
                     ? (int32_t)b : -1;
    }

    for (uint32_t a = 0u; (a < c.area_count) && (status == GT_OK); ++a)
    {
        c.areas[a].body = (c.areas[a].body < 0) ? c.home : c.areas[a].body;
    }

    // Kepler's third law: the course's first world takes a year
    if (status == GT_OK)
    {
        double reference = c.first_orbit;

        for (uint32_t b = 0u; b < _world->bodies.count; ++b)
        {
            const struct gt_body* body = GT_INTERNAL_BODY(&c, b);

            if ( (body->flags & GT_BODY_COURSE) &&
                 (body->parent >= 0) &&
                 (GT_INTERNAL_BODY(&c, body->parent)->kind ==
                  GT_BODY_CORE) )
            {
                reference = (double)body->orbit;

                break;
            }
        }

        for (uint32_t b = 0u; b < _world->bodies.count; ++b)
        {
            struct gt_body* body = GT_INTERNAL_BODY(&c, b);

            if ( (body->parent >= 0) &&
                 (body->kind != GT_BODY_STAR) &&
                 (body->orbit > 0.0f) &&
                 (GT_INTERNAL_BODY(&c, body->parent)->kind ==
                  GT_BODY_CORE) )
            {
                body->period = (float)(c.year * gt_math_pow(
                                   (double)body->orbit / reference, 1.5));
            }
        }
    }

    // the lands, and how finely each world is made
    status = (status == GT_OK) ? gt_internal_cosmos_lands(&c) : status;

    uint64_t total = 0u;

    for (uint32_t b = 0u; (b < _world->bodies.count) && (status == GT_OK);
         ++b)
    {
        struct gt_body* body = GT_INTERNAL_BODY(&c, b);

        if ( (body->kind != GT_BODY_PLANET) &&
             (body->kind != GT_BODY_MOON) )
        {
            continue;
        }

        if (body->resolution <= 0)
        {
            const struct gt_internal_land* land = gt_internal_land_of(
                                                      &c, (int32_t)b);
            const double detail = gt_internal_read(&c, GT_COSMOS_DETAIL,
                                                   body->area);
            const double share  = land ? gt_math_max(
                                      (1.0 - gt_math_cos(land->cover)) * 0.5,
                                      0.01) : 1.0;
            const double cells  = land ? gt_math_max((double)land->cells,
                                                     64.0) : 500.0;

            body = GT_INTERNAL_BODY(&c, b);
            body->resolution = gt_internal_tess_fit(body->tessellation,
                                                    cells * detail / share);
        }

        total += gt_internal_tess_count(body->tessellation, body->resolution);
    }

    if ( (status == GT_OK) &&
         (total > (uint64_t)c.limit) )
    {
        (void)snprintf(message, sizeof(message),
                       "the cosmos needs %llu facets; world.cell_limit is %u",
                       (unsigned long long)total, (unsigned)c.limit);
        status = gt_internal_world_fail(_world, GT_ERR_CAPACITY, message);
    }

    if (status == GT_OK)
    {
        status = gt_vec_reserve(&_world->facets, (uint32_t)total);
    }

    // every rocky world, made and surfaced
    for (uint32_t b = 0u; (b < _world->bodies.count) && (status == GT_OK);
         ++b)
    {
        const struct gt_body body  = *GT_INTERNAL_BODY(&c, b);
        const int32_t        first = (int32_t)_world->facets.count;

        if ( (body.kind != GT_BODY_PLANET) &&
             (body.kind != GT_BODY_MOON) )
        {
            continue;
        }

        switch (body.tessellation)
        {
            case GT_TESS_QUAD:
                status = gt_internal_tess_quad(&c, (int32_t)b,
                                               body.resolution);
                break;
            case GT_TESS_VOXEL:
                status = gt_internal_tess_voxel(&c, (int32_t)b,
                                                body.resolution, NULL);
                break;
            case GT_TESS_POINTS:
                status = gt_internal_tess_points(&c, (int32_t)b,
                                                 body.resolution);
                break;
            default:
                status = gt_internal_tess_hex(&c, (int32_t)b,
                                              body.resolution);
                break;
        }

        GT_INTERNAL_BODY(&c, b)->first_facet = first;
        GT_INTERNAL_BODY(&c, b)->facet_count = (int32_t)_world->facets.count -
                                               first;
        status = (status == GT_OK)
                     ? gt_internal_cosmos_surface(&c, (int32_t)b)
                     : status;
    }

    status = (status == GT_OK) ? gt_internal_cosmos_landings(&c) : status;
    status = (status == GT_OK) ? gt_internal_cosmos_lanes(&c) : status;
    _world->home = c.home;

    free(c.areas);
    free(c.order);
    free(c.lands);

    if ( (status == GT_ERR_MEMORY) &&
         (_world->status == GT_OK) )
    {
        return gt_internal_world_fail(_world, GT_ERR_MEMORY,
                                      "the cosmos ran out of memory");
    }

    return status;
}
