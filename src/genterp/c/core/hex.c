/*******************************************************************************
* genterp [c]                                                              hex.c
*
*   Axial hex geometry and the hex map.
*
*
* path:      /src/genterp/c/core/hex.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.11.10
*                                                            revised: 2026.11.10
*******************************************************************************/

#include "../../../../inc/genterp/c/core/hex.h"  // corresponding header

// std
#include <stdlib.h>  // malloc, free
// genterp
#include "../../../../inc/genterp/c/core/gt_math.h"  // GT_MATH_SQRT3, round
#include "../../../../inc/genterp/c/core/random.h"   // gt_hash3


//==============================================================================
// 1.  CELLS
//==============================================================================

const int32_t GT_HEX_DIRECTIONS[6][2] =
{
    {  1,  0 }, {  1, -1 }, {  0, -1 }, { -1,  0 }, { -1,  1 }, {  0,  1 }
};

void
gt_hex_to_world(int32_t _q,
                int32_t _r,
                double* _x,
                double* _z)
{
    *_x = GT_MATH_SQRT3 * ((double)_q + (double)_r * 0.5);
    *_z = 1.5 * (double)_r;

    return;
}

/*
gt_hex_round
  Round all three cube coordinates, then fix the one that moved most, so the
three still sum to zero.
*/
struct gt_hex
gt_hex_round(double _q,
             double _r)
{
    const double s  = -_q - _r;
    double       rq = gt_math_floor(_q + 0.5);
    double       rr = gt_math_floor(_r + 0.5);
    const double rs = gt_math_floor(s + 0.5);
    const double dq = gt_math_abs(rq - _q);
    const double dr = gt_math_abs(rr - _r);
    const double ds = gt_math_abs(rs - s);

    if ( (dq > dr) &&
         (dq > ds) )
    {
        rq = -rr - rs;
    }
    else if (dr > ds)
    {
        rr = -rq - rs;
    }

    struct gt_hex h;

    h.q = (int32_t)rq;
    h.r = (int32_t)rr;

    return h;
}

struct gt_hex
gt_hex_from_world(double _x,
                  double _z)
{
    return gt_hex_round(GT_MATH_SQRT3 / 3.0 * _x - _z / 3.0,
                        (2.0 / 3.0) * _z);
}

int32_t
gt_hex_distance(int32_t _aq,
                int32_t _ar,
                int32_t _bq,
                int32_t _br)
{
    const int32_t dq = _aq - _bq;
    const int32_t dr = _ar - _br;
    const int32_t ds = dq + dr;

    return ((dq < 0 ? -dq : dq) + (dr < 0 ? -dr : dr) +
            (ds < 0 ? -ds : ds)) / 2;
}

uint32_t
gt_hex_cluster_size(int32_t _radius)
{
    return (_radius < 0)
               ? 0u
               : 1u + 3u * (uint32_t)_radius * (uint32_t)(_radius + 1);
}

int32_t
gt_hex_radius_for(uint32_t _count)
{
    int32_t k = 0;

    while (gt_hex_cluster_size(k) < _count)
    {
        ++k;
    }

    return k;
}

uint32_t
gt_hex_spiral(int32_t        _q,
              int32_t        _r,
              int32_t        _radius,
              struct gt_hex* _out,
              uint32_t       _capacity)
{
    uint32_t n = 0u;

    if (n < _capacity)
    {
        _out[n].q = _q;
        _out[n].r = _r;
    }

    ++n;

    // ring k starts k steps south-west and walks each side
    for (int32_t k = 1; k <= _radius; ++k)
    {
        int32_t cq = _q + GT_HEX_DIRECTIONS[4][0] * k;
        int32_t cr = _r + GT_HEX_DIRECTIONS[4][1] * k;

        for (int32_t side = 0; side < 6; ++side)
        {
            for (int32_t step = 0; step < k; ++step)
            {
                if (n < _capacity)
                {
                    _out[n].q = cq;
                    _out[n].r = cr;
                }

                ++n;
                cq += GT_HEX_DIRECTIONS[side][0];
                cr += GT_HEX_DIRECTIONS[side][1];
            }
        }
    }

    return n;
}


//==============================================================================
// 2.  THE HEX MAP
//==============================================================================

static uint32_t
gt_internal_hex_map_slot(const struct gt_hex_map* _map,
                         int32_t                  _q,
                         int32_t                  _r)
{
    const uint32_t mask = _map->capacity - 1u;
    uint32_t       slot = gt_hash3(_q, _r, 0x51f0u) & mask;

    // linear probing to the key or an empty slot
    while ( (_map->values[slot] != -1) &&
            ( (_map->keys[2u * slot] != _q) ||
              (_map->keys[2u * slot + 1u] != _r) ) )
    {
        slot = (slot + 1u) & mask;
    }

    return slot;
}

int32_t
gt_hex_map_init(struct gt_hex_map* _map,
                uint32_t           _expected)
{
    uint32_t capacity = 16u;

    while (capacity < _expected * 2u)
    {
        capacity *= 2u;
    }

    _map->keys     = (int32_t*)malloc(sizeof(int32_t) * 2u * capacity);
    _map->values   = (int32_t*)malloc(sizeof(int32_t) * capacity);
    _map->capacity = capacity;
    _map->count    = 0u;

    if ( (_map->keys == NULL) ||
         (_map->values == NULL) )
    {
        gt_hex_map_free(_map);

        return GT_ERR_MEMORY;
    }

    gt_hex_map_clear(_map);

    return GT_OK;
}

static int32_t
gt_internal_hex_map_grow(struct gt_hex_map* _map)
{
    struct gt_hex_map bigger;

    if (gt_hex_map_init(&bigger, _map->capacity) != GT_OK)
    {
        return GT_ERR_MEMORY;
    }

    for (uint32_t i = 0u; i < _map->capacity; ++i)
    {
        if (_map->values[i] != -1)
        {
            const uint32_t slot = gt_internal_hex_map_slot(
                                      &bigger,
                                      _map->keys[2u * i],
                                      _map->keys[2u * i + 1u]);

            bigger.keys[2u * slot]      = _map->keys[2u * i];
            bigger.keys[2u * slot + 1u] = _map->keys[2u * i + 1u];
            bigger.values[slot]         = _map->values[i];
            ++bigger.count;
        }
    }

    gt_hex_map_free(_map);
    *_map = bigger;

    return GT_OK;
}

int32_t
gt_hex_map_put(struct gt_hex_map* _map,
               int32_t            _q,
               int32_t            _r,
               int32_t            _value)
{
    // keep the load under one half
    if ( ((_map->count + 1u) * 2u > _map->capacity) &&
         (gt_internal_hex_map_grow(_map) != GT_OK) )
    {
        return GT_ERR_MEMORY;
    }

    const uint32_t slot = gt_internal_hex_map_slot(_map, _q, _r);

    if (_map->values[slot] == -1)
    {
        ++_map->count;
    }

    _map->keys[2u * slot]      = _q;
    _map->keys[2u * slot + 1u] = _r;
    _map->values[slot]         = _value;

    return GT_OK;
}

int32_t
gt_hex_map_get(const struct gt_hex_map* _map,
               int32_t                  _q,
               int32_t                  _r)
{
    if (_map->capacity == 0u)
    {
        return -1;
    }

    return _map->values[gt_internal_hex_map_slot(_map, _q, _r)];
}

void
gt_hex_map_clear(struct gt_hex_map* _map)
{
    for (uint32_t i = 0u; i < _map->capacity; ++i)
    {
        _map->values[i] = -1;
    }

    _map->count = 0u;

    return;
}

void
gt_hex_map_free(struct gt_hex_map* _map)
{
    free(_map->keys);
    free(_map->values);
    _map->keys     = NULL;
    _map->values   = NULL;
    _map->capacity = 0u;
    _map->count    = 0u;

    return;
}
