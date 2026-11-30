/*******************************************************************************
* genterp [c]                                                             djin.h
*
*   genterp's djins: every parameter of every stage, and of every view that
* draws a world, as a row of a djin -- an option_env frame registered in a
* djin registry (djinterp's c/option). This header is what genterp adds to
* djinterp's machine; the machine itself is used as it is.
*
*   A ROW AND ITS META. A djin's table is struct gt_djin_row: djinterp's own
* row (struct dj_option_env_var, built with the D_OPTION_ENV_*_KNOB macros,
* so its default is a GT_CFG_* knob and `get -v` names it) and genterp's meta
* beside it: the group a settings form files it under, how to show it (a
* color, a seed, an angle), a real's range, and whether it reads per
* instance. Generated forms read the meta; nothing else does.
*
*   REAL KNOBS AND REAL RANGES. djinterp has _KNOB forms for every kind but
* REAL ("added when a lane first needs one"): genterp needs one, and defines
* GT_OPTION_ENV_REAL_KNOB the way djinterp's are made. option_env holds an
* INT's range but not a REAL's, so genterp holds it, as uxoxo does: a real
* default outside its range refuses to register, and a real bound outside it
* is unbound again from the source that bound it, with the reason.
*
*   INSTANCES. A djin may be scoped by the world's instances -- every vertex
* and edge of the graph, by its instance name, and every cell a setting has
* named ("c12_m30" is cell q=12, r=-30). Then "terrain.algebra.relief=2"
* binds relief in the scope of the instance `algebra`, and a stage reads a
* row through a chain of instances, most specific first -- a tile, its site,
* its area -- by option_env's own rule widened to the chain: the binding of
* highest standing wins, and among equals the most specific. So a value the
* console sets for the whole world still wins over one a file set for a
* region, and a region's wins over the world's from the same source.
*   A djin may instead be scoped by names of its own -- the biome table's
* scopes are the biomes -- or not at all.
*
*   PROGRAM BINDINGS. A djin may carry a settings script bound from PROGRAM
* whenever it registers or is cleared: how per-scope defaults are given,
* which a row cannot hold. The biome table does this, one knob a biome.
*
*   SPREADS. A binding may hold the values a draw may give in place of one
* value (kit/spread.h): "feature.volcano_height=6..9", "6..9@7" for a
* triangle peaked at 7, "biome=forest|plains:3" by weight, a color range
* "#204060..#60a020". Each end, and each item, is checked as a value of
* the row is, so a spread never reaches past what the row takes (ruling
* 21). A spread is bound in a scope and from a source as a value is, and
* wins or yields by the same rule. What reads a row through a spread gets
* a value drawn for the element that reads it -- the chain's first
* instance, or the element a stage names -- from a stream of its own: the
* djins' seed (a world sets its own), the djin, the row and the element. So
* an element draws the same value every time it is grown, and what one
* draws moves nothing another draws. With no spread bound nothing is drawn
* and nothing changes. Which rows take one: an int, a real, a choice, a
* bool and a color; not a seed, a flag set, other text, or a row its meta
* marks fixed.
*
*
* path:      /inc/genterp/c/djin/djin.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.11.10
*                                                            revised: 2026.11.22
*******************************************************************************/

#ifndef GENTERP_C_DJIN_H
#define GENTERP_C_DJIN_H 1

/*
TABLE OF CONTENTS
=================
1.  ROWS
    ----
    1.  GT_OPTION_ENV_REAL_KNOB
    2.  gt_hint
    3.  gt_djin_meta
    4.  gt_djin_row
    5.  Meta builders
2.  DJINS
    -----
    1.  gt_stage
    2.  gt_scoping
    3.  gt_djin
    4.  GT_DJIN_STORAGE
    5.  Registering
    6.  Instances
3.  READING
    -------
    1.  Through a chain of instances
    2.  Typed
    3.  For an element, through a spread
4.  SETTINGS BY FULL NAME
    ---------------------
    1.  Binding
    2.  Explaining
    3.  Exporting
*/

// std
#include <stddef.h>  // size_t
// djinterp
#include <djinterp/c/option/option_env.h>           // the machine
#include <djinterp/c/option/option_env_registry.h>  // the djin registry
#include <djinterp/c/modules/math/interval.h>        // dj_interval_imax
#include <djinterp/c/modules/math/interval_float.h>  // dj_interval_dbl
// genterp
#include "../genterp.h"         // framework root
#include "../core/strbuf.h"     // gt_strbuf
#include "../../config/c/djin/cfg_djin.h"  // GT_CFG_DJIN_*
// re_std
#include <re_std/c/cstdint/dstdint.h>  // int32_t, uint32_t, int64_t


D_EXTERN_C_BEGIN


//==============================================================================
// 1.  ROWS
//==============================================================================


// 1.1    GT_OPTION_ENV_REAL_KNOB
//------------------------------------------------------------------------------
// 1.1.1
// GT_OPTION_ENV_REAL_KNOB
//   macro: a real variable whose default is a knob, made as djinterp's
// _KNOB forms are: the knob evaluated once, for the default, and its name
// stringised into the row.
#define GT_OPTION_ENV_REAL_KNOB(name, knob, help)                              \
    D_OPTION_ENV_ROW(D_OPTION_ENV_KIND_REAL, name, NULL, 0u, NULL, 0u, NULL,   \
                     0, INT64_MIN, INT64_MAX, knob, NULL, #knob, help)

// 1.2    gt_hint
//------------------------------------------------------------------------------
// 1.2.1
// gt_hint
//   enum: how a settings form shows a row.
enum gt_hint
{
    GT_HINT_NONE     = 0,
    GT_HINT_COLOR    = 1,  // TEXT "#rrggbb"
    GT_HINT_SEED     = 2,  // an INT a die can roll
    GT_HINT_ANGLE    = 3,  // a REAL in degrees
    GT_HINT_FRACTION = 4,  // a REAL in [0, 1], shown as a percent
    GT_HINT_PIN      = 5,  // TEXT "q,r": a cell, or empty for none
    GT_HINT_LIST     = 6   // TEXT: names separated by spaces
};

// 1.3    gt_djin_meta
//------------------------------------------------------------------------------
// 1.3.1
// gt_djin_meta
//   struct: what genterp knows of a row beside djinterp's row.
struct gt_djin_meta
{
    const char* group;    // a heading in a settings form
    double      minimum;  // a REAL's least, or -GT_DJIN_UNBOUNDED
    double      maximum;  // a REAL's most, or GT_DJIN_UNBOUNDED
    double      step;     // a form's step; 0 for none
    int32_t     hint;     // enum gt_hint
    int32_t     scoped;   // what reads it per instance: GT_ON_* bits; 0
                          // when only its global value is read
    int32_t     fixed;    // 1 when it takes one value, never a spread
};

// 1.3.3
// gt_on
//   enum: the instances a scoped row is read for -- what an inspector offers
// it for. A cell's chain runs through its tile or area, so a row read for
// cells can be bound in a vertex's scope and reach every cell under it.
enum gt_on
{
    GT_ON_VERTEX  = 1,
    GT_ON_EDGE    = 2,
    GT_ON_CELL    = 4,
    GT_ON_ANY     = 7,  // a vertex, an edge or a cell
    GT_ON_FEATURE = 8   // a feature, by its key (gt_world_feature_key)
};

// 1.3.2
// GT_DJIN_UNBOUNDED
//   constant: a real range's open end.
#define GT_DJIN_UNBOUNDED 1.0e308

// 1.4    gt_djin_row
//------------------------------------------------------------------------------
// 1.4.1
// gt_djin_row
//   struct: one row: djinterp's, and genterp's meta.
struct gt_djin_row
{
    struct dj_option_env_var var;
    struct gt_djin_meta      meta;
};

// 1.5    Meta builders
//------------------------------------------------------------------------------
// 1.5.1
// GT_META / GT_META_REAL / GT_META_ON / GT_META_REAL_ON
//   macro: a row's meta: its group and hint; a real's range and step; and,
// for the _ON forms, the instances it is read for (GT_ON_* bits). The
// _FIXED form is a row that takes one value and never a spread.
#define GT_META(group, hint)                                                   \
    { (group), -GT_DJIN_UNBOUNDED, GT_DJIN_UNBOUNDED, 0.0, (hint), 0, 0 }
#define GT_META_ON(group, hint, on)                                            \
    { (group), -GT_DJIN_UNBOUNDED, GT_DJIN_UNBOUNDED, 0.0, (hint), (on), 0 }
#define GT_META_REAL(group, minimum, maximum, step, hint)                      \
    { (group), (minimum), (maximum), (step), (hint), 0, 0 }
#define GT_META_REAL_ON(group, minimum, maximum, step, hint, on)               \
    { (group), (minimum), (maximum), (step), (hint), (on), 0 }
#define GT_META_FIXED(group, hint)                                             \
    { (group), -GT_DJIN_UNBOUNDED, GT_DJIN_UNBOUNDED, 0.0, (hint), 0, 1 }


//==============================================================================
// 2.  DJINS
//==============================================================================


// 2.1    gt_stage
//------------------------------------------------------------------------------
// 2.1.1
// gt_stage
//   enum: what a change to a djin's rows needs done again.
enum gt_stage
{
    GT_STAGE_VIEW  = 0,  // nothing generated: a view draws again
    GT_STAGE_WORLD = 1,  // the world is generated again
    GT_STAGE_GRAPH = 2   // the graph is built again, then the world
};

// 2.2    gt_scoping
//------------------------------------------------------------------------------
// 2.2.1
// gt_scoping
//   enum: what a djin's scopes are.
enum gt_scoping
{
    GT_SCOPING_NONE      = 0,
    GT_SCOPING_INSTANCES = 1,  // the world's instances
    GT_SCOPING_NAMED     = 2   // names of its own
};

// 2.3    gt_djin
//------------------------------------------------------------------------------
// 2.3.1
// gt_djin
//   struct: one djin: its frame (over storage its module declares with
// GT_DJIN_STORAGE), its rows, and what genterp knows of it.
struct gt_djin
{
    struct dj_option_env           frame;
    const struct gt_djin_row*      rows;
    const char*                    name;         // its slug: "terrain"
    const char*                    title;        // "Terrain"
    const char*                    help;         // one line
    const char* const*             scope_names;  // NAMED: its own scopes
    const char*                    program;      // bound from PROGRAM; or
                                                 // null
    struct dj_option_env_registry* registry;     // null until registered
    uint32_t                       count;        // rows
    uint32_t                       scope_count;
    int32_t                        stage;        // enum gt_stage
    int32_t                        scoping;      // enum gt_scoping
    int32_t                        viewed;       // 1 for a view's djin
    struct gt_djin_state*          state;        // the state it is
                                                 // registered in
    int32_t                        spreads;      // spread bindings and
                                                 // limits it holds
};

// 2.4    GT_DJIN_STORAGE
//------------------------------------------------------------------------------
// 2.4.1
// GT_DJIN_STORAGE
//   macro: declares a djin's frame storage and the djin, statically: `vars`
// rows, GT_CFG_DJIN_BINDINGS bindings, GT_CFG_DJIN_TEXT bytes of text. A
// module then calls GT_DJIN_VIEW once before gt_djin_register.
#define GT_DJIN_STORAGE(ident, vars)                                           \
    D_OPTION_ENV_DECLARE(ident##_storage_type, GT_CFG_DJIN_BINDINGS, vars,     \
                         GT_CFG_DJIN_TEXT);                                    \
    static struct ident##_storage_type ident##_storage =                       \
        D_OPTION_ENV_STORAGE_INIT;                                             \
    static struct gt_djin ident

// 2.4.2
// GT_DJIN_VIEW
//   macro: makes a djin's frame over its storage.
#define GT_DJIN_VIEW(ident)                                                    \
    D_OPTION_ENV_VIEW(&(ident).frame, ident##_storage)

// 2.5    Registering
//------------------------------------------------------------------------------

// gt_djin_state
//   struct: everything the djins keep between calls: the djins registered,
// the instances and their names, the resolver, the held bindings, and what
// a module that defines djins keeps beside them (a world's ten djins and
// their storage). Every function of this header acts on the state in use.
// A program that never names one uses the process's own; one that holds
// several worlds gives each a state and puts it in use around each call
// (ruling 12).
struct gt_djin_state;

// a new, empty state; null when the host has no memory for one
struct gt_djin_state* gt_djin_state_new(void);
// returns a state and all it holds; null empties the process's own
void                  gt_djin_state_free(struct gt_djin_state* _state);
// puts a state in use, null for the process's own, and gives back the one
// that was (null when it was the process's own)
struct gt_djin_state* gt_djin_state_use(struct gt_djin_state* _state);
// what a module keeps beside its djins in the state in use, and how it is
// returned when the state is
void* gt_djin_state_module(void);
void  gt_djin_state_set_module(void*   _module,
                               void  (*_free)(void* _module));



/**
 * @brief Registers a djin: names its frame, declares its rows, adds it to a
 *        registry, sets its scopes and binds its program script.
 *
 * @param[in,out] _djin      the djin, its frame made over its storage and its
 *                           rows, name, title, stage and scoping set.
 * @param[in,out] _registry  the registry.
 * @param[out]    _message   why it failed; may be null.
 * @param[in]     _capacity  its room.
 * @return GT_OK; GT_ERR_SETTING when a row is malformed or its default is
 *         out of its range (the message names the knob), or the registry
 *         refuses it; GT_ERR_CAPACITY past GT_CFG_DJIN_MAX djins.
 */
int32_t gt_djin_register(struct gt_djin*                _djin,
                         struct dj_option_env_registry* _registry,
                         char*                          _message,
                         size_t                         _capacity);

// takes every djin out of its registry, so a program -- a test -- can
// register them again in another
void    gt_djin_unregister_all(void);
// how many djins are registered; the one at a place; the one of a name
uint32_t        gt_djin_count(void);
struct gt_djin* gt_djin_at(uint32_t _index);
struct gt_djin* gt_djin_find(const char* _name,
                             size_t      _size);
// a row's variable id in its djin's frame
uint32_t        gt_djin_var(const struct gt_djin* _djin,
                            uint32_t              _row);
// a row by its name, or -1
int32_t         gt_djin_row_index(const struct gt_djin* _djin,
                                  const char*           _name);

// removes every binding a djin holds, from every source, and binds its
// program script again
void    gt_djin_clear(struct gt_djin* _djin);
// removes every binding a djin holds from one source
void    gt_djin_clear_source(struct gt_djin* _djin,
                             int32_t         _source);

// 2.6    Instances
//------------------------------------------------------------------------------

/**
 * @brief Sets the world's instances as the scopes of every djin scoped by
 *        them. Bindings follow their instances by name: when the list
 *        changes other than by growing at its end, every scoped binding is
 *        bound again under its instance's new place, and one naming an
 *        instance the list lacks is held -- and tried again at every change
 *        after -- not lost.
 *
 * @param[in] _names  the names, identifiers; copied.
 * @param[in] _count  how many.
 */
void               gt_djin_set_instances(const char* const* _names,
                                         uint32_t           _count);
// the bindings held for instances the list lacks, from one source (-1 for
// every source), appended as a script; how many
uint32_t           gt_djin_held(int32_t           _source,
                                struct gt_strbuf* _out);
// forgets what is held, from one source or (-1) every source
void               gt_djin_drop_held(int32_t _source);
// the instances set, and how many
const char* const* gt_djin_instances(uint32_t* _count);
// the scope id of instance _index in a djin's frame
uint32_t           gt_djin_scope(const struct gt_djin* _djin,
                                 int32_t               _index);

// gt_djin_resolver
//   function: asked for an instance a binding names that does not exist
// yet -- a cell a setting names before any setting named it. Returns 1
// when it made one, so the binding is tried again.
typedef int32_t (*gt_djin_resolver)(const char* _name,
                                    size_t      _size,
                                    void*       _context);

// sets the resolver; null for none
void    gt_djin_set_resolver(gt_djin_resolver _resolver,
                             void*            _context);


//==============================================================================
// 3.  READING
//==============================================================================


// 3.1    Through a chain of instances
//------------------------------------------------------------------------------

/**
 * @brief A row's value in force for a chain of instances, most specific
 *        first: of every binding in the chain's scopes and the global
 *        scope, the one of highest standing, and among equals the most
 *        specific; with none, the default.
 *
 * @param[in]  _djin    the djin.
 * @param[in]  _row     the row.
 * @param[in]  _chain   instance indices, most specific first; -1 entries
 *                      are skipped; may be null when _count is 0.
 * @param[in]  _count   how many.
 * @param[out] _value   the value, and where it came from.
 * @return the chain place of the binding in force; _count for a global
 *         binding; -1 for the default.
 */
int32_t gt_djin_get(const struct gt_djin*       _djin,
                    uint32_t                    _row,
                    const int32_t*              _chain,
                    uint32_t                    _count,
                    struct dj_option_env_value* _value);

// 3.2    Typed
//------------------------------------------------------------------------------
//   gt_djin_get read as one type; a chain of 0 reads the global value.

double      gt_djin_real(const struct gt_djin* _djin,
                         uint32_t              _row,
                         const int32_t*        _chain,
                         uint32_t              _count);
int64_t     gt_djin_int(const struct gt_djin* _djin,
                        uint32_t              _row,
                        const int32_t*        _chain,
                        uint32_t              _count);
int32_t     gt_djin_bool(const struct gt_djin* _djin,
                         uint32_t              _row,
                         const int32_t*        _chain,
                         uint32_t              _count);
const char* gt_djin_text(const struct gt_djin* _djin,
                         uint32_t              _row,
                         const int32_t*        _chain,
                         uint32_t              _count);
// a NAMED djin's row in one of its scopes, by the scope's place in its list
double      gt_djin_named_real(const struct gt_djin* _djin,
                               uint32_t              _row,
                               uint32_t              _scope);
const char* gt_djin_named_text(const struct gt_djin* _djin,
                               uint32_t              _row,
                               uint32_t              _scope);

// 3.3    For an element, through a spread
//------------------------------------------------------------------------------
//   gt_djin_get, with the element that reads named: what a spread in force
// is drawn for. A stage names an element that is no instance -- a feature
// by its key, a cell by its name -- so that each draws its own. Null, or
// "", draws for the chain's first instance, as gt_djin_get does; with no
// chain, for the world.

int32_t     gt_djin_get_for(const struct gt_djin*       _djin,
                            uint32_t                    _row,
                            const int32_t*              _chain,
                            uint32_t                    _count,
                            const char*                 _element,
                            struct dj_option_env_value* _value);
double      gt_djin_real_for(const struct gt_djin* _djin,
                             uint32_t              _row,
                             const int32_t*        _chain,
                             uint32_t              _count,
                             const char*           _element);
int64_t     gt_djin_int_for(const struct gt_djin* _djin,
                            uint32_t              _row,
                            const int32_t*        _chain,
                            uint32_t              _count,
                            const char*           _element);

// the spread in force for a row through a chain, as it is written, into
// _out; 0, and "", when the binding in force is one value or none
size_t      gt_djin_spread(const struct gt_djin* _djin,
                           uint32_t              _row,
                           const int32_t*        _chain,
                           uint32_t              _count,
                           char*                 _out,
                           size_t                _capacity);

// the limit in force for a row through a chain (ruling 39 C) -- what the
// limits of the global scope and of each scope of the chain leave together
// -- as "[LOW..HIGH]", into _out; 0, and "", where none is. A limit is bound
// as a value written in brackets, NAME=[LOW..HIGH], of an int or a real
// row; it bounds what every scope under it reads, and binds no value
size_t      gt_djin_limit(const struct gt_djin* _djin,
                          uint32_t              _row,
                          const int32_t*        _chain,
                          uint32_t              _count,
                          char*                 _out,
                          size_t                _capacity);

// the limit in force for a row through a chain as djinterp's math interval
// (ruling 49 A): an int's row's as dj_interval_imax, a real's as
// dj_interval_dbl, closed and continuous. 1 and _out set where a limit is in
// force over a row of that kind; 0 otherwise, _out untouched
int         gt_djin_limit_int(const struct gt_djin*    _djin,
                              uint32_t                 _row,
                              const int32_t*           _chain,
                              uint32_t                 _count,
                              struct dj_interval_imax* _out);
int         gt_djin_limit_real(const struct gt_djin*   _djin,
                               uint32_t                _row,
                               const int32_t*          _chain,
                               uint32_t                _count,
                               struct dj_interval_dbl* _out);

// GT_SPREAD_* bits: which forms of spread a row takes; 0 for none
enum gt_spread_takes
{
    GT_SPREAD_RANGE = 1,  // LOW..HIGH; for a real, LOW..HIGH@MODE too
    GT_SPREAD_LIST  = 2   // A|B:WEIGHT|...
};

int32_t     gt_djin_row_spreads(const struct gt_djin_row* _row);

// the seed every spread is drawn under, in the state in use: a world sets
// its own when it is generated (gt_world_generate)
void        gt_djin_set_seed(uint64_t _seed);
uint64_t    gt_djin_seed(void);

// writes a value as a settings file would: a name where it has one
void        gt_djin_value_text(const struct dj_option_env_var*   _row,
                               const struct dj_option_env_value* _value,
                               char*                             _out,
                               size_t                            _capacity);
// writes a value as the JSON exports do: a bool as true or false, a real or
// a plain int as a number, a name or a text as a string
void        gt_djin_value_json(const struct dj_option_env_var*   _row,
                               const struct dj_option_env_value* _value,
                               struct gt_strbuf*                 _out);


//==============================================================================
// 4.  SETTINGS BY FULL NAME
//==============================================================================
//   Full names are djinterp's: "djin.variable" or "djin.scope.variable". These
// wrap the registry's own calls with what genterp adds: real ranges, the
// resolver, and a reason in words for every refusal.


// 4.1    Binding
//------------------------------------------------------------------------------

/**
 * @brief Carries out one statement -- "name=value", "name" for a bool's
 *        true, "-name" to remove this source's binding -- from a source.
 *
 * @param[in,out] _registry  the registry.
 * @param[in]     _statement the statement.
 * @param[in]     _source    enum dj_option_env_source.
 * @param[out]    _message   why it failed, with a suggestion for a name that
 *                           names nothing; may be null.
 * @param[in]     _capacity  its room.
 * @return GT_OK, or GT_ERR_SETTING.
 */
int32_t gt_settings_put(struct dj_option_env_registry* _registry,
                        const char*                    _statement,
                        int32_t                        _source,
                        char*                          _message,
                        size_t                         _capacity);

/**
 * @brief Carries out a script: statements split as djinterp splits them, at
 *        ';', line breaks and '#' comments. A failing statement is reported
 *        and the rest still run, so one bad line in a file costs one line.
 *
 * @param[out] _report  one line per failure, "line N: why"; may be null.
 * @return how many statements failed.
 */
int32_t gt_settings_load(struct dj_option_env_registry* _registry,
                         const char*                    _script,
                         int32_t                        _source,
                         struct gt_strbuf*              _report);

// binds from the process's environment, under a prefix: GENTERP_TERRAIN_SEED;
// what is out of a real's range is unbound again and reported; how many
// were refused
int32_t gt_settings_import(struct dj_option_env_registry* _registry,
                           const char*                    _prefix,
                           struct gt_strbuf*              _report);

// 4.2    Explaining
//------------------------------------------------------------------------------

// what `get -v` prints: the value in force and its source, what it won
// over, the default and the knob it came from, the range and the help
void    gt_settings_explain(struct dj_option_env_registry* _registry,
                            const char*                    _name,
                            struct gt_strbuf*              _out);
// what `get` prints: the value in force, or why there is none
int32_t gt_settings_get(struct dj_option_env_registry* _registry,
                        const char*                    _name,
                        struct gt_strbuf*              _out);

// 4.3    Exporting
//------------------------------------------------------------------------------

// every registered djin, its rows and their meta, as JSON: what a settings
// form is generated from
void    gt_djin_schema_json(struct gt_strbuf* _out);
// every global value in force, and its source, as JSON
void    gt_djin_values_json(struct gt_strbuf* _out);
// every binding any source made, scoped or not, as JSON
void    gt_djin_bindings_json(struct gt_strbuf* _out);
// every scoped row of every instance-scoped djin that is read for _on
// (GT_ON_* bits), read through a chain, as JSON: what an inspector shows for
// one instance
void    gt_djin_chain_json(const int32_t*    _chain,
                           uint32_t          _count,
                           int32_t           _on,
                           struct gt_strbuf* _out);
// every binding in source _source as a script that loads them back: what
// "save" writes
void    gt_djin_script(int32_t           _source,
                       struct gt_strbuf* _out);


D_EXTERN_C_END


//==============================================================================
// THE SAME, OF A NAMED STATE
//==============================================================================
//   Each function of this header that reaches the djins' state has a form
// that names it, its name ending in `_in` and its state first. A world
// calls these with its own state (gt_world_attach records it), so what one
// world does never reaches another, whatever state is in use. The forms
// without `_in` act on the state in use, as before. They go at step 8, in
// the commit that moves the old files, with the process's own state and
// the pointer to the state in use (decision 32 B): a program that is to
// outlive step 8 calls the `_in` forms.
struct gt_djin_state* gt_djin_state_current(void);
void* gt_djin_state_module_in(const struct gt_djin_state* _state);
void  gt_djin_state_set_module_in(struct gt_djin_state* _state,
                                  void*                 _module,
                                  void                (*_free)(void* _module));
int32_t gt_djin_register_in(struct gt_djin_state* _state,
    struct gt_djin*                _djin,
    struct dj_option_env_registry* _registry,
    char*                          _message,
    size_t                         _capacity);
void gt_djin_unregister_all_in(struct gt_djin_state* _state);
uint32_t gt_djin_count_in(struct gt_djin_state* _state);
struct gt_djin* gt_djin_at_in(struct gt_djin_state* _state,
    uint32_t _index);
struct gt_djin* gt_djin_find_in(struct gt_djin_state* _state,
    const char* _name,
    size_t      _size);
void gt_djin_set_instances_in(struct gt_djin_state* _state,
    const char* const* _names,
    uint32_t           _count);
uint32_t gt_djin_held_in(struct gt_djin_state* _state,
    int32_t           _source,
    struct gt_strbuf* _out);
void gt_djin_drop_held_in(struct gt_djin_state* _state,
    int32_t _source);
const char* const* gt_djin_instances_in(struct gt_djin_state* _state,
    uint32_t* _count);
void gt_djin_set_resolver_in(struct gt_djin_state* _state,
    gt_djin_resolver _resolver,
    void*            _context);
int32_t gt_settings_put_in(struct gt_djin_state* _state,
    struct dj_option_env_registry* _registry,
    const char*                    _statement,
    int32_t                        _source,
    char*                          _message,
    size_t                         _capacity);
int32_t gt_settings_load_in(struct gt_djin_state* _state,
    struct dj_option_env_registry* _registry,
    const char*                    _script,
    int32_t                        _source,
    struct gt_strbuf*              _report);
int32_t gt_settings_import_in(struct gt_djin_state* _state,
    struct dj_option_env_registry* _registry,
    const char*                    _prefix,
    struct gt_strbuf*              _report);
void gt_settings_explain_in(struct gt_djin_state* _state,
    struct dj_option_env_registry* _registry,
    const char*                    _name,
    struct gt_strbuf*              _out);
int32_t gt_settings_get_in(struct gt_djin_state* _state,
    struct dj_option_env_registry* _registry,
    const char*                    _name,
    struct gt_strbuf*              _out);
void gt_djin_schema_json_in(struct gt_djin_state* _state,
    struct gt_strbuf* _out);
void gt_djin_values_json_in(struct gt_djin_state* _state,
    struct gt_strbuf* _out);
void gt_djin_bindings_json_in(struct gt_djin_state* _state,
    struct gt_strbuf* _out);
void gt_djin_script_in(struct gt_djin_state* _state,
    int32_t           _source,
    struct gt_strbuf* _out);
void gt_djin_chain_json_in(struct gt_djin_state* _state,
    const int32_t*    _chain,
    uint32_t          _count,
    int32_t           _on,
    struct gt_strbuf* _out);
void gt_djin_set_seed_in(struct gt_djin_state* _state,
    uint64_t _seed);
uint64_t gt_djin_seed_in(const struct gt_djin_state* _state);


#endif  // GENTERP_C_DJIN_H
