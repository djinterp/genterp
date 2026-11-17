/*******************************************************************************
* genterp [c]                                                           layout.c
*
*   The layout stage: every site and gate becomes a place on the grid. A
* place's rank is how many prerequisites deep it is; ranks run along the
* course's direction, and how the places of one rank spread across depends
* on layout.kind. A pinned place (layout.<instance>.at=q,r) stands where it
* is told and the others make room. Then overlaps are pushed apart and each
* place snaps to a cell, keeping layout.site_gap empty cells between any two
* footprints.
*   Positions are worked out in cells -- x across, y along the course --
* turned to the course's direction, and only then made world units.
*   layout.kind=trail is path.c's: it lays places hex by hex. Every kind
* ends with each place's footprint planned (slot_hexes): a hexagon, or the
* chain path.footprint asks for, shaped first so the spot keeps room for it.
*
*
* path:      /src/genterp/c/world/layout.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.11.10
*                                                            revised: 2026.11.12
*******************************************************************************/

#include "./world_internal.h"  // the stages

// std
#include <stdlib.h>  // malloc, calloc, free, strtol
#include <string.h>  // memset
// genterp
#include "../../../../inc/genterp/c/core/gt_math.h"  // sqrt, sin, cos
#include "../../../../inc/genterp/c/core/hex.h"      // gt_hex_*
#include "../../../../inc/genterp/c/core/random.h"   // gt_rng


struct gt_internal_spot
{
    double  x;       // across, in cells
    double  y;       // along the course, in cells
    int32_t radius;
    int32_t fixed;   // 1 for a pinned place
    int32_t pin_q;
    int32_t pin_r;
};

// "q,r" read; 1 when it reads
static int
gt_internal_layout_pin(const char* _text,
                       int32_t*    _q,
                       int32_t*    _r)
{
    char* end = NULL;

    if ( (_text == NULL) ||
         (_text[0] == '\0') )
    {
        return 0;
    }

    const long q = strtol(_text, &end, 10);

    if ( (end == NULL) ||
         (*end != ',') )
    {
        return 0;
    }

    const char* rest = end + 1;
    const long  r    = strtol(rest, &end, 10);

    if ( (end == rest) ||
         (*end != '\0') )
    {
        return 0;
    }

    *_q = (int32_t)q;
    *_r = (int32_t)r;

    return 1;
}

// a cells-across/cells-along point turned to world units, and back
static void
gt_internal_layout_turn(int32_t _direction,
                        double  _x,
                        double  _y,
                        double* _wx,
                        double* _wz)
{
    switch (_direction)
    {
        case 1:  *_wx =  _y; *_wz =  _x; break;   // east
        case 2:  *_wx = -_x; *_wz =  _y; break;   // south
        case 3:  *_wx = -_y; *_wz = -_x; break;   // west
        default: *_wx =  _x; *_wz = -_y; break;   // north
    }

    *_wx *= GT_MATH_SQRT3;
    *_wz *= GT_MATH_SQRT3;

    return;
}

static void
gt_internal_layout_unturn(int32_t _direction,
                          double  _wx,
                          double  _wz,
                          double* _x,
                          double* _y)
{
    const double x = _wx / GT_MATH_SQRT3;
    const double z = _wz / GT_MATH_SQRT3;

    switch (_direction)
    {
        case 1:  *_x =  z; *_y =  x; break;
        case 2:  *_x = -x; *_y =  z; break;
        case 3:  *_x = -z; *_y = -x; break;
        default: *_x =  x; *_y = -z; break;
    }

    return;
}

// stations, for a route stage that runs without terrain
static int32_t
gt_internal_layout_stations(struct gt_world* _world)
{
    const struct gt_place* places = (const struct gt_place*)
                                        _world->places.data;

    for (uint32_t p = 0u; p < _world->places.count; ++p)
    {
        float* s = (float*)gt_vec_push(&_world->stations);

        if (s == NULL)
        {
            return gt_internal_world_fail(_world, GT_ERR_MEMORY,
                                          "out of memory laying out");
        }

        s[0] = places[p].x;
        s[1] = places[p].z;
    }

    return GT_OK;
}

/*
gt_internal_layout
  Ranks are the longest chain of prerequisites before a place, found by
relaxing every edge until nothing moves (at most once per place, so a cycle
in a bad template ends rather than spins). Area tiers come from terrain.tier,
then the template, then the order areas first appear in.
*/
int32_t
gt_internal_layout(struct gt_world* _world,
                   uint64_t         _seed)
{
    const struct gt_djin*  L  = gt_world_djin(_world, GT_DJIN_LAYOUT);
    const struct gt_djin*  T  = gt_world_djin(_world, GT_DJIN_TERRAIN);
    const struct gt_graph* g  = &_world->graph;
    const uint32_t         nv = gt_graph_vertex_count(g);

    // the places: sites and gates, in document order
    free(_world->place_of);
    _world->place_of       = (int32_t*)malloc(sizeof(int32_t) * (nv ? nv : 1u));
    _world->place_of_count = nv;

    int32_t* area_of = (int32_t*)malloc(sizeof(int32_t) * (nv ? nv : 1u));

    if ( (_world->place_of == NULL) ||
         (area_of == NULL) )
    {
        free(area_of);

        return gt_internal_world_fail(_world, GT_ERR_MEMORY,
                                      "out of memory laying out");
    }

    for (uint32_t i = 0u; i < nv; ++i)
    {
        const struct gt_vertex* v = gt_graph_vertex(g, (int32_t)i);

        _world->place_of[i] = -1;
        area_of[i]          = -1;

        if (v->role == GT_ROLE_AREA)
        {
            struct gt_area* a = (struct gt_area*)gt_vec_push(&_world->areas);

            if (a == NULL)
            {
                free(area_of);

                return gt_internal_world_fail(_world, GT_ERR_MEMORY,
                                              "out of memory laying out");
            }

            a->vertex  = (int32_t)i;
            a->biome   = -1;
            area_of[i] = (int32_t)_world->areas.count - 1;
        }
        else if ( (v->role == GT_ROLE_SITE) ||
                  (v->role == GT_ROLE_GATE) )
        {
            struct gt_place* p = (struct gt_place*)gt_vec_push(&_world->places);

            if (p == NULL)
            {
                free(area_of);

                return gt_internal_world_fail(_world, GT_ERR_MEMORY,
                                              "out of memory laying out");
            }

            p->vertex           = (int32_t)i;
            p->gate             = (v->role == GT_ROLE_GATE);
            p->area             = -1;
            p->first_slot       = -1;
            p->biome            = -1;
            _world->place_of[i] = (int32_t)_world->places.count - 1;
        }
    }

    const uint32_t np = _world->places.count;
    const uint32_t na = _world->areas.count;

    if (np == 0u)
    {
        free(area_of);

        return gt_internal_world_fail(_world, GT_ERR_EMPTY,
                                      "the graph has no sites or gates: is "
                                      "graph.site_types right?");
    }

    struct gt_place* places = (struct gt_place*)_world->places.data;

    for (uint32_t p = 0u; p < np; ++p)
    {
        const struct gt_vertex* v = gt_graph_vertex(g, places[p].vertex);

        places[p].area = (v->area >= 0) ? area_of[v->area] : -1;
    }

    free(area_of);

    // ranks: the longest chain of prerequisites before each place
    int32_t* rank  = (int32_t*)calloc(np, sizeof(int32_t));
    int32_t* pairs = (int32_t*)malloc(sizeof(int32_t) * 2u *
                                      (gt_graph_edge_count(g) + 1u));
    uint32_t npair = 0u;

    if ( (rank == NULL) ||
         (pairs == NULL) )
    {
        free(rank);
        free(pairs);

        return gt_internal_world_fail(_world, GT_ERR_MEMORY,
                                      "out of memory laying out");
    }

    for (uint32_t e = 0u; e < gt_graph_edge_count(g); ++e)
    {
        const struct gt_edge* edge = gt_graph_edge(g, (int32_t)e);
        const int32_t         a    = gt_internal_place_of(_world, edge->from);
        const int32_t         b    = gt_internal_place_of(_world, edge->to);

        if ( (a >= 0) &&
             (b >= 0) &&
             (a != b) )
        {
            pairs[2u * npair]      = a;
            pairs[2u * npair + 1u] = b;
            ++npair;
        }
    }

    for (uint32_t pass = 0u; pass <= np; ++pass)
    {
        int moved = 0;

        for (uint32_t k = 0u; k < npair; ++k)
        {
            const int32_t a = pairs[2u * k];
            const int32_t b = pairs[2u * k + 1u];

            if (rank[b] < rank[a] + 1)
            {
                rank[b] = rank[a] + 1;
                moved   = 1;
            }
        }

        if (!moved)
        {
            break;
        }
    }

    free(pairs);

    int32_t max_rank = 0;

    for (uint32_t p = 0u; p < np; ++p)
    {
        places[p].rank = rank[p];
        max_rank       = (rank[p] > max_rank) ? rank[p] : max_rank;
    }

    free(rank);

    // area tiers: a setting, the template's weight, else order of appearance
    int32_t chain[GT_INTERNAL_CHAIN];
    double  max_tier = 0.0;

    for (uint32_t a = 0u; a < na; ++a)
    {
        struct gt_area*            area = (struct gt_area*)gt_vec_at(
                                              &_world->areas, a);
        const struct gt_vertex*    v    = gt_graph_vertex(g, area->vertex);
        const uint32_t             n    = gt_world_vertex_chain(
                                              _world, area->vertex, chain,
                                              GT_INTERNAL_CHAIN);
        struct dj_option_env_value tier;
        const int32_t              won  = gt_djin_get(T, GT_TERRAIN_TIER,
                                                      chain, n, &tier);

        if ( (won >= 0) &&
             (tier.integer >= 0) )
        {
            area->tier = (float)tier.integer;
        }
        else if (v->tier == v->tier)
        {
            area->tier = (float)v->tier;
        }
        else
        {
            area->tier = -1.0f;
        }
    }

    // the rest by the rank they start at, densely
    for (uint32_t a = 0u; a < na; ++a)
    {
        struct gt_area* area = (struct gt_area*)gt_vec_at(&_world->areas, a);

        if (area->tier < 0.0f)
        {
            int32_t first = max_rank + 1;

            for (uint32_t p = 0u; p < np; ++p)
            {
                if ( (places[p].area == (int32_t)a) &&
                     (places[p].rank < first) )
                {
                    first = places[p].rank;
                }
            }

            int32_t below = 0;

            for (uint32_t b = 0u; b < na; ++b)
            {
                int32_t other = max_rank + 1;

                for (uint32_t p = 0u; p < np; ++p)
                {
                    if ( (places[p].area == (int32_t)b) &&
                         (places[p].rank < other) )
                    {
                        other = places[p].rank;
                    }
                }

                below += (other < first) ? 1 : 0;
            }

            area->tier = (float)below;
        }

        max_tier = gt_math_max(max_tier, (double)area->tier);
    }

    // the settings
    const int32_t  kind        = (int32_t)gt_djin_int(L, GT_LAYOUT_KIND,
                                                      NULL, 0u);
    const int32_t  direction   = (int32_t)gt_djin_int(L, GT_LAYOUT_DIRECTION,
                                                      NULL, 0u);
    const double   depth_step  = gt_djin_real(L, GT_LAYOUT_DEPTH_STEP, NULL,
                                              0u);
    const double   lateral     = gt_djin_real(L, GT_LAYOUT_LATERAL_STEP, NULL,
                                              0u);
    const double   area_gap    = gt_djin_real(L, GT_LAYOUT_AREA_GAP, NULL,
                                              0u);
    const int32_t  gap         = (int32_t)gt_djin_int(L, GT_LAYOUT_SITE_GAP,
                                                      NULL, 0u);
    const double   wander      = gt_djin_real(L, GT_LAYOUT_WANDER, NULL, 0u);
    const double   wander_rate = gt_djin_real(L, GT_LAYOUT_WANDER_RATE, NULL,
                                              0u);
    const double   jitter      = gt_djin_real(L, GT_LAYOUT_JITTER, NULL, 0u);
    const int32_t  relax       = (int32_t)gt_djin_int(L, GT_LAYOUT_RELAX,
                                                      NULL, 0u);
    const int32_t  gate_radius = (int32_t)gt_djin_int(L, GT_LAYOUT_GATE_RADIUS,
                                                      NULL, 0u);
    struct gt_rng  rng;

    gt_rng_seed(&rng, gt_internal_stage_seed(L, GT_LAYOUT_SEED, _seed,
                                             "layout"));

    const double phase = gt_rng_real(&rng) * GT_MATH_TAU;

    struct gt_internal_spot* spot = (struct gt_internal_spot*)calloc(
                                        np, sizeof(struct gt_internal_spot));

    if (spot == NULL)
    {
        return gt_internal_world_fail(_world, GT_ERR_MEMORY,
                                      "out of memory laying out");
    }

    // a lateral group is (area, rank): its members spread across
    for (uint32_t p = 0u; p < np; ++p)
    {
        const struct gt_vertex* v     = gt_graph_vertex(g, places[p].vertex);
        const uint32_t          n     = gt_internal_place_chain(_world,
                                                                (int32_t)p,
                                                                chain);
        const int64_t           r_set = gt_djin_int(L, GT_LAYOUT_RADIUS, chain,
                                                    n);

        spot[p].radius = places[p].gate
                             ? gate_radius
                             : (r_set >= 0)
                                   ? (int32_t)r_set
                                   : gt_hex_radius_for(
                                         (uint32_t)v->child_count);

        int32_t     pq  = 0;
        int32_t     pr  = 0;
        const char* pin = gt_djin_text(L, GT_LAYOUT_AT, chain, n);

        if (gt_internal_layout_pin(pin, &pq, &pr))
        {
            double wx = 0.0;
            double wz = 0.0;

            gt_hex_to_world(pq, pr, &wx, &wz);
            gt_internal_layout_unturn(direction, wx, wz, &spot[p].x,
                                      &spot[p].y);
            spot[p].fixed  = 1;
            spot[p].pin_q  = pq;
            spot[p].pin_r  = pr;
            places[p].pinned = 1;
        }
    }

    // the trail lays its places itself, hex by hex
    if (kind == GT_LAYOUT_TRAIL)
    {
        for (uint32_t p = 0u; p < np; ++p)
        {
            places[p].radius = spot[p].radius;

            if (spot[p].fixed)
            {
                places[p].q = spot[p].pin_q;
                places[p].r = spot[p].pin_r;
            }
        }

        free(spot);

        const int32_t status = gt_internal_trail_layout(_world, _seed);

        if (status != GT_OK)
        {
            return status;
        }

        return gt_internal_layout_stations(_world);
    }

    // chain footprints, shaped now: the spot keeps room for the shape
    const double heading = (direction == 1) ? 0.0
                         : (direction == 2) ? GT_MATH_PI * 0.5
                         : (direction == 3) ? GT_MATH_PI
                                            : -GT_MATH_PI * 0.5;
    uint32_t     total   = 0u;

    for (uint32_t p = 0u; p < np; ++p)
    {
        const struct gt_vertex* v = gt_graph_vertex(g, places[p].vertex);

        total += (v->child_count > 0) ? (uint32_t)v->child_count : 1u;
    }

    int32_t* shape       = (int32_t*)malloc(sizeof(int32_t) * 2u * total +
                                            sizeof(int32_t) * 2u * np);

    if (shape == NULL)
    {
        free(spot);

        return gt_internal_world_fail(_world, GT_ERR_MEMORY,
                                      "out of memory laying out");
    }

    int32_t* shape_first = shape + 2u * total;
    int32_t* shape_count = shape_first + np;
    uint32_t used        = 0u;

    for (uint32_t p = 0u; p < np; ++p)
    {
        const struct gt_vertex* v  = gt_graph_vertex(g, places[p].vertex);
        const int32_t           fp = gt_internal_footprint_of(_world,
                                                              (int32_t)p);
        const int32_t           n  = (v->child_count > 0) ? v->child_count
                                                          : 1;

        shape_first[p] = (int32_t)used;
        shape_count[p] = 0;

        if (gt_internal_is_disc(fp))
        {
            continue;
        }

        int32_t radius = 0;
        const uint32_t made = gt_internal_footprint_shape(
                                  _world, (int32_t)p, n, heading,
                                  gt_internal_stage_seed(
                                      gt_world_djin(_world, GT_DJIN_PATH),
                                      GT_PATH_SEED, _seed, "path"),
                                  shape + used, shape + total + used,
                                  &radius);

        shape_count[p] = (int32_t)made;
        spot[p].radius = radius;
        used          += made;
    }

    // the tiers in use, ascending, and each area's place across
    double* area_x = (double*)calloc(na + 1u, sizeof(double));

    if (area_x == NULL)
    {
        free(spot);
        free(shape);

        return gt_internal_world_fail(_world, GT_ERR_MEMORY,
                                      "out of memory laying out");
    }

    for (uint32_t a = 0u; a < na; ++a)
    {
        const float tier  = ((struct gt_area*)gt_vec_at(&_world->areas,
                                                        a))->tier;
        int32_t     index = 0;
        int32_t     count = 0;

        for (uint32_t b = 0u; b < na; ++b)
        {
            if (((struct gt_area*)gt_vec_at(&_world->areas, b))->tier == tier)
            {
                index += (b < a) ? 1 : 0;
                ++count;
            }
        }

        area_x[a] = ((double)index - (double)(count - 1) * 0.5) * area_gap;
    }

    // the spiral's angle and radius, walked in course order
    double turn   = 0.0;
    double radius = depth_step * 0.8;

    for (int32_t r = 0; r <= max_rank; ++r)
    {
        for (uint32_t p = 0u; p < np; ++p)
        {
            if (places[p].rank != r)
            {
                continue;
            }

            // its place among the group it spreads across with
            const int32_t group = (kind == 3) ? -2 : places[p].area;
            int32_t       index = 0;
            int32_t       count = 0;

            for (uint32_t o = 0u; o < np; ++o)
            {
                if ( (places[o].rank == r) &&
                     ( (group == -2) ||
                       (places[o].area == group) ) )
                {
                    index += (o < p) ? 1 : 0;
                    ++count;
                }
            }

            const double spread = ((double)index - (double)(count - 1) * 0.5) *
                                  lateral;
            const double jx     = (gt_rng_real(&rng) - 0.5) * jitter;
            const double jy     = (gt_rng_real(&rng) - 0.5) * jitter * 0.9;
            double       x      = 0.0;
            double       y      = 0.0;

            switch (kind)
            {
                case 1:
                {
                    // radial: ranks as rings, areas as sectors
                    const double ring  = ((double)r + 0.6) * depth_step;
                    const double slice = GT_MATH_TAU /
                                         (double)((na > 0u) ? na : 1u);
                    const double angle = slice *
                                         ((double)(places[p].area < 0
                                                       ? 0 : places[p].area) +
                                          0.5) +
                                         spread / gt_math_max(ring, 1.0) +
                                         phase;

                    x = gt_math_cos(angle) * ring + jx;
                    y = gt_math_sin(angle) * ring + jy;
                    break;
                }

                case 2:
                {
                    // spiral: one road, winding out, depth_step between turns
                    x       = gt_math_cos(turn + phase) * radius + jx;
                    y       = gt_math_sin(turn + phase) * radius + jy;
                    turn   += lateral / gt_math_max(radius, lateral);
                    radius  = depth_step * 0.8 + depth_step * turn /
                                                 GT_MATH_TAU;
                    break;
                }

                case 3:
                    // grid: straight rows
                    x = spread;
                    y = (double)r * depth_step;
                    break;

                default:
                    // layered: rows of ranks, areas side by side by tier
                    x = ((places[p].area >= 0) ? area_x[places[p].area]
                                               : 0.0) +
                        spread +
                        gt_math_sin((double)r * wander_rate + phase) * wander +
                        jx;
                    y = (double)r * depth_step + jy;
                    break;
            }

            if (!spot[p].fixed)
            {
                spot[p].x = x;
                spot[p].y = y;
            }
        }
    }

    free(area_x);

    // push overlapping places apart; along the course only half as hard, so
    // ranks keep their order
    for (int32_t pass = 0; pass < relax; ++pass)
    {
        int moved = 0;

        for (uint32_t a = 0u; a < np; ++a)
        {
            for (uint32_t b = a + 1u; b < np; ++b)
            {
                struct gt_internal_spot* A   = &spot[a];
                struct gt_internal_spot* B   = &spot[b];
                const double             min = (double)(A->radius + B->radius +
                                                        gap) + 1.4;
                double                   dx  = B->x - A->x;
                double                   dy  = B->y - A->y;
                double                   d   = gt_math_sqrt(dx * dx + dy * dy);

                if (d >= min)
                {
                    continue;
                }

                if (d < 1e-6)
                {
                    dx = 1.0;
                    dy = 0.0;
                    d  = 1.0;
                }

                const double push = (min - d) * 0.5 + 0.01;
                const double wa   = A->fixed ? 0.0 : (B->fixed ? 2.0 : 1.0);
                const double wb   = B->fixed ? 0.0 : (A->fixed ? 2.0 : 1.0);

                A->x -= dx / d * push * wa;
                A->y -= dy / d * push * wa * 0.5;
                B->x += dx / d * push * wb;
                B->y += dy / d * push * wb * 0.5;
                moved = 1;
            }
        }

        if (!moved)
        {
            break;
        }
    }

    // snap: pinned places first, then by rank, each to the nearest cell
    // that keeps every gap
    int32_t* order = (int32_t*)malloc(sizeof(int32_t) * np);
    int32_t* done  = (int32_t*)malloc(sizeof(int32_t) * np);

    if ( (order == NULL) ||
         (done == NULL) )
    {
        free(order);
        free(done);
        free(spot);
        free(shape);

        return gt_internal_world_fail(_world, GT_ERR_MEMORY,
                                      "out of memory laying out");
    }

    uint32_t n_order = 0u;

    for (int pinned = 1; pinned >= 0; --pinned)
    {
        for (int32_t r = 0; r <= max_rank; ++r)
        {
            for (uint32_t p = 0u; p < np; ++p)
            {
                if ( (spot[p].fixed == pinned) &&
                     (places[p].rank == r) )
                {
                    order[n_order++] = (int32_t)p;
                }
            }
        }
    }

    struct gt_hex ring[1801];

    for (uint32_t k = 0u; k < n_order; ++k)
    {
        const int32_t p  = order[k];
        double        wx = 0.0;
        double        wz = 0.0;

        gt_internal_layout_turn(direction, spot[p].x, spot[p].y, &wx, &wz);

        // a named cell, not a compound literal: C++ has none
        struct gt_hex pinned = { 0, 0 };

        pinned.q = spot[p].pin_q;
        pinned.r = spot[p].pin_r;

        const struct gt_hex near = spot[p].fixed
                                       ? pinned
                                       : gt_hex_from_world(wx, wz);
        const uint32_t      n    = gt_hex_spiral(near.q, near.r,
                                                 spot[p].fixed ? 0 : 24, ring,
                                                 1801u);
        struct gt_hex       at   = near;

        for (uint32_t c = 0u; (c < n) && (c < 1801u); ++c)
        {
            int ok = 1;

            for (uint32_t d = 0u; (d < k) && ok; ++d)
            {
                const int32_t o = done[d];

                ok = (gt_hex_distance(ring[c].q, ring[c].r, places[o].q,
                                      places[o].r) >=
                      spot[p].radius + spot[o].radius + gap + 1);
            }

            if (ok)
            {
                at = ring[c];
                break;
            }
        }

        places[p].q      = at.q;
        places[p].r      = at.r;
        places[p].radius = spot[p].radius;

        double x = 0.0;
        double z = 0.0;

        gt_hex_to_world(at.q, at.r, &x, &z);
        places[p].x = (float)x;
        places[p].z = (float)z;
        done[k]     = p;
    }

    free(order);
    free(done);
    free(spot);

    // every footprint's hexes, by slot
    struct gt_hex disc[1801];

    for (uint32_t p = 0u; p < np; ++p)
    {
        const int32_t fp = gt_internal_footprint_of(_world, (int32_t)p);
        uint32_t      n  = 0u;

        places[p].first_slot = (int32_t)_world->slot_hexes.count;

        if (gt_internal_is_disc(fp))
        {
            n = gt_internal_disc_cells(fp, places[p].q, places[p].r,
                                       places[p].radius, disc);
        }
        else
        {
            n = (uint32_t)shape_count[p];

            for (uint32_t i = 0u; i < n; ++i)
            {
                disc[i].q = places[p].q + shape[shape_first[p] + (int32_t)i];
                disc[i].r = places[p].r +
                            shape[total + (uint32_t)shape_first[p] + i];
            }
        }

        for (uint32_t i = 0u; i < n; ++i)
        {
            int32_t* h = (int32_t*)gt_vec_push(&_world->slot_hexes);

            if (h == NULL)
            {
                free(shape);

                return gt_internal_world_fail(_world, GT_ERR_MEMORY,
                                              "out of memory laying out");
            }

            h[0] = disc[i].q;
            h[1] = disc[i].r;
        }

        places[p].slot_count = (int32_t)n;
    }

    free(shape);
    (void)max_tier;

    return gt_internal_layout_stations(_world);
}
