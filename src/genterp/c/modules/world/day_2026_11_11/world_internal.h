/*******************************************************************************
* genterp [c]                                                   world_internal.h
*
*   What the world's sources share and nothing else sees: the stages, and
* the helpers they read settings with.
*
*
* path:      /src/genterp/c/modules/world/day_2026_11_11/world_internal.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.11.10
*                                                            revised: 2026.11.10
*******************************************************************************/

#ifndef SRC_GENTERP_C_MODULES_WORLD_DAY_2026_11_11_WORLD_INTERNAL_H
#define SRC_GENTERP_C_MODULES_WORLD_DAY_2026_11_11_WORLD_INTERNAL_H 1

#include "../../../../../../inc/genterp/c/modules/world/day_2026_11_11/names.h"  // the day's names, apart from today's

// genterp
#include "../../../../../../inc/genterp/c/modules/world/day_2026_11_11/world.h"  // the world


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


#endif  // SRC_GENTERP_C_MODULES_WORLD_DAY_2026_11_11_WORLD_INTERNAL_H
