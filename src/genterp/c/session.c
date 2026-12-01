/*******************************************************************************
* genterp [c]                                                          session.c
*
*   The core: sessions, the stem registry, contexts, instances and growing.
* Nothing here is at file scope but constant tables.
*
*
* path:      /src/genterp/c/session.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.11.16
*******************************************************************************/

#include "../../../inc/genterp/c/session.h"
#include "../../../inc/genterp/config/c/cfg_budget.h"  // GT_CFG_BUDGET_*

// std
#include <stdlib.h>  // malloc, realloc, free
#include <string.h>  // memcpy, memset, strcmp, strlen


//==============================================================================
// 1.  WHAT THE CORE HOLDS
//==============================================================================

#define GT_INTERNAL_NAME 64u

// a block's header: its size, so what a session holds can be counted
union gt_internal_header
{
    size_t   size;
    uint64_t wide;
    double   real;
    void*    pointer;
};

// bytes that grow at their end
struct gt_internal_buffer
{
    unsigned char* data;
    size_t         size;
    size_t         capacity;
};

// how one need of an instance is met
struct gt_internal_input
{
    int32_t                   how;    // 0 unmet, 1 given, 2 bound
    uint32_t                  gift;   // bound: the giver's gift
    struct gt_instance*       from;   // bound: the giver
    struct gt_internal_buffer given;  // given: a copy
};

struct gt_instance
{
    struct gt_context*         context;
    const struct gt_stem*      stem;
    struct gt_instance*        parent;
    char                       name[GT_INTERNAL_NAME];
    uint64_t                   seed;
    int32_t                    generator;  // -1: its parent's
    int32_t                    grown;
    int32_t                    mark;       // 1 while walked, 2 when ordered
    double                     scale;      // 0: its parent's
    void*                      values;     // the stem's plain struct
    struct gt_internal_input*  inputs;     // one a need
    struct gt_internal_buffer* made;       // one a gift
    uint32_t*                  slots;      // a gift's place among its shape
    struct dj_table*           tables;
    struct dj_text*            texts;
    struct dj_tables           set;
    uint64_t                   output;     // bytes made, as budgeted
    uint32_t                   hash32;
    uint64_t                   hash64;
};

struct gt_context
{
    struct gt_session*       session;
    uint64_t                 root_seed;
    uint64_t                 draws;
    struct gt_context_values values;
    struct gt_instance**     instances;  // in the order of their names
    uint32_t                 count;
    uint32_t                 capacity;
};

struct gt_session
{
    struct gt_report         report;
    char                     report_instance[GT_INTERNAL_NAME];
    char                     report_what[GT_INTERNAL_NAME];
    struct gt_session_values values;
    uint64_t                 spent[4];
    const struct gt_stem**   stems;
    uint32_t                 stem_count;
    uint32_t                 stem_capacity;
    struct gt_context**      contexts;
    uint32_t                 context_count;
    uint32_t                 context_capacity;
};

struct gt_grow
{
    struct gt_instance* instance;
    struct dj_random    random;
};

static const char* const GT_INTERNAL_GENERATORS[] = { "xoshiro256", "pcg64" };

static const struct dj_row GT_INTERNAL_SESSION_ROWS[] =
{
    D_ROW_INT_NAMED("budget.steps", struct gt_session_values, budget_steps,
                    D_FIELD_U64, GT_CFG_BUDGET_STEPS, 0, INT64_MAX, "steps",
                    "Budgets",
                    "the work one growing may take; 0 for no bound"),
    D_ROW_INT_NAMED("budget.bytes", struct gt_session_values, budget_bytes,
                    D_FIELD_U64, GT_CFG_BUDGET_BYTES, 0, INT64_MAX, "bytes",
                    "Budgets",
                    "the memory a session may hold; 0 for no bound"),
    D_ROW_INT_NAMED("budget.output", struct gt_session_values, budget_output,
                    D_FIELD_U64, GT_CFG_BUDGET_OUTPUT, 0, INT64_MAX, "bytes",
                    "Budgets",
                    "what a session's instances may make; 0 for no bound"),
    D_ROW_INT_NAMED("budget.cells", struct gt_session_values, budget_cells,
                    D_FIELD_U64, GT_CFG_BUDGET_CELLS, 0, INT64_MAX, "cells",
                    "Budgets",
                    "the cells one growing may make; 0 for no bound")
};

static const struct dj_row GT_INTERNAL_CONTEXT_ROWS[] =
{
    D_ROW_CHOICE_NAMED("random.generator", struct gt_context_values,
                       random_generator, D_FIELD_I32, GT_INTERNAL_GENERATORS,
                       0, "Chance", "the generator every stream is of"),
    D_ROW_REAL_NAMED("scale", struct gt_context_values, scale, D_FIELD_F64,
                     0.0, 0.0, D_ROW_UNBOUNDED, 0.0, "m", "Lengths",
                     "metres to one unit of length; 0 is unset")
};

#define GT_INTERNAL_COUNT(a) ((uint32_t)(sizeof(a) / sizeof((a)[0])))


//==============================================================================
// 2.  REFUSALS, MEMORY, NAMES
//==============================================================================

// gt_internal_keep
//   copies a name into one of the session's report texts.
static const char*
gt_internal_keep(char*       _into,
                 const char* _text)
{
    size_t length = 0u;

    if (_text == NULL)
    {
        return NULL;
    }

    while ( (length < (GT_INTERNAL_NAME - 1u)) &&
            (_text[length] != '\0') )
    {
        _into[length] = _text[length];
        ++length;
    }

    _into[length] = '\0';

    return _into;
}

// gt_internal_refuse
//   writes the session's report, and gives the status back.
static int32_t
gt_internal_refuse(struct gt_session*        _session,
                   int32_t                   _status,
                   int32_t                   _detail,
                   const struct gt_instance* _instance,
                   const struct gt_stem*     _stem,
                   const char*               _what,
                   uint64_t                  _row,
                   uint32_t                  _field,
                   int64_t                   _amount)
{
    struct gt_report* report = &_session->report;

    if ( (_stem == NULL) &&
         (_instance != NULL) )
    {
        _stem = _instance->stem;
    }

    report->status   = _status;
    report->detail   = _detail;
    report->stem     = (_stem != NULL) ? _stem->name : NULL;
    report->instance = gt_internal_keep(
                           _session->report_instance,
                           (_instance != NULL) ? _instance->name : NULL);
    report->what     = gt_internal_keep(_session->report_what, _what);
    report->row      = _row;
    report->field    = _field;
    report->amount   = _amount;

    return _status;
}

// gt_internal_take
//   _size zeroed bytes the session counts; null, with a report, when the
// budget or the host has none.
static void*
gt_internal_take(struct gt_session* _session,
                 size_t             _size)
{
    union gt_internal_header* block = NULL;

    if ( (_session->values.budget_bytes != 0u) &&
         ( (_session->spent[GT_BUDGET_BYTES] + _size) >
           _session->values.budget_bytes ) )
    {
        (void)gt_internal_refuse(_session, GT_ERR_BUDGET, 0, NULL, NULL,
                                 "budget.bytes", 0u, 0u, (int64_t)_size);

        return NULL;
    }

    block = (union gt_internal_header*)calloc(1u, sizeof(*block) + _size);

    if (block == NULL)
    {
        (void)gt_internal_refuse(_session, GT_ERR_MEMORY, 0, NULL, NULL, NULL,
                                 0u, 0u, (int64_t)_size);

        return NULL;
    }

    block->size                      = _size;
    _session->spent[GT_BUDGET_BYTES] += _size;

    return block + 1;
}

// gt_internal_give_back
//   returns a block to the host. Null is allowed.
static void
gt_internal_give_back(struct gt_session* _session,
                      void*              _block)
{
    union gt_internal_header* block = (union gt_internal_header*)_block;

    if (block == NULL)
    {
        return;
    }

    --block;
    _session->spent[GT_BUDGET_BYTES] -= block->size;
    free(block);

    return;
}

// gt_internal_add
//   _bytes zeroed bytes at a buffer's end; null, with a report, when
// refused.
static unsigned char*
gt_internal_add(struct gt_session*         _session,
                struct gt_internal_buffer* _buffer,
                size_t                     _bytes)
{
    unsigned char* at = NULL;

    if ((_buffer->size + _bytes) > _buffer->capacity)
    {
        size_t         capacity = (_buffer->capacity < 32u)
                                      ? 64u
                                      : (_buffer->capacity * 2u);
        unsigned char* grown    = NULL;

        if (capacity < (_buffer->size + _bytes))
        {
            capacity = _buffer->size + _bytes;
        }

        grown = (unsigned char*)gt_internal_take(_session, capacity);

        if (grown == NULL)
        {
            return NULL;
        }

        if (_buffer->size > 0u)
        {
            memcpy(grown, _buffer->data, _buffer->size);
        }

        gt_internal_give_back(_session, _buffer->data);
        _buffer->data     = grown;
        _buffer->capacity = capacity;
    }

    at            = _buffer->data + _buffer->size;
    _buffer->size += _bytes;

    return at;
}

// gt_internal_drop
//   empties a buffer and returns its bytes.
static void
gt_internal_drop(struct gt_session*         _session,
                 struct gt_internal_buffer* _buffer)
{
    gt_internal_give_back(_session, _buffer->data);
    _buffer->data     = NULL;
    _buffer->size     = 0u;
    _buffer->capacity = 0u;

    return;
}

// gt_internal_name_ok
//   whether _name is lower-case letters, digits and `_`, in parts joined by
// at most _dots dots, and short enough to keep.
static bool
gt_internal_name_ok(const char* _name,
                    uint32_t    _dots)
{
    size_t   i     = 0u;
    size_t   part  = 0u;
    uint32_t dots  = 0u;

    if (_name == NULL)
    {
        return false;
    }

    for (i = 0u; _name[i] != '\0'; ++i)
    {
        const char c = _name[i];

        if (i >= (GT_INTERNAL_NAME - 1u))
        {
            return false;
        }

        if (c == '.')
        {
            if ( (part == 0u) ||
                 (++dots > _dots) )
            {
                return false;
            }

            part = 0u;
        }
        else if ( ( (c >= 'a') && (c <= 'z') ) ||
                  ( (c >= '0') && (c <= '9') ) ||
                  (c == '_') )
        {
            ++part;
        }
        else
        {
            return false;
        }
    }

    return (part > 0u);
}

// gt_internal_same_record
//   whether two record types lay the same fields in the same bytes.
static bool
gt_internal_same_record(const struct dj_record* _a,
                        const struct dj_record* _b)
{
    uint32_t f = 0u;

    if (_a == _b)
    {
        return true;
    }

    if ( (_a == NULL)                        ||
         (_b == NULL)                        ||
         (_a->size != _b->size)              ||
         (_a->field_count != _b->field_count) )
    {
        return false;
    }

    for (f = 0u; f < _a->field_count; ++f)
    {
        if ( (_a->fields[f].kind != _b->fields[f].kind)     ||
             (_a->fields[f].offset != _b->fields[f].offset) ||
             (_a->fields[f].count != _b->fields[f].count)   ||
             (strcmp(_a->fields[f].name, _b->fields[f].name) != 0) )
        {
            return false;
        }
    }

    return true;
}


//==============================================================================
// 3.  A SESSION
//==============================================================================

struct gt_session*
gt_session_new(void)
{
    struct gt_session* session =
        (struct gt_session*)calloc(1u, sizeof(struct gt_session));

    if (session != NULL)
    {
        (void)d_rows_defaults(GT_INTERNAL_SESSION_ROWS,
                              GT_INTERNAL_COUNT(GT_INTERNAL_SESSION_ROWS),
                              &session->values);
    }

    return session;
}

void
gt_session_free(struct gt_session* _session)
{
    if (_session == NULL)
    {
        return;
    }

    while (_session->context_count > 0u)
    {
        gt_context_free(_session->contexts[_session->context_count - 1u]);
    }

    gt_internal_give_back(_session, _session->contexts);
    gt_internal_give_back(_session, (void*)_session->stems);
    free(_session);

    return;
}

const struct gt_report*
gt_session_report(const struct gt_session* _session)
{
    return &_session->report;
}

const struct dj_row*
gt_session_rows(uint32_t* _count)
{
    if (_count != NULL)
    {
        *_count = GT_INTERNAL_COUNT(GT_INTERNAL_SESSION_ROWS);
    }

    return GT_INTERNAL_SESSION_ROWS;
}

const struct gt_session_values*
gt_session_get(const struct gt_session* _session)
{
    return &_session->values;
}

int32_t
gt_session_set_int(struct gt_session* _session,
                   const char*        _row,
                   int64_t            _value)
{
    const uint32_t count = GT_INTERNAL_COUNT(GT_INTERNAL_SESSION_ROWS);
    const uint32_t at    = d_rows_find(GT_INTERNAL_SESSION_ROWS, count, _row);
    enum dj_row_status status = D_ROW_OK;

    if (at >= count)
    {
        return gt_internal_refuse(_session, GT_ERR_UNKNOWN, 0, NULL, NULL,
                                  _row, 0u, 0u, 0);
    }

    status = d_row_set_int(&GT_INTERNAL_SESSION_ROWS[at], &_session->values,
                           _value);

    if (status != D_ROW_OK)
    {
        return gt_internal_refuse(_session, GT_ERR_ROW, (int32_t)status, NULL,
                                  NULL, _row, 0u, 0u, _value);
    }

    return GT_OK;
}

uint64_t
gt_session_spent(const struct gt_session* _session,
                 int32_t                  _budget)
{
    return ( (_budget < 0) ||
             (_budget > (int32_t)GT_BUDGET_CELLS) )
               ? 0u
               : _session->spent[_budget];
}

// gt_internal_stem_check
//   holds a stem to what it declares; GT_OK, or the refusal.
static int32_t
gt_internal_stem_check(struct gt_session*    _session,
                       const struct gt_stem* _stem)
{
    struct dj_tables       set;
    struct dj_tables_fault fault;
    struct dj_table*       tables = NULL;
    struct dj_text*        texts  = NULL;
    enum dj_tables_status  found  = D_TABLES_OK;
    uint32_t               at     = 0u;
    uint32_t               g      = 0u;
    uint32_t               n      = 0u;

    if ( (!gt_internal_name_ok(_stem->name, 1u)) ||
         (_stem->version == 0u) )
    {
        return gt_internal_refuse(_session, GT_ERR_NAME, 0, NULL, _stem,
                                  _stem->name, 0u, 0u,
                                  (int64_t)_stem->version);
    }

    if ( (_stem->grow == NULL)       ||
         (_stem->gives == NULL)      ||
         (_stem->gift_count == 0u)   ||
         ( (_stem->row_count > 0u) && (_stem->rows == NULL) ) ||
         ( (_stem->need_count > 0u) && (_stem->needs == NULL) ) )
    {
        return gt_internal_refuse(_session, GT_ERR_ARGUMENT, 0, NULL, _stem,
                                  NULL, 0u, 0u, 0);
    }

    if (_stem->row_count > 0u)
    {
        const enum dj_row_status rows =
            d_rows_check_table(_stem->rows, _stem->row_count,
                               _stem->rows_size, &at);

        if (rows != D_ROW_OK)
        {
            return gt_internal_refuse(_session, GT_ERR_SCHEMA, (int32_t)rows,
                                      NULL, _stem,
                                      _stem->rows[at].field.name, 0u, at, 0);
        }
    }

    for (n = 0u; n < _stem->need_count; ++n)
    {
        const struct gt_need* need  = &_stem->needs[n];
        bool                  sound = gt_internal_name_ok(need->name, 0u);

        for (g = 0u; sound && (g < n); ++g)
        {
            sound = (strcmp(_stem->needs[g].name, need->name) != 0);
        }

        if (sound)
        {
            sound = (need->shape == (int32_t)GT_SHAPE_TABLE)
                        ? ( (need->record != NULL) &&
                            (d_record_check(need->record, NULL) ==
                             D_RECORD_OK) )
                        : ( (need->shape == (int32_t)GT_SHAPE_TEXT) &&
                            (need->record == NULL) );
        }

        if (!sound)
        {
            return gt_internal_refuse(_session, GT_ERR_SCHEMA, 200, NULL,
                                      _stem, need->name, 0u, n, 0);
        }
    }

    // the gifts, as the set they will be, with no row yet
    tables = (struct dj_table*)gt_internal_take(
                 _session, sizeof(struct dj_table) * _stem->gift_count);
    texts  = (struct dj_text*)gt_internal_take(
                 _session, sizeof(struct dj_text) * _stem->gift_count);

    if ( (tables == NULL) ||
         (texts == NULL) )
    {
        gt_internal_give_back(_session, tables);
        gt_internal_give_back(_session, texts);

        return _session->report.status;
    }

    memset(&set, 0, sizeof(set));
    memset(&fault, 0, sizeof(fault));
    set.tables = tables;
    set.texts  = texts;

    for (g = 0u; g < _stem->gift_count; ++g)
    {
        const struct gt_gift* gift  = &_stem->gives[g];
        bool                  sound = gt_internal_name_ok(gift->name, 0u);

        // a name once among the gifts, and a record where the shape has one
        for (n = 0u; sound && (n < g); ++n)
        {
            sound = (strcmp(_stem->gives[n].name, gift->name) != 0);
        }

        if (sound)
        {
            sound = (gift->shape == (int32_t)GT_SHAPE_TABLE)
                        ? (gift->record != NULL)
                        : ( (gift->shape == (int32_t)GT_SHAPE_TEXT) &&
                            (gift->record == NULL) );
        }

        if (!sound)
        {
            found = D_TABLES_NAME;
            (void)gt_internal_refuse(_session, GT_ERR_SCHEMA,
                                     100 + (int32_t)found, NULL, _stem,
                                     gift->name, 0u, g, 0);

            break;
        }

        if (gift->shape == (int32_t)GT_SHAPE_TABLE)
        {
            tables[set.table_count].name   = gift->name;
            tables[set.table_count].record = gift->record;
            ++set.table_count;
        }
        else
        {
            texts[set.text_count].name = gift->name;
            ++set.text_count;
        }
    }

    // with the names sound, what is left to find is in a table's record
    if (found == D_TABLES_OK)
    {
        found = d_tables_check_schema(&set, &fault);

        if (found != D_TABLES_OK)
        {
            (void)gt_internal_refuse(_session, GT_ERR_SCHEMA,
                                     100 + (int32_t)found, NULL, _stem,
                                     tables[fault.table].name, 0u,
                                     fault.field, (int64_t)fault.detail);
        }
    }

    gt_internal_give_back(_session, tables);
    gt_internal_give_back(_session, texts);

    return (found == D_TABLES_OK) ? (int32_t)GT_OK : (int32_t)GT_ERR_SCHEMA;
}

int32_t
gt_session_register(struct gt_session*    _session,
                    const struct gt_stem* _stem)
{
    int32_t  status = GT_OK;
    uint32_t s      = 0u;

    if (_stem == NULL)
    {
        return gt_internal_refuse(_session, GT_ERR_ARGUMENT, 0, NULL, NULL,
                                  NULL, 0u, 0u, 0);
    }

    status = gt_internal_stem_check(_session, _stem);

    if (status != GT_OK)
    {
        return status;
    }

    for (s = 0u; s < _session->stem_count; ++s)
    {
        if ( (_session->stems[s]->version == _stem->version) &&
             (strcmp(_session->stems[s]->name, _stem->name) == 0) )
        {
            return gt_internal_refuse(_session, GT_ERR_NAME, 0, NULL, _stem,
                                      _stem->name, 0u, 0u,
                                      (int64_t)_stem->version);
        }
    }

    if (_session->stem_count == _session->stem_capacity)
    {
        const uint32_t         capacity = _session->stem_capacity + 16u;
        const struct gt_stem** stems    =
            (const struct gt_stem**)gt_internal_take(
                _session, sizeof(struct gt_stem*) * capacity);

        if (stems == NULL)
        {
            return _session->report.status;
        }

        if (_session->stem_count > 0u)
        {
            memcpy((void*)stems, (const void*)_session->stems,
                   sizeof(struct gt_stem*) * _session->stem_count);
        }

        gt_internal_give_back(_session, (void*)_session->stems);
        _session->stems         = stems;
        _session->stem_capacity = capacity;
    }

    _session->stems[_session->stem_count++] = _stem;

    return GT_OK;
}

const struct gt_stem*
gt_session_stem(const struct gt_session* _session,
                const char*              _name,
                uint32_t                 _version)
{
    const struct gt_stem* found = NULL;
    uint32_t              s     = 0u;

    if (_name == NULL)
    {
        return NULL;
    }

    for (s = 0u; s < _session->stem_count; ++s)
    {
        const struct gt_stem* stem = _session->stems[s];

        if (strcmp(stem->name, _name) != 0)
        {
            continue;
        }

        if ( (stem->version == _version) ||
             ( (_version == 0u) &&
               ( (found == NULL) || (stem->version > found->version) ) ) )
        {
            found = stem;
        }
    }

    return found;
}

uint32_t
gt_session_stem_count(const struct gt_session* _session)
{
    return _session->stem_count;
}

const struct gt_stem*
gt_session_stem_at(const struct gt_session* _session,
                   uint32_t                 _index)
{
    return (_index < _session->stem_count) ? _session->stems[_index] : NULL;
}


//==============================================================================
// 4.  A CONTEXT
//==============================================================================

// gt_internal_unmake
//   returns what an instance made, and its claim on the output budget.
static void
gt_internal_unmake(struct gt_instance* _instance)
{
    struct gt_session* session = _instance->context->session;
    uint32_t           g       = 0u;

    for (g = 0u; g < _instance->stem->gift_count; ++g)
    {
        gt_internal_drop(session, &_instance->made[g]);
    }

    session->spent[GT_BUDGET_OUTPUT] -= _instance->output;
    _instance->output                = 0u;
    _instance->grown                 = 0;

    return;
}

// gt_internal_depends
//   whether _instance stands in _on or has a need bound to it.
static bool
gt_internal_depends(const struct gt_instance* _instance,
                    const struct gt_instance* _on)
{
    uint32_t n = 0u;

    if (_instance->parent == _on)
    {
        return true;
    }

    for (n = 0u; n < _instance->stem->need_count; ++n)
    {
        if ( (_instance->inputs[n].how == 2) &&
             (_instance->inputs[n].from == _on) )
        {
            return true;
        }
    }

    return false;
}

// gt_internal_stale
//   an instance, and every instance that depends on it, is no longer
// grown.
static void
gt_internal_stale(struct gt_instance* _instance)
{
    struct gt_context* context = _instance->context;
    uint32_t           i       = 0u;

    if (_instance->mark != 0)
    {
        return;
    }

    _instance->mark = 1;
    gt_internal_unmake(_instance);

    for (i = 0u; i < context->count; ++i)
    {
        if (gt_internal_depends(context->instances[i], _instance))
        {
            gt_internal_stale(context->instances[i]);
        }
    }

    _instance->mark = 0;

    return;
}

// gt_internal_instance_free
//   returns an instance and all it holds.
static void
gt_internal_instance_free(struct gt_instance* _instance)
{
    struct gt_session* session = _instance->context->session;
    uint32_t           n       = 0u;

    if (_instance->made != NULL)
    {
        gt_internal_unmake(_instance);
    }

    if (_instance->inputs != NULL)
    {
        for (n = 0u; n < _instance->stem->need_count; ++n)
        {
            gt_internal_drop(session, &_instance->inputs[n].given);
        }
    }

    gt_internal_give_back(session, _instance->values);
    gt_internal_give_back(session, _instance->inputs);
    gt_internal_give_back(session, _instance->made);
    gt_internal_give_back(session, _instance->slots);
    gt_internal_give_back(session, _instance->tables);
    gt_internal_give_back(session, _instance->texts);
    gt_internal_give_back(session, _instance);

    return;
}

struct gt_context*
gt_context_new(struct gt_session* _session,
               uint64_t           _root_seed)
{
    struct gt_context* context = NULL;

    if (_session->context_count == _session->context_capacity)
    {
        const uint32_t      capacity = _session->context_capacity + 8u;
        struct gt_context** contexts =
            (struct gt_context**)gt_internal_take(
                _session, sizeof(struct gt_context*) * capacity);

        if (contexts == NULL)
        {
            return NULL;
        }

        if (_session->context_count > 0u)
        {
            memcpy(contexts, _session->contexts,
                   sizeof(struct gt_context*) * _session->context_count);
        }

        gt_internal_give_back(_session, _session->contexts);
        _session->contexts         = contexts;
        _session->context_capacity = capacity;
    }

    context = (struct gt_context*)gt_internal_take(_session,
                                                   sizeof(*context));

    if (context == NULL)
    {
        return NULL;
    }

    context->session   = _session;
    context->root_seed = _root_seed;
    (void)d_rows_defaults(GT_INTERNAL_CONTEXT_ROWS,
                          GT_INTERNAL_COUNT(GT_INTERNAL_CONTEXT_ROWS),
                          &context->values);
    _session->contexts[_session->context_count++] = context;

    return context;
}

void
gt_context_free(struct gt_context* _context)
{
    struct gt_session* session = NULL;
    uint32_t           i       = 0u;

    if (_context == NULL)
    {
        return;
    }

    session = _context->session;

    for (i = 0u; i < _context->count; ++i)
    {
        gt_internal_instance_free(_context->instances[i]);
    }

    for (i = 0u; i < session->context_count; ++i)
    {
        if (session->contexts[i] == _context)
        {
            session->contexts[i] =
                session->contexts[session->context_count - 1u];
            --session->context_count;

            break;
        }
    }

    gt_internal_give_back(session, _context->instances);
    gt_internal_give_back(session, _context);

    return;
}

const struct dj_row*
gt_context_rows(uint32_t* _count)
{
    if (_count != NULL)
    {
        *_count = GT_INTERNAL_COUNT(GT_INTERNAL_CONTEXT_ROWS);
    }

    return GT_INTERNAL_CONTEXT_ROWS;
}

const struct gt_context_values*
gt_context_get(const struct gt_context* _context)
{
    return &_context->values;
}

// gt_internal_context_changed
//   a row every instance may read changed: none is grown.
static void
gt_internal_context_changed(struct gt_context* _context)
{
    uint32_t i = 0u;

    for (i = 0u; i < _context->count; ++i)
    {
        gt_internal_unmake(_context->instances[i]);
    }

    return;
}

int32_t
gt_context_set_choice(struct gt_context* _context,
                      const char*        _row,
                      const char*        _choice)
{
    const uint32_t     count  = GT_INTERNAL_COUNT(GT_INTERNAL_CONTEXT_ROWS);
    const uint32_t     at     = d_rows_find(GT_INTERNAL_CONTEXT_ROWS, count,
                                            _row);
    enum dj_row_status status = D_ROW_OK;

    if ( (at >= count) ||
         (_choice == NULL) )
    {
        return gt_internal_refuse(_context->session, GT_ERR_UNKNOWN, 0, NULL,
                                  NULL, _row, 0u, 0u, 0);
    }

    status = d_row_set_choice_named(&GT_INTERNAL_CONTEXT_ROWS[at],
                                    &_context->values, _choice);

    if (status != D_ROW_OK)
    {
        return gt_internal_refuse(_context->session, GT_ERR_ROW,
                                  (int32_t)status, NULL, NULL, _row, 0u, 0u,
                                  0);
    }

    gt_internal_context_changed(_context);

    return GT_OK;
}

int32_t
gt_context_set_real(struct gt_context* _context,
                    const char*        _row,
                    double             _value)
{
    const uint32_t     count  = GT_INTERNAL_COUNT(GT_INTERNAL_CONTEXT_ROWS);
    const uint32_t     at     = d_rows_find(GT_INTERNAL_CONTEXT_ROWS, count,
                                            _row);
    enum dj_row_status status = D_ROW_OK;

    if (at >= count)
    {
        return gt_internal_refuse(_context->session, GT_ERR_UNKNOWN, 0, NULL,
                                  NULL, _row, 0u, 0u, 0);
    }

    status = d_row_set_real(&GT_INTERNAL_CONTEXT_ROWS[at], &_context->values,
                            _value);

    if (status != D_ROW_OK)
    {
        return gt_internal_refuse(_context->session, GT_ERR_ROW,
                                  (int32_t)status, NULL, NULL, _row, 0u, 0u,
                                  0);
    }

    gt_internal_context_changed(_context);

    return GT_OK;
}

uint64_t
gt_context_root_seed(const struct gt_context* _context)
{
    return _context->root_seed;
}

uint64_t
gt_context_draws(const struct gt_context* _context)
{
    return _context->draws;
}

void
gt_context_set_draws(struct gt_context* _context,
                     uint64_t           _draws)
{
    _context->draws = _draws;

    return;
}

struct gt_instance*
gt_context_find(const struct gt_context* _context,
                const char*              _name)
{
    uint32_t i = 0u;

    if (_name == NULL)
    {
        return NULL;
    }

    for (i = 0u; i < _context->count; ++i)
    {
        if (strcmp(_context->instances[i]->name, _name) == 0)
        {
            return _context->instances[i];
        }
    }

    return NULL;
}

uint32_t
gt_context_count(const struct gt_context* _context)
{
    return _context->count;
}

struct gt_instance*
gt_context_at(const struct gt_context* _context,
              uint32_t                 _index)
{
    return (_index < _context->count) ? _context->instances[_index] : NULL;
}

struct gt_instance*
gt_context_add(struct gt_context*  _context,
               const char*         _name,
               const char*         _stem,
               uint32_t            _version,
               struct gt_instance* _parent)
{
    struct gt_session*    session  = _context->session;
    const struct gt_stem* stem     = gt_session_stem(session, _stem, _version);
    struct gt_instance*   instance = NULL;
    uint32_t              g        = 0u;
    uint32_t              at       = 0u;

    if ( (!gt_internal_name_ok(_name, 0u)) ||
         (gt_context_find(_context, _name) != NULL) )
    {
        (void)gt_internal_refuse(session, GT_ERR_NAME, 0, NULL, stem, _name,
                                 0u, 0u, 0);

        return NULL;
    }

    if ( (stem == NULL) ||
         ( (_parent != NULL) && (_parent->context != _context) ) )
    {
        (void)gt_internal_refuse(session, GT_ERR_UNKNOWN, 0, NULL, NULL,
                                 (stem == NULL) ? _stem : _name, 0u, 0u,
                                 (int64_t)_version);

        return NULL;
    }

    if (_context->count == _context->capacity)
    {
        const uint32_t       capacity  = _context->capacity + 16u;
        struct gt_instance** instances =
            (struct gt_instance**)gt_internal_take(
                session, sizeof(struct gt_instance*) * capacity);

        if (instances == NULL)
        {
            return NULL;
        }

        if (_context->count > 0u)
        {
            memcpy(instances, _context->instances,
                   sizeof(struct gt_instance*) * _context->count);
        }

        gt_internal_give_back(session, _context->instances);
        _context->instances = instances;
        _context->capacity  = capacity;
    }

    instance = (struct gt_instance*)gt_internal_take(session,
                                                     sizeof(*instance));

    if (instance == NULL)
    {
        return NULL;
    }

    instance->context   = _context;
    instance->stem      = stem;
    instance->parent    = _parent;
    instance->generator = -1;
    (void)gt_internal_keep(instance->name, _name);

    // one block each, of at least a byte, so a stem with no rows or no
    // needs is not mistaken for a refusal
    instance->values = gt_internal_take(session, (size_t)stem->rows_size + 1u);
    instance->inputs = (struct gt_internal_input*)gt_internal_take(
                           session, sizeof(struct gt_internal_input) *
                                    ((size_t)stem->need_count + 1u));
    instance->made   = (struct gt_internal_buffer*)gt_internal_take(
                           session, sizeof(struct gt_internal_buffer) *
                                    stem->gift_count);
    instance->slots  = (uint32_t*)gt_internal_take(
                           session, sizeof(uint32_t) * stem->gift_count);
    instance->tables = (struct dj_table*)gt_internal_take(
                           session, sizeof(struct dj_table) *
                                    stem->gift_count);
    instance->texts  = (struct dj_text*)gt_internal_take(
                           session, sizeof(struct dj_text) *
                                    stem->gift_count);

    if ( (instance->values == NULL) ||
         (instance->inputs == NULL) ||
         (instance->made == NULL)   ||
         (instance->slots == NULL)  ||
         (instance->tables == NULL) ||
         (instance->texts == NULL) )
    {
        // the refusal is the first allocation's; made may be null, which
        // gt_internal_instance_free allows
        gt_internal_instance_free(instance);

        return NULL;
    }

    instance->set.tables = instance->tables;
    instance->set.texts  = instance->texts;

    for (g = 0u; g < stem->gift_count; ++g)
    {
        if (stem->gives[g].shape == (int32_t)GT_SHAPE_TABLE)
        {
            instance->slots[g] = instance->set.table_count;
            instance->tables[instance->set.table_count].name   =
                stem->gives[g].name;
            instance->tables[instance->set.table_count].record =
                stem->gives[g].record;
            ++instance->set.table_count;
        }
        else
        {
            instance->slots[g] = instance->set.text_count;
            instance->texts[instance->set.text_count].name =
                stem->gives[g].name;
            ++instance->set.text_count;
        }
    }

    if (stem->row_count > 0u)
    {
        (void)d_rows_defaults(stem->rows, stem->row_count, instance->values);
    }

    // its seed: the root's seed at the count of draws
    instance->seed = d_random_seed_at(_context->root_seed, _context->draws);
    ++_context->draws;

    // into its place among the names
    at = _context->count;

    while ( (at > 0u) &&
            (strcmp(_context->instances[at - 1u]->name, instance->name) > 0) )
    {
        _context->instances[at] = _context->instances[at - 1u];
        --at;
    }

    _context->instances[at] = instance;
    ++_context->count;

    return instance;
}

int32_t
gt_context_remove(struct gt_context*  _context,
                  struct gt_instance* _instance)
{
    uint32_t i  = 0u;
    uint32_t at = _context->count;

    for (i = 0u; i < _context->count; ++i)
    {
        if (_context->instances[i] == _instance)
        {
            at = i;
        }
        else if (gt_internal_depends(_context->instances[i], _instance))
        {
            return gt_internal_refuse(_context->session, GT_ERR_NEED, 0,
                                      _context->instances[i], NULL,
                                      _instance->name, 0u, 0u, 0);
        }
    }

    if (at == _context->count)
    {
        return gt_internal_refuse(_context->session, GT_ERR_UNKNOWN, 0, NULL,
                                  NULL, NULL, 0u, 0u, 0);
    }

    gt_internal_instance_free(_instance);

    for (i = at; (i + 1u) < _context->count; ++i)
    {
        _context->instances[i] = _context->instances[i + 1u];
    }

    --_context->count;

    return GT_OK;
}


//==============================================================================
// 5.  AN INSTANCE
//==============================================================================

const char*
gt_instance_name(const struct gt_instance* _instance)
{
    return _instance->name;
}

const struct gt_stem*
gt_instance_stem(const struct gt_instance* _instance)
{
    return _instance->stem;
}

struct gt_instance*
gt_instance_parent(const struct gt_instance* _instance)
{
    return _instance->parent;
}

uint64_t
gt_instance_seed(const struct gt_instance* _instance)
{
    return _instance->seed;
}

void
gt_instance_set_seed(struct gt_instance* _instance,
                     uint64_t            _seed)
{
    _instance->seed = _seed;
    gt_internal_stale(_instance);

    return;
}

int32_t
gt_instance_set_generator(struct gt_instance* _instance,
                          const char*         _choice)
{
    uint32_t place = 0u;

    if (_choice == NULL)
    {
        _instance->generator = -1;
        gt_internal_stale(_instance);

        return GT_OK;
    }

    for (place = 0u; place < GT_INTERNAL_COUNT(GT_INTERNAL_GENERATORS);
         ++place)
    {
        if (strcmp(GT_INTERNAL_GENERATORS[place], _choice) == 0)
        {
            _instance->generator = (int32_t)place;
            gt_internal_stale(_instance);

            return GT_OK;
        }
    }

    return gt_internal_refuse(_instance->context->session, GT_ERR_ROW,
                              (int32_t)D_ROW_CHOICE, _instance, NULL,
                              "random.generator", 0u, 0u, 0);
}

int32_t
gt_instance_generator(const struct gt_instance* _instance)
{
    const struct gt_instance* at = _instance;

    while (at != NULL)
    {
        if (at->generator >= 0)
        {
            return at->generator;
        }

        at = at->parent;
    }

    return _instance->context->values.random_generator;
}

int32_t
gt_instance_set_scale(struct gt_instance* _instance,
                      double              _metres)
{
    // a NaN fails the first comparison
    if ( (!(_metres >= 0.0)) ||
         (_metres > D_ROW_UNBOUNDED) )
    {
        return gt_internal_refuse(_instance->context->session, GT_ERR_ROW,
                                  (int32_t)D_ROW_RANGE, _instance, NULL,
                                  "scale", 0u, 0u, 0);
    }

    _instance->scale = _metres;
    gt_internal_stale(_instance);

    return GT_OK;
}

int32_t
gt_instance_scale(const struct gt_instance* _instance,
                  double*                   _metres)
{
    const struct gt_instance* at    = _instance;
    double                    scale = _instance->context->values.scale;

    while (at != NULL)
    {
        if (at->scale > 0.0)
        {
            scale = at->scale;

            break;
        }

        at = at->parent;
    }

    if (!(scale > 0.0))
    {
        return gt_internal_refuse(_instance->context->session, GT_ERR_STATE,
                                  0, _instance, NULL, "scale", 0u, 0u, 0);
    }

    *_metres = scale;

    return GT_OK;
}

const void*
gt_instance_values(const struct gt_instance* _instance)
{
    return _instance->values;
}

// gt_internal_row
//   the row of an instance's stem named _row; null, with a report, when
// there is none.
static const struct dj_row*
gt_internal_row(struct gt_instance* _instance,
                const char*         _row)
{
    const struct gt_stem* stem = _instance->stem;
    const uint32_t        at   =
        (_row == NULL) ? stem->row_count
                       : d_rows_find(stem->rows, stem->row_count, _row);

    if (at >= stem->row_count)
    {
        (void)gt_internal_refuse(_instance->context->session, GT_ERR_UNKNOWN,
                                 0, _instance, NULL, _row, 0u, 0u, 0);

        return NULL;
    }

    return &stem->rows[at];
}

// gt_internal_set_done
//   what a setter comes to: a refusal with the row's status, or a change.
static int32_t
gt_internal_set_done(struct gt_instance* _instance,
                     const char*         _row,
                     enum dj_row_status  _status)
{
    if (_status != D_ROW_OK)
    {
        return gt_internal_refuse(_instance->context->session, GT_ERR_ROW,
                                  (int32_t)_status, _instance, NULL, _row,
                                  0u, 0u, 0);
    }

    gt_internal_stale(_instance);

    return GT_OK;
}

int32_t
gt_instance_set_bool(struct gt_instance* _instance,
                     const char*         _row,
                     bool                _value)
{
    const struct dj_row* row = gt_internal_row(_instance, _row);

    return (row == NULL)
               ? (int32_t)GT_ERR_UNKNOWN
               : gt_internal_set_done(
                     _instance, _row,
                     d_row_set_bool(row, _instance->values, _value));
}

int32_t
gt_instance_set_int(struct gt_instance* _instance,
                    const char*         _row,
                    int64_t             _value)
{
    const struct dj_row* row = gt_internal_row(_instance, _row);

    return (row == NULL)
               ? (int32_t)GT_ERR_UNKNOWN
               : gt_internal_set_done(
                     _instance, _row,
                     d_row_set_int(row, _instance->values, _value));
}

int32_t
gt_instance_set_real(struct gt_instance* _instance,
                     const char*         _row,
                     double              _value)
{
    const struct dj_row* row = gt_internal_row(_instance, _row);

    return (row == NULL)
               ? (int32_t)GT_ERR_UNKNOWN
               : gt_internal_set_done(
                     _instance, _row,
                     d_row_set_real(row, _instance->values, _value));
}

int32_t
gt_instance_set_choice(struct gt_instance* _instance,
                       const char*         _row,
                       const char*         _choice)
{
    const struct dj_row* row = gt_internal_row(_instance, _row);

    if (row == NULL)
    {
        return GT_ERR_UNKNOWN;
    }

    return gt_internal_set_done(
               _instance, _row,
               (_choice == NULL)
                   ? D_ROW_CHOICE
                   : d_row_set_choice_named(row, _instance->values, _choice));
}

int32_t
gt_instance_set_flags(struct gt_instance* _instance,
                      const char*         _row,
                      uint64_t            _bits)
{
    const struct dj_row* row = gt_internal_row(_instance, _row);

    return (row == NULL)
               ? (int32_t)GT_ERR_UNKNOWN
               : gt_internal_set_done(
                     _instance, _row,
                     d_row_set_flags(row, _instance->values, _bits));
}

int32_t
gt_instance_set_text(struct gt_instance* _instance,
                     const char*         _row,
                     const char*         _text,
                     size_t              _length)
{
    const struct dj_row* row = gt_internal_row(_instance, _row);

    return (row == NULL)
               ? (int32_t)GT_ERR_UNKNOWN
               : gt_internal_set_done(
                     _instance, _row,
                     d_row_set_text(row, _instance->values, _text, _length));
}

// gt_internal_need
//   the place of the need named _need; the count of needs, with a report,
// when there is none.
static uint32_t
gt_internal_need(struct gt_instance* _instance,
                 const char*         _need)
{
    const struct gt_stem* stem = _instance->stem;
    uint32_t              n    = 0u;

    for (n = 0u; (_need != NULL) && (n < stem->need_count); ++n)
    {
        if (strcmp(stem->needs[n].name, _need) == 0)
        {
            return n;
        }
    }

    (void)gt_internal_refuse(_instance->context->session, GT_ERR_UNKNOWN, 0,
                             _instance, NULL, _need, 0u, 0u, 0);

    return stem->need_count;
}

// gt_internal_give
//   meets need _n with a copy of _bytes bytes.
static int32_t
gt_internal_give(struct gt_instance* _instance,
                 uint32_t            _n,
                 const void*         _data,
                 size_t              _bytes)
{
    struct gt_session*        session = _instance->context->session;
    struct gt_internal_input* input   = &_instance->inputs[_n];
    struct gt_internal_buffer copy    = { NULL, 0u, 0u };

    if ( (_bytes > 0u) &&
         (gt_internal_add(session, &copy, _bytes) == NULL) )
    {
        session->report.instance = gt_internal_keep(session->report_instance,
                                                    _instance->name);

        return session->report.status;
    }

    if (_bytes > 0u)
    {
        memcpy(copy.data, _data, _bytes);
    }

    gt_internal_drop(session, &input->given);
    input->given = copy;
    input->how   = 1;
    input->from  = NULL;
    gt_internal_stale(_instance);

    return GT_OK;
}

int32_t
gt_instance_give_text(struct gt_instance* _instance,
                      const char*         _need,
                      const char*         _bytes,
                      size_t              _length)
{
    struct gt_session* session = _instance->context->session;
    const uint32_t     n       = gt_internal_need(_instance, _need);
    size_t             at      = 0u;

    if (n >= _instance->stem->need_count)
    {
        return GT_ERR_UNKNOWN;
    }

    if (_instance->stem->needs[n].shape != (int32_t)GT_SHAPE_TEXT)
    {
        return gt_internal_refuse(session, GT_ERR_NEED, 0, _instance, NULL,
                                  _need, 0u, 0u, 0);
    }

    if (!d_text_is_utf8(_bytes, _length, &at))
    {
        return gt_internal_refuse(session, GT_ERR_ARTIFACT,
                                  (int32_t)D_TABLES_UTF8, _instance, NULL,
                                  _need, (uint64_t)at, 0u, 0);
    }

    return gt_internal_give(_instance, n, _bytes, _length);
}

int32_t
gt_instance_give_rows(struct gt_instance* _instance,
                      const char*         _need,
                      const void*         _rows,
                      size_t              _count)
{
    struct gt_session* session = _instance->context->session;
    const uint32_t     n       = gt_internal_need(_instance, _need);
    size_t             row     = 0u;
    uint32_t           field   = 0u;

    if (n >= _instance->stem->need_count)
    {
        return GT_ERR_UNKNOWN;
    }

    if (_instance->stem->needs[n].shape != (int32_t)GT_SHAPE_TABLE)
    {
        return gt_internal_refuse(session, GT_ERR_NEED, 0, _instance, NULL,
                                  _need, 0u, 0u, 0);
    }

    if (d_record_refusal(_instance->stem->needs[n].record, _rows, _count,
                         &row, &field))
    {
        return gt_internal_refuse(session, GT_ERR_ARTIFACT,
                                  (int32_t)D_TABLES_NAN, _instance, NULL,
                                  _need, (uint64_t)row, field, 0);
    }

    return gt_internal_give(_instance, n, _rows,
                            _count * _instance->stem->needs[n].record->size);
}

int32_t
gt_instance_bind(struct gt_instance* _instance,
                 const char*         _need,
                 struct gt_instance* _from,
                 const char*         _gift)
{
    struct gt_session*    session = _instance->context->session;
    const uint32_t        n       = gt_internal_need(_instance, _need);
    const struct gt_need* need    = NULL;
    uint32_t              g       = 0u;

    if (n >= _instance->stem->need_count)
    {
        return GT_ERR_UNKNOWN;
    }

    need = &_instance->stem->needs[n];

    if (_from == NULL)
    {
        gt_internal_drop(session, &_instance->inputs[n].given);
        _instance->inputs[n].how  = 0;
        _instance->inputs[n].from = NULL;
        gt_internal_stale(_instance);

        return GT_OK;
    }

    for (g = 0u; (_gift != NULL) && (g < _from->stem->gift_count); ++g)
    {
        if (strcmp(_from->stem->gives[g].name, _gift) == 0)
        {
            break;
        }
    }

    if ( (_gift == NULL)                     ||
         (g >= _from->stem->gift_count)      ||
         (_from->context != _instance->context) )
    {
        return gt_internal_refuse(session, GT_ERR_UNKNOWN, 0, _instance, NULL,
                                  _gift, 0u, 0u, 0);
    }

    if ( (_from == _instance)                               ||
         (_from->stem->gives[g].shape != need->shape)       ||
         ( (need->shape == (int32_t)GT_SHAPE_TABLE) &&
           (!gt_internal_same_record(need->record,
                                     _from->stem->gives[g].record)) ) )
    {
        return gt_internal_refuse(session, GT_ERR_NEED, 0, _instance, NULL,
                                  _need, 0u, 0u, 0);
    }

    gt_internal_drop(session, &_instance->inputs[n].given);
    _instance->inputs[n].how  = 2;
    _instance->inputs[n].from = _from;
    _instance->inputs[n].gift = g;
    gt_internal_stale(_instance);

    return GT_OK;
}

bool
gt_instance_grown(const struct gt_instance* _instance)
{
    return (_instance->grown != 0);
}

const struct dj_tables*
gt_instance_made(const struct gt_instance* _instance)
{
    return (_instance->grown != 0) ? &_instance->set : NULL;
}

const void*
gt_instance_rows(const struct gt_instance* _instance,
                 const char*               _gift,
                 size_t*                   _count,
                 const struct dj_record**  _record)
{
    uint32_t at = 0u;

    if (_count != NULL)
    {
        *_count = 0u;
    }

    if ( (_instance->grown == 0) ||
         (_gift == NULL) )
    {
        return NULL;
    }

    at = d_tables_find_table(&_instance->set, _gift);

    if (at >= _instance->set.table_count)
    {
        return NULL;
    }

    if (_count != NULL)
    {
        *_count = _instance->tables[at].count;
    }

    if (_record != NULL)
    {
        *_record = _instance->tables[at].record;
    }

    return _instance->tables[at].rows;
}

const char*
gt_instance_text(const struct gt_instance* _instance,
                 const char*               _gift,
                 size_t*                   _length)
{
    uint32_t at = 0u;

    if (_length != NULL)
    {
        *_length = 0u;
    }

    if ( (_instance->grown == 0) ||
         (_gift == NULL) )
    {
        return NULL;
    }

    at = d_tables_find_text(&_instance->set, _gift);

    if (at >= _instance->set.text_count)
    {
        return NULL;
    }

    if (_length != NULL)
    {
        *_length = _instance->texts[at].length;
    }

    // a text of no bytes is still a text
    return (_instance->texts[at].bytes != NULL) ? _instance->texts[at].bytes
                                                : "";
}

int32_t
gt_instance_hash(const struct gt_instance* _instance,
                 uint32_t*                 _hash32,
                 uint64_t*                 _hash64)
{
    if (_instance->grown == 0)
    {
        return gt_internal_refuse(_instance->context->session, GT_ERR_STATE,
                                  0, _instance, NULL, NULL, 0u, 0u, 0);
    }

    if (_hash32 != NULL)
    {
        *_hash32 = _instance->hash32;
    }

    if (_hash64 != NULL)
    {
        *_hash64 = _instance->hash64;
    }

    return GT_OK;
}


//==============================================================================
// 6.  WHAT A STEM GROWS THROUGH
//==============================================================================

// gt_internal_gift
//   the place of the gift named _gift of shape _shape; the count of gifts,
// with a report, when there is none.
static uint32_t
gt_internal_gift(struct gt_grow* _grow,
                 const char*     _gift,
                 int32_t         _shape)
{
    const struct gt_stem* stem = _grow->instance->stem;
    uint32_t              g    = 0u;

    for (g = 0u; (_gift != NULL) && (g < stem->gift_count); ++g)
    {
        if ( (stem->gives[g].shape == _shape) &&
             (strcmp(stem->gives[g].name, _gift) == 0) )
        {
            return g;
        }
    }

    (void)gt_internal_refuse(_grow->instance->context->session,
                             GT_ERR_UNKNOWN, 0, _grow->instance, NULL, _gift,
                             0u, 0u, 0);

    return stem->gift_count;
}

// gt_internal_make
//   _bytes zeroed bytes at the end of gift _g, counted as output; null,
// with a report, when refused.
static unsigned char*
gt_internal_make(struct gt_grow* _grow,
                 uint32_t        _g,
                 size_t          _bytes)
{
    struct gt_instance* instance = _grow->instance;
    struct gt_session*  session  = instance->context->session;
    unsigned char*      at       = NULL;

    if ( (session->values.budget_output != 0u) &&
         ( (session->spent[GT_BUDGET_OUTPUT] + _bytes) >
           session->values.budget_output ) )
    {
        (void)gt_internal_refuse(session, GT_ERR_BUDGET, 0, instance, NULL,
                                 "budget.output", 0u, 0u, (int64_t)_bytes);

        return NULL;
    }

    at = gt_internal_add(session, &instance->made[_g], _bytes);

    if (at == NULL)
    {
        // the refusal is the session's: say whose growing it stopped
        session->report.stem     = instance->stem->name;
        session->report.instance = gt_internal_keep(session->report_instance,
                                                    instance->name);

        return NULL;
    }

    session->spent[GT_BUDGET_OUTPUT] += _bytes;
    instance->output                 += _bytes;

    return at;
}

uint64_t
gt_grow_seed(const struct gt_grow* _grow)
{
    return _grow->instance->seed;
}

struct dj_random*
gt_grow_random(struct gt_grow* _grow)
{
    return &_grow->random;
}

int32_t
gt_grow_scale(struct gt_grow* _grow,
              double*         _metres)
{
    return gt_instance_scale(_grow->instance, _metres);
}

int32_t
gt_grow_spend(struct gt_grow* _grow,
              uint64_t        _steps)
{
    struct gt_session* session = _grow->instance->context->session;

    session->spent[GT_BUDGET_STEPS] += _steps;

    if ( (session->values.budget_steps != 0u) &&
         (session->spent[GT_BUDGET_STEPS] > session->values.budget_steps) )
    {
        return gt_internal_refuse(session, GT_ERR_BUDGET, 0, _grow->instance,
                                  NULL, "budget.steps", 0u, 0u,
                                  (int64_t)_steps);
    }

    return GT_OK;
}

int32_t
gt_grow_cells(struct gt_grow* _grow,
              uint64_t        _cells)
{
    struct gt_session* session = _grow->instance->context->session;

    if ( (session->values.budget_cells != 0u) &&
         ( _cells >
           (session->values.budget_cells - session->spent[GT_BUDGET_CELLS]) ) )
    {
        return gt_internal_refuse(session, GT_ERR_BUDGET, 0, _grow->instance,
                                  NULL, "budget.cells", 0u, 0u,
                                  (int64_t)_cells);
    }

    session->spent[GT_BUDGET_CELLS] += _cells;

    return GT_OK;
}

uint64_t
gt_grow_room(const struct gt_grow* _grow,
             int32_t               _budget)
{
    const struct gt_session* session = _grow->instance->context->session;
    uint64_t                 bound   = 0u;

    switch (_budget)
    {
        case GT_BUDGET_STEPS:  bound = session->values.budget_steps;  break;
        case GT_BUDGET_BYTES:  bound = session->values.budget_bytes;  break;
        case GT_BUDGET_OUTPUT: bound = session->values.budget_output; break;
        case GT_BUDGET_CELLS:  bound = session->values.budget_cells;  break;
        default:               return 0u;
    }

    if (bound == 0u)
    {
        return UINT64_MAX;
    }

    return (session->spent[_budget] >= bound)
               ? 0u
               : (bound - session->spent[_budget]);
}

void*
gt_grow_rows(struct gt_grow* _grow,
             const char*     _gift,
             size_t          _count,
             size_t*         _first)
{
    const struct gt_stem* stem = _grow->instance->stem;
    const uint32_t        g    = gt_internal_gift(_grow, _gift,
                                                  (int32_t)GT_SHAPE_TABLE);
    size_t                size = 0u;

    if (g >= stem->gift_count)
    {
        return NULL;
    }

    size = stem->gives[g].record->size;

    if (_first != NULL)
    {
        *_first = _grow->instance->made[g].size / size;
    }

    return gt_internal_make(_grow, g, _count * size);
}

void*
gt_grow_table(struct gt_grow* _grow,
              const char*     _gift,
              size_t*         _count)
{
    const struct gt_stem* stem = _grow->instance->stem;
    const uint32_t        g    = gt_internal_gift(_grow, _gift,
                                                  (int32_t)GT_SHAPE_TABLE);

    if (_count != NULL)
    {
        *_count = 0u;
    }

    if (g >= stem->gift_count)
    {
        return NULL;
    }

    if (_count != NULL)
    {
        *_count = _grow->instance->made[g].size / stem->gives[g].record->size;
    }

    return _grow->instance->made[g].data;
}

int32_t
gt_grow_text(struct gt_grow* _grow,
             const char*     _gift,
             const char*     _bytes,
             size_t          _length,
             struct dj_span* _span)
{
    struct gt_instance* instance = _grow->instance;
    const uint32_t      g        = gt_internal_gift(_grow, _gift,
                                                    (int32_t)GT_SHAPE_TEXT);
    unsigned char*      at       = NULL;

    if (g >= instance->stem->gift_count)
    {
        return GT_ERR_UNKNOWN;
    }

    if (_span != NULL)
    {
        _span->offset = (uint32_t)instance->made[g].size;
        _span->length = (uint32_t)_length;
    }

    if (_length == 0u)
    {
        return GT_OK;
    }

    at = gt_internal_make(_grow, g, _length);

    if (at == NULL)
    {
        return instance->context->session->report.status;
    }

    memcpy(at, _bytes, _length);

    return GT_OK;
}

// gt_internal_input_of
//   what meets the need named _need of shape _shape: its bytes and their
// count; null when it is unmet.
static const unsigned char*
gt_internal_input_of(const struct gt_grow* _grow,
                     const char*           _need,
                     int32_t               _shape,
                     size_t*               _bytes,
                     uint32_t*             _place)
{
    const struct gt_instance* instance = _grow->instance;
    const struct gt_stem*     stem     = instance->stem;
    uint32_t                  n        = 0u;

    *_bytes = 0u;

    for (n = 0u; (_need != NULL) && (n < stem->need_count); ++n)
    {
        const struct gt_internal_input* input = &instance->inputs[n];

        if ( (stem->needs[n].shape != _shape) ||
             (strcmp(stem->needs[n].name, _need) != 0) )
        {
            continue;
        }

        *_place = n;

        if (input->how == 1)
        {
            *_bytes = input->given.size;

            // what is given may be nothing, and is still given
            return (input->given.data != NULL)
                       ? input->given.data
                       : (const unsigned char*)"";
        }

        if (input->how == 2)
        {
            *_bytes = input->from->made[input->gift].size;

            return (input->from->made[input->gift].data != NULL)
                       ? input->from->made[input->gift].data
                       : (const unsigned char*)"";
        }

        return NULL;
    }

    return NULL;
}

const void*
gt_grow_need_rows(const struct gt_grow* _grow,
                  const char*           _need,
                  size_t*               _count)
{
    size_t               bytes = 0u;
    uint32_t             place = 0u;
    const unsigned char* rows  = gt_internal_input_of(
                                     _grow, _need, (int32_t)GT_SHAPE_TABLE,
                                     &bytes, &place);

    if (_count != NULL)
    {
        *_count = (rows == NULL)
                      ? 0u
                      : (bytes /
                         _grow->instance->stem->needs[place].record->size);
    }

    return rows;
}

const char*
gt_grow_need_text(const struct gt_grow* _grow,
                  const char*           _need,
                  size_t*               _length)
{
    size_t               bytes = 0u;
    uint32_t             place = 0u;
    const unsigned char* text  = gt_internal_input_of(
                                     _grow, _need, (int32_t)GT_SHAPE_TEXT,
                                     &bytes, &place);

    if (_length != NULL)
    {
        *_length = bytes;
    }

    return (const char*)text;
}

int32_t
gt_grow_refuse(struct gt_grow* _grow,
               int32_t         _detail,
               const char*     _what,
               int64_t         _amount)
{
    return gt_internal_refuse(_grow->instance->context->session, GT_ERR_STEM,
                              _detail, _grow->instance, NULL, _what, 0u, 0u,
                              _amount);
}


//==============================================================================
// 7.  GROWING
//==============================================================================

// gt_internal_views
//   points an instance's set at what it has made.
static void
gt_internal_views(struct gt_instance* _instance)
{
    const struct gt_stem* stem = _instance->stem;
    uint32_t              g    = 0u;

    for (g = 0u; g < stem->gift_count; ++g)
    {
        const struct gt_internal_buffer* made = &_instance->made[g];

        if (stem->gives[g].shape == (int32_t)GT_SHAPE_TABLE)
        {
            _instance->tables[_instance->slots[g]].rows  = made->data;
            _instance->tables[_instance->slots[g]].count =
                made->size / stem->gives[g].record->size;
        }
        else
        {
            _instance->texts[_instance->slots[g]].bytes  =
                (const char*)made->data;
            _instance->texts[_instance->slots[g]].length = made->size;
        }
    }

    return;
}

// gt_internal_grow
//   grows one instance, whose givers are grown.
static int32_t
gt_internal_grow(struct gt_instance* _instance)
{
    struct gt_session*     session = _instance->context->session;
    const struct gt_stem*  stem    = _instance->stem;
    struct gt_grow         grow;
    struct dj_tables_fault fault;
    struct dj_hash         hash;
    enum dj_tables_status  found   = D_TABLES_OK;
    unsigned char*         scratch = NULL;
    size_t                 need    = 0u;
    int32_t                status  = GT_OK;
    uint32_t               n       = 0u;
    uint32_t               row     = 0u;

    gt_internal_unmake(_instance);

    for (n = 0u; n < stem->need_count; ++n)
    {
        if ( (stem->needs[n].required != 0) &&
             (_instance->inputs[n].how == 0) )
        {
            return gt_internal_refuse(session, GT_ERR_NEED, 0, _instance,
                                      NULL, stem->needs[n].name, 0u, 0u, 0);
        }
    }

    if ( (stem->row_count > 0u) &&
         (d_rows_check(stem->rows, stem->row_count, _instance->values, &row)
          != D_ROW_OK) )
    {
        return gt_internal_refuse(
                   session, GT_ERR_ROW,
                   (int32_t)d_rows_check(stem->rows, stem->row_count,
                                         _instance->values, NULL),
                   _instance, NULL, stem->rows[row].field.name, 0u, row, 0);
    }

    memset(&grow, 0, sizeof(grow));
    memset(&fault, 0, sizeof(fault));
    grow.instance = _instance;
    (void)d_random_start(&grow.random, gt_instance_generator(_instance),
                         _instance->seed);

    // any report from here on is this growing's
    session->report.status = GT_OK;
    status                 = stem->grow(&grow, _instance->values);

    if (status != GT_OK)
    {
        // a stem that gave a status and made no report still names itself
        if (session->report.status != status)
        {
            (void)gt_internal_refuse(session, status, 0, _instance, NULL,
                                     NULL, 0u, 0u, 0);
        }

        gt_internal_unmake(_instance);

        return status;
    }

    gt_internal_views(_instance);

    // what it made, held to what it declared
    need = d_tables_scratch(&_instance->set);

    if (need > 0u)
    {
        scratch = (unsigned char*)gt_internal_take(session, need);

        if (scratch == NULL)
        {
            session->report.stem     = stem->name;
            session->report.instance =
                gt_internal_keep(session->report_instance, _instance->name);
            gt_internal_unmake(_instance);

            return session->report.status;
        }
    }

    found = d_tables_check_rows(&_instance->set, scratch, &fault);
    gt_internal_give_back(session, scratch);

    if (found != D_TABLES_OK)
    {
        const char* what = (found == D_TABLES_UTF8)
                               ? _instance->texts[fault.text].name
                               : _instance->tables[fault.table].name;

        status = gt_internal_refuse(session, GT_ERR_ARTIFACT, (int32_t)found,
                                    _instance, NULL, what,
                                    (uint64_t)fault.row, fault.field, 0);
        gt_internal_unmake(_instance);

        return status;
    }

    if (stem->check != NULL)
    {
        session->report.status = GT_OK;
        status                 = stem->check(&grow, _instance->values,
                                             &_instance->set);

        if (status != GT_OK)
        {
            if (session->report.status != status)
            {
                (void)gt_internal_refuse(session, status, 0, _instance, NULL,
                                         NULL, 0u, 0u, 0);
            }

            gt_internal_unmake(_instance);

            return status;
        }
    }

    d_hash_start(&hash);

    if (stem->hash != NULL)
    {
        stem->hash(&_instance->set, &hash);
    }
    else
    {
        d_hash_text(&hash, stem->name, strlen(stem->name));
        d_hash_u32(&hash, stem->version);
        d_tables_hash(&hash, &_instance->set);
    }

    _instance->hash32 = d_hash_value32(&hash);
    _instance->hash64 = d_hash_value64(&hash);
    _instance->grown  = 1;

    return GT_OK;
}

int32_t
gt_context_grow(struct gt_context* _context)
{
    struct gt_session* session = _context->session;
    int32_t            status  = GT_OK;
    uint32_t           done    = 0u;
    uint32_t           i       = 0u;
    uint32_t           o       = 0u;

    session->spent[GT_BUDGET_STEPS] = 0u;
    session->spent[GT_BUDGET_CELLS] = 0u;

    for (done = 0u; (status == GT_OK) && (done < _context->count); ++done)
    {
        struct gt_instance* next = NULL;

        // the first by name whose parent and givers are all in order
        for (i = 0u; (next == NULL) && (i < _context->count); ++i)
        {
            struct gt_instance* instance = _context->instances[i];
            bool                ready    = (instance->mark != 2);

            for (o = 0u; ready && (o < _context->count); ++o)
            {
                if ( (_context->instances[o]->mark != 2) &&
                     gt_internal_depends(instance, _context->instances[o]) )
                {
                    ready = false;
                }
            }

            if (ready)
            {
                next = instance;
            }
        }

        if (next == NULL)
        {
            // none is free of the rest: a ring. Name the first left.
            for (i = 0u; i < _context->count; ++i)
            {
                if (_context->instances[i]->mark != 2)
                {
                    next = _context->instances[i];

                    break;
                }
            }

            status = gt_internal_refuse(session, GT_ERR_CYCLE, 0, next, NULL,
                                        NULL, 0u, 0u, 0);

            break;
        }

        if (next->grown == 0)
        {
            status = gt_internal_grow(next);
        }

        next->mark = 2;
    }

    for (i = 0u; i < _context->count; ++i)
    {
        _context->instances[i]->mark = 0;
    }

    return status;
}

int32_t
gt_context_hash(const struct gt_context* _context,
                uint32_t*                _hash32,
                uint64_t*                _hash64)
{
    struct dj_hash nothing;
    uint32_t       hash32 = 0u;
    uint64_t       hash64 = 0u;
    uint32_t       i      = 0u;

    d_hash_start(&nothing);
    hash32 = d_hash_value32(&nothing);
    hash64 = d_hash_value64(&nothing);

    for (i = 0u; i < _context->count; ++i)
    {
        const struct gt_instance* instance = _context->instances[i];

        if (instance->grown == 0)
        {
            return gt_internal_refuse(_context->session, GT_ERR_STATE, 0,
                                      instance, NULL, NULL, 0u, 0u, 0);
        }

        if (i == 0u)
        {
            hash32 = instance->hash32;
            hash64 = instance->hash64;
        }
        else
        {
            hash32 = d_hash_chain32(hash32, instance->hash32);
            hash64 = d_hash_chain64(hash64, instance->hash64);
        }
    }

    if (_hash32 != NULL)
    {
        *_hash32 = hash32;
    }

    if (_hash64 != NULL)
    {
        *_hash64 = hash64;
    }

    return GT_OK;
}
