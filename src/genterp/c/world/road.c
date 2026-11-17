/*******************************************************************************
* genterp [c]                                                             road.c
*
*   The road, decor and route stages.
*
*   ROADS follow the graph's edges between places. Where the layout planned
* a trail between two places (layout.kind=trail), the road runs along it.
* Otherwise a road finds its way by A* over the cells, paying for every
* unit it climbs, for water and for crossing another place's footprint, and
* paying less on a road already laid, so roads share their way where they
* can. Required edges are laid first, so alternatives join them. A road
* over a river or a lake crosses on a bridge.
*   DECOR grows on open land: each biome's densities, scaled per instance,
* with more rock where it is hard or steep and fewer trees up high.
*   ROUTES are for views that draw no land: stations snapped to a coarse
* grid and lines that turn only at the angles a schematic map allows.
*
*
* path:      /src/genterp/c/world/road.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.11.10
*                                                            revised: 2026.11.12
*******************************************************************************/

#include "./world_internal.h"  // the stages

// std
#include <stdlib.h>  // malloc, calloc, free
#include <string.h>  // memset
// genterp
#include "../../../../inc/genterp/c/core/gt_math.h"  // gt_math_*
#include "../../../../inc/genterp/c/core/hex.h"      // gt_hex_*
#include "../../../../inc/genterp/c/core/random.h"   // gt_rng, gt_hash3


//==============================================================================
// 1.  THE EDGES BETWEEN PLACES
//==============================================================================

struct gt_internal_link
{
    int32_t edge;
    int32_t from;  // place
    int32_t to;    // place
    int32_t alt;
};

// the graph's edges that join two places, required ones first, then by the
// rank they reach, then in document order
static uint32_t
gt_internal_links(const struct gt_world*   _world,
                  struct gt_internal_link* _out)
{
    const struct gt_place* places = (const struct gt_place*)_world->places.data;
    uint32_t               n      = 0u;

    for (uint32_t e = 0u; e < gt_graph_edge_count(&_world->graph); ++e)
    {
        const struct gt_edge* edge = gt_graph_edge(&_world->graph, (int32_t)e);
        const int32_t         a    = gt_internal_place_of(_world, edge->from);
        const int32_t         b    = gt_internal_place_of(_world, edge->to);

        if ( (a < 0) ||
             (b < 0) ||
             (a == b) )
        {
            continue;
        }

        struct gt_internal_link link = { (int32_t)e, a, b, edge->alt };
        uint32_t                at   = n;

        // insertion, stable: every key differs by edge in the end
        while ( (at > 0u) &&
                ( (_out[at - 1u].alt > link.alt) ||
                  ( (_out[at - 1u].alt == link.alt) &&
                    (places[_out[at - 1u].to].rank > places[b].rank) ) ) )
        {
            _out[at] = _out[at - 1u];
            --at;
        }

        _out[at] = link;
        ++n;
    }

    return n;
}


//==============================================================================
// 2.  ROADS
//==============================================================================

struct gt_internal_heap
{
    int32_t* cell;
    double*  key;
    uint32_t count;
};

static void
gt_internal_heap_push(struct gt_internal_heap* _h,
                      int32_t                  _cell,
                      double                   _key)
{
    uint32_t i = _h->count++;

    _h->cell[i] = _cell;
    _h->key[i]  = _key;

    while (i > 0u)
    {
        const uint32_t p = (i - 1u) / 2u;

        if (_h->key[p] <= _h->key[i])
        {
            break;
        }

        const int32_t c = _h->cell[p];
        const double  k = _h->key[p];

        _h->cell[p] = _h->cell[i];
        _h->key[p]  = _h->key[i];
        _h->cell[i] = c;
        _h->key[i]  = k;
        i           = p;
    }

    return;
}

static int32_t
gt_internal_heap_pop(struct gt_internal_heap* _h)
{
    const int32_t top = _h->cell[0];

    --_h->count;
    _h->cell[0] = _h->cell[_h->count];
    _h->key[0]  = _h->key[_h->count];

    uint32_t i = 0u;

    for (;;)
    {
        const uint32_t l = 2u * i + 1u;
        const uint32_t r = l + 1u;
        uint32_t       m = i;

        if ( (l < _h->count) &&
             (_h->key[l] < _h->key[m]) )
        {
            m = l;
        }

        if ( (r < _h->count) &&
             (_h->key[r] < _h->key[m]) )
        {
            m = r;
        }

        if (m == i)
        {
            break;
        }

        const int32_t c = _h->cell[m];
        const double  k = _h->key[m];

        _h->cell[m] = _h->cell[i];
        _h->key[m]  = _h->key[i];
        _h->cell[i] = c;
        _h->key[i]  = k;
        i           = m;
    }

    return top;
}

// the cells of a straight line between two cells
static uint32_t
gt_internal_hex_line(int32_t  _aq,
                     int32_t  _ar,
                     int32_t  _bq,
                     int32_t  _br,
                     int32_t* _q,
                     int32_t* _r,
                     uint32_t _capacity)
{
    const int32_t n = gt_hex_distance(_aq, _ar, _bq, _br);
    uint32_t      w = 0u;

    for (int32_t i = 0; (i <= n) && (w < _capacity); ++i)
    {
        const double        t = (n == 0) ? 0.0 : (double)i / (double)n;
        const struct gt_hex h = gt_hex_round(
                                    (double)_aq + ((double)(_bq - _aq)) * t +
                                    1e-6,
                                    (double)_ar + ((double)(_br - _ar)) * t +
                                    1e-6);

        _q[w] = h.q;
        _r[w] = h.r;
        ++w;
    }

    return w;
}

// where a road runs over a cell: a bridge's deck over a river or a lake,
// just above the sea, else the ground
static double
gt_internal_road_top(const struct gt_world* _world,
                     const struct gt_cell*  _c,
                     int32_t                _cell)
{
    const double level = (double)((const float*)_world->levels.data)[_cell];

    if (_c->flags & (GT_CELL_RIVER | GT_CELL_LAKE | GT_CELL_BRIDGE))
    {
        return gt_math_max((double)_c->height, level + 0.35);
    }

    return (_c->flags & GT_CELL_WATER) ? 0.12 : (double)_c->height;
}

// the trail the layout planned between two places, or null; _reversed
// when it runs from the second to the first
static const struct gt_trail*
gt_internal_planned(const struct gt_world* _world,
                    int32_t                _from,
                    int32_t                _to,
                    int*                   _reversed)
{
    for (uint32_t t = 0u; t < _world->trails.count; ++t)
    {
        const struct gt_trail* tr = (const struct gt_trail*)gt_vec_at(
                                        &_world->trails, t);

        if (tr->kind == GT_TRAIL_SPUR)
        {
            continue;
        }

        if ( (tr->from == _from) &&
             (tr->to == _to) )
        {
            *_reversed = 0;

            return tr;
        }

        if ( (tr->from == _to) &&
             (tr->to == _from) )
        {
            *_reversed = 1;

            return tr;
        }
    }

    return NULL;
}

int32_t
gt_internal_roads(struct gt_world* _world)
{
    const struct gt_djin* R          = gt_genterp_djin(GT_DJIN_ROAD);
    const int32_t         alts       = gt_djin_bool(R, GT_ROAD_ALTERNATIVES,
                                                    NULL, 0u);
    const double          slope_cost = gt_djin_real(R, GT_ROAD_SLOPE_COST,
                                                    NULL, 0u);
    const double          water_cost = gt_djin_real(R, GT_ROAD_WATER_COST,
                                                    NULL, 0u);
    const double          site_cost  = gt_djin_real(R, GT_ROAD_SITE_COST,
                                                    NULL, 0u);
    const double          reuse      = gt_djin_real(R, GT_ROAD_REUSE, NULL,
                                                    0u);
    const double          heuristic  = gt_djin_real(R, GT_ROAD_HEURISTIC,
                                                    NULL, 0u);
    const double          lift       = gt_djin_real(R, GT_ROAD_LIFT, NULL, 0u);
    const int32_t         trail      = ((int32_t)gt_djin_int(
                                           gt_genterp_djin(GT_DJIN_LAYOUT),
                                           GT_LAYOUT_KIND, NULL, 0u) ==
                                        GT_LAYOUT_TRAIL);
    const int32_t         cross      = (int32_t)gt_djin_int(
                                           gt_genterp_djin(GT_DJIN_PATH),
                                           GT_PATH_CROSS, NULL, 0u);
    struct gt_cell*       cells      = (struct gt_cell*)_world->cells.data;
    const uint32_t        nc         = _world->cells.count;
    const struct gt_place* places    = (const struct gt_place*)
                                           _world->places.data;
    const int32_t*        slots      = (const int32_t*)_world->slots.data;
    const uint32_t        ne         = gt_graph_edge_count(&_world->graph);
    struct gt_internal_link* links   = (struct gt_internal_link*)malloc(
                                           sizeof(struct gt_internal_link) *
                                           (ne ? ne : 1u));
    double*               dist       = (double*)malloc(sizeof(double) *
                                                       (nc ? nc : 1u));
    int32_t*              came       = (int32_t*)malloc(sizeof(int32_t) *
                                                        (nc ? nc : 1u));
    unsigned char*        closed     = (unsigned char*)malloc(nc ? nc : 1u);
    int32_t*              path       = (int32_t*)malloc(sizeof(int32_t) *
                                                        (nc ? nc : 1u));
    struct gt_internal_heap heap;
    int32_t               chain[GT_INTERNAL_CHAIN];

    heap.cell  = (int32_t*)malloc(sizeof(int32_t) * (6u * nc + 8u));
    heap.key   = (double*)malloc(sizeof(double) * (6u * nc + 8u));
    heap.count = 0u;

    if ( (links == NULL) || (dist == NULL) || (came == NULL) ||
         (closed == NULL) || (path == NULL) || (heap.cell == NULL) ||
         (heap.key == NULL) )
    {
        free(links); free(dist); free(came); free(closed); free(path);
        free(heap.cell); free(heap.key);

        return gt_internal_world_fail(_world, GT_ERR_MEMORY,
                                      "out of memory laying roads");
    }

    const uint32_t nl     = gt_internal_links(_world, links);
    int32_t        status = GT_OK;

    for (uint32_t k = 0u; (k < nl) && (status == GT_OK); ++k)
    {
        const struct gt_internal_link* link = &links[k];
        const uint32_t                 n    = gt_world_edge_chain(
                                                  _world, link->edge, chain,
                                                  GT_INTERNAL_CHAIN);
        const int64_t                  kind = gt_djin_int(R, GT_ROAD_KIND,
                                                          chain, n);

        if ( (kind == 2) ||
             ( link->alt &&
               !alts ) )
        {
            continue;
        }

        const int32_t s = slots[places[link->from].first_slot];
        const int32_t g = slots[places[link->to].first_slot];

        if ( (s < 0) ||
             (g < 0) )
        {
            continue;
        }

        uint32_t               length   = 0u;
        int                    reversed = 0;
        const struct gt_trail* plan     = gt_internal_planned(_world,
                                                              link->from,
                                                              link->to,
                                                              &reversed);

        if (plan != NULL)
        {
            // along the trail: its footprints' hexes at either end
            const int32_t a_cell = gt_hex_map_get(
                                       &_world->index,
                                       reversed ? plan->to_q : plan->from_q,
                                       reversed ? plan->to_r : plan->from_r);
            const int32_t b_cell = gt_hex_map_get(
                                       &_world->index,
                                       reversed ? plan->from_q : plan->to_q,
                                       reversed ? plan->from_r : plan->to_r);

            if ( (a_cell < 0) ||
                 (b_cell < 0) )
            {
                continue;
            }

            path[length++] = a_cell;

            for (int32_t i = 0; i < plan->hex_count; ++i)
            {
                const int32_t  j = reversed ? plan->hex_count - 1 - i : i;
                const int32_t* h = (const int32_t*)gt_vec_at(
                                       &_world->trail_hexes,
                                       (uint32_t)(plan->first_hex + j));
                const int32_t  c = gt_hex_map_get(&_world->index, h[0], h[1]);

                if ( (c >= 0) &&
                     (length < nc) )
                {
                    path[length++] = c;
                }
            }

            if (length < nc)
            {
                path[length++] = b_cell;
            }
        }
        else if ( trail &&
                  (cross != 1) )
        {
            // the trail lays its own ways; an edge it left out has none
            continue;
        }
        else if (kind == 1)
        {
            // straight: the cells of a line
            int32_t*       lq = (int32_t*)malloc(sizeof(int32_t) * 2u * nc);
            const uint32_t m  = (lq == NULL)
                                    ? 0u
                                    : gt_internal_hex_line(
                                          cells[s].q, cells[s].r, cells[g].q,
                                          cells[g].r, lq, lq + nc, nc);

            for (uint32_t i = 0u; i < m; ++i)
            {
                const int32_t c = gt_hex_map_get(&_world->index, lq[i],
                                                 lq[nc + i]);

                if (c >= 0)
                {
                    path[length++] = c;
                }
            }

            free(lq);
        }
        else
        {
            // path: A* over the land
            for (uint32_t i = 0u; i < nc; ++i)
            {
                dist[i]   = 1e300;
                came[i]   = -1;
                closed[i] = 0u;
            }

            heap.count = 0u;
            dist[s]    = 0.0;
            gt_internal_heap_push(&heap, s, 0.0);

            while (heap.count > 0u)
            {
                const int32_t cur = gt_internal_heap_pop(&heap);

                if (cur == g)
                {
                    break;
                }

                if (closed[cur])
                {
                    continue;
                }

                closed[cur] = 1u;

                const double here = gt_math_max((double)cells[cur].height,
                                                0.0);

                for (int d = 0; d < 6; ++d)
                {
                    const int32_t j = gt_hex_map_get(
                                          &_world->index,
                                          cells[cur].q +
                                          GT_HEX_DIRECTIONS[d][0],
                                          cells[cur].r +
                                          GT_HEX_DIRECTIONS[d][1]);

                    if ( (j < 0) ||
                         closed[j] )
                    {
                        continue;
                    }

                    const struct gt_cell* c    = &cells[j];
                    double                cost = 1.0 + slope_cost *
                                                 gt_math_abs(
                                                     gt_math_max(
                                                         (double)c->height,
                                                         0.0) - here);

                    if (c->flags & GT_CELL_WATER)
                    {
                        cost += water_cost;
                    }

                    if ( (c->place >= 0)          &&
                         (c->place != link->from) &&
                         (c->place != link->to) )
                    {
                        cost += site_cost;
                    }

                    if (c->flags & GT_CELL_ROAD)
                    {
                        cost *= reuse;
                    }

                    const double nd = dist[cur] + cost;

                    if ( (nd < dist[j]) &&
                         (heap.count < 6u * nc + 8u) )
                    {
                        dist[j] = nd;
                        came[j] = cur;
                        gt_internal_heap_push(
                            &heap, j,
                            nd + (double)gt_hex_distance(c->q, c->r,
                                                         cells[g].q,
                                                         cells[g].r) *
                                 heuristic);
                    }
                }
            }

            if (came[g] < 0)
            {
                continue;
            }

            for (int32_t v = g; (v >= 0) && (length < nc); v = came[v])
            {
                path[length++] = v;

                if (v == s)
                {
                    break;
                }
            }

            // it was built backward
            for (uint32_t i = 0u; i < length / 2u; ++i)
            {
                const int32_t t       = path[i];
                path[i]               = path[length - 1u - i];
                path[length - 1u - i] = t;
            }
        }

        // only the stretch between the two plateaus
        uint32_t a = 0u;
        uint32_t b = (length > 0u) ? length - 1u : 0u;

        for (uint32_t i = 0u; i < length; ++i)
        {
            a = (cells[path[i]].place == link->from) ? i : a;
        }

        for (uint32_t i = length; i > 0u; --i)
        {
            if (cells[path[i - 1u]].place == link->to)
            {
                b = i - 1u;
            }
        }

        if ( (length < 2u) ||
             (b <= a) )
        {
            continue;
        }

        struct gt_road* road = (struct gt_road*)gt_vec_push(&_world->roads);

        if (road == NULL)
        {
            status = GT_ERR_MEMORY;
            break;
        }

        road->edge        = link->edge;
        road->from        = link->from;
        road->to          = link->to;
        road->alt         = link->alt;
        road->kind        = (int32_t)kind;
        road->first_point = (int32_t)_world->points.count;

        // footprints that touch: a short way over the seam
        if (b == a + 1u)
        {
            const struct gt_cell* c0 = &cells[path[a]];
            const struct gt_cell* c1 = &cells[path[b]];
            const double          t  = gt_math_max(
                                           gt_internal_road_top(_world, c0,
                                                                path[a]),
                                           gt_internal_road_top(_world, c1,
                                                                path[b])) +
                                       lift;

            for (int e = 0; e < 2; ++e)
            {
                const float f = e ? 0.75f : 0.25f;
                float*      p = (float*)gt_vec_push(&_world->points);

                if (p == NULL)
                {
                    status = GT_ERR_MEMORY;
                    break;
                }

                p[0] = c0->x + (c1->x - c0->x) * f;
                p[1] = (float)t;
                p[2] = c0->z + (c1->z - c0->z) * f;
            }

            road->point_count = (int32_t)_world->points.count -
                                road->first_point;
            continue;
        }

        // a point at each cell's center and each crossing's middle
        for (uint32_t i = a; i < b; ++i)
        {
            const struct gt_cell* c0 = &cells[path[i]];
            const struct gt_cell* c1 = &cells[path[i + 1u]];
            const double          t0 = gt_internal_road_top(_world, c0,
                                                            path[i]) + lift;
            const double          t1 = gt_internal_road_top(_world, c1,
                                                            path[i + 1u]) +
                                       lift;

            if (i > a)
            {
                float* p = (float*)gt_vec_push(&_world->points);

                if (p == NULL)
                {
                    status = GT_ERR_MEMORY;
                    break;
                }

                p[0] = c0->x;
                p[1] = (float)t0;
                p[2] = c0->z;
            }

            float* m = (float*)gt_vec_push(&_world->points);

            if (m == NULL)
            {
                status = GT_ERR_MEMORY;
                break;
            }

            m[0] = (c0->x + c1->x) * 0.5f;
            m[1] = (float)gt_math_max(t0, t1);
            m[2] = (c0->z + c1->z) * 0.5f;
        }

        road->point_count = (int32_t)_world->points.count - road->first_point;

        for (uint32_t i = a + 1u; i < b; ++i)
        {
            cells[path[i]].flags |= GT_CELL_ROAD;

            // over a river or a lake: a bridge
            if (cells[path[i]].flags & (GT_CELL_RIVER | GT_CELL_LAKE))
            {
                cells[path[i]].flags |= GT_CELL_BRIDGE;
            }
        }
    }

    free(links); free(dist); free(came); free(closed); free(path);
    free(heap.cell); free(heap.key);

    return (status == GT_OK)
               ? GT_OK
               : gt_internal_world_fail(_world, status,
                                        "out of memory laying roads");
}


//==============================================================================
// 3.  DECOR
//==============================================================================

static int32_t
gt_internal_put_prop(struct gt_world*      _world,
                     struct gt_rng*        _rng,
                     int32_t               _type,
                     int32_t               _cell,
                     const struct gt_cell* _c,
                     double                _spread,
                     double                _scale_min,
                     double                _scale_max)
{
    struct gt_prop* p = (struct gt_prop*)gt_vec_push(&_world->props);

    if (p == NULL)
    {
        return GT_ERR_MEMORY;
    }

    const double angle  = gt_rng_real(_rng) * GT_MATH_TAU;
    const double radius = gt_math_sqrt(gt_rng_real(_rng)) * _spread;

    p->type     = _type;
    p->cell     = _cell;
    p->x        = (float)((double)_c->x + gt_math_cos(angle) * radius);
    p->z        = (float)((double)_c->z + gt_math_sin(angle) * radius);
    p->y        = _c->height;
    p->scale    = (float)gt_math_lerp(_scale_min, _scale_max,
                                      gt_rng_real(_rng));
    p->rotation = (float)(gt_rng_real(_rng) * GT_MATH_TAU);
    p->tint     = (float)gt_rng_real(_rng);

    return GT_OK;
}

int32_t
gt_internal_decor(struct gt_world* _world,
                  uint64_t         _seed)
{
    const struct gt_djin* D          = gt_genterp_djin(GT_DJIN_DECOR);
    const struct gt_djin* B          = gt_genterp_djin(GT_DJIN_BIOME);
    const uint64_t        seed       = gt_internal_stage_seed(D,
                                                              GT_DECOR_SEED,
                                                              _seed, "decor");
    const uint32_t        seed32     = (uint32_t)(seed >> 32);
    const double          treeline   = gt_djin_real(D, GT_DECOR_TREELINE,
                                                    NULL, 0u);
    const double          scale_min  = gt_djin_real(D, GT_DECOR_SCALE_MIN,
                                                    NULL, 0u);
    const double          scale_max  = gt_djin_real(D, GT_DECOR_SCALE_MAX,
                                                    NULL, 0u);
    const double          spread     = gt_djin_real(D, GT_DECOR_SPREAD, NULL,
                                                    0u);
    const double          rock_hard  = gt_djin_real(D,
                                                    GT_DECOR_ROCK_DIFFICULTY,
                                                    NULL, 0u);
    const double          rock_steep = gt_djin_real(D, GT_DECOR_ROCK_STEEP,
                                                    NULL, 0u);
    const double          cluster    = gt_djin_real(D, GT_DECOR_CLUSTER, NULL,
                                                    0u);
    const int32_t         clear      = gt_djin_bool(D, GT_DECOR_CLEAR_ROADS,
                                                    NULL, 0u);
    static const int32_t  ROWS[GT_PROP_TYPES] =
    {
        GT_BIOME_TREE, GT_BIOME_PINE, GT_BIOME_BUSH, GT_BIOME_FLOWER,
        GT_BIOME_ROCK, GT_BIOME_CACTUS, GT_BIOME_REED
    };
    double                density[GT_BIOMES][GT_PROP_TYPES];
    int32_t               chain[GT_INTERNAL_CHAIN];

    for (uint32_t b = 0u; b < GT_BIOMES; ++b)
    {
        for (int32_t t = 0; t < GT_PROP_TYPES; ++t)
        {
            density[b][t] = gt_djin_named_real(B, (uint32_t)ROWS[t], b);
        }
    }

    for (uint32_t i = 0u; i < _world->cells.count; ++i)
    {
        const struct gt_cell* c = (const struct gt_cell*)gt_vec_at(
                                      &_world->cells, i);

        if ( (c->flags & (GT_CELL_WATER | GT_CELL_PLAZA | GT_CELL_SNOW |
                          GT_CELL_SAND | GT_CELL_TRAIL | GT_CELL_ICE |
                          GT_CELL_LAVA | GT_CELL_BRIDGE)) ||
             ( clear &&
               (c->flags & GT_CELL_ROAD) ) )
        {
            continue;
        }

        // standing water beside it: reeds grow there
        int wet = 0;

        for (int d = 0; (d < 6) && !wet; ++d)
        {
            const int32_t j = gt_hex_map_get(&_world->index,
                                             c->q + GT_HEX_DIRECTIONS[d][0],
                                             c->r + GT_HEX_DIRECTIONS[d][1]);

            wet = (j >= 0) &&
                  ( ((const struct gt_cell*)gt_vec_at(&_world->cells,
                                                      (uint32_t)j))->flags &
                    (GT_CELL_LAKE | GT_CELL_RIVER) );
        }

        const uint32_t n     = gt_world_cell_chain(_world, (int32_t)i, chain,
                                                   GT_INTERNAL_CHAIN);
        const double   scale = gt_djin_real(D, GT_DECOR_DENSITY, chain, n);

        if (scale <= 0.0)
        {
            continue;
        }

        struct gt_rng rng;

        gt_rng_seed(&rng, (uint64_t)gt_hash3(c->q, c->r, seed32 + 7u));

        for (int32_t t = 0; t < GT_PROP_TYPES; ++t)
        {
            double p = density[c->biome][t] * scale;

            if (t == GT_PROP_ROCK)
            {
                p += (double)c->difficulty * rock_hard +
                     (((double)c->steep > 0.75) ? rock_steep : 0.0);
            }

            if ( ( (t == GT_PROP_TREE) ||
                   (t == GT_PROP_PINE) ||
                   (t == GT_PROP_BUSH) ) &&
                 ((double)c->height > treeline) )
            {
                p *= 0.08;
            }

            if ( ((double)c->steep > 1.2) &&
                 (t != GT_PROP_ROCK) )
            {
                p *= 0.3;
            }

            if (t == GT_PROP_REED)
            {
                p += ((c->flags & GT_CELL_MARSH) ? 0.55 : 0.0) +
                     (wet ? 0.18 : 0.0);
            }
            else if ( (c->flags & GT_CELL_MARSH) &&
                      (t != GT_PROP_BUSH) )
            {
                p *= 0.4;
            }

            if (gt_rng_real(&rng) >= p)
            {
                continue;
            }

            if (gt_internal_put_prop(_world, &rng, t, (int32_t)i, c, spread,
                                     scale_min, scale_max) != GT_OK)
            {
                return gt_internal_world_fail(_world, GT_ERR_MEMORY,
                                              "out of memory growing props");
            }

            // thick woods: company for a tree; flowers grow in patches
            if ( (t == GT_PROP_TREE) &&
                 (density[c->biome][t] >= 0.5) )
            {
                for (int k = 0; k < 2; ++k)
                {
                    if ( (gt_rng_real(&rng) < cluster * (k ? 0.5 : 1.0)) &&
                         (gt_internal_put_prop(_world, &rng, t, (int32_t)i, c,
                                               spread, scale_min,
                                               scale_max) != GT_OK) )
                    {
                        return gt_internal_world_fail(_world, GT_ERR_MEMORY,
                                                      "out of memory growing "
                                                      "props");
                    }
                }
            }
            else if ( (t == GT_PROP_FLOWER) &&
                      (gt_rng_real(&rng) < 0.6) &&
                      (gt_internal_put_prop(_world, &rng, t, (int32_t)i, c,
                                            spread, scale_min,
                                            scale_max) != GT_OK) )
            {
                return gt_internal_world_fail(_world, GT_ERR_MEMORY,
                                              "out of memory growing props");
            }
        }
    }

    return GT_OK;
}


//==============================================================================
// 4.  ROUTES
//==============================================================================

static int32_t
gt_internal_route_point(struct gt_world* _world,
                        double           _x,
                        double           _z)
{
    float* p = (float*)gt_vec_push(&_world->route_points);

    if (p == NULL)
    {
        return GT_ERR_MEMORY;
    }

    p[0] = (float)_x;
    p[1] = (float)_z;

    return GT_OK;
}

static double
gt_internal_sign(double _v)
{
    return (_v > 0.0) ? 1.0 : (_v < 0.0) ? -1.0 : 0.0;
}

int32_t
gt_internal_routes(struct gt_world* _world)
{
    const struct gt_djin*  RT      = gt_genterp_djin(GT_DJIN_ROUTE);
    const double           spacing = gt_djin_real(RT, GT_ROUTE_GRID, NULL,
                                                  0u) * GT_MATH_SQRT3;
    const int32_t          angles  = (int32_t)gt_djin_int(RT, GT_ROUTE_ANGLES,
                                                          NULL, 0u);
    const int32_t          late    = (int32_t)gt_djin_int(RT, GT_ROUTE_BEND,
                                                          NULL, 0u);
    const struct gt_place* places  = (const struct gt_place*)
                                         _world->places.data;
    const uint32_t         np      = _world->places.count;
    float*                 st      = (float*)_world->stations.data;

    // stations: each place snapped to the grid, a free point if taken
    for (uint32_t p = 0u; p < np; ++p)
    {
        const double gx = gt_math_floor((double)places[p].x / spacing + 0.5);
        const double gz = gt_math_floor((double)places[p].z / spacing + 0.5);
        double       bx = gx;
        double       bz = gz;
        int          ok = 0;

        for (int32_t k = 0; (k <= 8) && !ok; ++k)
        {
            for (int32_t dz = -k; (dz <= k) && !ok; ++dz)
            {
                for (int32_t dx = -k; (dx <= k) && !ok; ++dx)
                {
                    if ( (dx != -k) && (dx != k) &&
                         (dz != -k) && (dz != k) )
                    {
                        continue;
                    }

                    int free_spot = 1;

                    for (uint32_t o = 0u; (o < p) && free_spot; ++o)
                    {
                        free_spot = !( ((double)st[2u * o] ==
                                        (gx + dx) * spacing) &&
                                       ((double)st[2u * o + 1u] ==
                                        (gz + dz) * spacing) );
                    }

                    if (free_spot)
                    {
                        bx = gx + dx;
                        bz = gz + dz;
                        ok = 1;
                    }
                }
            }
        }

        st[2u * p]      = (float)(bx * spacing);
        st[2u * p + 1u] = (float)(bz * spacing);
    }

    // lines: one per edge between places, bent at the angles allowed
    const uint32_t           ne    = gt_graph_edge_count(&_world->graph);
    struct gt_internal_link* links = (struct gt_internal_link*)malloc(
                                         sizeof(struct gt_internal_link) *
                                         (ne ? ne : 1u));

    if (links == NULL)
    {
        return gt_internal_world_fail(_world, GT_ERR_MEMORY,
                                      "out of memory drawing routes");
    }

    const uint32_t nl = gt_internal_links(_world, links);

    for (uint32_t k = 0u; k < nl; ++k)
    {
        const struct gt_internal_link* link = &links[k];
        const double ax = (double)st[2u * (uint32_t)link->from];
        const double az = (double)st[2u * (uint32_t)link->from + 1u];
        const double bx = (double)st[2u * (uint32_t)link->to];
        const double bz = (double)st[2u * (uint32_t)link->to + 1u];
        const double dx = bx - ax;
        const double dz = bz - az;
        double       cx = ax;
        double       cz = az;

        if (angles == 1)
        {
            // orthogonal: one right angle
            cx = late ? ax : bx;
            cz = late ? bz : az;
        }
        else if (angles == 0)
        {
            // octilinear: a diagonal and a straight
            const double d = gt_math_min(gt_math_abs(dx), gt_math_abs(dz));

            cx = late ? bx - gt_internal_sign(dx) * d
                      : ax + gt_internal_sign(dx) * d;
            cz = late ? bz - gt_internal_sign(dz) * d
                      : az + gt_internal_sign(dz) * d;
        }

        struct gt_route* route = (struct gt_route*)gt_vec_push(
                                     &_world->routes);

        if (route == NULL)
        {
            free(links);

            return gt_internal_world_fail(_world, GT_ERR_MEMORY,
                                          "out of memory drawing routes");
        }

        route->edge        = link->edge;
        route->from        = link->from;
        route->to          = link->to;
        route->alt         = link->alt;
        route->line        = (places[link->to].area >= 0)
                                 ? places[link->to].area
                                 : places[link->from].area;
        route->first_point = (int32_t)_world->route_points.count;

        // its place among lines already joining the same two stations
        route->offset = 0;

        for (uint32_t o = 0u; o + 1u < _world->routes.count; ++o)
        {
            const struct gt_route* other = (const struct gt_route*)gt_vec_at(
                                               &_world->routes, o);

            route->offset += ( ( (other->from == link->from) &&
                                 (other->to == link->to) ) ||
                               ( (other->from == link->to) &&
                                 (other->to == link->from) ) ) ? 1 : 0;
        }

        int32_t status = gt_internal_route_point(_world, ax, az);

        if ( (status == GT_OK) &&
             (angles != 2) &&
             ( (cx != ax) || (cz != az) ) &&
             ( (cx != bx) || (cz != bz) ) )
        {
            status = gt_internal_route_point(_world, cx, cz);
        }

        if (status == GT_OK)
        {
            status = gt_internal_route_point(_world, bx, bz);
        }

        if (status != GT_OK)
        {
            free(links);

            return gt_internal_world_fail(_world, GT_ERR_MEMORY,
                                          "out of memory drawing routes");
        }

        route->point_count = (int32_t)_world->route_points.count -
                             route->first_point;
    }

    free(links);

    return GT_OK;
}
