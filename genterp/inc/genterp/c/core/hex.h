/*******************************************************************************
* genterp [c]                                                              hex.h
*
*   The hex grid every genterp world lives on: pointy-top cells in axial
* coordinates (q, r), circumradius 1, so a cell's center is at x = sqrt(3)
* (q + r/2), z = 3r/2. Distances, rounding a point to its cell, the spiral
* that numbers a cluster from its center outward -- the "concentric hexes" a
* site's tiles sit on -- and a map from coordinates to an index.
*
*
* path:      /inc/genterp/c/core/hex.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.11.10
*                                                            revised: 2026.11.10
*******************************************************************************/

#ifndef GENTERP_C_CORE_HEX_H
#define GENTERP_C_CORE_HEX_H 1

/*
TABLE OF CONTENTS
=================
1.  CELLS
    -----
    1.  gt_hex
    2.  GT_HEX_DIRECTIONS
    3.  Geometry
    4.  Clusters
2.  THE HEX MAP
    -----------
    1.  gt_hex_map
    2.  Using it
*/

// std
#include <stddef.h>  // size_t
// genterp
#include "../genterp.h"  // framework root
// re_std
#include <re_std/c/cstdint/dstdint.h>  // int32_t, uint32_t


D_EXTERN_C_BEGIN


//==============================================================================
// 1.  CELLS
//==============================================================================


// 1.1    gt_hex
//------------------------------------------------------------------------------
// 1.1.1
// gt_hex
//   struct: a cell's axial coordinates.
struct gt_hex
{
    int32_t q;
    int32_t r;
};

// 1.2    GT_HEX_DIRECTIONS
//------------------------------------------------------------------------------
// 1.2.1
// GT_HEX_DIRECTIONS
//   constant: the six neighbours' offsets, counter-clockwise from east.
extern const int32_t GT_HEX_DIRECTIONS[6][2];

// 1.3    Geometry
//------------------------------------------------------------------------------

// a cell's center in world units
void          gt_hex_to_world(int32_t _q,
                              int32_t _r,
                              double* _x,
                              double* _z);
// the cell a point lies in
struct gt_hex gt_hex_from_world(double _x,
                                double _z);
// the cell nearest fractional axial coordinates
struct gt_hex gt_hex_round(double _q,
                           double _r);
// steps between two cells
int32_t       gt_hex_distance(int32_t _aq,
                              int32_t _ar,
                              int32_t _bq,
                              int32_t _br);

// 1.4    Clusters
//------------------------------------------------------------------------------

// cells in a cluster of radius _radius: 1, 7, 19, 37, ...
uint32_t gt_hex_cluster_size(int32_t _radius);
// the least radius whose cluster holds _count cells
int32_t  gt_hex_radius_for(uint32_t _count);

/**
 * @brief The cells of a cluster, center first and then ring after ring, each
 *        ring counter-clockwise from its south-west corner: the order a
 *        site's tiles take.
 *
 * @param[in]  _q         the center's q.
 * @param[in]  _r         the center's r.
 * @param[in]  _radius    the cluster's radius.
 * @param[out] _out       where; may be null when _capacity is 0.
 * @param[in]  _capacity  its room.
 * @return how many cells the cluster has, whether or not they fitted.
 */
uint32_t gt_hex_spiral(int32_t        _q,
                       int32_t        _r,
                       int32_t        _radius,
                       struct gt_hex* _out,
                       uint32_t       _capacity);


//==============================================================================
// 2.  THE HEX MAP
//==============================================================================


// 2.1    gt_hex_map
//------------------------------------------------------------------------------
// 2.1.1
// gt_hex_map
//   struct: an open-addressing map from a cell to an index. It is only ever
// looked up, never iterated, so its order cannot reach a world.
struct gt_hex_map
{
    int32_t* keys;      // q and r, interleaved
    int32_t* values;    // -1 for an empty slot
    uint32_t capacity;  // a power of two
    uint32_t count;
};

// 2.2    Using it
//------------------------------------------------------------------------------

// makes an empty map with room for at least _expected cells; GT_ERR_MEMORY
int32_t gt_hex_map_init(struct gt_hex_map* _map,
                        uint32_t           _expected);
// sets a cell's index, growing as needed; GT_ERR_MEMORY
int32_t gt_hex_map_put(struct gt_hex_map* _map,
                       int32_t            _q,
                       int32_t            _r,
                       int32_t            _value);
// a cell's index, or -1
int32_t gt_hex_map_get(const struct gt_hex_map* _map,
                       int32_t                  _q,
                       int32_t                  _r);
// empties it, keeping its room
void    gt_hex_map_clear(struct gt_hex_map* _map);
// frees it
void    gt_hex_map_free(struct gt_hex_map* _map);


D_EXTERN_C_END


#endif  // GENTERP_C_CORE_HEX_H
