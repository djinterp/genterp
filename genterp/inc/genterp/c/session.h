/*******************************************************************************
* genterp [c]                                                          session.h
*
*   The core, as a host holds it. A SESSION owns everything: the stems
* registered in it, the contexts made in it, every byte they take, and the
* budgets that bound them. Nothing of the core lies at file scope, so a
* process holds as many sessions as it likes, and two never meet.
*   A CONTEXT is a set of named instances and what they share: a root seed,
* the count of seeds drawn from it, and the rows `random.generator` and
* `scale`. An INSTANCE is one stem at work: its rows' values in the stem's
* own plain struct, its seed, what it was given and what it made.
*   Growing a context grows each instance that is not grown, an instance
* after its parent and after whatever its needs are bound to, and otherwise
* in the order of the names; never in the order they were added.
*   EVERY REFUSAL IS A KEY AND ITS FIELDS (gt_report): a status, and the
* stem, the instance, the row or table, the place and the amount it is
* about. No sentence is made here; a host has a table for that.
*   BUDGETS are rows of a session (PL13 C). Three are shared with every
* project: `budget.bytes` bounds what the session holds, checked before
* each allocation; `budget.output` what its instances have made;
* `budget.steps` the work of one call to gt_context_grow. One is genterp's
* own: `budget.cells`, the cells one call to gt_context_grow may make. Each
* is 0 for no bound, and begins at its knob's default
* (config/c/cfg_budget.h). The first that runs out refuses, by name.
*
*
* path:      /inc/genterp/c/session.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.11.16
*******************************************************************************/

#ifndef GENTERP_C_SESSION_H
#define GENTERP_C_SESSION_H 1

/*
TABLE OF CONTENTS
=================
1.  REFUSALS
    --------
    1.  gt_report
2.  A SESSION
    ---------
    1.  gt_session_new, gt_session_free, gt_session_report
    2.  gt_session_values, gt_session_rows, gt_session_get,
        gt_session_set_int, gt_session_spent
    3.  gt_session_register, gt_session_stem, gt_session_stem_count,
        gt_session_stem_at
3.  A CONTEXT
    ---------
    1.  gt_context_new, gt_context_free
    2.  gt_context_values, gt_context_rows, gt_context_set_choice,
        gt_context_set_real, gt_context_get
    3.  gt_context_root_seed, gt_context_draws, gt_context_set_draws
    4.  gt_context_add, gt_context_remove, gt_context_find,
        gt_context_count, gt_context_at
    5.  gt_context_grow, gt_context_hash
4.  AN INSTANCE
    -----------
    1.  gt_instance_name, gt_instance_stem, gt_instance_parent
    2.  gt_instance_seed, gt_instance_set_seed
    3.  gt_instance_set_generator, gt_instance_generator,
        gt_instance_set_scale, gt_instance_scale
    4.  gt_instance_values, gt_instance_set_bool, gt_instance_set_int,
        gt_instance_set_real, gt_instance_set_choice, gt_instance_set_flags,
        gt_instance_set_text
    5.  gt_instance_give_text, gt_instance_give_rows, gt_instance_bind
    6.  gt_instance_grown, gt_instance_made, gt_instance_rows,
        gt_instance_text, gt_instance_hash
*/

// std
#include <stdbool.h>  // bool
#include <stddef.h>   // size_t
// re_std
#include <re_std/c/cstdint/dstdint.h>  // int32_t, uint32_t, uint64_t
// genterp
#include "./stem.h"  // gt_stem, dj_row, dj_tables

struct gt_session;
struct gt_context;
struct gt_instance;


//==============================================================================
// 1.  REFUSALS
//==============================================================================


// 1.1    gt_report
//------------------------------------------------------------------------------

// gt_report
//   struct: the last refusal of a session, as a key and its fields. A
// member the refusal does not use is null or 0. The texts are the
// session's, and stand until its next refusal.
struct gt_report
{
    int32_t     status;    // enum gt_status
    int32_t     detail;    // GT_ERR_ROW: a dj_row_status; GT_ERR_ARTIFACT: a
                           // dj_tables_status; GT_ERR_STEM: the stem's own
    const char* stem;      // the stem's name
    const char* instance;  // the instance's name
    const char* what;      // the row, need, gift or budget
    uint64_t    row;       // a row of a table, or a byte of a text
    uint32_t    field;     // a field's place in its record's list
    int64_t     amount;    // what was asked for, where a budget ran out
};


//==============================================================================
// 2.  A SESSION
//==============================================================================


// 2.1    gt_session_new, gt_session_free, gt_session_report
//------------------------------------------------------------------------------

/**
 * A new session: no stem, no context, no budget set.
 *
 * @return The session; null when the host has no memory for one.
 */
struct gt_session* gt_session_new(void);

/**
 * Gives back a session and everything made in it: every context, every
 * instance, every table. Null is allowed.
 */
void gt_session_free(struct gt_session* _session);

/**
 * The session's last refusal. Its status is GT_OK until something is
 * refused.
 */
const struct gt_report* gt_session_report(const struct gt_session* _session);

// 2.2    gt_session_values, gt_session_rows, gt_session_get,
//        gt_session_set_int, gt_session_spent
//------------------------------------------------------------------------------

// gt_session_values
//   struct: a session's rows, as their plain struct. 0 is no bound.
struct gt_session_values
{
    uint64_t budget_steps;   // `budget.steps`
    uint64_t budget_bytes;   // `budget.bytes`
    uint64_t budget_output;  // `budget.output`
    uint64_t budget_cells;   // `budget.cells`
};

// gt_budget
//   enum: the budgets, as gt_session_spent counts them.
enum gt_budget
{
    GT_BUDGET_STEPS  = 0,
    GT_BUDGET_BYTES  = 1,
    GT_BUDGET_OUTPUT = 2,
    GT_BUDGET_CELLS  = 3
};

/**
 * The table of a session's rows: `budget.steps`, `budget.bytes`,
 * `budget.output`, `budget.cells`, over gt_session_values.
 */
const struct dj_row* gt_session_rows(uint32_t* _count);

/**
 * A session's rows' values.
 */
const struct gt_session_values* gt_session_get(
    const struct gt_session* _session);

/**
 * Sets one of a session's rows by its name.
 *
 * @return GT_OK; GT_ERR_UNKNOWN; GT_ERR_ROW.
 */
int32_t gt_session_set_int(struct gt_session* _session,
                           const char*        _row,
                           int64_t            _value);

/**
 * What a budget stands at: the bytes the session holds, the bytes its
 * instances have made, or the steps or cells of the last gt_context_grow.
 *
 * @param  _budget enum gt_budget.
 */
uint64_t gt_session_spent(const struct gt_session* _session,
                          int32_t                  _budget);

// 2.3    gt_session_register, gt_session_stem, gt_session_stem_count,
//        gt_session_stem_at
//------------------------------------------------------------------------------

/**
 * Registers a stem, by address. The stem is held to what it declares: its
 * name's form, its rows' table against its struct, every gift's record,
 * every link and span against the gifts.
 *
 * @return GT_OK; GT_ERR_NAME (misformed, or that name and version are
 *         taken); GT_ERR_ARGUMENT; GT_ERR_MEMORY; GT_ERR_SCHEMA, with the
 *         row, gift or need at fault in the report's `what`, and in its
 *         detail a dj_row_status for a row, 100 and a dj_tables_status for
 *         a gift, or 200 for a need.
 */
int32_t gt_session_register(struct gt_session*    _session,
                            const struct gt_stem* _stem);

/**
 * A registered stem by name and version; version 0 is the greatest
 * registered.
 *
 * @return The stem; null when there is none.
 */
const struct gt_stem* gt_session_stem(const struct gt_session* _session,
                                      const char*              _name,
                                      uint32_t                 _version);

uint32_t              gt_session_stem_count(const struct gt_session* _session);
const struct gt_stem* gt_session_stem_at(const struct gt_session* _session,
                                         uint32_t                 _index);


//==============================================================================
// 3.  A CONTEXT
//==============================================================================


// 3.1    gt_context_new, gt_context_free
//------------------------------------------------------------------------------

/**
 * A new context in a session, with the seed every instance's seed is drawn
 * from.
 *
 * @return The context; null when refused (the session's report says why).
 */
struct gt_context* gt_context_new(struct gt_session* _session,
                                  uint64_t           _root_seed);

/**
 * Gives back a context and its instances. Null is allowed.
 */
void gt_context_free(struct gt_context* _context);

// 3.2    gt_context_values, gt_context_rows, gt_context_set_choice,
//        gt_context_set_real, gt_context_get
//------------------------------------------------------------------------------

// gt_context_values
//   struct: a context's rows, as their plain struct.
struct gt_context_values
{
    double  scale;             // `scale`: metres to one unit of length; 0
                               // is unset, and a length is refused until
                               // it is set
    int32_t random_generator;  // `random.generator`: enum dj_random_kind
    int32_t reserved;          // 0
};

/**
 * The table of a context's rows: `random.generator`, `scale`, over
 * gt_context_values.
 */
const struct dj_row* gt_context_rows(uint32_t* _count);

const struct gt_context_values* gt_context_get(
    const struct gt_context* _context);

/**
 * Sets a context's choice row by its name, to a choice by its name:
 * `random.generator` to `xoshiro256` or `pcg64`. Every instance that reads
 * it is no longer grown.
 *
 * @return GT_OK; GT_ERR_UNKNOWN; GT_ERR_ROW.
 */
int32_t gt_context_set_choice(struct gt_context* _context,
                              const char*        _row,
                              const char*        _choice);

/**
 * Sets a context's real row by its name: `scale`.
 *
 * @return GT_OK; GT_ERR_UNKNOWN; GT_ERR_ROW.
 */
int32_t gt_context_set_real(struct gt_context* _context,
                            const char*        _row,
                            double             _value);

// 3.3    gt_context_root_seed, gt_context_draws, gt_context_set_draws
//------------------------------------------------------------------------------

uint64_t gt_context_root_seed(const struct gt_context* _context);

/**
 * How many seeds have been drawn from the root seed. With the root seed it
 * is the whole of a context's state of chance, and what a document keeps.
 */
uint64_t gt_context_draws(const struct gt_context* _context);

/**
 * Puts the count of draws back, as a document read from a file does.
 */
void     gt_context_set_draws(struct gt_context* _context,
                              uint64_t           _draws);

// 3.4    gt_context_add, gt_context_remove, gt_context_find,
//        gt_context_count, gt_context_at
//------------------------------------------------------------------------------

/**
 * Makes an instance of a stem. Its rows take their defaults. Its seed is
 * drawn now: the root seed's seed at the count of draws, which then rises
 * by one. So a seed depends on how many were drawn before it and on
 * nothing else, and is kept: adding, removing or renaming another instance
 * changes no seed already drawn.
 *
 * @param  _name    Lower-case letters, digits and `_`; at most 63 bytes;
 *                  not taken in this context.
 * @param  _stem    A registered stem's name.
 * @param  _version Its version; 0 for the greatest registered.
 * @param  _parent  The instance it stands in, or null.
 * @return The instance; null when refused: GT_ERR_NAME, GT_ERR_UNKNOWN,
 *         GT_ERR_BUDGET, GT_ERR_MEMORY.
 */
struct gt_instance* gt_context_add(struct gt_context*  _context,
                                   const char*         _name,
                                   const char*         _stem,
                                   uint32_t            _version,
                                   struct gt_instance* _parent);

/**
 * Removes an instance and what it made.
 *
 * @return GT_OK; GT_ERR_NEED when another instance stands in it or is
 *         bound to it (the report names that one).
 */
int32_t gt_context_remove(struct gt_context*  _context,
                          struct gt_instance* _instance);

struct gt_instance* gt_context_find(const struct gt_context* _context,
                                    const char*              _name);
uint32_t            gt_context_count(const struct gt_context* _context);

/**
 * An instance by its place in the order of the names.
 */
struct gt_instance* gt_context_at(const struct gt_context* _context,
                                  uint32_t                 _index);

// 3.5    gt_context_grow, gt_context_hash
//------------------------------------------------------------------------------

/**
 * Grows every instance that is not grown. It stops at the first refusal;
 * instances grown before it stay grown.
 *
 * @return GT_OK; GT_ERR_CYCLE; GT_ERR_NEED; GT_ERR_BUDGET; GT_ERR_ARTIFACT;
 *         GT_ERR_STEM; GT_ERR_MEMORY. The report names the instance.
 */
int32_t gt_context_grow(struct gt_context* _context);

/**
 * The context's hash: its instances' hashes chained in the order of their
 * names (d_hash_chain32, d_hash_chain64). A context of one instance has
 * that instance's hash; a context of none has the hash of nothing.
 *
 * @return GT_OK; GT_ERR_STATE when an instance is not grown.
 */
int32_t gt_context_hash(const struct gt_context* _context,
                        uint32_t*                _hash32,
                        uint64_t*                _hash64);


//==============================================================================
// 4.  AN INSTANCE
//==============================================================================


// 4.1    gt_instance_name, gt_instance_stem, gt_instance_parent
//------------------------------------------------------------------------------

const char*           gt_instance_name(const struct gt_instance* _instance);
const struct gt_stem* gt_instance_stem(const struct gt_instance* _instance);
struct gt_instance*   gt_instance_parent(const struct gt_instance* _instance);

// 4.2    gt_instance_seed, gt_instance_set_seed
//------------------------------------------------------------------------------

uint64_t gt_instance_seed(const struct gt_instance* _instance);

/**
 * Gives an instance a seed of the host's choosing, as a document read from
 * a file does. The instance is no longer grown.
 */
void     gt_instance_set_seed(struct gt_instance* _instance,
                              uint64_t            _seed);

// 4.3    gt_instance_set_generator, gt_instance_generator,
//        gt_instance_set_scale, gt_instance_scale
//------------------------------------------------------------------------------
// `random.generator` and `scale` are read along the chain: an instance's
// own where it has one, else its parent's, and at last the context's.

/**
 * Sets an instance's own generator by name; null for its parent's.
 *
 * @return GT_OK; GT_ERR_ROW.
 */
int32_t gt_instance_set_generator(struct gt_instance* _instance,
                                  const char*         _choice);

/**
 * The generator in force for an instance: enum dj_random_kind.
 */
int32_t gt_instance_generator(const struct gt_instance* _instance);

/**
 * Sets an instance's own scale; 0 for its parent's.
 *
 * @return GT_OK; GT_ERR_ROW.
 */
int32_t gt_instance_set_scale(struct gt_instance* _instance,
                              double              _metres);

/**
 * The scale in force for an instance.
 *
 * @return GT_OK with *_metres set; GT_ERR_STATE, with `scale` in the
 *         report, when none is set anywhere along the chain.
 */
int32_t gt_instance_scale(const struct gt_instance* _instance,
                          double*                   _metres);

// 4.4    gt_instance_values, gt_instance_set_bool, gt_instance_set_int,
//        gt_instance_set_real, gt_instance_set_choice, gt_instance_set_flags,
//        gt_instance_set_text
//------------------------------------------------------------------------------
// Each setter names a row of the instance's stem, sets it as the row
// allows, and leaves the instance no longer grown; or refuses, and changes
// nothing: GT_ERR_UNKNOWN, or GT_ERR_ROW with the row's own status.

/**
 * An instance's rows' values: its stem's plain struct.
 */
const void* gt_instance_values(const struct gt_instance* _instance);

int32_t gt_instance_set_bool(struct gt_instance* _instance,
                             const char*         _row,
                             bool                _value);
int32_t gt_instance_set_int(struct gt_instance* _instance,
                            const char*         _row,
                            int64_t             _value);
int32_t gt_instance_set_real(struct gt_instance* _instance,
                             const char*         _row,
                             double              _value);
int32_t gt_instance_set_choice(struct gt_instance* _instance,
                               const char*         _row,
                               const char*         _choice);
int32_t gt_instance_set_flags(struct gt_instance* _instance,
                              const char*         _row,
                              uint64_t            _bits);
int32_t gt_instance_set_text(struct gt_instance* _instance,
                             const char*         _row,
                             const char*         _text,
                             size_t              _length);

// 4.5    gt_instance_give_text, gt_instance_give_rows, gt_instance_bind
//------------------------------------------------------------------------------

/**
 * Meets a need for text from outside. The bytes are copied, and held to
 * UTF-8.
 *
 * @return GT_OK; GT_ERR_UNKNOWN; GT_ERR_NEED (the need is a table);
 *         GT_ERR_ARTIFACT; GT_ERR_BUDGET; GT_ERR_MEMORY.
 */
int32_t gt_instance_give_text(struct gt_instance* _instance,
                              const char*         _need,
                              const char*         _bytes,
                              size_t              _length);

/**
 * Meets a need for a table from outside: _count records of the need's own
 * record type, copied.
 *
 * @return As gt_instance_give_text.
 */
int32_t gt_instance_give_rows(struct gt_instance* _instance,
                              const char*         _need,
                              const void*         _rows,
                              size_t              _count);

/**
 * Meets a need with what another instance of the same context gives. That
 * instance is then grown first. Null for _from leaves the need unmet.
 *
 * @return GT_OK; GT_ERR_UNKNOWN; GT_ERR_NEED when the shapes or the record
 *         types differ.
 */
int32_t gt_instance_bind(struct gt_instance* _instance,
                         const char*         _need,
                         struct gt_instance* _from,
                         const char*         _gift);

// 4.6    gt_instance_grown, gt_instance_made, gt_instance_rows,
//        gt_instance_text, gt_instance_hash
//------------------------------------------------------------------------------

bool gt_instance_grown(const struct gt_instance* _instance);

/**
 * What a grown instance made: every table and text, with every record's
 * field list. A host reads this and needs no header of the stem's.
 *
 * @return The set; null when the instance is not grown.
 */
const struct dj_tables* gt_instance_made(const struct gt_instance* _instance);

/**
 * One table a grown instance made.
 *
 * @return Its first record, with *_count and (if asked) *_record set; null
 *         when there is none.
 */
const void* gt_instance_rows(const struct gt_instance* _instance,
                             const char*               _gift,
                             size_t*                   _count,
                             const struct dj_record**  _record);

/**
 * One text a grown instance made.
 */
const char* gt_instance_text(const struct gt_instance* _instance,
                             const char*               _gift,
                             size_t*                   _length);

/**
 * A grown instance's hash: its stem's name and version, and what it made
 * (d_tables_hash); or, for a stem with a hash of its own, what that feeds.
 *
 * @return GT_OK; GT_ERR_STATE when it is not grown.
 */
int32_t gt_instance_hash(const struct gt_instance* _instance,
                         uint32_t*                 _hash32,
                         uint64_t*                 _hash64);


#endif  // GENTERP_C_SESSION_H
