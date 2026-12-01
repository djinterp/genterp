/*******************************************************************************
* genterp [c]                                                             stem.h
*
*   A stem: one algorithm that makes one kind of thing, said as data. This
* header is all a stem's author needs, and a stem needs nothing else of
* genterp: not a session, not a host, not another stem.
*   A STEM DECLARES, in one constant record: its name (`family.algorithm`)
* and version; its parameters, as a plain struct and a table of rows
* (kit/row.h); what it needs, by name and shape; what it gives, by name
* and shape (a table of one record type, or a text: kit/table.h); and the
* function that grows it.
*   A STEM GROWS through a gt_grow, and through nothing else. From it the
* stem has its parameters as its own plain struct, a stream of random
* numbers that is its alone, what it needs, and room for what it gives. It
* reads no clock, no address and no state of its own between two calls: the
* same rows, the same seed and the same needs give the same tables, byte
* for byte, on every platform.
*   WHAT A STEM MADE IS CHECKED BY THE CORE, for every stem alike: links
* in range and acyclic where declared, spans inside their text, text
* UTF-8, no NaN. A stem's own `check` holds what only it can know.
*
*
* path:      /inc/genterp/c/stem.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.11.16
*******************************************************************************/

#ifndef GENTERP_C_STEM_H
#define GENTERP_C_STEM_H 1

/*
TABLE OF CONTENTS
=================
1.  WHAT A STEM DECLARES
    --------------------
    1.  gt_shape
    2.  gt_gift
    3.  gt_need
    4.  gt_stem_grow_fn, gt_stem_check_fn, gt_stem_hash_fn
    5.  gt_stem
2.  WHAT A STEM GROWS THROUGH
    -------------------------
    1.  gt_grow_seed, gt_grow_random, gt_grow_scale
    2.  gt_grow_spend, gt_grow_cells, gt_grow_room
    3.  gt_grow_rows, gt_grow_table
    4.  gt_grow_text
    5.  gt_grow_need_rows, gt_grow_need_text
    6.  gt_grow_refuse
*/

// std
#include <stddef.h>  // size_t
// re_std
#include <re_std/c/cstdint/dstdint.h>  // int32_t, uint32_t, uint64_t
// genterp
#include "./genterp.h"     // enum gt_status
#include "./kit/hash.h"    // dj_hash
#include "./kit/random.h"  // dj_random
#include "./kit/record.h"  // dj_record, dj_span
#include "./kit/row.h"     // dj_row
#include "./kit/table.h"   // dj_tables


//==============================================================================
// 1.  WHAT A STEM DECLARES
//==============================================================================


// 1.1    gt_shape
//------------------------------------------------------------------------------

// gt_shape
//   enum: the shapes of what is given and needed. A link is not a third
// shape: it is a field of a table's record.
enum gt_shape
{
    GT_SHAPE_TABLE = 0,  // records of one type
    GT_SHAPE_TEXT  = 1   // UTF-8 bytes
};

// 1.2    gt_gift
//------------------------------------------------------------------------------

// gt_gift
//   struct: one thing a stem gives.
struct gt_gift
{
    const char*             name;
    int32_t                 shape;   // enum gt_shape
    const struct dj_record* record;  // a table's record type; null for text
};

// 1.3    gt_need
//------------------------------------------------------------------------------

// gt_need
//   struct: one thing a stem reads that it does not make: given to its
// instance from outside, or bound to what another instance gives.
struct gt_need
{
    const char*             name;
    int32_t                 shape;     // enum gt_shape
    const struct dj_record* record;    // the record type it reads; null for
                                       // text
    int32_t                 required;  // 0: the stem grows without it
};

// 1.4    gt_stem_grow_fn, gt_stem_check_fn, gt_stem_hash_fn
//------------------------------------------------------------------------------

struct gt_grow;

// gt_stem_grow_fn
//   function: grows one instance. _rows is the stem's own plain struct,
// every row in its range. It gives GT_OK, or what a gt_grow_* call gave
// it, or gt_grow_refuse's.
typedef int32_t (*gt_stem_grow_fn)(struct gt_grow* _grow,
                                   const void*     _rows);

// gt_stem_check_fn
//   function: holds what only the stem knows of what it made, after the
// core's own checks pass. GT_OK, or gt_grow_refuse's.
typedef int32_t (*gt_stem_check_fn)(struct gt_grow*         _grow,
                                    const void*             _rows,
                                    const struct dj_tables* _made);

// gt_stem_hash_fn
//   function: feeds what an instance made, for a stem whose hash is older
// than the core's and must not move. Null in every new stem: the core
// feeds the stem's name, its version and the set (d_tables_hash).
typedef void (*gt_stem_hash_fn)(const struct dj_tables* _made,
                                struct dj_hash*         _state);

// 1.5    gt_stem
//------------------------------------------------------------------------------

// gt_stem
//   struct: a stem, whole. It is constant, and is registered by address:
// it must outlive every session it is registered in.
struct gt_stem
{
    const char*           name;       // `family.algorithm`: lower-case
                                      // letters, digits and `_`, one `.`
    uint32_t              version;    // from 1; a changed result is a new
                                      // version, and the old stays
    const struct dj_row*  rows;       // its parameters' table; null for none
    uint32_t              row_count;
    uint32_t              rows_size;  // the bytes of its plain struct
    const struct gt_need* needs;
    uint32_t              need_count;
    const struct gt_gift* gives;
    uint32_t              gift_count;
    gt_stem_grow_fn       grow;
    gt_stem_check_fn      check;      // or null
    gt_stem_hash_fn       hash;       // or null: the core's
};


//==============================================================================
// 2.  WHAT A STEM GROWS THROUGH
//==============================================================================


// 2.1    gt_grow_seed, gt_grow_random, gt_grow_scale
//------------------------------------------------------------------------------

/**
 * The seed this instance was given when it was made.
 */
uint64_t gt_grow_seed(const struct gt_grow* _grow);

/**
 * The instance's own stream, started from its seed with the generator its
 * context names. Every draw a stem makes is the next of this stream.
 */
struct dj_random* gt_grow_random(struct gt_grow* _grow);

/**
 * The scale in force for this instance: metres to one unit of length. A
 * stem that makes or reads a length in metres asks, and returns what it is
 * given when that is not GT_OK.
 *
 * @return GT_OK with *_metres set; GT_ERR_STATE, with `scale` in the
 *         report, when no scale is set along the instance's chain.
 */
int32_t gt_grow_scale(struct gt_grow* _grow,
                      double*         _metres);

// 2.2    gt_grow_spend, gt_grow_cells, gt_grow_room
//------------------------------------------------------------------------------

/**
 * Counts steps of work against the session's budget. A stem says what one
 * step is, and calls this in every loop whose length its rows or its needs
 * decide.
 *
 * @return GT_OK; GT_ERR_BUDGET when `budget.steps` has run out, which the
 *         stem returns at once.
 */
int32_t gt_grow_spend(struct gt_grow* _grow,
                      uint64_t        _steps);

/**
 * Counts cells a stem is about to make against `budget.cells`, before it
 * makes them. A stem that makes cells (land, facets, a board's squares)
 * calls this with each batch.
 *
 * @return GT_OK, the cells counted; GT_ERR_BUDGET, with nothing counted,
 *         when they are more than the budget leaves, which the stem
 *         returns at once.
 */
int32_t gt_grow_cells(struct gt_grow* _grow,
                      uint64_t        _cells);

/**
 * What a budget leaves this growing: its bound less what is spent, 0 when
 * it has run out, or UINT64_MAX when it has no bound. A stem that cannot
 * count as it goes bounds itself by this before it begins.
 *
 * @param  _budget enum gt_budget (session.h); 0 for one unknown.
 */
uint64_t gt_grow_room(const struct gt_grow* _grow,
                      int32_t               _budget);

// 2.3    gt_grow_rows, gt_grow_table
//------------------------------------------------------------------------------

/**
 * Adds _count zeroed records to the end of a table the stem gives.
 *
 * @param  _gift  The table's name.
 * @param  _count How many records.
 * @param  _first If given, the place of the first of them.
 * @return The first new record; null when refused (no such table, or a
 *         budget out), with the reason in the session's report. Adding to
 *         a table moves it: a pointer from an earlier call is dead.
 */
void* gt_grow_rows(struct gt_grow* _grow,
                   const char*     _gift,
                   size_t          _count,
                   size_t*         _first);

/**
 * A table the stem gives, as it stands: its first record and its count.
 *
 * @return The first record; null when the table is empty or unknown.
 */
void* gt_grow_table(struct gt_grow* _grow,
                    const char*     _gift,
                    size_t*         _count);

// 2.4    gt_grow_text
//------------------------------------------------------------------------------

/**
 * Adds bytes to the end of a text the stem gives.
 *
 * @param  _gift   The text's name.
 * @param  _bytes  UTF-8.
 * @param  _length How many bytes.
 * @param  _span   If given, where they now lie in that text.
 * @return GT_OK; GT_ERR_UNKNOWN; GT_ERR_BUDGET; GT_ERR_MEMORY.
 */
int32_t gt_grow_text(struct gt_grow* _grow,
                     const char*     _gift,
                     const char*     _bytes,
                     size_t          _length,
                     struct dj_span* _span);

// 2.5    gt_grow_need_rows, gt_grow_need_text
//------------------------------------------------------------------------------

/**
 * A table the stem needs.
 *
 * @return Its first record, with *_count set; null, and *_count 0, when the
 *         need is unmet or is no table.
 */
const void* gt_grow_need_rows(const struct gt_grow* _grow,
                              const char*           _need,
                              size_t*               _count);

/**
 * A text the stem needs.
 *
 * @return Its first byte, with *_length set; null when the need is unmet or
 *         is no text.
 */
const char* gt_grow_need_text(const struct gt_grow* _grow,
                              const char*           _need,
                              size_t*               _length);

// 2.6    gt_grow_refuse
//------------------------------------------------------------------------------

/**
 * Refuses to grow, for a reason of the stem's own.
 *
 * @param  _detail The stem's code for the reason.
 * @param  _what   A key for it, constant: the report keeps the pointer.
 * @param  _amount A number that goes with it, or 0.
 * @return GT_ERR_STEM, which the stem returns.
 */
int32_t gt_grow_refuse(struct gt_grow* _grow,
                       int32_t         _detail,
                       const char*     _what,
                       int64_t         _amount);


#endif  // GENTERP_C_STEM_H
