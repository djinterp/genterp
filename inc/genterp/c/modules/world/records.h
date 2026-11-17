/*******************************************************************************
* genterp [c/modules/world]                                            records.h
*
*   What a world holds, as tables a host can read without this header: each
* of a world's eighteen tables by a number, with its name, its rows and the
* field list (kit/record.h) of one row. A list says every byte of its row,
* so a host that has the list has the layout, and the world's hash is taken
* through the lists, a field at a time, low byte first.
*   VERSION 1'S HASH is FNV-1a in 32 bits over thirteen of the tables, one
* after another with no count between them, in the order of
* gt_world_table's first thirteen names; a cell's `instance` is fed as -1,
* being a name's place and no part of the land. That is the value every
* pinned world has, and it is what gt_world_hash_records feeds. The five
* tables after them are outside it.
*
*
* path:      /inc/genterp/c/modules/world/records.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.11.16
*******************************************************************************/

#ifndef GENTERP_C_MODULES_WORLD_RECORDS_H
#define GENTERP_C_MODULES_WORLD_RECORDS_H 1

/*
TABLE OF CONTENTS
=================
1.  TABLES
    ------
    1.  gt_world_table
    2.  GT_WORLD_TABLES_HASHED
    3.  gt_world_table_name
    4.  gt_world_table_record
    5.  gt_world_table_rows
    6.  gt_world_tables_check
    7.  gt_world_gifts, gt_world_as_tables
2.  THE HASH
    --------
    1.  gt_world_hash_records, gt_world_hash_tables
    2.  gt_world_refusal
*/

// std
#include <stdbool.h>  // bool
#include <stddef.h>   // size_t
// genterp
#include "../../kit/hash.h"     // dj_hash
#include "../../kit/record.h"   // dj_record
#include "../../kit/table.h"    // dj_table, dj_tables
#include "../../stem.h"         // gt_gift
#include "../../world/world.h"  // gt_world, gt_vec
// re_std
#include <re_std/c/cstdint/dstdint.h>  // int32_t, uint32_t


//==============================================================================
// 1.  TABLES
//==============================================================================


// 1.1    gt_world_table
//------------------------------------------------------------------------------

// gt_world_table
//   enum: a world's tables. The first thirteen, in this order, are what
// version 1's hash reads.
enum gt_world_table
{
    GT_WORLD_TABLE_CELLS         = 0,
    GT_WORLD_TABLE_PLACES        = 1,
    GT_WORLD_TABLE_POINTS        = 2,   // roads' points: x, y, z
    GT_WORLD_TABLE_PROPS         = 3,
    GT_WORLD_TABLE_ROUTE_POINTS  = 4,   // x, z
    GT_WORLD_TABLE_BODIES        = 5,
    GT_WORLD_TABLE_FACETS        = 6,
    GT_WORLD_TABLE_CORNERS       = 7,   // facets' corners: x, y, z
    GT_WORLD_TABLE_LANDINGS      = 8,
    GT_WORLD_TABLE_LANDING_SLOTS = 9,   // a facet, or -1
    GT_WORLD_TABLE_LANES         = 10,
    GT_WORLD_TABLE_LANE_POINTS   = 11,  // x, y, z, height
    GT_WORLD_TABLE_ASTEROIDS     = 12,
    GT_WORLD_TABLE_SLOTS         = 13,  // a footprint's cells
    GT_WORLD_TABLE_ROADS         = 14,
    GT_WORLD_TABLE_AREAS         = 15,
    GT_WORLD_TABLE_ROUTES        = 16,
    GT_WORLD_TABLE_STATIONS      = 17,  // x, z: one for each place
    GT_WORLD_TABLE_SLOT_HEXES    = 18,  // q, r: a footprint's hexes
    GT_WORLD_TABLE_TRAILS        = 19,
    GT_WORLD_TABLE_TRAIL_HEXES   = 20,  // q, r
    GT_WORLD_TABLE_LEVELS        = 21,  // a cell's water level
    GT_WORLD_TABLE_CELL_FEATURES = 22,  // a cell's feature, or -1
    GT_WORLD_TABLE_FEATURES      = 23,
    GT_WORLD_TABLE_FEATURE_CELLS = 24,  // a feature's cells
    GT_WORLD_TABLE_COUNT         = 25
};

// 1.2    GT_WORLD_TABLES_HASHED
//------------------------------------------------------------------------------

// GT_WORLD_TABLES_HASHED
//   constant: how many tables the world's hash reads, in the order of
// gt_world_table_hashed: the first thirteen, which are all the world of
// 2026-11-11 has, then the six the world of 2026-11-13 added. A world of
// 2026-11-11 has those six empty, and an empty table feeds nothing, so one
// order gives both worlds their hashes.
#define GT_WORLD_TABLES_HASHED 19

/**
 * The table the world's hash reads _i-th, for _i below
 * GT_WORLD_TABLES_HASHED; -1 past them.
 */
int32_t gt_world_table_hashed(int32_t _i);

// 1.3    gt_world_table_name
//------------------------------------------------------------------------------

/**
 * A table's name: "cells", "lane_points".
 *
 * @param  _table enum gt_world_table.
 * @return The name; null when _table is no table.
 */
const char* gt_world_table_name(int32_t _table);

// 1.4    gt_world_table_record
//------------------------------------------------------------------------------

/**
 * The record type of one row of a table: its size and its field list.
 *
 * @param  _table enum gt_world_table.
 * @return The record type; null when _table is no table.
 */
const struct dj_record* gt_world_table_record(int32_t _table);

// 1.5    gt_world_table_rows
//------------------------------------------------------------------------------

/**
 * A table's rows in a world: their first byte, their count and the bytes of
 * each, which is its record's size.
 *
 * @param  _world The world.
 * @param  _table enum gt_world_table.
 * @return The rows; null when _table is no table.
 */
const struct gt_vec* gt_world_table_rows(const struct gt_world* _world,
                                         int32_t                _table);

// 1.6    gt_world_tables_check
//------------------------------------------------------------------------------

/**
 * Holds every table's field list to its record (d_record_check): each field
 * named once, in the order it lies, with no byte outside a field.
 *
 * @param  _table If given and a list is at fault, the first such table.
 * @param  _field If given and a list is at fault, the field at fault.
 * @return enum dj_record_status: D_RECORD_OK, or the first fault.
 */
int32_t gt_world_tables_check(int32_t*  _table,
                              uint32_t* _field);

// 1.7    gt_world_gifts, gt_world_as_tables
//------------------------------------------------------------------------------

// GT_WORLD_GIFTS
//   constant: the eighteen tables as what the stem `world` gives, in the
// order of enum gt_world_table.
extern const struct gt_gift GT_WORLD_GIFTS[GT_WORLD_TABLE_COUNT];

/**
 * A world's tables as a set (kit/table.h): one table a gift, over the
 * world's own rows, with nothing copied.
 *
 * @param  _world  The world.
 * @param  _tables Room for GT_WORLD_TABLE_COUNT tables.
 * @param  _set    The set, over _tables.
 */
void gt_world_as_tables(const struct gt_world* _world,
                        struct dj_table*       _tables,
                        struct dj_tables*      _set);


//==============================================================================
// 2.  THE HASH
//==============================================================================


// 2.1    gt_world_hash_records, gt_world_hash_tables
//------------------------------------------------------------------------------

/**
 * Feeds what version 1's hash reads of a world: the first thirteen tables,
 * in order, each row by its field list. The 32-bit value of a state started
 * fresh is the world's hash; the same state's 64-bit value is the same
 * world's hash in 64 bits.
 *
 * @param  _world The world, generated.
 * @param  _state A hash, started.
 */
void gt_world_hash_records(const struct gt_world* _world,
                            struct dj_hash*        _state);

/**
 * Feeds what version 1's hash reads of a set of a world's tables, found by
 * name: what gt_world_hash_records feeds of the world they came from. It
 * is the stem `world`'s hash.
 *
 * @param  _made  The tables, as the stem `world` gives them.
 * @param  _state A hash, started.
 */
void gt_world_hash_tables(const struct dj_tables* _made,
                          struct dj_hash*         _state);

// 2.2    gt_world_refusal
//------------------------------------------------------------------------------

/**
 * Whether any real that version 1's hash reads is a NaN, and where: what a
 * refused hash is explained by.
 *
 * @param  _world The world, generated.
 * @param  _table If given and one is found, its table.
 * @param  _row   If given and one is found, its row in that table.
 * @param  _field If given and one is found, its field in that row's list.
 * @return True when a NaN is found.
 */
bool gt_world_refusal(const struct gt_world* _world,
                      int32_t*               _table,
                      size_t*                _row,
                      uint32_t*              _field);


#endif  // GENTERP_C_MODULES_WORLD_RECORDS_H
