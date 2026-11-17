/*******************************************************************************
* genterp [c]                                                             path.c
*
*   How linear a course is: layout.kind=trail, and every layout's footprint
* shapes.
*
*   THE TRAIL. A hand-drawn course map is a chain of hexes, each beside the
* next, climbing toward the summit. Here every place is laid in course order
* (its area's tier, its area, its rank) on a trail walked hex by hex: from
* the place before it, path.gap hexes of trail, then its own footprint,
* touching the trail's last hex. A place whose latest prerequisite is not
* the last place on the main way may go down a side path from that
* prerequisite instead: path.linearity is the share that go straight on, 1
* making one chain. Edges the trail does not follow get cross paths of their
* own (path.cross), routed round footprints and meeting other trails at
* junctions; shortcuts join near places into loops and spurs run to dead
* ends.
*   A walk steers by an ideal point that moves along its heading, so a trail
* heading between two hex directions zigzags the way a drawn one does; the
* heading turns by path.winding and is pulled back to its way by path.drift.
* Every hex keeps path.clearance hexes from any footprint or trail it does
* not join, and a trail never touches itself; a walk that runs into a wall
* backs up and tries the next hex, and a place that finds no room by
* walking is put in the nearest room there is and joined by a routed trail.
*
*   FOOTPRINTS. path.footprint shapes a site's own hexes in any layout: a
* cluster (the hexagon, spiral order), a coil (the hexagon wound as one
* chain), a trail, a line, or a branch, where each hex stands beside the one
* it needs among its siblings, so a site's own edges make forks and
* crossings.
*
*
* path:      /src/genterp/c/world/path.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.11.12
*                                                            revised: 2026.11.12
*******************************************************************************/

#include "./world_internal.h"  // the stages

// std
#include <stdlib.h>  // malloc, calloc, realloc, free
#include <string.h>  // memset, memcpy
// genterp
#include "../../../../inc/genterp/c/core/gt_math.h"  // gt_math_*
#include "../../../../inc/genterp/c/core/hex.h"      // gt_hex_*
#include "../../../../inc/genterp/c/core/random.h"   // gt_rng, gt_hash01


//==============================================================================
// 1.  SHARED
//==============================================================================

// an owner code for a trail's hexes in the occupancy map; a place's own
// hexes are its index
#define GT_INTERNAL_TRAIL_OWNER 0x100000
#define GT_INTERNAL_NOBODY      (-1)
#define GT_INTERNAL_HEX_STEP    GT_MATH_SQRT3

// the angle of each hex direction, in the x-z plane
static double
gt_internal_dir_angle(int32_t _d)
{
    static const double ANGLES[6] =
    {
        0.0, -GT_MATH_PI / 3.0, -2.0 * GT_MATH_PI / 3.0, GT_MATH_PI,
        2.0 * GT_MATH_PI / 3.0, GT_MATH_PI / 3.0
    };

    return ANGLES[((_d % 6) + 6) % 6];
}

// a - b, wrapped into (-pi, pi]
static double
gt_internal_angle_diff(double _a,
                       double _b)
{
    double d = _a - _b;

    while (d > GT_MATH_PI)
    {
        d -= GT_MATH_TAU;
    }

    while (d <= -GT_MATH_PI)
    {
        d += GT_MATH_TAU;
    }

    return d;
}

// the hex direction nearest an angle; one that lies between two (north
// does) takes the side _lean (+1 or -1) says, so callers can alternate
static int32_t
gt_internal_dir_of(double  _angle,
                   int32_t _lean)
{
    int32_t best = 0;
    double  near = 1e300;

    for (int32_t d = 0; d < 6; ++d)
    {
        const double e = gt_math_abs(gt_internal_angle_diff(
                                         _angle + (double)_lean * 1e-3,
                                         gt_internal_dir_angle(d)));

        if (e < near - 1e-9)
        {
            near = e;
            best = d;
        }
    }

    return best;
}

static void
gt_internal_center(int32_t _q,
                   int32_t _r,
                   double* _x,
                   double* _z)
{
    gt_hex_to_world(_q, _r, _x, _z);

    return;
}

// the way layout.direction points, as an angle
static double
gt_internal_main_heading(int32_t _direction)
{
    switch (_direction)
    {
        case 1:  return 0.0;                 // east
        case 2:  return GT_MATH_PI * 0.5;    // south
        case 3:  return GT_MATH_PI;          // west
        default: return -GT_MATH_PI * 0.5;   // north
    }
}

// a growable list of hexes
struct gt_internal_hexes
{
    int32_t* q;
    int32_t* r;
    uint32_t count;
    uint32_t capacity;
};

static int32_t
gt_internal_hexes_push(struct gt_internal_hexes* _h,
                       int32_t                   _q,
                       int32_t                   _r)
{
    if (_h->count == _h->capacity)
    {
        const uint32_t cap = (_h->capacity < 16u) ? 16u : _h->capacity * 2u;
        int32_t*       q   = (int32_t*)realloc(_h->q, sizeof(int32_t) * cap);

        if (q == NULL)
        {
            return GT_ERR_MEMORY;
        }

        _h->q = q;

        int32_t* r = (int32_t*)realloc(_h->r, sizeof(int32_t) * cap);

        if (r == NULL)
        {
            return GT_ERR_MEMORY;
        }

        _h->r        = r;
        _h->capacity = cap;
    }

    _h->q[_h->count] = _q;
    _h->r[_h->count] = _r;
    ++_h->count;

    return GT_OK;
}

static void
gt_internal_hexes_free(struct gt_internal_hexes* _h)
{
    free(_h->q);
    free(_h->r);
    memset(_h, 0, sizeof(*_h));

    return;
}

/*
gt_internal_snail
  A hexagon of cells as one chain: the center, then each ring in turn, each
entered at a cell beside the last ring's last, so every cell is beside the
next. A coil footprint's order.
*/
static uint32_t
gt_internal_snail(int32_t        _q,
                  int32_t        _r,
                  int32_t        _radius,
                  struct gt_hex* _out,
                  uint32_t       _capacity)
{
    uint32_t      n     = 0u;
    struct gt_hex last  = { _q, _r };
    struct gt_hex ring[6 * 64];

    if (_capacity == 0u)
    {
        return 0u;
    }

    _out[n++] = last;

    for (int32_t k = 1; (k <= _radius) && (k <= 64); ++k)
    {
        uint32_t m  = 0u;
        int32_t  cq = _q + GT_HEX_DIRECTIONS[4][0] * k;
        int32_t  cr = _r + GT_HEX_DIRECTIONS[4][1] * k;

        for (int32_t side = 0; side < 6; ++side)
        {
            for (int32_t step = 0; step < k; ++step)
            {
                ring[m].q = cq;
                ring[m].r = cr;
                ++m;
                cq += GT_HEX_DIRECTIONS[side][0];
                cr += GT_HEX_DIRECTIONS[side][1];
            }
        }

        uint32_t start = 0u;

        for (uint32_t i = 0u; i < m; ++i)
        {
            if (gt_hex_distance(ring[i].q, ring[i].r, last.q, last.r) == 1)
            {
                start = i;
                break;
            }
        }

        for (uint32_t i = 0u; (i < m) && (n < _capacity); ++i)
        {
            _out[n++] = ring[(start + i) % m];
        }

        last = _out[n - 1u];
    }

    return n;
}


//==============================================================================
// 2.  THE OCCUPANCY AND THE WALK
//==============================================================================

struct gt_internal_pathing
{
    struct gt_world*  world;
    struct gt_hex_map occ;        // hex -> owner, or -1
    struct gt_rng     rng;
    uint32_t          seed32;
    int32_t           clearance;
    double            drift;
    int32_t           min_q;      // the extent of what is laid
    int32_t           max_q;
    int32_t           min_r;
    int32_t           max_r;
    int32_t           any;
    struct gt_hex     disc[1801]; // scratch
};

static int32_t
gt_internal_owner(const struct gt_internal_pathing* _w,
                  int32_t                           _q,
                  int32_t                           _r)
{
    return gt_hex_map_get(&_w->occ, _q, _r);
}

static int32_t
gt_internal_mark(struct gt_internal_pathing* _w,
                 int32_t                     _q,
                 int32_t                     _r,
                 int32_t                     _owner)
{
    if (_owner >= 0)
    {
        if (!_w->any)
        {
            _w->min_q = _w->max_q = _q;
            _w->min_r = _w->max_r = _r;
            _w->any   = 1;
        }

        _w->min_q = (_q < _w->min_q) ? _q : _w->min_q;
        _w->max_q = (_q > _w->max_q) ? _q : _w->max_q;
        _w->min_r = (_r < _w->min_r) ? _r : _w->min_r;
        _w->max_r = (_r > _w->max_r) ? _r : _w->max_r;
    }

    return gt_hex_map_put(&_w->occ, _q, _r, _owner);
}

/*
gt_internal_free_for
  Whether a hex may become _owner's: it is empty, and no hex within the
clearance belongs to anyone but _owner and its two friends (the footprint a
trail leaves, the trail a footprint ends). _loose skips the clearance: a
trail's first hex, beside the footprint it leaves.
*/
static int
gt_internal_free_for(const struct gt_internal_pathing* _w,
                     int32_t                           _q,
                     int32_t                           _r,
                     int32_t                           _owner,
                     int32_t                           _friend_a,
                     int32_t                           _friend_b,
                     int                               _loose)
{
    if (gt_internal_owner(_w, _q, _r) >= 0)
    {
        return 0;
    }

    if (_loose ||
        (_w->clearance <= 0))
    {
        return 1;
    }

    struct gt_hex  near[127];
    const uint32_t n = gt_hex_spiral(_q, _r, _w->clearance, near, 127u);

    for (uint32_t i = 1u; (i < n) && (i < 127u); ++i)
    {
        const int32_t o = gt_internal_owner(_w, near[i].q, near[i].r);

        if ( (o >= 0)          &&
             (o != _owner)     &&
             (o != _friend_a)  &&
             (o != _friend_b) )
        {
            return 0;
        }
    }

    return 1;
}

// whether a hex touches any of _owner's hexes but (_pq, _pr): a trail may
// not touch itself
static int
gt_internal_touches_self(const struct gt_internal_pathing* _w,
                         int32_t                           _q,
                         int32_t                           _r,
                         int32_t                           _owner,
                         int32_t                           _pq,
                         int32_t                           _pr)
{
    for (int32_t d = 0; d < 6; ++d)
    {
        const int32_t q = _q + GT_HEX_DIRECTIONS[d][0];
        const int32_t r = _r + GT_HEX_DIRECTIONS[d][1];

        if ( ( (q != _pq) || (r != _pr) ) &&
             (gt_internal_owner(_w, q, r) == _owner) )
        {
            return 1;
        }
    }

    return 0;
}

struct gt_internal_frame
{
    int32_t pq;          // the hex it steps from
    int32_t pr;
    double  theta;       // the heading it steered by
    double  ix;          // the ideal point it aimed at
    double  iz;
    double  turn;
    int32_t cand[6];     // directions, best first
    int32_t count;
    int32_t next;
};

/*
gt_internal_walk
  Lays _n hexes from (_q0, _r0) -- not itself one -- each beside the last,
for _owner: steering by an ideal point that moves along the heading, which
turns by _winding and is pulled to _theta0 by the drift. A hex that is not
free, or touches the walk's own hexes, is passed over; a step with nowhere
to go backs up. Returns _n with every hex marked and written, or 0 with
none marked; _end gets the heading at the end.
*/
static uint32_t
gt_internal_walk(struct gt_internal_pathing* _w,
                 int32_t                     _q0,
                 int32_t                     _r0,
                 double                      _theta,
                 double                      _theta0,
                 double                      _winding,
                 double                      _drift,
                 uint32_t                    _n,
                 int32_t                     _owner,
                 int32_t                     _friend_a,
                 int32_t                     _friend_b,
                 int32_t*                    _out_q,
                 int32_t*                    _out_r,
                 double*                     _end)
{
    if (_n == 0u)
    {
        if (_end != NULL)
        {
            *_end = _theta;
        }

        return 0u;
    }

    struct gt_internal_frame* f = (struct gt_internal_frame*)malloc(
                                      sizeof(struct gt_internal_frame) * _n);

    if (f == NULL)
    {
        return 0u;
    }

    const uint32_t budget = 60u + 14u * _n;
    uint32_t       spent  = 0u;
    uint32_t       depth  = 0u;
    int32_t        pq     = _q0;
    int32_t        pr     = _r0;
    double         theta  = _theta;
    double         turn   = 0.0;
    double         ix     = 0.0;
    double         iz     = 0.0;
    int32_t        fresh  = 1;

    gt_internal_center(_q0, _r0, &ix, &iz);

    while ( (depth < _n) &&
            (spent < budget) )
    {
        struct gt_internal_frame* fr = &f[depth];

        if (fresh)
        {
            // steer: a smoothed turn, and the drift back to the way
            const double kick = (gt_rng_real(&_w->rng) - 0.5) * 2.0;

            turn  = turn * 0.55 + kick * _winding * 0.62;
            theta = theta + turn +
                    gt_internal_angle_diff(_theta0, theta) * _drift * 0.32;

            fr->pq    = pq;
            fr->pr    = pr;
            fr->theta = theta;
            fr->turn  = turn;
            fr->ix    = ix + gt_math_cos(theta) * GT_INTERNAL_HEX_STEP;
            fr->iz    = iz + gt_math_sin(theta) * GT_INTERNAL_HEX_STEP;
            fr->count = 0;
            fr->next  = 0;

            double score[6];

            for (int32_t d = 0; d < 6; ++d)
            {
                if (gt_math_abs(gt_internal_angle_diff(
                                    gt_internal_dir_angle(d), theta)) >
                    GT_MATH_PI * 0.6)
                {
                    continue;
                }

                double cx = 0.0;
                double cz = 0.0;

                gt_internal_center(pq + GT_HEX_DIRECTIONS[d][0],
                                   pr + GT_HEX_DIRECTIONS[d][1], &cx, &cz);

                const double dx = cx - fr->ix;
                const double dz = cz - fr->iz;
                const double s  = gt_math_sqrt(dx * dx + dz * dz) +
                                  gt_rng_real(&_w->rng) * 0.3 * _winding;
                int32_t      at = fr->count;

                // insertion: best first
                while ( (at > 0) &&
                        (score[at - 1] > s) )
                {
                    score[at]    = score[at - 1];
                    fr->cand[at] = fr->cand[at - 1];
                    --at;
                }

                score[at]    = s;
                fr->cand[at] = d;
                ++fr->count;
            }

            fresh = 0;
        }

        ++spent;

        int took = 0;

        while (fr->next < fr->count)
        {
            const int32_t d = fr->cand[fr->next++];
            const int32_t q = fr->pq + GT_HEX_DIRECTIONS[d][0];
            const int32_t r = fr->pr + GT_HEX_DIRECTIONS[d][1];

            if ( !gt_internal_free_for(_w, q, r, _owner, _friend_a, _friend_b,
                                       depth == 0u) ||
                 gt_internal_touches_self(_w, q, r, _owner, fr->pq, fr->pr) )
            {
                continue;
            }

            if (gt_internal_mark(_w, q, r, _owner) != GT_OK)
            {
                break;
            }

            _out_q[depth] = q;
            _out_r[depth] = r;

            double cx = 0.0;
            double cz = 0.0;

            gt_internal_center(q, r, &cx, &cz);
            ix    = (fr->ix + cx) * 0.5;
            iz    = (fr->iz + cz) * 0.5;
            pq    = q;
            pr    = r;
            theta = fr->theta;
            turn  = fr->turn;
            ++depth;
            fresh = 1;
            took  = 1;
            break;
        }

        if (took)
        {
            continue;
        }

        // nowhere to go: back up a step
        if (depth == 0u)
        {
            break;
        }

        --depth;
        gt_internal_mark(_w, _out_q[depth], _out_r[depth],
                         GT_INTERNAL_NOBODY);

        // resume the frame that laid it, at its next choice
        pq    = f[depth].pq;
        pr    = f[depth].pr;
        theta = f[depth].theta;
        turn  = f[depth].turn;
        gt_internal_center(pq, pr, &ix, &iz);
        fresh = 0;
    }

    if (depth < _n)
    {
        for (uint32_t i = 0u; i < depth; ++i)
        {
            gt_internal_mark(_w, _out_q[i], _out_r[i], GT_INTERNAL_NOBODY);
        }

        free(f);

        return 0u;
    }

    if (_end != NULL)
    {
        *_end = theta;
    }

    free(f);

    return _n;
}


//==============================================================================
// 3.  FOOTPRINTS
//==============================================================================

// the footprint a place takes: a gate is always a hexagon
int32_t
gt_internal_footprint_of(const struct gt_world* _world,
                         int32_t                _place)
{
    const struct gt_place* p = (const struct gt_place*)gt_vec_at(
                                   &_world->places, (uint32_t)_place);
    int32_t                chain[GT_INTERNAL_CHAIN];

    if (p->gate)
    {
        return GT_FOOTPRINT_CLUSTER;
    }

    const uint32_t n = gt_internal_place_chain(_world, _place, chain);

    return (int32_t)gt_djin_int(gt_world_djin(_world, GT_DJIN_PATH),
                                GT_PATH_FOOTPRINT, chain, n);
}

int
gt_internal_is_disc(int32_t _footprint)
{
    return (_footprint == GT_FOOTPRINT_CLUSTER) ||
           (_footprint == GT_FOOTPRINT_COIL);
}

// a site's children, by slot, and each one's latest earlier prerequisite
// among them (or the one before it): the tree a branch footprint grows
static uint32_t
gt_internal_children(const struct gt_world* _world,
                     int32_t                _place,
                     int32_t*               _vertex,
                     int32_t*               _parent,
                     int32_t*               _extra,
                     int32_t*               _named,
                     uint32_t               _capacity)
{
    const struct gt_graph* g  = &_world->graph;
    const struct gt_place* pl = (const struct gt_place*)gt_vec_at(
                                    &_world->places, (uint32_t)_place);
    const struct gt_vertex* site = gt_graph_vertex(g, pl->vertex);
    uint32_t               n     = 0u;

    for (int32_t c = site->first_child; (c >= 0) && (n < _capacity);
         c = gt_graph_vertex(g, c)->next_sibling)
    {
        if (gt_graph_vertex(g, c)->slot >= 0)
        {
            _vertex[n] = c;
            _parent[n] = (n > 0u) ? (int32_t)n - 1 : -1;
            _extra[n]  = -1;
            _named[n]  = 0;
            ++n;
        }
    }

    // edges among them: the latest earlier prerequisite is the parent; one
    // more is kept, for a crossing
    for (uint32_t e = 0u; e < gt_graph_edge_count(g); ++e)
    {
        const struct gt_edge* edge = gt_graph_edge(g, (int32_t)e);
        int32_t               a    = -1;
        int32_t               b    = -1;

        for (uint32_t k = 0u; k < n; ++k)
        {
            a = (_vertex[k] == edge->from) ? (int32_t)k : a;
            b = (_vertex[k] == edge->to) ? (int32_t)k : b;
        }

        if ( (a < 0) ||
             (b < 0) ||
             (a >= b) )
        {
            continue;
        }

        // the latest prerequisite is the parent; the one before, the extra
        if (!_named[b])
        {
            _parent[b] = a;
            _named[b]  = 1;
        }
        else if (a > _parent[b])
        {
            _extra[b]  = _parent[b];
            _parent[b] = a;
        }
        else if (a > _extra[b])
        {
            _extra[b] = a;
        }
    }

    return n;
}

/*
gt_internal_grow_shape
  A chain footprint of _n hexes laid from (_q0, _r0) -- its first slot --
heading _theta and keeping to _way, for _owner: a trail or a line walks; a
branch puts each
child beside its parent child, straight on from it the first time and to a
side after, beside its extra prerequisite too when a hex allows. Returns _n
with every hex marked, or 0 with none.
*/
static uint32_t
gt_internal_grow_shape(struct gt_internal_pathing* _w,
                       int32_t                     _place,
                       int32_t                     _footprint,
                       int32_t                     _q0,
                       int32_t                     _r0,
                       double                      _theta,
                       double                      _way,
                       double                      _winding,
                       uint32_t                    _n,
                       int32_t                     _owner,
                       int32_t                     _friend_a,
                       int32_t                     _friend_b,
                       int32_t*                    _q,
                       int32_t*                    _r,
                       double*                     _end)
{
    if ( (_n == 0u) ||
         !gt_internal_free_for(_w, _q0, _r0, _owner, _friend_a, _friend_b,
                               0) )
    {
        return 0u;
    }

    if (gt_internal_mark(_w, _q0, _r0, _owner) != GT_OK)
    {
        return 0u;
    }

    _q[0] = _q0;
    _r[0] = _r0;

    if (_n == 1u)
    {
        *_end = _theta;

        return 1u;
    }

    if (_footprint != GT_FOOTPRINT_BRANCH)
    {
        const int     line = (_footprint == GT_FOOTPRINT_LINE);
        const uint32_t got = gt_internal_walk(
                                 _w, _q0, _r0, _theta, line ? _theta : _way,
                                 line ? 0.0 : gt_math_max(_winding, 0.35),
                                 line ? 1.0 : _w->drift, _n - 1u, _owner,
                                 _friend_a, _friend_b, _q + 1, _r + 1, _end);

        if (got != _n - 1u)
        {
            gt_internal_mark(_w, _q0, _r0, GT_INTERNAL_NOBODY);

            return 0u;
        }

        return _n;
    }

    // a branch: each child beside its parent child
    int32_t* vertex  = (int32_t*)malloc(sizeof(int32_t) * _n * 5u);

    if (vertex == NULL)
    {
        gt_internal_mark(_w, _q0, _r0, GT_INTERNAL_NOBODY);

        return 0u;
    }

    int32_t* parent  = vertex + _n;
    int32_t* extra   = parent + _n;
    int32_t* forks   = extra + _n;
    int32_t* named   = forks + _n;
    double*  heading = (double*)malloc(sizeof(double) * _n);

    if (heading == NULL)
    {
        free(vertex);
        gt_internal_mark(_w, _q0, _r0, GT_INTERNAL_NOBODY);

        return 0u;
    }

    const uint32_t known = gt_internal_children(_w->world, _place, vertex,
                                                parent, extra, named, _n);

    for (uint32_t k = known; k < _n; ++k)
    {
        parent[k] = (int32_t)k - 1;
        extra[k]  = -1;
    }

    memset(forks, 0, sizeof(int32_t) * _n);
    heading[0] = _theta;

    // where each child would stand were hexes not in the way: a child aims
    // a step on from its parent's
    double* ideal = (double*)malloc(sizeof(double) * 2u * _n);

    if (ideal == NULL)
    {
        free(vertex);
        free(heading);
        gt_internal_mark(_w, _q0, _r0, GT_INTERNAL_NOBODY);

        return 0u;
    }

    gt_internal_center(_q0, _r0, &ideal[0], &ideal[1]);

    uint32_t laid = 1u;

    for (uint32_t k = 1u; k < _n; ++k)
    {
        const int32_t par = (parent[k] >= 0) ? parent[k] : (int32_t)k - 1;
        double        want = heading[par];

        if (forks[par] > 0)
        {
            // a fork: off to a side, alternating
            const double side = ((forks[par] & 1) ? 1.0 : -1.0) *
                                ((forks[par] > 2) ? 2.0 : 1.0);

            want = heading[par] + side * GT_MATH_PI / 3.0;
        }

        ++forks[par];

        const double tx = ideal[2 * par] +
                          gt_math_cos(want) * GT_INTERNAL_HEX_STEP;
        const double tz = ideal[2 * par + 1] +
                          gt_math_sin(want) * GT_INTERNAL_HEX_STEP;
        int32_t      best   = -1;
        double       best_s = 1e300;

        for (int32_t d = 0; d < 6; ++d)
        {
            const int32_t q = _q[par] + GT_HEX_DIRECTIONS[d][0];
            const int32_t r = _r[par] + GT_HEX_DIRECTIONS[d][1];

            if (!gt_internal_free_for(_w, q, r, _owner, _friend_a, _friend_b,
                                      0))
            {
                continue;
            }

            double cx = 0.0;
            double cz = 0.0;

            gt_internal_center(q, r, &cx, &cz);

            // how far from where it aims, in steps
            double s = gt_math_sqrt((cx - tx) * (cx - tx) +
                                    (cz - tz) * (cz - tz)) /
                       GT_INTERNAL_HEX_STEP;

            // beside its other prerequisite: a crossing
            if ( (extra[k] >= 0) &&
                 ((uint32_t)extra[k] < k) &&
                 (gt_hex_distance(q, r, _q[extra[k]], _r[extra[k]]) == 1) )
            {
                s -= 1.2;
            }

            s += gt_rng_real(&_w->rng) * 0.05;

            if (s < best_s)
            {
                best_s = s;
                best   = d;
            }
        }

        int32_t bq = 0;
        int32_t br = 0;

        if (best >= 0)
        {
            bq         = _q[par] + GT_HEX_DIRECTIONS[best][0];
            br         = _r[par] + GT_HEX_DIRECTIONS[best][1];
            heading[k] = want;
        }
        else
        {
            // hemmed in: the nearest free hex beside any child laid
            int found = 0;

            for (int32_t radius = 1; (radius <= 8) && !found; ++radius)
            {
                const uint32_t m = gt_hex_spiral(_q[par], _r[par], radius,
                                                 _w->disc, 1801u);

                for (uint32_t i = 1u; (i < m) && !found; ++i)
                {
                    const int32_t q = _w->disc[i].q;
                    const int32_t r = _w->disc[i].r;

                    if (!gt_internal_free_for(_w, q, r, _owner, _friend_a,
                                              _friend_b, 0))
                    {
                        continue;
                    }

                    for (uint32_t j = 0u; (j < k) && !found; ++j)
                    {
                        if (gt_hex_distance(q, r, _q[j], _r[j]) == 1)
                        {
                            bq    = q;
                            br    = r;
                            found = 1;
                        }
                    }
                }
            }

            if (!found)
            {
                break;
            }

            heading[k] = heading[par];
        }

        if (gt_internal_mark(_w, bq, br, _owner) != GT_OK)
        {
            break;
        }

        _q[k] = bq;
        _r[k] = br;

        // its ideal: half way between where it aimed and where it stands
        {
            double cx = 0.0;
            double cz = 0.0;

            gt_internal_center(bq, br, &cx, &cz);
            ideal[2 * k]     = (tx + cx) * 0.5;
            ideal[2 * k + 1] = (tz + cz) * 0.5;
        }

        ++laid;
    }

    free(ideal);

    if (laid < _n)
    {
        for (uint32_t i = 0u; i < laid; ++i)
        {
            gt_internal_mark(_w, _q[i], _r[i], GT_INTERNAL_NOBODY);
        }

        free(vertex);
        free(heading);

        return 0u;
    }

    *_end = heading[_n - 1u];
    free(vertex);
    free(heading);

    return _n;
}

// a chain's center: the slot nearest the middle of its hexes
static uint32_t
gt_internal_center_slot(const int32_t* _q,
                        const int32_t* _r,
                        uint32_t       _n)
{
    double mx = 0.0;
    double mz = 0.0;

    for (uint32_t i = 0u; i < _n; ++i)
    {
        double x = 0.0;
        double z = 0.0;

        gt_internal_center(_q[i], _r[i], &x, &z);
        mx += x;
        mz += z;
    }

    mx /= (double)((_n > 0u) ? _n : 1u);
    mz /= (double)((_n > 0u) ? _n : 1u);

    uint32_t best = 0u;
    double   near = 1e300;

    for (uint32_t i = 0u; i < _n; ++i)
    {
        double x = 0.0;
        double z = 0.0;

        gt_internal_center(_q[i], _r[i], &x, &z);

        const double d = (x - mx) * (x - mx) + (z - mz) * (z - mz);

        if (d < near - 1e-9)
        {
            near = d;
            best = i;
        }
    }

    return best;
}

static int32_t
gt_internal_pathing_init(struct gt_internal_pathing* _w,
                         struct gt_world*            _world,
                         uint64_t                    _seed)
{
    memset(_w, 0, sizeof(*_w));
    _w->world  = _world;
    _w->seed32 = (uint32_t)(_seed >> 32);
    gt_rng_seed(&_w->rng, _seed);

    return gt_hex_map_init(&_w->occ, 1024u);
}

uint32_t
gt_internal_footprint_shape(const struct gt_world* _world,
                            int32_t                _place,
                            int32_t                _count,
                            double                 _heading,
                            uint64_t               _seed,
                            int32_t*               _q,
                            int32_t*               _r,
                            int32_t*               _radius)
{
    const struct gt_djin*      P  = gt_world_djin(_world, GT_DJIN_PATH);
    const int32_t              fp = gt_internal_footprint_of(_world, _place);
    struct gt_internal_pathing w;
    int32_t                    chain[GT_INTERNAL_CHAIN];
    const uint32_t             nc = gt_internal_place_chain(_world, _place,
                                                            chain);
    const uint32_t             n  = (_count > 0) ? (uint32_t)_count : 1u;
    double                     end = _heading;

    *_radius = 0;

    if ( gt_internal_is_disc(fp) ||
         (gt_internal_pathing_init(&w, (struct gt_world*)_world,
                                   _seed ^ (uint64_t)(_place + 1) *
                                           0x9e3779b97f4a7c15ull) != GT_OK) )
    {
        return 0u;
    }

    w.clearance = 0;
    w.drift     = gt_djin_real(P, GT_PATH_DRIFT, NULL, 0u);

    // a free plane: it cannot fail but in memory
    uint32_t got = gt_internal_grow_shape(
                       &w, _place, fp, 0, 0, _heading, _heading,
                       gt_djin_real(P, GT_PATH_WINDING, chain, nc), n, 0,
                       GT_INTERNAL_NOBODY, GT_INTERNAL_NOBODY, _q, _r, &end);

    gt_hex_map_free(&w.occ);

    if (got == 0u)
    {
        // a straight line is always possible
        for (uint32_t i = 0u; i < n; ++i)
        {
            _q[i] = (int32_t)i;
            _r[i] = 0;
        }

        got = n;
    }

    // about its center slot
    const uint32_t c  = gt_internal_center_slot(_q, _r, got);
    const int32_t  cq = _q[c];
    const int32_t  cr = _r[c];

    for (uint32_t i = 0u; i < got; ++i)
    {
        _q[i] -= cq;
        _r[i] -= cr;

        const int32_t d = gt_hex_distance(0, 0, _q[i], _r[i]);

        *_radius = (d > *_radius) ? d : *_radius;
    }

    return got;
}


//==============================================================================
// 4.  THE TRAIL LAYOUT
//==============================================================================

struct gt_internal_laid
{
    int32_t  footprint;  // enum gt_footprint
    int32_t  disc;       // 1 for a hexagon
    int32_t  radius;     // a hexagon's
    int32_t  count;      // a chain's hexes
    int32_t  first;      // into slot_hexes
    int32_t  placed;
    int32_t  continued;  // 1 once the way has gone straight on from it
    int32_t  sides;      // side paths that have left it
    int32_t  side;       // 1 when it is on a side path
    double   heading;    // the way it was going when it ended
    double   way;        // the way its path keeps to
};

// a trail record, its hexes pushed; GT_OK or GT_ERR_MEMORY
static int32_t
gt_internal_add_trail(struct gt_world* _world,
                      int32_t          _from,
                      int32_t          _to,
                      int32_t          _edge,
                      int32_t          _kind,
                      const int32_t*   _q,
                      const int32_t*   _r,
                      uint32_t         _n,
                      int32_t          _from_q,
                      int32_t          _from_r,
                      int32_t          _to_q,
                      int32_t          _to_r)
{
    struct gt_trail* t = (struct gt_trail*)gt_vec_push(&_world->trails);

    if (t == NULL)
    {
        return GT_ERR_MEMORY;
    }

    t->from      = _from;
    t->to        = _to;
    t->edge      = _edge;
    t->kind      = _kind;
    t->first_hex = (int32_t)_world->trail_hexes.count;
    t->hex_count = (int32_t)_n;
    t->from_q    = _from_q;
    t->from_r    = _from_r;
    t->to_q      = _to_q;
    t->to_r      = _to_r;

    for (uint32_t i = 0u; i < _n; ++i)
    {
        int32_t* h = (int32_t*)gt_vec_push(&_world->trail_hexes);

        if (h == NULL)
        {
            return GT_ERR_MEMORY;
        }

        h[0] = _q[i];
        h[1] = _r[i];
    }

    return GT_OK;
}

// a place's slot hexes pushed, and its record set
static int32_t
gt_internal_add_slots(struct gt_world* _world,
                      int32_t          _place,
                      const int32_t*   _q,
                      const int32_t*   _r,
                      uint32_t         _n,
                      uint32_t         _center,
                      int32_t          _radius)
{
    struct gt_place* p = (struct gt_place*)gt_vec_at(&_world->places,
                                                     (uint32_t)_place);

    p->first_slot = (int32_t)_world->slot_hexes.count;
    p->slot_count = (int32_t)_n;
    p->q          = _q[_center];
    p->r          = _r[_center];
    p->radius     = _radius;

    double x = 0.0;
    double z = 0.0;

    gt_hex_to_world(p->q, p->r, &x, &z);
    p->x = (float)x;
    p->z = (float)z;

    for (uint32_t i = 0u; i < _n; ++i)
    {
        int32_t* h = (int32_t*)gt_vec_push(&_world->slot_hexes);

        if (h == NULL)
        {
            return GT_ERR_MEMORY;
        }

        h[0] = _q[i];
        h[1] = _r[i];
    }

    return GT_OK;
}

// a hexagon's cells in its footprint's slot order
uint32_t
gt_internal_disc_cells(int32_t        _footprint,
                       int32_t        _q,
                       int32_t        _r,
                       int32_t        _radius,
                       struct gt_hex* _out)
{
    const uint32_t count = gt_hex_cluster_size(_radius);
    const uint32_t cap   = (count < 1801u) ? count : 1801u;

    if (_footprint == GT_FOOTPRINT_COIL)
    {
        return gt_internal_snail(_q, _r, _radius, _out, cap);
    }

    gt_hex_spiral(_q, _r, _radius, _out, cap);

    return cap;
}

/*
gt_internal_place_footprint
  Lays a place's footprint so it touches (_q0, _r0) going _theta: a
hexagon centered _radius beyond the hex past it, the nearest of three
headings that fits; a chain grown from that hex. On success its hexes are
marked and written to _q/_r (slot order), and _center is its center slot.
*/
static uint32_t
gt_internal_place_footprint(struct gt_internal_pathing* _w,
                            int32_t                     _place,
                            const struct gt_internal_laid* _l,
                            int32_t                     _q0,
                            int32_t                     _r0,
                            double                      _theta,
                            double                      _way,
                            double                      _winding,
                            int32_t                     _friend_a,
                            int32_t                     _friend_b,
                            int32_t*                    _q,
                            int32_t*                    _r,
                            uint32_t*                   _center,
                            double*                     _end)
{
    const int32_t d0 = gt_internal_dir_of(_theta, (_place & 1) ? 1 : -1);

    for (int32_t k = 0; k < 3; ++k)
    {
        const int32_t d  = d0 + ((k == 0) ? 0 : (k == 1) ? 1 : -1);
        const int32_t eq = _q0 + GT_HEX_DIRECTIONS[(d + 6) % 6][0];
        const int32_t er = _r0 + GT_HEX_DIRECTIONS[(d + 6) % 6][1];

        if (_l->disc)
        {
            const int32_t  cq = eq + GT_HEX_DIRECTIONS[(d + 6) % 6][0] *
                                     _l->radius;
            const int32_t  cr = er + GT_HEX_DIRECTIONS[(d + 6) % 6][1] *
                                     _l->radius;
            const uint32_t n  = gt_internal_disc_cells(_l->footprint, cq, cr,
                                                       _l->radius, _w->disc);
            int            ok = 1;

            for (uint32_t i = 0u; (i < n) && ok; ++i)
            {
                ok = gt_internal_free_for(_w, _w->disc[i].q, _w->disc[i].r,
                                          _place, _friend_a, _friend_b, 0);
            }

            if (!ok)
            {
                continue;
            }

            for (uint32_t i = 0u; i < n; ++i)
            {
                gt_internal_mark(_w, _w->disc[i].q, _w->disc[i].r, _place);
                _q[i] = _w->disc[i].q;
                _r[i] = _w->disc[i].r;
            }

            *_center = 0u;   // a hexagon's center is its first slot
            *_end    = _theta;

            return n;
        }

        const uint32_t got = gt_internal_grow_shape(
                                 _w, _place, _l->footprint, eq, er, _theta,
                                 _way, _winding, (uint32_t)_l->count, _place,
                                 _friend_a, _friend_b, _q, _r, _end);

        if (got > 0u)
        {
            *_center = gt_internal_center_slot(_q, _r, got);

            return got;
        }
    }

    return 0u;
}

// a place's hex nearest a heading from its center: where a way leaves it
static void
gt_internal_exit(const struct gt_world*         _world,
                 int32_t                        _place,
                 const struct gt_internal_laid* _l,
                 double                         _theta,
                 int                            _straight,
                 int32_t*                       _q,
                 int32_t*                       _r)
{
    const struct gt_place* p     = (const struct gt_place*)gt_vec_at(
                                       &_world->places, (uint32_t)_place);
    const int32_t*         hexes = (const int32_t*)_world->slot_hexes.data;

    if (_l->disc)
    {
        const int32_t d = gt_internal_dir_of(_theta, (_place & 1) ? -1 : 1);

        *_q = p->q + GT_HEX_DIRECTIONS[d][0] * _l->radius;
        *_r = p->r + GT_HEX_DIRECTIONS[d][1] * _l->radius;

        return;
    }

    // a trail or a line goes on from its last hex
    if ( _straight &&
         (_l->footprint != GT_FOOTPRINT_BRANCH) )
    {
        *_q = hexes[2 * (p->first_slot + p->slot_count - 1)];
        *_r = hexes[2 * (p->first_slot + p->slot_count - 1) + 1];

        return;
    }

    double cx = 0.0;
    double cz = 0.0;

    gt_internal_center(p->q, p->r, &cx, &cz);

    double  best  = -1e300;
    int32_t count = p->slot_count;

    *_q = p->q;
    *_r = p->r;

    for (int32_t i = 0; i < count; ++i)
    {
        const int32_t q = hexes[2 * (p->first_slot + i)];
        const int32_t r = hexes[2 * (p->first_slot + i) + 1];
        double        x = 0.0;
        double        z = 0.0;

        gt_internal_center(q, r, &x, &z);

        const double s = (x - cx) * gt_math_cos(_theta) +
                         (z - cz) * gt_math_sin(_theta) -
                         0.05 * gt_math_abs((double)i -
                                            (double)(count - 1) * 0.5);

        if (s > best)
        {
            best = s;
            *_q  = q;
            *_r  = r;
        }
    }

    return;
}

/*
gt_internal_route
  A trail from one footprint to another over the free plane, by A*: a
footprint not its own is a wall, ground near one costs more, and another
trail's hexes cost _cross_cost of the usual when it is under 1 (trails share
their way and part at junctions) or that much more (they keep around).
Writes the
hexes between the two footprints and the footprints' hexes it leaves and
reaches; returns how many, or -1 for no way.
*/
struct gt_internal_node
{
    int32_t q;
    int32_t r;
    int32_t came;
    int32_t closed;
    double  g;
};

static int32_t
gt_internal_route(struct gt_internal_pathing* _w,
                  int32_t                     _from,
                  int32_t                     _to,
                  int32_t                     _owner,
                  double                      _cross_cost,
                  int                         _through,
                  struct gt_internal_hexes*   _out,
                  int32_t*                    _from_q,
                  int32_t*                    _from_r,
                  int32_t*                    _to_q,
                  int32_t*                    _to_r)
{
    const struct gt_place* a      = (const struct gt_place*)gt_vec_at(
                                        &_w->world->places, (uint32_t)_from);
    const struct gt_place* b      = (const struct gt_place*)gt_vec_at(
                                        &_w->world->places, (uint32_t)_to);
    const int32_t*         hexes  = (const int32_t*)_w->world->slot_hexes.data;
    const int32_t          margin = 18;
    const int32_t          lo_q   = _w->min_q - margin;
    const int32_t          hi_q   = _w->max_q + margin;
    const int32_t          lo_r   = _w->min_r - margin;
    const int32_t          hi_r   = _w->max_r + margin;
    struct gt_hex_map      index;
    struct gt_internal_node* nodes = NULL;
    uint32_t               count  = 0u;
    uint32_t               cap    = 0u;
    int32_t*               heap   = NULL;
    double*                key    = NULL;
    uint32_t               hn     = 0u;
    uint32_t               hcap   = 0u;
    int32_t                goal   = -1;

    _out->count = 0u;

    if (gt_hex_map_init(&index, 1024u) != GT_OK)
    {
        return -1;
    }

    // a node for a hex, made when first seen
#define GT_INTERNAL_NODE_OF(qq, rr, made)                                      \
    do {                                                                       \
        made = gt_hex_map_get(&index, (qq), (rr));                             \
        if (made < 0) {                                                        \
            if (count == cap) {                                                \
                const uint32_t nc = (cap < 256u) ? 256u : cap * 2u;            \
                struct gt_internal_node* nn = (struct gt_internal_node*)       \
                    realloc(nodes, sizeof(struct gt_internal_node) * nc);      \
                if (nn == NULL) { made = -1; break; }                          \
                nodes = nn; cap = nc;                                          \
            }                                                                  \
            nodes[count].q = (qq); nodes[count].r = (rr);                      \
            nodes[count].came = -1; nodes[count].closed = 0;                   \
            nodes[count].g = 1e300;                                            \
            if (gt_hex_map_put(&index, (qq), (rr), (int32_t)count) != GT_OK) { \
                made = -1; break; }                                            \
            made = (int32_t)count++;                                           \
        }                                                                      \
    } while (0)

#define GT_INTERNAL_HEAP_PUSH(node, k)                                         \
    do {                                                                       \
        if (hn == hcap) {                                                      \
            const uint32_t nc = (hcap < 256u) ? 256u : hcap * 2u;              \
            int32_t* nh = (int32_t*)realloc(heap, sizeof(int32_t) * nc);       \
            double*  nk = (double*)realloc(key, sizeof(double) * nc);          \
            if (nh != NULL) heap = nh;                                         \
            if (nk != NULL) key = nk;                                          \
            if ((nh == NULL) || (nk == NULL)) break;                           \
            hcap = nc;                                                         \
        }                                                                      \
        uint32_t i_ = hn++;                                                    \
        heap[i_] = (node); key[i_] = (k);                                      \
        while (i_ > 0u) {                                                      \
            const uint32_t p_ = (i_ - 1u) / 2u;                                \
            if (key[p_] <= key[i_]) break;                                     \
            const int32_t tn = heap[p_]; const double tk = key[p_];            \
            heap[p_] = heap[i_]; key[p_] = key[i_];                            \
            heap[i_] = tn; key[i_] = tk; i_ = p_;                              \
        }                                                                      \
    } while (0)

    // every hex of the footprint it leaves is a start
    for (int32_t i = 0; i < a->slot_count; ++i)
    {
        int32_t n = -1;

        GT_INTERNAL_NODE_OF(hexes[2 * (a->first_slot + i)],
                            hexes[2 * (a->first_slot + i) + 1], n);

        if (n < 0)
        {
            break;
        }

        nodes[n].g = 0.0;
        GT_INTERNAL_HEAP_PUSH(n, (double)gt_hex_distance(nodes[n].q,
                                                         nodes[n].r, b->q,
                                                         b->r));
    }

    uint32_t expanded = 0u;

    while ( (hn > 0u) &&
            (expanded < 400000u) )
    {
        // pop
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

            const int32_t tn = heap[m];
            const double  tk = key[m];

            heap[m] = heap[i];
            key[m]  = key[i];
            heap[i] = tn;
            key[i]  = tk;
            i       = m;
        }

        if (nodes[cur].closed)
        {
            continue;
        }

        nodes[cur].closed = 1;
        ++expanded;

        if (gt_internal_owner(_w, nodes[cur].q, nodes[cur].r) == _to)
        {
            goal = cur;
            break;
        }

        for (int32_t d = 0; d < 6; ++d)
        {
            const int32_t q = nodes[cur].q + GT_HEX_DIRECTIONS[d][0];
            const int32_t r = nodes[cur].r + GT_HEX_DIRECTIONS[d][1];

            if ( (q < lo_q) || (q > hi_q) || (r < lo_r) || (r > hi_r) )
            {
                continue;
            }

            const int32_t o    = gt_internal_owner(_w, q, r);
            double        cost = 1.0 + 0.35 * gt_hash01(q, r, _w->seed32);

            if (o == _from)
            {
                continue;
            }

            // another footprint: a wall, or the way through the places
            // between
            if ( (o >= 0) &&
                 (o < GT_INTERNAL_TRAIL_OWNER) &&
                 (o != _to) )
            {
                if (!_through)
                {
                    continue;
                }

                cost *= 0.5;
            }

            // another trail: shared cheaply, as roads share, or kept clear of
            if (o >= GT_INTERNAL_TRAIL_OWNER)
            {
                cost = (_cross_cost < 1.0) ? cost * _cross_cost
                                           : cost + _cross_cost;
            }
            else if ( (o < 0) &&
                      !gt_internal_free_for(_w, q, r, _owner, _from, _to,
                                            0) )
            {
                cost += 2.5;  // close by something it does not join
            }

            int32_t n = -1;

            GT_INTERNAL_NODE_OF(q, r, n);

            if ( (n < 0) ||
                 nodes[n].closed )
            {
                continue;
            }

            const double g = nodes[cur].g + cost;

            if (g < nodes[n].g)
            {
                nodes[n].g    = g;
                nodes[n].came = cur;
                GT_INTERNAL_HEAP_PUSH(n, g + (double)gt_hex_distance(q, r,
                                                                     b->q,
                                                                     b->r));
            }
        }
    }

#undef GT_INTERNAL_NODE_OF
#undef GT_INTERNAL_HEAP_PUSH

    int32_t result = -1;

    if (goal >= 0)
    {
        // back from the goal: the hexes between the two footprints
        int32_t  at   = nodes[goal].came;
        uint32_t made = 0u;

        *_to_q = nodes[goal].q;
        *_to_r = nodes[goal].r;

        while ( (at >= 0) &&
                (gt_internal_owner(_w, nodes[at].q, nodes[at].r) != _from) )
        {
            if (gt_internal_hexes_push(_out, nodes[at].q, nodes[at].r) !=
                GT_OK)
            {
                break;
            }

            ++made;
            at = nodes[at].came;
        }

        if (at >= 0)
        {
            *_from_q = nodes[at].q;
            *_from_r = nodes[at].r;

            // it was found backward
            for (uint32_t i = 0u; i < made / 2u; ++i)
            {
                const int32_t tq = _out->q[i];
                const int32_t tr = _out->r[i];

                _out->q[i]              = _out->q[made - 1u - i];
                _out->r[i]              = _out->r[made - 1u - i];
                _out->q[made - 1u - i]  = tq;
                _out->r[made - 1u - i]  = tr;
            }

            result = (int32_t)made;
        }
    }

    free(nodes);
    free(heap);
    free(key);
    gt_hex_map_free(&index);

    return result;
}

// marks a routed trail's hexes: a hex another trail holds keeps its owner,
// a junction
static void
gt_internal_mark_route(struct gt_internal_pathing*     _w,
                       const struct gt_internal_hexes* _h,
                       int32_t                         _owner)
{
    for (uint32_t i = 0u; i < _h->count; ++i)
    {
        if (gt_internal_owner(_w, _h->q[i], _h->r[i]) < 0)
        {
            gt_internal_mark(_w, _h->q[i], _h->r[i], _owner);
        }
    }

    return;
}

/*
gt_internal_trail_layout
  See the head of this file. Places come in course order; each but the
first hangs off another (`parent`): the main way's last place, or, down a
side path, its latest prerequisite.
*/
int32_t
gt_internal_trail_layout(struct gt_world* _world,
                         uint64_t         _seed)
{
    const struct gt_djin* P   = gt_world_djin(_world, GT_DJIN_PATH);
    const struct gt_djin* L   = gt_world_djin(_world, GT_DJIN_LAYOUT);
    struct gt_place*      pl  = (struct gt_place*)_world->places.data;
    const uint32_t        np  = _world->places.count;
    const struct gt_area* ar  = (const struct gt_area*)_world->areas.data;
    const struct gt_graph* g  = &_world->graph;
    const uint64_t        seed = gt_internal_stage_seed(P, GT_PATH_SEED,
                                                        _seed, "path");
    const double          linearity = gt_djin_real(P, GT_PATH_LINEARITY, NULL,
                                                   0u);
    const int32_t         fork      = (int32_t)gt_djin_int(P, GT_PATH_FORK,
                                                           NULL, 0u);
    const int32_t         reach     = (int32_t)gt_djin_int(
                                          P, GT_PATH_SIDE_REACH, NULL, 0u);
    const int32_t         cross     = (int32_t)gt_djin_int(P, GT_PATH_CROSS,
                                                           NULL, 0u);
    const int32_t         around    = (int32_t)gt_djin_int(
                                          P, GT_PATH_CROSSING, NULL, 0u);
    const int32_t         shortcuts = (int32_t)gt_djin_int(
                                          P, GT_PATH_SHORTCUTS, NULL, 0u);
    const int32_t         spurs     = (int32_t)gt_djin_int(P, GT_PATH_SPURS,
                                                           NULL, 0u);
    const int32_t         spur_len  = (int32_t)gt_djin_int(
                                          P, GT_PATH_SPUR_LENGTH, NULL, 0u);
    const double          main_way  = gt_internal_main_heading(
                                          (int32_t)gt_djin_int(
                                              L, GT_LAYOUT_DIRECTION, NULL,
                                              0u));
    const double          fork_angle = GT_MATH_PI *
                                       ((fork == 0) ? 1.0 / 3.0
                                        : (fork == 2) ? 2.0 / 3.0 : 0.5);
    struct gt_internal_pathing w;
    int32_t               chain[GT_INTERNAL_CHAIN];
    int32_t               status = GT_OK;

    if (gt_internal_pathing_init(&w, _world, seed) != GT_OK)
    {
        return gt_internal_world_fail(_world, GT_ERR_MEMORY,
                                      "out of memory laying the trail");
    }

    w.clearance = (int32_t)gt_djin_int(P, GT_PATH_CLEARANCE, NULL, 0u);
    w.drift     = gt_djin_real(P, GT_PATH_DRIFT, NULL, 0u);

    int32_t* order  = (int32_t*)malloc(sizeof(int32_t) * np * 4u);
    struct gt_internal_laid* laid = (struct gt_internal_laid*)calloc(
                                        np, sizeof(struct gt_internal_laid));
    int32_t  maxn   = 1;

    for (uint32_t p = 0u; p < np; ++p)
    {
        const int32_t cells = (int32_t)gt_hex_cluster_size(pl[p].radius);

        maxn = (cells > maxn) ? cells : maxn;
        maxn = (pl[p].slot_count > maxn) ? pl[p].slot_count : maxn;
    }

    maxn = (maxn < 1801) ? 1801 : maxn;

    int32_t* fq = (int32_t*)malloc(sizeof(int32_t) * (size_t)maxn * 2u);
    struct gt_internal_hexes way;

    memset(&way, 0, sizeof(way));

    if ( (order == NULL) ||
         (laid == NULL) ||
         (fq == NULL) )
    {
        free(order);
        free(laid);
        free(fq);
        gt_hex_map_free(&w.occ);

        return gt_internal_world_fail(_world, GT_ERR_MEMORY,
                                      "out of memory laying the trail");
    }

    int32_t* fr     = fq + maxn;
    int32_t* pos    = order + np;
    int32_t* parent = pos + np;
    int32_t* latest = parent + np;

    // course order: its area's tier, its area, its rank, its place
    for (uint32_t k = 0u; k < np; ++k)
    {
        const int32_t p  = (int32_t)k;
        const double  tp = (pl[p].area >= 0) ? (double)ar[pl[p].area].tier
                                             : -1.0;
        uint32_t      at = k;

        while (at > 0u)
        {
            const int32_t o  = order[at - 1u];
            const double  to = (pl[o].area >= 0) ? (double)ar[pl[o].area].tier
                                                 : -1.0;
            const int     after = (to > tp) ||
                                  ( (to == tp) &&
                                    ( (pl[o].area > pl[p].area) ||
                                      ( (pl[o].area == pl[p].area) &&
                                        (pl[o].rank > pl[p].rank) ) ) );

            if (!after)
            {
                break;
            }

            order[at] = order[at - 1u];
            --at;
        }

        order[at] = p;
    }

    for (uint32_t k = 0u; k < np; ++k)
    {
        pos[order[k]] = (int32_t)k;
        latest[k]     = -1;
        parent[k]     = -1;
    }

    // each place's latest prerequisite before it in course order
    for (uint32_t e = 0u; e < gt_graph_edge_count(g); ++e)
    {
        const struct gt_edge* edge = gt_graph_edge(g, (int32_t)e);
        const int32_t         a    = gt_internal_place_of(_world, edge->from);
        const int32_t         b    = gt_internal_place_of(_world, edge->to);

        if ( (a >= 0) && (b >= 0) && (a != b) &&
             (pos[a] < pos[b]) &&
             ( (latest[b] < 0) || (pos[a] > pos[latest[b]]) ) )
        {
            latest[b] = a;
        }
    }

    // what each place hangs off
    int32_t tail = order[0];

    for (uint32_t k = 1u; k < np; ++k)
    {
        const int32_t  p     = order[k];
        const uint32_t n     = gt_internal_place_chain(_world, p, chain);
        const int32_t  pick  = (int32_t)gt_djin_int(P, GT_PATH_BRANCH, chain,
                                                    n);
        const int32_t  lp    = latest[p];
        const double   roll  = gt_rng_real(&w.rng);
        int            main_ = (lp < 0) || (lp == tail) || (pick == 1) ||
                               ( (pick == 0) && (roll < linearity) );

        if (pick == 2)
        {
            main_ = (lp < 0) ? 1 : 0;
        }

        if (main_)
        {
            parent[p] = tail;
            tail      = p;
        }
        else
        {
            parent[p]   = lp;
            laid[p].side = 1;
        }
    }

    // each place's footprint, as it will be laid
    for (uint32_t p = 0u; p < np; ++p)
    {
        const struct gt_vertex* v = gt_graph_vertex(g, pl[p].vertex);

        laid[p].footprint = gt_internal_footprint_of(_world, (int32_t)p);
        laid[p].disc      = gt_internal_is_disc(laid[p].footprint);
        laid[p].radius    = pl[p].radius;
        laid[p].count     = (v->child_count > 0) ? v->child_count : 1;
        laid[p].count     = (laid[p].count < maxn) ? laid[p].count : maxn;
        laid[p].heading   = main_way;
        laid[p].way       = main_way;
    }

    // lay them
    for (uint32_t k = 0u; (k < np) && (status == GT_OK); ++k)
    {
        const int32_t  p     = order[k];
        const int32_t  a     = parent[p];
        const uint32_t n     = gt_internal_place_chain(_world, p, chain);
        const int32_t  gap   = (int32_t)gt_djin_int(P, GT_PATH_GAP, chain, n);
        const double   wind  = gt_djin_real(P, GT_PATH_WINDING, chain, n);
        const int32_t  owner = GT_INTERNAL_TRAIL_OWNER +
                               (int32_t)_world->trails.count;
        uint32_t       got   = 0u;
        uint32_t       center = 0u;
        double         end   = main_way;
        int32_t        ex_q  = 0;
        int32_t        ex_r  = 0;
        uint32_t       steps = 0u;
        double         theta = main_way;
        double         way_  = main_way;
        int            straight = 1;

        if (a < 0)
        {
            // the start: at its pin, or the origin
            const int32_t q0 = pl[p].pinned ? pl[p].q : 0;
            const int32_t r0 = pl[p].pinned ? pl[p].r : 0;

            if (laid[p].disc)
            {
                got = gt_internal_disc_cells(laid[p].footprint, q0, r0,
                                             laid[p].radius, w.disc);

                for (uint32_t i = 0u; i < got; ++i)
                {
                    fq[i] = w.disc[i].q;
                    fr[i] = w.disc[i].r;
                    gt_internal_mark(&w, fq[i], fr[i], p);
                }
            }
            else
            {
                got    = gt_internal_grow_shape(&w, p, laid[p].footprint, q0,
                                                r0, main_way, main_way, wind,
                                                (uint32_t)laid[p].count, p,
                                                GT_INTERNAL_NOBODY,
                                                GT_INTERNAL_NOBODY, fq, fr,
                                                &end);
                center = gt_internal_center_slot(fq, fr, got);
            }

            laid[p].heading = end;
            status = gt_internal_add_slots(_world, p, fq, fr, got, center,
                                           laid[p].radius);
            laid[p].placed = 1;

            if (!laid[p].disc)
            {
                int32_t far = 0;

                for (uint32_t i = 0u; i < got; ++i)
                {
                    const int32_t d = gt_hex_distance(fq[i], fr[i],
                                                      fq[center], fr[center]);

                    far = (d > far) ? d : far;
                }

                pl[p].radius = far;
            }

            continue;
        }

        // the way it leaves its parent: straight on, or off to a side
        if ( laid[p].side &&
             ( (!laid[a].side) || laid[a].continued ) )
        {
            const uint32_t an   = gt_internal_place_chain(_world, a, chain);
            const int32_t  pick = (int32_t)gt_djin_int(P, GT_PATH_SIDE, chain,
                                                       an);
            double         s    = (laid[a].sides & 1) ? -1.0 : 1.0;

            if (pick == 1)
            {
                s = 1.0;
            }
            else if (pick == 2)
            {
                s = -1.0;
            }
            else if (pick == 3)
            {
                s = (gt_rng_real(&w.rng) < 0.5) ? -1.0 : 1.0;
            }

            // left is counter-clockwise: toward -angle in x-z
            theta    = laid[a].heading - s * fork_angle;
            way_     = theta;
            straight = 0;
            ++laid[a].sides;
        }
        else
        {
            theta           = laid[a].heading;
            way_            = laid[a].way;
            laid[a].continued = 1;
        }

        const int32_t length = gap + ((!straight) ? reach : 0);

        gt_internal_exit(_world, a, &laid[a], theta, straight, &ex_q, &ex_r);

        // walk, then lay the footprint; a longer walk if it will not fit
        int placed = 0;

        if (!pl[p].pinned)
        {
            for (int32_t attempt = 0; (attempt < 10) && !placed; ++attempt)
            {
                const uint32_t want = (uint32_t)(length + attempt / 2);

                if (way.capacity < want + 2u)
                {
                    for (uint32_t i = way.count; i < want + 2u; ++i)
                    {
                        if (gt_internal_hexes_push(&way, 0, 0) != GT_OK)
                        {
                            status = GT_ERR_MEMORY;
                            break;
                        }
                    }
                }

                if (status != GT_OK)
                {
                    break;
                }

                double t_end = theta;

                steps = (want == 0u)
                            ? 0u
                            : gt_internal_walk(&w, ex_q, ex_r, theta, way_,
                                               wind, w.drift, want, owner, a,
                                               GT_INTERNAL_NOBODY, way.q,
                                               way.r, &t_end);

                if ( (want > 0u) &&
                     (steps != want) )
                {
                    continue;
                }

                const int32_t lq = (steps > 0u) ? way.q[steps - 1u] : ex_q;
                const int32_t lr = (steps > 0u) ? way.r[steps - 1u] : ex_r;

                got = gt_internal_place_footprint(
                          &w, p, &laid[p], lq, lr, t_end, way_, wind,
                          (steps > 0u) ? owner : a, a, fq, fr, &center, &end);

                if (got > 0u)
                {
                    placed = 1;
                    break;
                }

                // undo the walk and try again
                for (uint32_t i = 0u; i < steps; ++i)
                {
                    gt_internal_mark(&w, way.q[i], way.r[i],
                                     GT_INTERNAL_NOBODY);
                }

                steps = 0u;
            }
        }

        if (status != GT_OK)
        {
            break;
        }

        int32_t from_q = ex_q;
        int32_t from_r = ex_r;
        int32_t to_q   = 0;
        int32_t to_r   = 0;
        int     routed = 0;

        if (!placed)
        {
            // no room by walking, or a pin: the nearest room there is, and a
            // routed trail
            const int32_t cq = pl[p].pinned ? pl[p].q : ex_q;
            const int32_t cr = pl[p].pinned ? pl[p].r : ex_r;
            struct gt_hex* ring = (struct gt_hex*)malloc(
                                      sizeof(struct gt_hex) *
                                      gt_hex_cluster_size(48));

            if (ring == NULL)
            {
                status = GT_ERR_MEMORY;
                break;
            }

            const uint32_t m = gt_hex_spiral(cq, cr, pl[p].pinned ? 0 : 48,
                                             ring, gt_hex_cluster_size(48));

            for (uint32_t i = 0u; (i < m) && !placed; ++i)
            {
                if (laid[p].disc)
                {
                    got = gt_internal_disc_cells(laid[p].footprint, ring[i].q,
                                                 ring[i].r, laid[p].radius,
                                                 w.disc);

                    int ok = 1;

                    for (uint32_t j = 0u; (j < got) && ok; ++j)
                    {
                        ok = pl[p].pinned ||
                             gt_internal_free_for(&w, w.disc[j].q,
                                                  w.disc[j].r, p,
                                                  GT_INTERNAL_NOBODY,
                                                  GT_INTERNAL_NOBODY, 0);
                    }

                    if (ok)
                    {
                        for (uint32_t j = 0u; j < got; ++j)
                        {
                            fq[j] = w.disc[j].q;
                            fr[j] = w.disc[j].r;

                            if (gt_internal_owner(&w, fq[j], fr[j]) < 0)
                            {
                                gt_internal_mark(&w, fq[j], fr[j], p);
                            }
                        }

                        center = 0u;
                        placed = 1;
                    }
                }
                else
                {
                    got = gt_internal_grow_shape(&w, p, laid[p].footprint,
                                                 ring[i].q, ring[i].r, theta,
                                                 way_, wind,
                                                 (uint32_t)laid[p].count, p,
                                                 GT_INTERNAL_NOBODY,
                                                 GT_INTERNAL_NOBODY, fq, fr,
                                                 &end);

                    if (got > 0u)
                    {
                        center = gt_internal_center_slot(fq, fr, got);
                        placed = 1;
                    }
                }
            }

            free(ring);

            if (!placed)
            {
                // a last resort: its hexes where they fall
                got = gt_internal_disc_cells(GT_FOOTPRINT_CLUSTER, cq, cr,
                                             laid[p].disc ? laid[p].radius
                                                          : 0, w.disc);

                for (uint32_t j = 0u; j < got; ++j)
                {
                    fq[j] = w.disc[j].q;
                    fr[j] = w.disc[j].r;
                }

                center = 0u;
                placed = 1;
            }

            routed = 1;
            steps  = 0u;
        }

        // its record, and where its way will leave it
        status = gt_internal_add_slots(_world, p, fq, fr, got, center,
                                       laid[p].radius);

        if (status != GT_OK)
        {
            break;
        }

        if (!laid[p].disc)
        {
            int32_t far = 0;

            for (uint32_t i = 0u; i < got; ++i)
            {
                const int32_t d = gt_hex_distance(fq[i], fr[i], fq[center],
                                                  fr[center]);

                far = (d > far) ? d : far;
            }

            pl[p].radius = far;
        }

        laid[p].placed  = 1;
        laid[p].heading = end;
        laid[p].way     = way_;

        // the trail that joins it to its parent: the edge it serves, if any
        int32_t edge = -1;

        for (uint32_t e = 0u; (e < gt_graph_edge_count(g)) && (edge < 0); ++e)
        {
            const struct gt_edge* ge = gt_graph_edge(g, (int32_t)e);

            if ( (gt_internal_place_of(_world, ge->from) == a) &&
                 (gt_internal_place_of(_world, ge->to) == p) )
            {
                edge = (int32_t)e;
            }
        }

        if (routed)
        {
            const int32_t made = gt_internal_route(&w, a, p, owner, 0.6, 0,
                                                   &way, &from_q, &from_r,
                                                   &to_q, &to_r);

            if (made >= 0)
            {
                gt_internal_mark_route(&w, &way, owner);
                status = gt_internal_add_trail(
                             _world, a, p, edge,
                             laid[p].side ? GT_TRAIL_SIDE : GT_TRAIL_TRUNK,
                             way.q, way.r, (uint32_t)made, from_q, from_r,
                             to_q, to_r);
            }

            way.count = 0u;
            continue;
        }

        // the footprint's hex beside the trail's last
        const int32_t lq = (steps > 0u) ? way.q[steps - 1u] : ex_q;
        const int32_t lr = (steps > 0u) ? way.r[steps - 1u] : ex_r;

        to_q = fq[0];
        to_r = fr[0];

        for (uint32_t i = 0u; i < got; ++i)
        {
            if (gt_hex_distance(fq[i], fr[i], lq, lr) == 1)
            {
                to_q = fq[i];
                to_r = fr[i];
                break;
            }
        }

        status = gt_internal_add_trail(_world, a, p, edge,
                                       laid[p].side ? GT_TRAIL_SIDE
                                                    : GT_TRAIL_TRUNK,
                                       way.q, way.r, steps, from_q, from_r,
                                       to_q, to_r);
    }

    // cross paths: the edges between places no trail joins
    if ( (status == GT_OK) &&
         (cross == 2) )
    {
        for (uint32_t e = 0u; (e < gt_graph_edge_count(g)) &&
                              (status == GT_OK); ++e)
        {
            const struct gt_edge* ge = gt_graph_edge(g, (int32_t)e);
            const int32_t         a  = gt_internal_place_of(_world, ge->from);
            const int32_t         b  = gt_internal_place_of(_world, ge->to);
            int                   joined = 0;

            if ( (a < 0) || (b < 0) || (a == b) )
            {
                continue;
            }

            for (uint32_t t = 0u; (t < _world->trails.count) && !joined; ++t)
            {
                const struct gt_trail* tr = (const struct gt_trail*)gt_vec_at(
                                                &_world->trails, t);

                joined = ( (tr->from == a) && (tr->to == b) ) ||
                         ( (tr->from == b) && (tr->to == a) );
            }

            if (joined)
            {
                continue;
            }

            int32_t       from_q = 0;
            int32_t       from_r = 0;
            int32_t       to_q   = 0;
            int32_t       to_r   = 0;
            const int32_t owner  = GT_INTERNAL_TRAIL_OWNER +
                                   (int32_t)_world->trails.count;
            // one is on the other's way from the start: the edge follows
            // the way already laid, through the places between
            int along = 0;

            for (int32_t x = parent[b]; (x >= 0) && !along; x = parent[x])
            {
                along = (x == a);
            }

            for (int32_t x = parent[a]; (x >= 0) && !along; x = parent[x])
            {
                along = (x == b);
            }

            const int32_t made   = gt_internal_route(
                                       &w, a, b, owner,
                                       (around && !along) ? 40.0 : 0.45,
                                       along, &way, &from_q, &from_r, &to_q,
                                       &to_r);

            if (made >= 0)
            {
                gt_internal_mark_route(&w, &way, owner);
                status = gt_internal_add_trail(_world, a, b, (int32_t)e,
                                               along ? GT_TRAIL_THROUGH
                                                     : GT_TRAIL_CROSS,
                                               way.q, way.r, (uint32_t)made,
                                               from_q, from_r, to_q, to_r);
            }

            way.count = 0u;
        }
    }

    // shortcuts: the nearest pairs no trail joins, into loops
    if ( (status == GT_OK) &&
         (shortcuts > 0) &&
         (np > 1u) )
    {
        const uint32_t pairs = np * (np - 1u) / 2u;
        int32_t*       cand  = (int32_t*)malloc(sizeof(int32_t) * 3u *
                                                (pairs ? pairs : 1u));
        uint32_t       nc    = 0u;

        if (cand == NULL)
        {
            status = GT_ERR_MEMORY;
        }

        for (uint32_t a = 0u; (a < np) && (cand != NULL); ++a)
        {
            for (uint32_t b = a + 1u; b < np; ++b)
            {
                int joined = 0;

                for (uint32_t t = 0u; (t < _world->trails.count) && !joined;
                     ++t)
                {
                    const struct gt_trail* tr = (const struct gt_trail*)
                                                    gt_vec_at(&_world->trails,
                                                              t);

                    joined = ( (tr->from == (int32_t)a) &&
                               (tr->to == (int32_t)b) ) ||
                             ( (tr->from == (int32_t)b) &&
                               (tr->to == (int32_t)a) );
                }

                const int32_t d = gt_hex_distance(pl[a].q, pl[a].r, pl[b].q,
                                                  pl[b].r) -
                                  pl[a].radius - pl[b].radius;

                // a loop worth closing: near, but not beside
                if ( joined ||
                     (d < 2) )
                {
                    continue;
                }

                uint32_t at = nc;

                while ( (at > 0u) &&
                        (cand[3u * (at - 1u) + 2u] > d) )
                {
                    cand[3u * at]      = cand[3u * (at - 1u)];
                    cand[3u * at + 1u] = cand[3u * (at - 1u) + 1u];
                    cand[3u * at + 2u] = cand[3u * (at - 1u) + 2u];
                    --at;
                }

                cand[3u * at]      = (int32_t)a;
                cand[3u * at + 1u] = (int32_t)b;
                cand[3u * at + 2u] = d;
                ++nc;
            }
        }

        int32_t made_count = 0;

        for (uint32_t i = 0u; (i < nc) && (made_count < shortcuts) &&
                              (status == GT_OK); ++i)
        {
            int32_t       from_q = 0;
            int32_t       from_r = 0;
            int32_t       to_q   = 0;
            int32_t       to_r   = 0;
            const int32_t a      = cand[3u * i];
            const int32_t b      = cand[3u * i + 1u];
            const int32_t owner  = GT_INTERNAL_TRAIL_OWNER +
                                   (int32_t)_world->trails.count;
            const int32_t made   = gt_internal_route(&w, a, b, owner,
                                                     around ? 40.0 : 0.45,
                                                     0, &way, &from_q,
                                                     &from_r, &to_q, &to_r);

            // no way, or one far round: no loop worth it
            if ( (made > 0) &&
                 (made <= cand[3u * i + 2u] * 3 + 4) )
            {
                gt_internal_mark_route(&w, &way, owner);
                status = gt_internal_add_trail(_world, a, b, -1,
                                               GT_TRAIL_SHORTCUT, way.q,
                                               way.r, (uint32_t)made, from_q,
                                               from_r, to_q, to_r);
                ++made_count;
            }

            way.count = 0u;
        }

        free(cand);
    }

    // spurs: dead ends off the trail, away from what is near
    for (int32_t s = 0; (s < spurs) && (status == GT_OK) &&
                        (_world->trail_hexes.count + _world->slot_hexes.count
                         > 0u); ++s)
    {
        const uint32_t total = _world->trail_hexes.count +
                               _world->slot_hexes.count;

        for (int32_t tries = 0; tries < 24; ++tries)
        {
            const uint32_t pick = (uint32_t)(gt_rng_real(&w.rng) *
                                             (double)total) % total;
            const int32_t* h    = (pick < _world->trail_hexes.count)
                                      ? (const int32_t*)gt_vec_at(
                                            &_world->trail_hexes, pick)
                                      : (const int32_t*)gt_vec_at(
                                            &_world->slot_hexes,
                                            pick -
                                            _world->trail_hexes.count);
            const int32_t  q0   = h[0];
            const int32_t  r0   = h[1];
            const int32_t  from = gt_internal_owner(&w, q0, r0);
            double         ax   = 0.0;
            double         az   = 0.0;
            double         cx   = 0.0;
            double         cz   = 0.0;
            int32_t        near = 0;

            // away from the middle of what is near it
            const uint32_t m = gt_hex_spiral(q0, r0, 3, w.disc, 1801u);

            for (uint32_t i = 1u; i < m; ++i)
            {
                if (gt_internal_owner(&w, w.disc[i].q, w.disc[i].r) >= 0)
                {
                    double x = 0.0;
                    double z = 0.0;

                    gt_internal_center(w.disc[i].q, w.disc[i].r, &x, &z);
                    ax += x;
                    az += z;
                    ++near;
                }
            }

            gt_internal_center(q0, r0, &cx, &cz);

            if (near == 0)
            {
                continue;
            }

            const double heading = gt_math_atan2(cz - az / (double)near,
                                                 cx - ax / (double)near);
            const int32_t owner  = GT_INTERNAL_TRAIL_OWNER +
                                   (int32_t)_world->trails.count;

            if (way.capacity < (uint32_t)spur_len + 2u)
            {
                for (uint32_t i = way.count; i < (uint32_t)spur_len + 2u; ++i)
                {
                    gt_internal_hexes_push(&way, 0, 0);
                }
            }

            uint32_t made = 0u;

            for (int32_t len = spur_len; (len >= 1) && (made == 0u); --len)
            {
                made = gt_internal_walk(&w, q0, r0, heading, heading, 0.3,
                                        0.6, (uint32_t)len, owner, from,
                                        GT_INTERNAL_NOBODY, way.q, way.r,
                                        NULL);
            }

            if (made == 0u)
            {
                continue;
            }

            int32_t place = (from >= 0) && (from < GT_INTERNAL_TRAIL_OWNER)
                                ? from : -1;

            if ( (place < 0) &&
                 (from >= GT_INTERNAL_TRAIL_OWNER) )
            {
                place = ((const struct gt_trail*)gt_vec_at(
                             &_world->trails,
                             (uint32_t)(from - GT_INTERNAL_TRAIL_OWNER)))->from;
            }

            status = gt_internal_add_trail(_world, place, -1, -1,
                                           GT_TRAIL_SPUR, way.q, way.r, made,
                                           q0, r0, way.q[made - 1u],
                                           way.r[made - 1u]);
            break;
        }

        way.count = 0u;
    }

    gt_internal_hexes_free(&way);
    free(order);
    free(laid);
    free(fq);
    gt_hex_map_free(&w.occ);

    return (status == GT_OK)
               ? GT_OK
               : gt_internal_world_fail(_world, status,
                                        "out of memory laying the trail");
}
