/*******************************************************************************
* genterp [c]                                                          feature.c
*
*   The feature stage: the wilds' landforms. It runs within the terrain, once
* the course's own ground -- its footprints and trails -- is set, and shapes
* only the rest: no feature touches a hex the course stands on, and ground
* within feature.clearance of one fades back to it.
*
*   HOW MANY. An area holds feature.<kind> of each kind, or, on auto, its
* biome's weight for the kind (biome.<b>.features) times feature.density,
* for every feature.scale cells of its wild ground, a fraction rounding up
* by chance. A cell can hold one of its own (feature.c4_m2.place=lake);
* sizes and strengths are read at the area, or at that cell.
*
*   IN ORDER. Lines first -- ridges, valleys, canyons -- then raised ground
* -- plateaus, mesas, buttes, hills, peaks, volcanoes, dunes -- then
* craters; heights are terraced again; then glaciers flow down from high
* ground; then water: lakes, ponds, marshes, crater lakes and lava, each
* filled to the lowest of its rim so it holds; then rivers, which run down
* from high ground (and from a glacier's foot, and a canyon's head) to the
* sea, a lake or another river, carving their beds, falling where the
* ground drops more than feature.falls, passing under a trail on a bridge,
* and, ending in a hollow, filling it as a lake; then islands off the coast.
*
*   WHAT IT LEAVES. Cells' heights and flags (GT_CELL_RIVER, _LAKE, _FALLS,
* _ICE, _MARSH, _LAVA, _BRIDGE), each cell's water level (levels) and
* feature (cell_features), and a record for each feature with its cells.
*
*
* path:      /src/genterp/c/world/feature.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.11.12
*                                                            revised: 2026.11.12
*******************************************************************************/

#include "./world_internal.h"  // the stages

// std
#include <stdio.h>   // snprintf
#include <stdlib.h>  // malloc, calloc, free, strtod
#include <string.h>  // memset, strlen, strncmp
// genterp
#include "../../../../inc/genterp/c/core/gt_math.h"  // gt_math_*
#include "../../../../inc/genterp/c/core/hex.h"      // gt_hex_*
#include "../../../../inc/genterp/c/core/random.h"   // gt_rng, gt_noise


//==============================================================================
// 1.  THE WILDS
//==============================================================================

#define GT_INTERNAL_NEAR_CAP 24

struct gt_internal_wilds
{
    struct gt_world*      world;
    const struct gt_djin* F;
    struct gt_cell*       cells;
    float*                levels;
    int32_t*              owner;      // cell_features
    uint32_t              nc;
    int32_t*              near;       // cells to the course's own hexes
    int32_t*              inland;     // cells to the sea or the map's edge
    unsigned char*        mark;       // the current feature's cells
    int32_t*              list;       // ... in order
    uint32_t              count;
    double                step;
    int32_t               clearance;
    struct gt_noise       noise;
    struct gt_rng         rng;
    uint32_t              seed32;
    int32_t               current;    // the feature being made, or -1
    int32_t               key;        // its place, for gt_world_feature_key
    struct gt_hex         ring[1801];
};

static int32_t
gt_internal_cell_at(const struct gt_internal_wilds* _w,
                    int32_t                         _q,
                    int32_t                         _r)
{
    return gt_hex_map_get(&_w->world->index, _q, _r);
}

// the cell beside a cell, a direction on; or -1
static int32_t
gt_internal_beside(const struct gt_internal_wilds* _w,
                   int32_t                         _c,
                   int32_t                         _d)
{
    return gt_internal_cell_at(_w, _w->cells[_c].q + GT_HEX_DIRECTIONS[_d][0],
                               _w->cells[_c].r + GT_HEX_DIRECTIONS[_d][1]);
}

// a hex the course stands on: a footprint's or a trail's
static int
gt_internal_course(const struct gt_internal_wilds* _w,
                   int32_t                         _c)
{
    return (_w->cells[_c].flags & (GT_CELL_PLAZA | GT_CELL_TRAIL)) != 0u;
}

// how much a feature may change a cell: none on and near the course
static double
gt_internal_fade(const struct gt_internal_wilds* _w,
                 int32_t                         _c)
{
    const double d = (double)_w->near[_c] - (double)_w->clearance;

    return (d <= 0.0) ? 0.0 : gt_math_smoothstep(0.0, 2.0, d);
}

static int
gt_internal_sea(const struct gt_internal_wilds* _w,
                int32_t                         _c)
{
    return (_w->cells[_c].flags & GT_CELL_WATER) &&
           !(_w->cells[_c].flags & (GT_CELL_LAKE | GT_CELL_RIVER));
}

// the distance between two cells' centers, in cells
static double
gt_internal_span(const struct gt_internal_wilds* _w,
                 int32_t                         _a,
                 int32_t                         _b)
{
    const double dx = (double)(_w->cells[_a].x - _w->cells[_b].x);
    const double dz = (double)(_w->cells[_a].z - _w->cells[_b].z);

    return gt_math_sqrt(dx * dx + dz * dz) / GT_MATH_SQRT3;
}

// starts a feature's record
static int32_t
gt_internal_begin(struct gt_internal_wilds* _w,
                  int32_t                   _kind,
                  int32_t                   _cell,
                  double                    _size)
{
    struct gt_feature* f = (struct gt_feature*)gt_vec_push(
                               &_w->world->features);

    if (f == NULL)
    {
        return GT_ERR_MEMORY;
    }

    int32_t* key = (int32_t*)gt_vec_push(&_w->world->feature_keys);

    if (key == NULL)
    {
        --_w->world->features.count;

        return GT_ERR_MEMORY;
    }

    *key     = _w->key;
    _w->key  = 0;
    memset(f, 0, sizeof(*f));
    f->kind  = _kind;
    f->cell  = _cell;
    f->end   = _cell;
    f->area  = _w->cells[_cell].area;
    f->size  = (float)_size;
    f->name  = gt_hash3(_kind, (int32_t)_w->world->features.count,
                        _w->seed32 + 101u);
    f->x     = _w->cells[_cell].x;
    f->z     = _w->cells[_cell].z;
    _w->current = (int32_t)_w->world->features.count - 1;

    for (uint32_t i = 0u; i < _w->count; ++i)
    {
        _w->mark[_w->list[i]] = 0u;
    }

    _w->count = 0u;

    return GT_OK;
}

// a cell is the current feature's
static void
gt_internal_touch(struct gt_internal_wilds* _w,
                  int32_t                   _c)
{
    if (_w->mark[_c])
    {
        return;
    }

    _w->mark[_c]            = 1u;
    _w->list[_w->count++]   = _c;
    _w->owner[_c]           = _w->current;

    return;
}

// ends the current feature: its cells kept, where its label stands
static int32_t
gt_internal_end(struct gt_internal_wilds* _w,
                double                    _level)
{
    struct gt_feature* f = (struct gt_feature*)gt_vec_at(
                               &_w->world->features, (uint32_t)_w->current);
    double             top = -1e300;

    f->first_cell = (int32_t)_w->world->feature_cells.count;
    f->cell_count = (int32_t)_w->count;
    f->level      = (float)_level;

    for (uint32_t i = 0u; i < _w->count; ++i)
    {
        int32_t* c = (int32_t*)gt_vec_push(&_w->world->feature_cells);

        if (c == NULL)
        {
            return GT_ERR_MEMORY;
        }

        *c  = _w->list[i];
        top = gt_math_max(top, gt_math_max((double)_w->cells[*c].height,
                                           (double)_w->levels[*c]));
    }

    f->y        = (float)(((_w->count > 0u) ? top : 0.0) + 1.6);

    // a line's label stands at its middle
    if ( (_w->count > 0u) &&
         ( (f->kind <= GT_FK_CANYON) ||
           (f->kind == GT_FK_GLACIER) ||
           (f->kind == GT_FK_RIVER) ) )
    {
        f->x = _w->cells[_w->list[_w->count / 2u]].x;
        f->z = _w->cells[_w->list[_w->count / 2u]].z;
    }

    _w->current = -1;

    return GT_OK;
}

// a cell's height changed by a feature, as far as it may be
static void
gt_internal_lift(struct gt_internal_wilds* _w,
                 int32_t                   _c,
                 double                    _delta)
{
    const double k = gt_internal_fade(_w, _c);

    if ( (k <= 0.0) ||
         gt_internal_sea(_w, _c) ||
         (gt_math_abs(_delta) < 1e-6) )
    {
        return;
    }

    _w->cells[_c].height = (float)((double)_w->cells[_c].height +
                                   _delta * k);
    _w->levels[_c]       = _w->cells[_c].height;

    if (gt_math_abs(_delta * k) > 0.08)
    {
        gt_internal_touch(_w, _c);
    }

    return;
}

// a cell's height drawn toward a target, as far as it may be
static void
gt_internal_toward(struct gt_internal_wilds* _w,
                   int32_t                   _c,
                   double                    _target,
                   double                    _amount)
{
    const double h = (double)_w->cells[_c].height;

    gt_internal_lift(_w, _c, (_target - h) * gt_math_clamp01(_amount));

    return;
}


//==============================================================================
// 2.  HOW MANY, AND WHERE
//==============================================================================

static const char* const GT_INTERNAL_KINDS[GT_FK_KINDS] =
{
    "valley", "ridge", "canyon", "mesa", "butte", "plateau", "hill", "peak",
    "volcano", "dunes", "crater", "lake", "pond", "marsh", "island",
    "glacier", "river"
};

// the count rows, by kind
static const int32_t GT_INTERNAL_COUNT_ROW[GT_FK_KINDS] =
{
    GT_FEATURE_VALLEYS, GT_FEATURE_RIDGES, GT_FEATURE_CANYONS,
    GT_FEATURE_MESAS, GT_FEATURE_BUTTES, GT_FEATURE_PLATEAUS,
    GT_FEATURE_HILLS, GT_FEATURE_PEAKS, GT_FEATURE_VOLCANOES,
    GT_FEATURE_DUNES, GT_FEATURE_CRATERS, GT_FEATURE_LAKES,
    GT_FEATURE_PONDS, GT_FEATURE_MARSHES, GT_FEATURE_ISLANDS,
    GT_FEATURE_GLACIERS, GT_FEATURE_RIVERS
};

// a biome's weight for a kind, from its features list: "lake:1,river:0.5"
static double
gt_internal_weight(const char* _list,
                   int32_t     _kind)
{
    const char*  name = GT_INTERNAL_KINDS[_kind];
    const size_t n    = strlen(name);
    const char*  p    = _list;

    while ( (p != NULL) &&
            (*p != '\0') )
    {
        while ( (*p == ' ') || (*p == ',') || (*p == ';') )
        {
            ++p;
        }

        const char* key = p;

        while ( (*p != '\0') && (*p != ':') && (*p != ',') && (*p != ' ') )
        {
            ++p;
        }

        const size_t size = (size_t)(p - key);
        double       w    = 1.0;

        if (*p == ':')
        {
            char* end = NULL;

            w = strtod(p + 1, &end);
            p = (end != NULL) ? end : p + 1;
        }

        if ( (size == n) &&
             (strncmp(key, name, n) == 0) )
        {
            return gt_math_max(0.0, w);
        }

        if (size == 0u)
        {
            ++p;
        }
    }

    return 0.0;
}

/*
gt_internal_pick
  A cell of an area's wild ground for a feature of radius _radius: far
enough from the course that most of it lies clear, and from the features
already made. _prefer picks among a few: -1 the lowest, 1 the highest, 0
the first. -1 when none is found.
*/
static int32_t
gt_internal_pick(struct gt_internal_wilds* _w,
                 const int32_t*            _wild,
                 uint32_t                  _count,
                 double                    _radius,
                 int32_t                   _prefer,
                 int32_t                   _sea)
{
    if (_count == 0u)
    {
        return -1;
    }

    const int32_t need  = (int32_t)gt_math_ceil(_radius * 0.6) +
                          _w->clearance;
    const int32_t shore = (int32_t)gt_math_ceil(_radius * 0.8) + 1;
    int32_t       best  = -1;
    int32_t       seen  = 0;

    for (int32_t tries = 0; (tries < 60) && (seen < 5); ++tries)
    {
        const int32_t c = _wild[(uint32_t)(gt_rng_real(&_w->rng) *
                                           (double)_count) % _count];

        // clear of the course, and of the sea and the map's edge
        if ( (!_sea) &&
             ( (_w->near[c] < need) ||
               (_w->inland[c] < shore) ) )
        {
            continue;
        }

        int ok = 1;

        for (uint32_t f = 0u; (f < _w->world->features.count) && ok; ++f)
        {
            const struct gt_feature* other = (const struct gt_feature*)
                                                 gt_vec_at(
                                                     &_w->world->features, f);

            ok = (gt_internal_span(_w, c, other->cell) >=
                  ((double)other->size * ((other->kind <= GT_FK_CANYON ||
                                           other->kind == GT_FK_RIVER ||
                                           other->kind == GT_FK_GLACIER)
                                              ? 0.15 : 0.75) +
                   _radius * 0.75));
        }

        if (!ok)
        {
            continue;
        }

        ++seen;

        if ( (best < 0) ||
             ( (_prefer < 0) &&
               (_w->cells[c].height < _w->cells[best].height) ) ||
             ( (_prefer > 0) &&
               (_w->cells[c].height > _w->cells[best].height) ) )
        {
            best = c;
        }

        if (_prefer == 0)
        {
            break;
        }
    }

    return best;
}

// the cells within _reach cells of a cell, through the ring scratch
static uint32_t
gt_internal_around(struct gt_internal_wilds* _w,
                   int32_t                   _c,
                   double                    _reach)
{
    int32_t r = (int32_t)gt_math_ceil(_reach) + 1;

    r = (r > 24) ? 24 : r;

    return gt_hex_spiral(_w->cells[_c].q, _w->cells[_c].r, r, _w->ring,
                         1801u);
}

// a disc's distance from its center, as a share of its radius, wandering
static double
gt_internal_disc_d(struct gt_internal_wilds* _w,
                   int32_t                   _center,
                   int32_t                   _c,
                   double                    _radius,
                   double                    _wobble)
{
    const double x = (double)_w->cells[_c].x;
    const double z = (double)_w->cells[_c].z;
    const double k = 1.0 + _wobble * gt_noise_perlin(&_w->noise, x * 0.21 +
                                                     3.7, z * 0.21 - 8.1);

    return gt_internal_span(_w, _center, _c) / gt_math_max(_radius * k, 0.3);
}


//==============================================================================
// 3.  LINES: RIDGES, VALLEYS, CANYONS
//==============================================================================

// a wandering line from a cell: _length points a cell apart; its points
// are x, z pairs
static uint32_t
gt_internal_line(struct gt_internal_wilds* _w,
                 int32_t                   _start,
                 int32_t                   _length,
                 double                    _wander,
                 double*                   _points)
{
    double angle = gt_rng_real(&_w->rng) * GT_MATH_TAU;
    double x     = (double)_w->cells[_start].x;
    double z     = (double)_w->cells[_start].z;
    double turn  = 0.0;

    for (int32_t i = 0; i < _length; ++i)
    {
        _points[2 * i]     = x;
        _points[2 * i + 1] = z;
        turn   = turn * 0.7 + (gt_rng_real(&_w->rng) - 0.5) * _wander;
        angle += turn;
        x     += gt_math_cos(angle) * GT_MATH_SQRT3;
        z     += gt_math_sin(angle) * GT_MATH_SQRT3;
    }

    return (uint32_t)_length;
}

// a point's distance to a line, in cells, and where along it (0 to 1)
static double
gt_internal_line_d(const double* _points,
                   uint32_t      _n,
                   double        _x,
                   double        _z,
                   double*       _t)
{
    double best = 1e300;

    *_t = 0.0;

    for (uint32_t i = 0u; i + 1u < _n; ++i)
    {
        const double ax = _points[2u * i];
        const double az = _points[2u * i + 1u];
        const double bx = _points[2u * i + 2u];
        const double bz = _points[2u * i + 3u];
        const double dx = bx - ax;
        const double dz = bz - az;
        const double ll = dx * dx + dz * dz;
        const double u  = (ll > 0.0)
                              ? gt_math_clamp01(((_x - ax) * dx +
                                                 (_z - az) * dz) / ll)
                              : 0.0;
        const double px = ax + dx * u - _x;
        const double pz = az + dz * u - _z;
        const double d  = gt_math_sqrt(px * px + pz * pz);

        if (d < best)
        {
            best = d;
            *_t  = ((double)i + u) / (double)((_n > 1u) ? _n - 1u : 1u);
        }
    }

    return best / GT_MATH_SQRT3;
}

/*
gt_internal_stamp_line
  A ridge (+1), valley (-1) or canyon (-2) along a wandering line from
_start: within _width cells its height changes, most on its spine, least at
its ends. Returns the cell at its lowest end, for a canyon's river, or -1.
*/
static int32_t
gt_internal_stamp_line(struct gt_internal_wilds* _w,
                       int32_t                   _kind,
                       int32_t                   _start,
                       double                    _width,
                       double                    _strength,
                       int32_t                   _length,
                       int32_t*                  _end)
{
    double* points = (double*)malloc(sizeof(double) * 2u *
                                     (uint32_t)(_length + 1));

    *_end = _start;

    if (points == NULL)
    {
        return -1;
    }

    const uint32_t n = gt_internal_line(_w, _start, _length,
                                        (_kind == GT_FK_CANYON) ? 0.55 : 0.4,
                                        points);
    const double   reach = _width * 1.6 + 1.0;

    // every cell near a point of the line, once
    for (uint32_t i = 0u; i < n; ++i)
    {
        const struct gt_hex at = gt_hex_from_world(points[2u * i],
                                                   points[2u * i + 1u]);
        const int32_t       c0 = gt_internal_cell_at(_w, at.q, at.r);

        if (c0 < 0)
        {
            continue;
        }

        if (i + 1u == n)
        {
            *_end = c0;
        }

        const uint32_t m = gt_internal_around(_w, c0, reach);

        for (uint32_t k = 0u; k < m; ++k)
        {
            const int32_t c = gt_internal_cell_at(_w, _w->ring[k].q,
                                                  _w->ring[k].r);

            if ( (c < 0) ||
                 _w->mark[c] )
            {
                continue;
            }

            double       t   = 0.0;
            const double d   = gt_internal_line_d(points, n,
                                                  (double)_w->cells[c].x,
                                                  (double)_w->cells[c].z, &t);
            const double end = gt_math_smoothstep(0.0, 0.18, t) *
                               gt_math_smoothstep(1.0, 0.82, t);
            const double u   = d / gt_math_max(_width, 0.3);
            double       delta = 0.0;

            if (u >= 1.0)
            {
                continue;
            }

            switch (_kind)
            {
                case GT_FK_RIDGE:
                    delta = _strength * gt_math_pow(1.0 - u, 1.4) *
                            (0.8 + 0.4 * gt_noise_ridged(
                                             &_w->noise,
                                             (double)_w->cells[c].x * 0.2,
                                             (double)_w->cells[c].z * 0.2,
                                             3, 2.03, 0.5));
                    break;

                case GT_FK_CANYON:
                    delta = -_strength *
                            ((u < 0.55) ? 1.0
                                        : 1.0 - gt_math_smoothstep(0.55, 1.0,
                                                                   u));
                    break;

                default:
                    delta = -_strength * (1.0 - u * u);
                    break;
            }

            gt_internal_lift(_w, c, delta * end);

            if (gt_internal_fade(_w, c) > 0.0)
            {
                gt_internal_touch(_w, c);
            }
        }
    }

    free(points);

    // a canyon's river starts at its higher end
    const int32_t s = _start;
    const int32_t e = *_end;

    return ( (s >= 0) && (e >= 0) )
               ? ((_w->cells[s].height >= _w->cells[e].height) ? s : e)
               : -1;
}

// a ridge along every border between two areas
static void
gt_internal_border_ridges(struct gt_internal_wilds* _w,
                          double                    _height)
{
    for (uint32_t c = 0u; c < _w->nc; ++c)
    {
        if ( (_w->cells[c].flags & GT_CELL_WATER) ||
             (_w->cells[c].area < 0) )
        {
            continue;
        }

        int border = 0;

        for (int32_t d = 0; (d < 6) && !border; ++d)
        {
            const int32_t j = gt_internal_beside(_w, c, d);

            border = (j >= 0) &&
                     !(_w->cells[j].flags & GT_CELL_WATER) &&
                     (_w->cells[j].area >= 0) &&
                     (_w->cells[j].area != _w->cells[c].area);
        }

        if (border)
        {
            gt_internal_lift(_w, (int32_t)c,
                             _height * (0.7 + 0.5 * gt_noise_ridged(
                                                    &_w->noise,
                                                    (double)_w->cells[c].x *
                                                    0.17,
                                                    (double)_w->cells[c].z *
                                                    0.17, 3, 2.03, 0.5)));
        }
    }

    return;
}


//==============================================================================
// 4.  RAISED GROUND AND CRATERS
//==============================================================================

/*
gt_internal_stamp_disc
  A landform about a center: a mesa, butte or plateau rises to a flat top;
a hill swells; a peak and a volcano are cones, the volcano's top a crater;
dunes ripple; a crater sinks inside a raised rim.
*/
static void
gt_internal_stamp_disc(struct gt_internal_wilds* _w,
                       int32_t                   _kind,
                       int32_t                   _center,
                       double                    _radius,
                       double                    _strength,
                       double                    _spacing)
{
    const double   base  = (double)_w->cells[_center].height;
    const double   top   = gt_math_quantize(base + _strength,
                                            gt_math_max(_w->step, 0.25));
    const double   outer = (_kind == GT_FK_CRATER) ? 1.7
                         : (_kind == GT_FK_PLATEAU) ? 1.15 : 1.0;
    const uint32_t m     = gt_internal_around(_w, _center, _radius * outer);
    const double   angle = gt_rng_real(&_w->rng) * GT_MATH_PI;
    const double   wob   = (_kind == GT_FK_MESA || _kind == GT_FK_PLATEAU)
                               ? 0.3 : (_kind == GT_FK_BUTTE) ? 0.15 : 0.2;

    for (uint32_t k = 0u; k < m; ++k)
    {
        const int32_t c = gt_internal_cell_at(_w, _w->ring[k].q,
                                              _w->ring[k].r);

        if (c < 0)
        {
            continue;
        }

        const double d = gt_internal_disc_d(_w, _center, c, _radius, wob);
        const double h = (double)_w->cells[c].height;

        if (d >= outer)
        {
            continue;
        }

        switch (_kind)
        {
            case GT_FK_MESA:
            case GT_FK_BUTTE:
                if (d < 0.92)
                {
                    gt_internal_toward(_w, c, gt_math_max(h, top), 1.0);
                }

                break;

            case GT_FK_PLATEAU:
                gt_internal_toward(_w, c, gt_math_max(h, top),
                                   1.0 - gt_math_smoothstep(0.7, 1.15, d));
                break;

            case GT_FK_HILL:
                gt_internal_lift(_w, c, _strength * (1.0 - d * d) *
                                        (1.0 - d * d));
                break;

            case GT_FK_PEAK:
                gt_internal_lift(_w, c, _strength *
                                        gt_math_pow(1.0 - d, 1.5) *
                                        (0.8 + 0.35 * gt_noise_ridged(
                                                   &_w->noise,
                                                   (double)_w->cells[c].x *
                                                   0.3,
                                                   (double)_w->cells[c].z *
                                                   0.3, 3, 2.03, 0.5)));
                break;

            case GT_FK_VOLCANO:
            {
                const double rim = _strength * gt_math_pow(0.8, 1.25);

                gt_internal_lift(_w, c,
                                 (d < 0.2)
                                     ? rim - _strength * 0.32 *
                                             (1.0 - d / 0.2)
                                     : _strength * gt_math_pow(1.0 - d,
                                                               1.25));
                break;
            }

            case GT_FK_DUNES:
            {
                const double x = (double)_w->cells[c].x;
                const double z = (double)_w->cells[c].z;
                const double s = (x * gt_math_cos(angle) +
                                  z * gt_math_sin(angle)) /
                                 (gt_math_max(_spacing, 1.0) * GT_MATH_SQRT3);
                const double wave = 0.5 + 0.5 * gt_math_sin(
                                        GT_MATH_TAU * s +
                                        1.5 * gt_noise_perlin(&_w->noise,
                                                              x * 0.15,
                                                              z * 0.15));

                gt_internal_lift(_w, c, _strength * wave * (1.0 - d * d));

                if ( (d < 0.9) &&
                     (gt_internal_fade(_w, c) > 0.5) &&
                     !(_w->cells[c].flags & GT_CELL_WATER) )
                {
                    _w->cells[c].flags |= GT_CELL_SAND;
                    gt_internal_touch(_w, c);
                }

                break;
            }

            case GT_FK_CRATER:
            {
                const double rim = _strength * 0.45;
                double       delta;

                if (d < 1.0)
                {
                    delta = -_strength * (1.0 - d * d) +
                            rim * gt_math_smoothstep(0.7, 1.0, d);

                    if ( (_radius >= 3.0) &&
                         (d < 0.22) )
                    {
                        delta += _strength * 0.55 * (1.0 - d / 0.22);
                    }
                }
                else
                {
                    delta = rim * (1.0 - gt_math_smoothstep(1.0, 1.7, d));
                }

                gt_internal_lift(_w, c, delta);
                break;
            }

            default:
                break;
        }
    }

    return;
}


//==============================================================================
// 5.  WATER AND ICE
//==============================================================================

/*
gt_internal_fill
  A basin about a center, filled so it holds. The cells it may flood are
those within its radius, clear of the course; every other cell beside one
of them is its shore, and the water stands below the lowest shore. An old
hollow (_carve 0: a crater's, a caldera's) floods where its floor lies below
that. A new one (_carve 1) stands at the center's ground, its bed sunk by
_depth toward the middle; a shore of wild ground lower than the water is
raised a little, a bank, rather than lowering the water. Returns the level,
or -1 when the basin would not hold above the sea.
*/
static double
gt_internal_fill(struct gt_internal_wilds* _w,
                 int32_t                   _center,
                 double                    _radius,
                 double                    _depth,
                 uint32_t                  _flags,
                 int                       _carve)
{
    const uint32_t m     = gt_internal_around(_w, _center, _radius * 1.4);
    int32_t        inside[1801];
    double         d_of[1801];
    uint32_t       n     = 0u;
    double         level = _carve ? (double)_w->cells[_center].height - 0.1
                                  : 1e300;

    // what it may flood
    for (uint32_t k = 0u; k < m; ++k)
    {
        const int32_t c = gt_internal_cell_at(_w, _w->ring[k].q,
                                              _w->ring[k].r);

        if ( (c < 0) ||
             gt_internal_course(_w, c) ||
             (gt_internal_fade(_w, c) < 0.5) ||
             (_w->cells[c].flags & (GT_CELL_WATER | GT_CELL_LAVA |
                                    GT_CELL_ICE)) )
        {
            continue;
        }

        const double d = gt_internal_disc_d(_w, _center, c, _radius, 0.25);

        if (d < 1.0)
        {
            inside[n] = c;
            d_of[n]   = d;
            ++n;
        }
    }

    if (n == 0u)
    {
        return -1.0;
    }

    // its shores: the water stands below the lowest that cannot be banked
    for (uint32_t i = 0u; i < n; ++i)
    {
        for (int32_t dir = 0; dir < 6; ++dir)
        {
            const int32_t j = gt_internal_cell_at(
                                  _w,
                                  _w->cells[inside[i]].q +
                                  GT_HEX_DIRECTIONS[dir][0],
                                  _w->cells[inside[i]].r +
                                  GT_HEX_DIRECTIONS[dir][1]);
            int           in = 0;

            if (j < 0)
            {
                level = -1.0;   // the map's edge: it would run off
                continue;
            }

            for (uint32_t k = 0u; (k < n) && !in; ++k)
            {
                in = (inside[k] == j);
            }

            if (in)
            {
                continue;
            }

            const double top  = (_w->cells[j].flags & GT_CELL_WATER)
                                    ? (double)_w->levels[j]
                                    : (double)_w->cells[j].height;
            const int    bank = _carve &&
                                !(_w->cells[j].flags & (GT_CELL_WATER |
                                                        GT_CELL_LAVA |
                                                        GT_CELL_ICE)) &&
                                !gt_internal_course(_w, j) &&
                                (gt_internal_fade(_w, j) >= 0.99);

            if ( !bank &&
                 (top - 0.12 < level) )
            {
                level = top - 0.12;
            }
        }
    }

    if ( (level > 1e299) ||
         (level < 0.2) )
    {
        return -1.0;
    }

    // banks where a shore is low
    if (_carve)
    {
        for (uint32_t i = 0u; i < n; ++i)
        {
            for (int32_t dir = 0; dir < 6; ++dir)
            {
                const int32_t j = gt_internal_cell_at(
                                      _w,
                                      _w->cells[inside[i]].q +
                                      GT_HEX_DIRECTIONS[dir][0],
                                      _w->cells[inside[i]].r +
                                      GT_HEX_DIRECTIONS[dir][1]);
                int           in = 0;

                for (uint32_t k = 0u; (k < n) && !in; ++k)
                {
                    in = (inside[k] == j);
                }

                if ( in ||
                     (j < 0) ||
                     (_w->cells[j].flags & (GT_CELL_WATER | GT_CELL_LAVA |
                                            GT_CELL_ICE)) ||
                     gt_internal_course(_w, j) ||
                     ((double)_w->cells[j].height >= level + 0.12) )
                {
                    continue;
                }

                _w->cells[j].height = (float)gt_math_max(
                                          gt_math_quantize(
                                              level + 0.25,
                                              gt_math_max(_w->step, 0.05)),
                                          level + 0.12);
                _w->levels[j]       = _w->cells[j].height;
                gt_internal_touch(_w, j);
            }
        }
    }

    for (uint32_t i = 0u; i < n; ++i)
    {
        const int32_t c     = inside[i];
        double        floor = (double)_w->cells[c].height;

        if (_carve)
        {
            floor = gt_math_min(floor, level - 0.15 -
                                       _depth * (1.0 - d_of[i] * d_of[i]));
        }

        if (floor < level)
        {
            _w->cells[c].height  = (float)floor;
            _w->cells[c].flags  |= _flags;
            _w->cells[c].flags  &= ~(GT_CELL_SAND | GT_CELL_MARSH);
            _w->levels[c]        = (float)level;
            gt_internal_touch(_w, c);
        }
    }

    return level;
}

// a marsh: low ground drawn level, some of it standing in water
static void
gt_internal_marsh(struct gt_internal_wilds* _w,
                  int32_t                   _center,
                  double                    _radius,
                  double                    _wet)
{
    const uint32_t m    = gt_internal_around(_w, _center, _radius);
    double         base = 1e300;

    for (uint32_t k = 0u; k < m; ++k)
    {
        const int32_t c = gt_internal_cell_at(_w, _w->ring[k].q,
                                              _w->ring[k].r);

        if ( (c >= 0) &&
             (gt_internal_fade(_w, c) > 0.0) &&
             !(_w->cells[c].flags & GT_CELL_WATER) &&
             (gt_internal_disc_d(_w, _center, c, _radius, 0.3) < 1.0) )
        {
            base = gt_math_min(base, (double)_w->cells[c].height);
        }
    }

    if (base > 1e299)
    {
        return;
    }

    base = gt_math_max(0.25, gt_math_quantize(base + 0.15,
                                              gt_math_max(_w->step, 0.05)));

    for (uint32_t k = 0u; k < m; ++k)
    {
        const int32_t c = gt_internal_cell_at(_w, _w->ring[k].q,
                                              _w->ring[k].r);

        if ( (c < 0) ||
             (_w->cells[c].flags & (GT_CELL_WATER | GT_CELL_LAVA)) ||
             (gt_internal_fade(_w, c) < 0.5) )
        {
            continue;
        }

        const double d = gt_internal_disc_d(_w, _center, c, _radius, 0.3);

        if (d >= 1.0)
        {
            continue;
        }

        const double h    = (double)_w->cells[c].height;
        double       keep = base;

        // a lake's or a river's bank stays above its water
        for (int32_t dir = 0; dir < 6; ++dir)
        {
            const int32_t j = gt_internal_beside(_w, c, dir);

            if ( (j >= 0) &&
                 (_w->cells[j].flags & (GT_CELL_LAKE | GT_CELL_RIVER)) )
            {
                keep = gt_math_max(keep, (double)_w->levels[j] + 0.13);
            }
        }

        _w->cells[c].height  = (float)gt_math_max(keep,
                                                  gt_math_lerp(h, base, 0.8));
        _w->levels[c]        = _w->cells[c].height;
        _w->cells[c].flags  |= GT_CELL_MARSH;
        gt_internal_touch(_w, c);

        // pools, where the noise is lowest
        if ( (d < 0.85) &&
             (gt_noise_perlin(&_w->noise, (double)_w->cells[c].x * 0.45,
                              (double)_w->cells[c].z * 0.45) * 0.5 + 0.5 <
              _wet) )
        {
            _w->cells[c].height  = (float)(base - 0.3);
            _w->levels[c]        = (float)(base - 0.06);
            _w->cells[c].flags  |= GT_CELL_WATER | GT_CELL_LAKE;
        }
    }

    return;
}

/*
gt_internal_glacier
  Ice flowing down from a high cell along the steepest way, _width cells
wide, its surface smoothed along its length. Returns the cell past its foot,
where a meltwater river may rise, or -1.
*/
static int32_t
gt_internal_glacier(struct gt_internal_wilds* _w,
                    int32_t                   _start,
                    double                    _width,
                    int32_t                   _length)
{
    int32_t* path = (int32_t*)malloc(sizeof(int32_t) *
                                     (uint32_t)(_length + 1));

    if (path == NULL)
    {
        return -1;
    }

    int32_t n   = 0;
    int32_t cur = _start;

    while ( (cur >= 0) &&
            (n < _length) )
    {
        path[n++] = cur;
        _w->mark[cur] = 2u;

        int32_t next = -1;
        double  low  = 1e300;

        for (int32_t d = 0; d < 6; ++d)
        {
            const int32_t j = gt_internal_beside(_w, cur, d);

            if ( (j < 0) ||
                 (_w->mark[j] == 2u) ||
                 (_w->cells[j].flags & GT_CELL_WATER) ||
                 gt_internal_course(_w, j) )
            {
                continue;
            }

            const double h = (double)_w->cells[j].height +
                             gt_rng_real(&_w->rng) * 0.3;

            if (h < low)
            {
                low  = h;
                next = j;
            }
        }

        cur = next;
    }

    for (int32_t i = 0; i < n; ++i)
    {
        _w->mark[path[i]] = 0u;
    }

    // the ice: within its width of the path, its top eased along it
    for (int32_t i = 0; i < n; ++i)
    {
        const double   along = (double)i / (double)((n > 1) ? n - 1 : 1);
        const double   w     = _width * (1.0 - 0.45 * along);
        const uint32_t m     = gt_internal_around(_w, path[i], w);
        const double   spine = (double)_w->cells[path[i]].height;

        for (uint32_t k = 0u; k < m; ++k)
        {
            const int32_t c = gt_internal_cell_at(_w, _w->ring[k].q,
                                                  _w->ring[k].r);

            if ( (c < 0) ||
                 (gt_internal_fade(_w, c) < 0.5) ||
                 (_w->cells[c].flags & GT_CELL_WATER) ||
                 (gt_internal_span(_w, path[i], c) > w) )
            {
                continue;
            }

            if (!(_w->cells[c].flags & GT_CELL_ICE))
            {
                gt_internal_toward(_w, c, spine + 0.2, 0.55);
                _w->cells[c].flags |= GT_CELL_ICE;
                gt_internal_touch(_w, c);
            }
        }
    }

    // past its foot: the lowest free neighbour of its last cell
    int32_t foot = -1;

    if (n > 0)
    {
        double low = 1e300;

        for (int32_t d = 0; d < 6; ++d)
        {
            const int32_t j = gt_internal_cell_at(
                                  _w,
                                  _w->cells[path[n - 1]].q +
                                  GT_HEX_DIRECTIONS[d][0],
                                  _w->cells[path[n - 1]].r +
                                  GT_HEX_DIRECTIONS[d][1]);

            if ( (j >= 0) &&
                 !(_w->cells[j].flags & (GT_CELL_ICE | GT_CELL_WATER)) &&
                 !gt_internal_course(_w, j) &&
                 ((double)_w->cells[j].height < low) )
            {
                low  = (double)_w->cells[j].height;
                foot = j;
            }
        }
    }

    free(path);

    return foot;
}

/*
gt_internal_drain
  Where water runs, everywhere at once: a priority flood from the sea, the
map's edge and the lakes, lowest first, through every cell but footprints,
ice and lava. Each cell gets the level water stands at there (`filled`: its
own ground, or higher in a hollow, up to where the hollow spills) and the
cell its water runs on to (`down`, -1 where it leaves). A trail is dear to
run along, and noise lets the way meander.
*/
struct gt_internal_drainage
{
    double*  filled;
    int32_t* down;
};

static int32_t
gt_internal_drain(struct gt_internal_wilds*    _w,
                  double                       _meander,
                  struct gt_internal_drainage* _d)
{
    const uint32_t nc   = _w->nc;
    int32_t*       heap = (int32_t*)malloc(sizeof(int32_t) * (6u * nc + 8u));
    double*        key  = (double*)malloc(sizeof(double) * (6u * nc + 8u));
    unsigned char* done = (unsigned char*)calloc(nc, 1u);
    uint32_t       hn   = 0u;

    _d->filled = (double*)malloc(sizeof(double) * nc);
    _d->down   = (int32_t*)malloc(sizeof(int32_t) * nc);

    if ( (heap == NULL) || (key == NULL) || (done == NULL) ||
         (_d->filled == NULL) || (_d->down == NULL) )
    {
        free(heap);
        free(key);
        free(done);

        return GT_ERR_MEMORY;
    }

#define GT_INTERNAL_DRAIN_PUSH(cell, k)                                        \
    do {                                                                       \
        uint32_t i_ = hn++;                                                    \
        heap[i_] = (cell); key[i_] = (k);                                      \
        while (i_ > 0u) {                                                      \
            const uint32_t p_ = (i_ - 1u) / 2u;                                \
            if (key[p_] <= key[i_]) break;                                     \
            const int32_t tc = heap[p_]; const double tk = key[p_];            \
            heap[p_] = heap[i_]; key[p_] = key[i_];                            \
            heap[i_] = tc; key[i_] = tk; i_ = p_;                              \
        }                                                                      \
    } while (0)

    for (uint32_t c = 0u; c < nc; ++c)
    {
        const struct gt_cell* cell = &_w->cells[c];
        int                   edge = 0;

        _d->filled[c] = (cell->flags & GT_CELL_WATER) ? (double)_w->levels[c]
                                                      : (double)cell->height;
        _d->down[c]   = -1;

        for (int32_t d = 0; (d < 6) && !edge; ++d)
        {
            edge = (gt_internal_cell_at(_w, cell->q + GT_HEX_DIRECTIONS[d][0],
                                        cell->r + GT_HEX_DIRECTIONS[d][1]) <
                    0);
        }

        if ( (cell->flags & GT_CELL_WATER) ||
             edge )
        {
            GT_INTERNAL_DRAIN_PUSH((int32_t)c, _d->filled[c]);
        }
    }

    while (hn > 0u)
    {
        const int32_t cur = heap[0];

        --hn;
        heap[0] = heap[hn];
        key[0]  = key[hn];

        for (uint32_t i = 0u;;)
        {
            const uint32_t l = 2u * i + 1u;
            const uint32_t r = l + 1u;
            uint32_t       m = i;

            if ( (l < hn) && (key[l] < key[m]) ) m = l;
            if ( (r < hn) && (key[r] < key[m]) ) m = r;
            if (m == i) break;

            const int32_t tc = heap[m];
            const double  tk = key[m];

            heap[m] = heap[i];
            key[m]  = key[i];
            heap[i] = tc;
            key[i]  = tk;
            i       = m;
        }

        if (done[cur])
        {
            continue;
        }

        done[cur] = 1u;

        for (int32_t d = 0; d < 6; ++d)
        {
            const int32_t j = gt_internal_beside(_w, cur, d);

            // footprints, ice and lava are walls; water was a source
            if ( (j < 0) ||
                 done[j] ||
                 (_w->cells[j].flags & (GT_CELL_PLAZA | GT_CELL_ICE |
                                        GT_CELL_LAVA | GT_CELL_WATER)) )
            {
                continue;
            }

            const double filled = gt_math_max((double)_w->cells[j].height,
                                              _d->filled[cur]);
            const double wander = _meander * 0.6 *
                                  gt_noise_perlin(&_w->noise,
                                                  (double)_w->cells[j].x *
                                                  0.31,
                                                  (double)_w->cells[j].z *
                                                  0.31);

            if (hn + 1u >= 6u * nc + 8u)
            {
                continue;
            }

            _d->filled[j] = filled;
            _d->down[j]   = cur;
            GT_INTERNAL_DRAIN_PUSH(j, filled + wander +
                                      (gt_internal_course(_w, j) ? 0.9 : 0.0));
        }
    }

#undef GT_INTERNAL_DRAIN_PUSH

    free(heap);
    free(key);
    free(done);

    return GT_OK;
}

/*
gt_internal_river
  Water running from a cell along the drainage: down to the sea, the map's
edge, a lake or another river. Its level never rises; where the ground
drops by feature.falls it falls; it runs under a trail on a bridge, clear
of the deck, never along one; a hollow it runs into fills as a lake, when
river_lakes says so and the hollow is small, else it ends there. Laid only
when it runs at least three cells. Returns how many it laid.
*/
static uint32_t
gt_internal_river(struct gt_internal_wilds*          _w,
                  const struct gt_internal_drainage* _d,
                  int32_t                            _source,
                  int32_t                            _length,
                  double                             _depth,
                  double                             _falls,
                  int                                _lakes)
{
    int32_t* path  = (int32_t*)malloc(sizeof(int32_t) *
                                      (uint32_t)(_length + 1) * 2u);
    double*  level = (double*)malloc(sizeof(double) *
                                     (uint32_t)(_length + 1));

    if ( (path == NULL) ||
         (level == NULL) )
    {
        free(path);
        free(level);

        return 0u;
    }

    int32_t* pool    = path + (_length + 1);
    int32_t  n       = 0;
    int32_t  cur     = _source;
    double   surface = _d->filled[_source] - 0.08;
    int      bridged = 0;

    while ( (cur >= 0) &&
            (n < _length) &&
            (_w->mark[cur] != 3u) )
    {
        const struct gt_cell* c = &_w->cells[cur];

        // water, or another river: it ends there
        if ( (cur != _source) &&
             (c->flags & (GT_CELL_WATER | GT_CELL_RIVER)) )
        {
            break;
        }

        // a hollow: a small one fills, as a lake; else the river ends
        if (_d->filled[cur] > (double)c->height + 0.3)
        {
            if (!_lakes)
            {
                break;
            }

            const double spill = _d->filled[cur];
            int32_t      m     = 0;
            int32_t      head  = 0;
            int          ok    = 1;

            pool[m++] = cur;
            _w->mark[cur] = 4u;

            while ( (head < m) && ok )
            {
                const int32_t x = pool[head++];

                for (int32_t d = 0; d < 6; ++d)
                {
                    const int32_t j = gt_internal_beside(_w, x, d);

                    // its own channel upstream stays a river
                    if ( (j < 0) ||
                         (_w->mark[j] == 4u) ||
                         (_w->mark[j] == 3u) ||
                         (_w->cells[j].flags & GT_CELL_WATER) ||
                         ((double)_w->cells[j].height >= spill - 0.05) )
                    {
                        continue;
                    }

                    if ( gt_internal_course(_w, j) ||
                         (m >= _length) )
                    {
                        ok = 0;   // it would drown the course, or a valley
                        break;
                    }

                    _w->mark[j] = 4u;
                    pool[m++]   = j;
                }
            }

            for (int32_t i = 0; i < m; ++i)
            {
                _w->mark[pool[i]] = 0u;
            }

            if ( !ok ||
                 (n < 2) )
            {
                break;
            }

            // the lake, and on from where it spills
            const double lake = gt_math_min(spill - 0.05, surface);

            for (int32_t i = 0; i < m; ++i)
            {
                const int32_t x = pool[i];

                _w->cells[x].height = (float)gt_math_min(
                                          (double)_w->cells[x].height,
                                          lake - 0.1);
                _w->cells[x].flags |= GT_CELL_WATER | GT_CELL_LAKE;
                _w->cells[x].flags &= ~(GT_CELL_SAND | GT_CELL_MARSH);
                _w->levels[x]       = (float)lake;
                gt_internal_touch(_w, x);
            }

            surface = lake;

            while ( (cur >= 0) &&
                    (_w->cells[cur].flags & GT_CELL_LAKE) )
            {
                cur = _d->down[cur];
            }

            continue;
        }

        const int course = gt_internal_course(_w, cur);

        if (course)
        {
            // one bridge at a time, the water clear of its deck
            if (bridged)
            {
                break;
            }

            surface = gt_math_min(surface, (double)c->height - 0.45);
        }
        else
        {
            surface = gt_math_min(surface,
                                  (double)c->height - _depth * 0.25);
        }

        bridged       = course;
        path[n]       = cur;
        level[n]      = surface;
        _w->mark[cur] = 3u;
        ++n;
        cur = _d->down[cur];
    }

    for (int32_t i = 0; i < n; ++i)
    {
        _w->mark[path[i]] = 0u;
    }

    uint32_t laid = 0u;

    if (n >= 3)
    {
        for (int32_t i = 0; i < n; ++i)
        {
            const int32_t c = path[i];

            if (gt_internal_course(_w, c))
            {
                _w->cells[c].flags |= GT_CELL_RIVER | GT_CELL_BRIDGE;
            }
            else
            {
                _w->cells[c].height = (float)gt_math_min(
                                          (double)_w->cells[c].height,
                                          level[i] - _depth);
                _w->cells[c].flags |= GT_CELL_WATER | GT_CELL_RIVER;
                _w->cells[c].flags &= ~(GT_CELL_SAND | GT_CELL_MARSH);
            }

            _w->levels[c] = (float)level[i];

            if ( (i + 1 < n) &&
                 (level[i] - level[i + 1] >= _falls) )
            {
                _w->cells[c].flags |= GT_CELL_FALLS;
            }

            gt_internal_touch(_w, c);
            ++laid;
        }
    }

    free(path);
    free(level);

    return laid;
}

// an island: sea near the coast raised into land
static void
gt_internal_island(struct gt_internal_wilds* _w,
                   int32_t                   _center,
                   double                    _radius)
{
    const uint32_t m = gt_internal_around(_w, _center, _radius);

    for (uint32_t k = 0u; k < m; ++k)
    {
        const int32_t c = gt_internal_cell_at(_w, _w->ring[k].q,
                                              _w->ring[k].r);

        if ( (c < 0) ||
             !gt_internal_sea(_w, c) )
        {
            continue;
        }

        const double d = gt_internal_disc_d(_w, _center, c, _radius, 0.3);

        if (d >= 1.0)
        {
            continue;
        }

        const double h = 0.3 + (1.0 - d * d) * (0.8 + _radius * 0.35);

        _w->cells[c].height  = (float)gt_math_max(0.25,
                                    gt_math_quantize(h, _w->step));
        _w->cells[c].flags  &= ~GT_CELL_WATER;
        _w->levels[c]        = _w->cells[c].height;
        gt_internal_touch(_w, c);
    }

    return;
}


//==============================================================================
// 6.  THE STAGE
//==============================================================================

struct gt_internal_order
{
    int32_t kind;
    int32_t area;    // -1 for a cell's own
    int32_t cell;    // a cell's own, else -1
    int32_t nth;     // its place among its area's of its kind, from 1; 0
                     // for one that follows from another; -1 for a cell's
};

// a feature's key from what it is made of: gt_world_feature_key
static size_t
gt_internal_key(const struct gt_world* _world,
                int32_t                _kind,
                int32_t                _area,
                int32_t                _cell,
                int32_t                _nth,
                char*                  _out,
                size_t                 _capacity)
{
    int made = 0;

    _out[0] = '\0';

    if ( (_nth < 0) &&
         (_cell >= 0) )
    {
        const struct gt_cell* c = (const struct gt_cell*)gt_vec_at(
                                      &_world->cells, (uint32_t)_cell);
        const char*           n = gt_world_instance(_world, c->instance);

        made = snprintf(_out, _capacity, "%s", (n != NULL) ? n : "");
    }
    else if ( (_nth > 0) &&
              (_area >= 0) )
    {
        const struct gt_area* a = (const struct gt_area*)gt_vec_at(
                                      &_world->areas, (uint32_t)_area);
        const char*           v = gt_world_instance(_world, a->vertex);

        made = snprintf(_out, _capacity, "%s_%s_%d",
                        gt_feature_kind_name(_kind),
                        (v != NULL) ? v : "", (int)_nth);
    }

    return (made <= 0) ? 0u
         : ((size_t)made >= _capacity) ? _capacity - 1u : (size_t)made;
}

// a size or strength row, for the feature an order makes: its own key's
// instance where a setting named it, then the cell's or the area's chain;
// a spread drawn for the feature itself
static double
gt_internal_row(const struct gt_internal_wilds* _w,
                int32_t                         _row,
                const struct gt_internal_order* _o)
{
    int32_t  chain[GT_INTERNAL_CHAIN];
    char     key[160];
    uint32_t n = 0u;

    (void)gt_internal_key(_w->world, _o->kind, _o->area, _o->cell, _o->nth,
                          key, sizeof(key));

    if (_o->nth > 0)
    {
        const int32_t own = gt_world_find_instance(_w->world, key);

        if (own >= 0)
        {
            chain[n++] = own;
        }
    }

    n += (_o->cell >= 0)
             ? gt_world_cell_chain(_w->world, _o->cell, chain + n,
                                   GT_INTERNAL_CHAIN - n)
             : (_o->area >= 0)
                   ? gt_world_vertex_chain(
                         _w->world,
                         ((const struct gt_area*)gt_vec_at(
                              &_w->world->areas,
                              (uint32_t)_o->area))->vertex,
                         chain + n, GT_INTERNAL_CHAIN - n)
                   : 0u;

    return (_row == GT_FEATURE_VALLEY_LENGTH ||
            _row == GT_FEATURE_RIDGE_LENGTH ||
            _row == GT_FEATURE_CANYON_LENGTH ||
            _row == GT_FEATURE_GLACIER_LENGTH ||
            _row == GT_FEATURE_RIVER_LENGTH)
               ? (double)gt_djin_int_for(_w->F, (uint32_t)_row, chain, n, key)
               : gt_djin_real_for(_w->F, (uint32_t)_row, chain, n, key);
}

size_t
gt_world_feature_key(const struct gt_world* _world,
                     int32_t                _feature,
                     char*                  _out,
                     size_t                 _capacity)
{
    if ( (_out == NULL) ||
         (_capacity == 0u) )
    {
        return 0u;
    }

    _out[0] = '\0';

    if ( (_world == NULL) ||
         (_feature < 0) ||
         ((uint32_t)_feature >= _world->features.count) ||
         ((uint32_t)_feature >= _world->feature_keys.count) )
    {
        return 0u;
    }

    const struct gt_feature* f   = (const struct gt_feature*)gt_vec_at(
                                       &_world->features, (uint32_t)_feature);
    const int32_t            nth = *(const int32_t*)gt_vec_at(
                                       &_world->feature_keys,
                                       (uint32_t)_feature);

    return gt_internal_key(_world, f->kind, f->area, f->cell, nth, _out,
                           _capacity);
}

int32_t
gt_internal_features(struct gt_world* _world,
                     uint64_t         _seed,
                     double           _step)
{
    const struct gt_djin*    F  = gt_world_djin(_world, GT_DJIN_FEATURE);
    const struct gt_djin*    B  = gt_world_djin(_world, GT_DJIN_BIOME);
    const uint64_t           seed = gt_internal_stage_seed(F, GT_FEATURE_SEED,
                                                           _seed, "feature");
    struct gt_internal_wilds w;
    int32_t                  chain[GT_INTERNAL_CHAIN];
    int32_t                  status = GT_OK;

    memset(&w, 0, sizeof(w));
    w.world     = _world;
    w.F         = F;
    w.cells     = (struct gt_cell*)_world->cells.data;
    w.levels    = (float*)_world->levels.data;
    w.owner     = (int32_t*)_world->cell_features.data;
    w.nc        = _world->cells.count;
    w.step      = _step;
    w.clearance = (int32_t)gt_djin_int(F, GT_FEATURE_CLEARANCE, NULL, 0u);
    w.seed32    = (uint32_t)(seed >> 32);
    w.current   = -1;
    gt_noise_init(&w.noise, seed ^ 0x5bd1e995u);
    gt_rng_seed(&w.rng, seed);

    if (w.nc == 0u)
    {
        return GT_OK;
    }

    w.near = (int32_t*)malloc(sizeof(int32_t) * w.nc * 3u);
    w.mark = (unsigned char*)calloc(w.nc, 1u);

    if ( (w.near == NULL) ||
         (w.mark == NULL) )
    {
        free(w.near);
        free(w.mark);

        return gt_internal_world_fail(_world, GT_ERR_MEMORY,
                                      "out of memory shaping the wilds");
    }

    w.list   = w.near + w.nc;
    w.inland = w.list + w.nc;

    // how far every cell is from the course's own hexes: breadth first
    {
        int32_t* queue = (int32_t*)malloc(sizeof(int32_t) * w.nc);
        uint32_t head  = 0u;
        uint32_t tail  = 0u;

        if (queue == NULL)
        {
            free(w.near);
            free(w.mark);

            return gt_internal_world_fail(_world, GT_ERR_MEMORY,
                                          "out of memory shaping the wilds");
        }

        for (uint32_t c = 0u; c < w.nc; ++c)
        {
            w.near[c] = GT_INTERNAL_NEAR_CAP;

            if (gt_internal_course(&w, (int32_t)c))
            {
                w.near[c]     = 0;
                queue[tail++] = (int32_t)c;
            }
        }

        while (head < tail)
        {
            const int32_t c = queue[head++];

            if (w.near[c] >= GT_INTERNAL_NEAR_CAP - 1)
            {
                continue;
            }

            for (int32_t d = 0; d < 6; ++d)
            {
                const int32_t j = gt_internal_beside(&w, c, d);

                if ( (j >= 0) &&
                     (w.near[j] > w.near[c] + 1) )
                {
                    w.near[j]     = w.near[c] + 1;
                    queue[tail++] = j;
                }
            }
        }

        free(queue);
    }

    // and from the sea and the map's edge
    {
        int32_t* queue = (int32_t*)malloc(sizeof(int32_t) * w.nc);
        uint32_t head  = 0u;
        uint32_t tail  = 0u;

        if (queue == NULL)
        {
            free(w.near);
            free(w.mark);

            return gt_internal_world_fail(_world, GT_ERR_MEMORY,
                                          "out of memory shaping the wilds");
        }

        for (uint32_t c = 0u; c < w.nc; ++c)
        {
            int edge = gt_internal_sea(&w, (int32_t)c);

            for (int32_t d = 0; (d < 6) && !edge; ++d)
            {
                edge = (gt_internal_beside(&w, c, d) < 0);
            }

            w.inland[c] = edge ? 0 : GT_INTERNAL_NEAR_CAP;

            if (edge)
            {
                queue[tail++] = (int32_t)c;
            }
        }

        while (head < tail)
        {
            const int32_t c = queue[head++];

            if (w.inland[c] >= GT_INTERNAL_NEAR_CAP - 1)
            {
                continue;
            }

            for (int32_t d = 0; d < 6; ++d)
            {
                const int32_t j = gt_internal_beside(&w, c, d);

                if ( (j >= 0) &&
                     (w.inland[j] > w.inland[c] + 1) )
                {
                    w.inland[j]   = w.inland[c] + 1;
                    queue[tail++] = j;
                }
            }
        }

        free(queue);
    }

    // each area's wild ground, and its sea, for picking centers
    const uint32_t na    = _world->areas.count;
    int32_t*       wild  = (int32_t*)malloc(sizeof(int32_t) * (w.nc + 1u) * 2u);
    uint32_t*      first = (uint32_t*)calloc((na + 1u) * 4u, sizeof(uint32_t));

    if ( (wild == NULL) ||
         (first == NULL) )
    {
        free(wild);
        free(first);
        free(w.near);
        free(w.mark);

        return gt_internal_world_fail(_world, GT_ERR_MEMORY,
                                      "out of memory shaping the wilds");
    }

    uint32_t* count     = first + (na + 1u);
    uint32_t* sea_first = count + (na + 1u);
    uint32_t* sea_count = sea_first + (na + 1u);
    int32_t*  sea       = wild + (w.nc + 1u);
    uint32_t  used      = 0u;
    uint32_t  sea_used  = 0u;

    for (uint32_t a = 0u; a < na; ++a)
    {
        first[a]     = used;
        sea_first[a] = sea_used;

        for (uint32_t c = 0u; c < w.nc; ++c)
        {
            if (w.cells[c].area != (int32_t)a)
            {
                continue;
            }

            if (gt_internal_sea(&w, (int32_t)c))
            {
                // shallow, near the coast
                if ( (w.cells[c].height > -1.8f) &&
                     (w.near[c] > w.clearance + 1) )
                {
                    sea[sea_used++] = (int32_t)c;
                }

                continue;
            }

            if (w.near[c] > w.clearance)
            {
                wild[used++] = (int32_t)c;
            }
        }

        count[a]     = used - first[a];
        sea_count[a] = sea_used - sea_first[a];
    }

    // what to make: each area's, kind by kind, then each cell's own
    struct gt_vec order;

    gt_vec_init(&order, (uint32_t)sizeof(struct gt_internal_order));

    const double scale = (double)gt_djin_int(F, GT_FEATURE_SCALE, NULL, 0u);

    for (int32_t kind = 0; (kind < GT_FK_KINDS) && (status == GT_OK); ++kind)
    {
        for (uint32_t a = 0u; (a < na) && (status == GT_OK); ++a)
        {
            const struct gt_area* area = (const struct gt_area*)gt_vec_at(
                                             &_world->areas, a);
            const uint32_t        n    = gt_world_vertex_chain(
                                             _world, area->vertex, chain,
                                             GT_INTERNAL_CHAIN);
            const int64_t         set  = gt_djin_int(
                                             F,
                                             (uint32_t)GT_INTERNAL_COUNT_ROW[
                                                 kind], chain, n);
            int64_t               many = set;

            if (set < 0)
            {
                const char*  list   = (area->biome >= 0)
                                          ? gt_djin_named_text(
                                                B, GT_BIOME_FEATURES,
                                                (uint32_t)area->biome)
                                          : "";
                const double ground = (kind == GT_FK_ISLAND)
                                          ? (double)sea_count[a] * 2.0
                                          : (double)count[a];
                const double want   = gt_internal_weight(list, kind) *
                                      gt_djin_real(F, GT_FEATURE_DENSITY,
                                                   chain, n) *
                                      ground / gt_math_max(scale, 1.0);

                many = (int64_t)gt_math_floor(want) +
                       ((gt_rng_real(&w.rng) <
                         want - gt_math_floor(want)) ? 1 : 0);
            }

            for (int64_t i = 0; (i < many) && (i < 64); ++i)
            {
                struct gt_internal_order* o = (struct gt_internal_order*)
                                                  gt_vec_push(&order);

                if (o == NULL)
                {
                    status = GT_ERR_MEMORY;
                    break;
                }

                o->kind = kind;
                o->area = (int32_t)a;
                o->cell = -1;
                o->nth  = (int32_t)i + 1;
            }
        }
    }

    for (uint32_t c = 0u; (c < w.nc) && (status == GT_OK); ++c)
    {
        const int32_t inst = w.cells[c].instance;

        if (inst < 0)
        {
            continue;
        }

        const int64_t kind = gt_djin_int(F, GT_FEATURE_PLACE, &inst, 1u);

        if ( (kind >= 0) &&
             (kind < GT_FK_KINDS) )
        {
            struct gt_internal_order* o = (struct gt_internal_order*)
                                              gt_vec_push(&order);

            if (o == NULL)
            {
                status = GT_ERR_MEMORY;
                break;
            }

            o->kind = (int32_t)kind;
            o->area = w.cells[c].area;
            o->cell = (int32_t)c;
            o->nth  = -1;
        }
    }

    // the passes, in the order the head of this file gives
    static const int32_t PASSES[GT_FK_KINDS] =
    {
        GT_FK_RIDGE, GT_FK_VALLEY, GT_FK_CANYON, GT_FK_PLATEAU, GT_FK_MESA,
        GT_FK_BUTTE, GT_FK_HILL, GT_FK_PEAK, GT_FK_VOLCANO, GT_FK_DUNES,
        GT_FK_CRATER, GT_FK_GLACIER, GT_FK_LAKE, GT_FK_POND, GT_FK_MARSH,
        GT_FK_RIVER, GT_FK_ISLAND
    };
    const int32_t  lava          = gt_djin_bool(F, GT_FEATURE_LAVA, NULL, 0u);
    const int32_t  melt          = gt_djin_bool(F, GT_FEATURE_MELT, NULL, 0u);
    const double   crater_lakes  = gt_djin_real(F, GT_FEATURE_CRATER_LAKES,
                                                NULL, 0u);
    const double   marsh_wet     = gt_djin_real(F, GT_FEATURE_MARSH_WET, NULL,
                                                0u);
    const double   meander       = gt_djin_real(F, GT_FEATURE_MEANDER, NULL,
                                                0u);
    const double   falls         = gt_djin_real(F, GT_FEATURE_FALLS, NULL, 0u);
    const int32_t  river_lakes   = gt_djin_bool(F, GT_FEATURE_RIVER_LAKES,
                                                NULL, 0u);
    int32_t        sources[256];
    uint32_t       source_count  = 0u;
    int32_t        craters[128];
    uint32_t       crater_count  = 0u;

    if ( (status == GT_OK) &&
         gt_djin_bool(F, GT_FEATURE_RIDGE_BORDERS, NULL, 0u) )
    {
        status = gt_internal_begin(&w, GT_FK_RIDGE, 0, 0.0);

        if (status == GT_OK)
        {
            gt_internal_border_ridges(&w, gt_djin_real(
                                              F, GT_FEATURE_RIDGE_HEIGHT,
                                              NULL, 0u) * 0.6);
            status = gt_internal_end(&w, 0.0);
        }
    }

    for (int32_t pass = 0; (pass < GT_FK_KINDS) && (status == GT_OK); ++pass)
    {
        const int32_t kind = PASSES[pass];

        // heights terraced again once the ground is raised and sunk
        if (kind == GT_FK_GLACIER)
        {
            for (uint32_t c = 0u; c < w.nc; ++c)
            {
                if ( !gt_internal_course(&w, (int32_t)c) &&
                     !(w.cells[c].flags & GT_CELL_WATER) &&
                     (w.owner[c] >= 0) )
                {
                    w.cells[c].height = (float)gt_math_max(
                                            0.25,
                                            gt_math_quantize(
                                                (double)w.cells[c].height,
                                                _step));
                    w.levels[c]       = w.cells[c].height;
                }
            }

            // a crater may hold a lake
            for (uint32_t k = 0u; (k < crater_count) && (status == GT_OK);
                 ++k)
            {
                const struct gt_feature* f = (const struct gt_feature*)
                                                 gt_vec_at(&_world->features,
                                                           (uint32_t)
                                                           craters[k]);

                if (gt_rng_real(&w.rng) < crater_lakes)
                {
                    status = gt_internal_begin(&w, GT_FK_LAKE, f->cell,
                                               (double)f->size * 0.8);

                    if (status == GT_OK)
                    {
                        const double level = gt_internal_fill(
                                                 &w, f->cell,
                                                 (double)f->size * 0.85, 0.4,
                                                 GT_CELL_WATER | GT_CELL_LAKE,
                                                 0);

                        status = gt_internal_end(&w, level);
                    }
                }
            }
        }

        for (uint32_t i = 0u; (i < order.count) && (status == GT_OK); ++i)
        {
            const struct gt_internal_order* o =
                (const struct gt_internal_order*)gt_vec_at(&order, i);

            if (o->kind != kind)
            {
                continue;
            }

            // its size and strength
            double  size     = 2.0;
            double  strength = 1.0;
            int32_t length   = 12;
            int32_t prefer   = 0;

            switch (kind)
            {
                case GT_FK_VALLEY:
                    size     = gt_internal_row(&w, GT_FEATURE_VALLEY_WIDTH, o);
                    strength = gt_internal_row(&w, GT_FEATURE_VALLEY_DEPTH, o);
                    length   = (int32_t)gt_internal_row(
                                   &w, GT_FEATURE_VALLEY_LENGTH, o);
                    break;
                case GT_FK_RIDGE:
                    size     = gt_internal_row(&w, GT_FEATURE_RIDGE_WIDTH, o);
                    strength = gt_internal_row(&w, GT_FEATURE_RIDGE_HEIGHT, o);
                    length   = (int32_t)gt_internal_row(
                                   &w, GT_FEATURE_RIDGE_LENGTH, o);
                    break;
                case GT_FK_CANYON:
                    size     = gt_internal_row(&w, GT_FEATURE_CANYON_WIDTH, o);
                    strength = gt_internal_row(&w, GT_FEATURE_CANYON_DEPTH, o);
                    length   = (int32_t)gt_internal_row(
                                   &w, GT_FEATURE_CANYON_LENGTH, o);
                    prefer   = 1;
                    break;
                case GT_FK_MESA:
                    size     = gt_internal_row(&w, GT_FEATURE_MESA_RADIUS, o);
                    strength = gt_internal_row(&w, GT_FEATURE_MESA_HEIGHT, o);
                    break;
                case GT_FK_BUTTE:
                    size     = gt_internal_row(&w, GT_FEATURE_BUTTE_RADIUS, o);
                    strength = gt_internal_row(&w, GT_FEATURE_BUTTE_HEIGHT, o);
                    break;
                case GT_FK_PLATEAU:
                    size     = gt_internal_row(&w, GT_FEATURE_PLATEAU_RADIUS,
                                               o);
                    strength = gt_internal_row(&w, GT_FEATURE_PLATEAU_HEIGHT,
                                               o);
                    break;
                case GT_FK_HILL:
                    size     = gt_internal_row(&w, GT_FEATURE_HILL_RADIUS, o);
                    strength = gt_internal_row(&w, GT_FEATURE_HILL_HEIGHT, o);
                    break;
                case GT_FK_PEAK:
                    size     = gt_internal_row(&w, GT_FEATURE_PEAK_RADIUS, o);
                    strength = gt_internal_row(&w, GT_FEATURE_PEAK_HEIGHT, o);
                    break;
                case GT_FK_VOLCANO:
                    size     = gt_internal_row(&w, GT_FEATURE_VOLCANO_RADIUS,
                                               o);
                    strength = gt_internal_row(&w, GT_FEATURE_VOLCANO_HEIGHT,
                                               o);
                    break;
                case GT_FK_DUNES:
                    size     = gt_internal_row(&w, GT_FEATURE_DUNE_RADIUS, o);
                    strength = gt_internal_row(&w, GT_FEATURE_DUNE_HEIGHT, o);
                    break;
                case GT_FK_CRATER:
                    size     = gt_internal_row(&w, GT_FEATURE_CRATER_RADIUS, o);
                    strength = gt_internal_row(&w, GT_FEATURE_CRATER_DEPTH, o);
                    break;
                case GT_FK_LAKE:
                    size     = gt_internal_row(&w, GT_FEATURE_LAKE_RADIUS, o);
                    strength = gt_internal_row(&w, GT_FEATURE_LAKE_DEPTH, o);
                    prefer   = -1;
                    break;
                case GT_FK_POND:
                    size     = gt_internal_row(&w, GT_FEATURE_POND_RADIUS, o);
                    strength = gt_internal_row(&w, GT_FEATURE_POND_DEPTH, o);
                    prefer   = -1;
                    break;
                case GT_FK_MARSH:
                    size     = gt_internal_row(&w, GT_FEATURE_MARSH_RADIUS, o);
                    prefer   = -1;
                    break;
                case GT_FK_ISLAND:
                    size     = gt_internal_row(&w, GT_FEATURE_ISLAND_RADIUS,
                                               o);
                    break;
                case GT_FK_GLACIER:
                    size     = gt_internal_row(&w, GT_FEATURE_GLACIER_WIDTH,
                                               o);
                    length   = (int32_t)gt_internal_row(
                                   &w, GT_FEATURE_GLACIER_LENGTH, o);
                    prefer   = 1;
                    break;
                case GT_FK_RIVER:
                    size     = 0.5;
                    strength = gt_internal_row(&w, GT_FEATURE_RIVER_DEPTH, o);
                    length   = (int32_t)gt_internal_row(
                                   &w, GT_FEATURE_RIVER_LENGTH, o);
                    prefer   = 1;
                    break;
                default:
                    break;
            }

            // where: its cell, or a pick of its area's ground; a feature
            // that makes nothing there tries elsewhere
            for (int32_t attempt = 0;
                 (attempt < ((o->cell >= 0) ? 1 : 6)) && (status == GT_OK);
                 ++attempt)
            {
                int32_t center = o->cell;

                if (center < 0)
                {
                    const int island = (kind == GT_FK_ISLAND);

                    center = gt_internal_pick(
                                 &w,
                                 island ? sea + sea_first[o->area]
                                        : wild + first[o->area],
                                 island ? sea_count[o->area] : count[o->area],
                                 (kind <= GT_FK_CANYON || kind == GT_FK_RIVER ||
                                  kind == GT_FK_GLACIER) ? 1.0 : size,
                                 prefer, island);
                }

                if (center < 0)
                {
                    continue;
                }

                if (kind == GT_FK_RIVER)
                {
                    if (source_count < 256u)
                    {
                        sources[source_count++] = center;
                    }

                    break;
                }

                // the record begun is this order's
                w.key  = o->nth;
                status = gt_internal_begin(&w, kind, center,
                                           (kind <= GT_FK_CANYON ||
                                            kind == GT_FK_GLACIER)
                                               ? (double)length : size);

                if (status != GT_OK)
                {
                    break;
                }

                double level = (double)w.cells[center].height;

                switch (kind)
                {
                    case GT_FK_VALLEY:
                    case GT_FK_RIDGE:
                    case GT_FK_CANYON:
                    {
                        int32_t       end  = center;
                        const int32_t head = gt_internal_stamp_line(
                                                 &w, kind, center, size,
                                                 strength, length, &end);
                        struct gt_feature* f = (struct gt_feature*)gt_vec_at(
                                                   &_world->features,
                                                   (uint32_t)w.current);

                        f->end = end;

                        if ( (kind == GT_FK_CANYON) &&
                             (head >= 0) &&
                             (source_count < 256u) )
                        {
                            sources[source_count++] = head;
                        }

                        break;
                    }

                    case GT_FK_GLACIER:
                    {
                        const int32_t foot = gt_internal_glacier(
                                                 &w, center, size, length);

                        if ( melt &&
                             (foot >= 0) &&
                             (source_count < 256u) )
                        {
                            sources[source_count++] = foot;
                        }

                        break;
                    }

                    case GT_FK_LAKE:
                    case GT_FK_POND:
                        level = gt_internal_fill(&w, center, size, strength,
                                                 GT_CELL_WATER | GT_CELL_LAKE,
                                                 1);
                        break;

                    case GT_FK_MARSH:
                        gt_internal_marsh(&w, center, size, marsh_wet);
                        break;

                    case GT_FK_ISLAND:
                        gt_internal_island(&w, center, size);
                        break;

                    default:
                        gt_internal_stamp_disc(&w, kind, center, size, strength,
                                               gt_internal_row(
                                                   &w, GT_FEATURE_DUNE_SPACING,
                                                   o));
                        break;
                }

                if ( (kind == GT_FK_CRATER) &&
                     (crater_count < 128u) )
                {
                    craters[crater_count++] = w.current;
                }

                // a volcano's crater: lava, or a lake
                if (kind == GT_FK_VOLCANO)
                {
                    level = gt_internal_fill(&w, center, size * 0.2, 0.2,
                                             lava ? GT_CELL_LAVA
                                                  : (GT_CELL_WATER |
                                                     GT_CELL_LAKE), 0);
                }

                // nothing made: another place, or none
                if ( (w.count == 0u) &&
                     (o->cell < 0) )
                {
                    --_world->features.count;
                    --_world->feature_keys.count;
                    w.current = -1;
                    continue;
                }

                status = gt_internal_end(&w, level);
                break;
            }
        }

        // rivers, once every other water is in place
        if ( (kind == GT_FK_RIVER) &&
             (status == GT_OK) &&
             (source_count > 0u) )
        {
            struct gt_internal_drainage drain;

            memset(&drain, 0, sizeof(drain));
            status = gt_internal_drain(&w, meander, &drain);

            for (uint32_t k = 0u; (k < source_count) && (status == GT_OK);
                 ++k)
            {
                const int32_t s = sources[k];

                if ( (s < 0) ||
                     (w.cells[s].flags & (GT_CELL_WATER | GT_CELL_ICE |
                                          GT_CELL_LAVA)) ||
                     gt_internal_course(&w, s) )
                {
                    continue;
                }

                struct gt_internal_order o = { GT_FK_RIVER, w.cells[s].area,
                                               -1, 0 };

                status = gt_internal_begin(&w, GT_FK_RIVER, s,
                                           gt_internal_row(
                                               &w, GT_FEATURE_RIVER_LENGTH,
                                               &o));

                if (status != GT_OK)
                {
                    break;
                }

                const uint32_t laid = gt_internal_river(
                                          &w, &drain, s,
                                          (int32_t)gt_internal_row(
                                              &w, GT_FEATURE_RIVER_LENGTH,
                                              &o),
                                          gt_internal_row(
                                              &w, GT_FEATURE_RIVER_DEPTH, &o),
                                          falls, river_lakes);
                struct gt_feature* f = (struct gt_feature*)gt_vec_at(
                                           &_world->features,
                                           (uint32_t)w.current);

                f->size = (float)laid;

                if (w.count > 0u)
                {
                    f->end = w.list[w.count - 1u];
                }

                status = gt_internal_end(&w, (double)w.levels[s]);

                // a river that would not run is no river
                if ( (status == GT_OK) &&
                     (laid == 0u) )
                {
                    --_world->features.count;
                }
            }

            free(drain.filled);
            free(drain.down);
        }
    }

    gt_vec_free(&order);
    free(wild);
    free(first);
    free(w.near);
    free(w.mark);

    return (status == GT_OK)
               ? GT_OK
               : gt_internal_world_fail(_world, status,
                                        "out of memory shaping the wilds");
}


//==============================================================================
// 7.  NAMES
//==============================================================================

size_t
gt_world_feature_name(const struct gt_world* _world,
                      int32_t                _feature,
                      char*                  _out,
                      size_t                 _capacity)
{
    if ( (_world == NULL) ||
         (_out == NULL) ||
         (_capacity == 0u) )
    {
        return 0u;
    }

    _out[0] = '\0';

    if ( (_feature < 0) ||
         ((uint32_t)_feature >= _world->features.count) )
    {
        return 0u;
    }

    const struct gt_feature* f = (const struct gt_feature*)gt_vec_at(
                                     &_world->features, (uint32_t)_feature);
    char                     name[48];

    gt_internal_made_name(f->name, f->kind, 7, name, sizeof(name));

    static const char* const PATTERN[GT_FK_KINDS] =
    {
        "%s Valley", "%s Ridge", "%s Canyon", "%s Mesa", "%s Butte",
        "%s Plateau", "%s Hill", "Mount %s", "%s Volcano", "%s Dunes",
        "%s Crater", "Lake %s", "%s Pond", "%s Marsh", "%s Isle",
        "%s Glacier", "%s River"
    };
    const int made = snprintf(_out, _capacity,
                              ( (f->kind >= 0) && (f->kind < GT_FK_KINDS) )
                                  ? PATTERN[f->kind] : "%s", name);

    return (made < 0) ? 0u
         : ((size_t)made >= _capacity) ? _capacity - 1u : (size_t)made;
}
