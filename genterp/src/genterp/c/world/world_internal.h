/*******************************************************************************
* genterp [c]                                                   world_internal.h
*
*   What the world's sources share and nothing else sees: the stages, and
* the helpers they read settings with.
*
*
* path:      /src/genterp/c/world/world_internal.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.11.10
*                                                            revised: 2026.11.10
*******************************************************************************/

#ifndef GENTERP_SRC_GENTERP_C_WORLD_INTERNAL_H
#define GENTERP_SRC_GENTERP_C_WORLD_INTERNAL_H 1

// genterp
#include "../../../../inc/genterp/c/world/world.h"  // the world


// the deepest chain a vertex has
#define GT_INTERNAL_CHAIN 32u

// the stages, in the order gt_world_generate runs them
int32_t  gt_internal_layout(struct gt_world* _world,
                            uint64_t         _seed);
int32_t  gt_internal_terrain(struct gt_world* _world,
                             uint64_t         _seed,
                             int32_t          _stages);
int32_t  gt_internal_roads(struct gt_world* _world);
int32_t  gt_internal_decor(struct gt_world* _world,
                           uint64_t         _seed);
int32_t  gt_internal_routes(struct gt_world* _world);
int32_t  gt_internal_cosmos(struct gt_world* _world,
                            uint64_t         _seed);

// layout.kind=trail: places, footprints and trails laid hex by hex
// (path.c); after the ranks, tiers and footprint radii are known
int32_t  gt_internal_trail_layout(struct gt_world* _world,
                                  uint64_t         _seed);
// a place's footprint hexes, relative to (0, 0), by slot: the shape
// path.footprint asks for, heading _heading (radians); how many were made
// (its slot count); _radius gets the farthest one's distance (path.c)
uint32_t gt_internal_footprint_shape(const struct gt_world* _world,
                                     int32_t                _place,
                                     int32_t                _count,
                                     double                 _heading,
                                     uint64_t               _seed,
                                     int32_t*               _q,
                                     int32_t*               _r,
                                     int32_t*               _radius);
// the footprint a place takes (enum gt_footprint): a gate's is a cluster
int32_t  gt_internal_footprint_of(const struct gt_world* _world,
                                  int32_t                _place);
// whether a footprint is a hexagon (a cluster or a coil)
int      gt_internal_is_disc(int32_t _footprint);
// a hexagon footprint's cells, in slot order (a coil's wound as one
// chain); at most 1801
uint32_t gt_internal_disc_cells(int32_t        _footprint,
                                int32_t        _q,
                                int32_t        _r,
                                int32_t        _radius,
                                struct gt_hex* _out);
// the feature stage, run within the terrain once the course's own ground
// is set and before slopes and colors are worked out (feature.c); _step
// is terrain.step
int32_t  gt_internal_features(struct gt_world* _world,
                              uint64_t         _seed,
                              double           _step);

// a name of two or three syllables, from a seed and two numbers
void     gt_internal_made_name(uint32_t _seed,
                               int32_t  _a,
                               int32_t  _b,
                               char*    _out,
                               size_t   _capacity);

// a stage's seed: its own row named "world" (-1) draws from the world's
uint64_t gt_internal_stage_seed(const struct gt_djin* _djin,
                                uint32_t              _row,
                                uint64_t              _world_seed,
                                const char*           _salt);
// "#rrggbb" or "#rgb" as 0xRRGGBB; _fallback for anything else
uint32_t gt_internal_color(const char* _text,
                           uint32_t    _fallback);
// a place's vertex chain
uint32_t gt_internal_place_chain(const struct gt_world* _world,
                                 int32_t                _place,
                                 int32_t*               _chain);
// the place a vertex stands at: its own, or its site's; -1 for none
int32_t  gt_internal_place_of(const struct gt_world* _world,
                              int32_t                _vertex);
// fails a world with a reason
int32_t  gt_internal_world_fail(struct gt_world* _world,
                                int32_t          _status,
                                const char*      _message);


#endif  // GENTERP_SRC_GENTERP_C_WORLD_INTERNAL_H
