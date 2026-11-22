/*******************************************************************************
* genterp [c]                                                             djin.c
*
*   Registering djins, reading them through chains of instances, binding by
* full name with real ranges held, and the exports a generated settings form
* is built from.
*
*
* path:      /src/genterp/c/djin/djin.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.11.10
*                                                            revised: 2026.11.10
*******************************************************************************/

#include "../../../../inc/genterp/c/djin/djin.h"  // corresponding header

// std
#include <stdio.h>   // snprintf
#include <stdlib.h>  // strtod, malloc, free
#include <string.h>  // memchr, memcpy, strlen, strncmp


//==============================================================================
// 1.  STATE
//==============================================================================

// the sources a binding can come from, by index: PROGRAM to OVERRIDE
#define GT_INTERNAL_SOURCES (D_OPTION_ENV_SOURCE_OVERRIDE + 1)

// everything the djins keep between calls. It was nine variables at file
// scope; it is one struct, so that a process may hold many (ruling 12).
struct gt_djin_state
{
    struct gt_djin*    djins[GT_CFG_DJIN_MAX];
    uint32_t           djin_count;
    const char* const* instances;         // into instance_text
    uint32_t           instance_count;
    char*              instance_text;     // the names, owned
    gt_djin_resolver   resolver;
    void*              resolver_context;
    // per source, scoped bindings that named an instance the list lost;
    // tried again whenever the list changes (3.)
    struct gt_strbuf   held[GT_INTERNAL_SOURCES];
    // 1 while bindings are carried across a change of instances
    int32_t            carrying;
    // what a module that defines djins keeps beside them, and how to
    // return it
    void*              module;
    void             (*module_free)(void* _module);
};

// The functions of this file take no state: each acts on the state in use.
// A caller that never names one has the process's own, which is why two
// objects are still at file scope: that state, and which state is in use.
static struct gt_djin_state  g_own;
static struct gt_djin_state* g_state = &g_own;

struct gt_djin_state*
gt_djin_state_new(void)
{
    return (struct gt_djin_state*)calloc(1u, sizeof(struct gt_djin_state));
}

// gt_internal_state_clear
//   returns what a state owns, and leaves it as a new one is.
static void
gt_internal_state_clear(struct gt_djin_state* _state)
{
    if ( (_state->module != NULL) &&
         (_state->module_free != NULL) )
    {
        _state->module_free(_state->module);
    }

    for (int32_t s = 0; s < GT_INTERNAL_SOURCES; ++s)
    {
        gt_strbuf_free(&_state->held[s]);
    }

    free(_state->instance_text);
    free((void*)_state->instances);
    memset(_state, 0, sizeof(*_state));

    return;
}

void
gt_djin_state_free(struct gt_djin_state* _state)
{
    if (_state == NULL)
    {
        // the process's own is emptied, and stays
        gt_internal_state_clear(&g_own);

        return;
    }

    if (g_state == _state)
    {
        g_state = &g_own;
    }

    gt_internal_state_clear(_state);
    free(_state);

    return;
}

struct gt_djin_state*
gt_djin_state_use(struct gt_djin_state* _state)
{
    struct gt_djin_state* before = (g_state == &g_own) ? NULL : g_state;

    g_state = (_state != NULL) ? _state : &g_own;

    return before;
}

struct gt_djin_state*
gt_djin_state_current(void)
{
    return g_state;
}

void*
gt_djin_state_module_in(const struct gt_djin_state* _state)
{
    return _state->module;
}

void
gt_djin_state_set_module_in(struct gt_djin_state* _state,
                            void*                 _module,
                            void                (*_free)(void* _module))
{
    _state->module      = _module;
    _state->module_free = _free;

    return;
}

void*
gt_djin_state_module(void)
{
    return gt_djin_state_module_in(g_state);
}

void
gt_djin_state_set_module(void*   _module,
                         void  (*_free)(void* _module))
{
    gt_djin_state_set_module_in(g_state, _module, _free);

    return;
}

#define GT_INTERNAL_LAYERS 32u

static void
gt_internal_say(char*       _message,
                size_t      _capacity,
                const char* _text)
{
    if ( (_message != NULL) &&
         (_capacity > 0u) )
    {
        snprintf(_message, _capacity, "%s", _text);
    }

    return;
}

// a source's name as genterp says it: the console binds from OVERRIDE
static const char*
gt_internal_source_name(int32_t _source)
{
    return (_source == D_OPTION_ENV_SOURCE_OVERRIDE)
               ? "console"
               : d_option_env_source_name(_source);
}


//==============================================================================
// 2.  REGISTERING
//==============================================================================

static void
gt_internal_djin_bind_program(struct gt_djin* _djin)
{
    if (_djin->program != NULL)
    {
        size_t offset = 0u;

        (void)d_option_env_load_from(&_djin->frame, _djin->program,
                                     D_OPTION_ENV_SOURCE_PROGRAM, &offset);
    }

    return;
}

static void
gt_internal_djin_apply_scopes(struct gt_djin_state* _state,
    struct gt_djin* _djin)
{
    if (_djin->scoping == GT_SCOPING_NAMED)
    {
        (void)d_option_env_set_scopes(&_djin->frame, _djin->scope_names,
                                      _djin->scope_count);
    }
    else if (_djin->scoping == GT_SCOPING_INSTANCES)
    {
        (void)d_option_env_set_scopes(&_djin->frame, _state->instances,
                                      _state->instance_count);
    }

    return;
}

int32_t
gt_djin_register_in(struct gt_djin_state* _state,
    struct gt_djin*                _djin,
    struct dj_option_env_registry* _registry,
    char*                          _message,
    size_t                         _capacity)
{
    _djin->state = _state;

    char text[256];

    if ( (_djin == NULL) ||
         (_registry == NULL) )
    {
        return GT_ERR_ARGUMENT;
    }

    if (_djin->registry != NULL)
    {
        snprintf(text, sizeof(text), "%s is registered already", _djin->name);
        gt_internal_say(_message, _capacity, text);

        return GT_ERR_SETTING;
    }

    if (_state->djin_count >= GT_CFG_DJIN_MAX)
    {
        gt_internal_say(_message, _capacity,
                        "more djins than GT_CFG_DJIN_MAX allows");

        return GT_ERR_CAPACITY;
    }

    struct dj_option_result r = d_option_env_set_name(&_djin->frame,
                                                      _djin->name);

    if (d_option_result_status(&r) != D_OPTION_STATUS_OK)
    {
        snprintf(text, sizeof(text), "%s is not an identifier", _djin->name);
        gt_internal_say(_message, _capacity, text);

        return GT_ERR_SETTING;
    }

    for (uint32_t i = 0u; i < _djin->count; ++i)
    {
        const struct gt_djin_row* row = &_djin->rows[i];

        // a real knob is checked here, since the preprocessor cannot
        if ( (row->var.kind == D_OPTION_ENV_KIND_REAL) &&
             ( (row->var.real < row->meta.minimum) ||
               (row->var.real > row->meta.maximum) ) )
        {
            char value[40];

            gt_format_real(value, sizeof(value), row->var.real);
            snprintf(text, sizeof(text),
                     "%s.%s: its default %s (%s) is outside %g to %g",
                     _djin->name, row->var.name, value,
                     (row->var.knob != NULL) ? row->var.knob : "no knob",
                     row->meta.minimum, row->meta.maximum);
            gt_internal_say(_message, _capacity, text);

            return GT_ERR_SETTING;
        }

        r = d_option_env_declare(&_djin->frame, &row->var);

        if (d_option_result_status(&r) != D_OPTION_STATUS_OK)
        {
            snprintf(text, sizeof(text), "%s.%s cannot be declared: %s",
                     _djin->name, row->var.name,
                     d_option_status_name((enum dj_option_status)
                                              d_option_result_status(&r)));
            gt_internal_say(_message, _capacity, text);

            return GT_ERR_SETTING;
        }
    }

    r = d_option_env_registry_add(_registry, &_djin->frame);

    if (d_option_result_status(&r) != D_OPTION_STATUS_OK)
    {
        snprintf(text, sizeof(text), "the registry refuses %s: %s",
                 _djin->name,
                 d_option_status_name((enum dj_option_status)
                                          d_option_result_status(&r)));
        gt_internal_say(_message, _capacity, text);

        return GT_ERR_SETTING;
    }

    _djin->registry          = _registry;
    _state->djins[_state->djin_count++]  = _djin;
    gt_internal_djin_apply_scopes(_state, _djin);
    gt_internal_djin_bind_program(_djin);

    return GT_OK;
}

int32_t
gt_djin_register(struct gt_djin*                _djin,
                 struct dj_option_env_registry* _registry,
                 char*                          _message,
                 size_t                         _capacity)
{
    return gt_djin_register_in(g_state, _djin, _registry, _message, _capacity);
}

/*
gt_djin_unregister_all
  A frame keeps its declarations, and option_env cannot take one back, so a
djin's frame is made empty again by zeroing it: its module makes it over its
storage again (GT_DJIN_VIEW) before it registers once more.
*/
void
gt_djin_unregister_all_in(struct gt_djin_state* _state)
{
    for (uint32_t i = 0u; i < _state->djin_count; ++i)
    {
        struct gt_djin* d = _state->djins[i];

        if (d->registry != NULL)
        {
            (void)d_option_env_registry_remove(d->registry, &d->frame);
        }

        d->registry = NULL;
        memset(&d->frame, 0, sizeof(d->frame));
    }

    _state->djin_count = 0u;

    return;
}

void
gt_djin_unregister_all(void)
{
    gt_djin_unregister_all_in(g_state);
    return;
}

uint32_t
gt_djin_count_in(struct gt_djin_state* _state)
{
    return _state->djin_count;
}

uint32_t
gt_djin_count(void)
{
    return gt_djin_count_in(g_state);
}

struct gt_djin*
gt_djin_at_in(struct gt_djin_state* _state,
    uint32_t _index)
{
    return (_index < _state->djin_count) ? _state->djins[_index] : NULL;
}

struct gt_djin*
gt_djin_at(uint32_t _index)
{
    return gt_djin_at_in(g_state, _index);
}

struct gt_djin*
gt_djin_find_in(struct gt_djin_state* _state,
    const char* _name,
    size_t      _size)
{
    for (uint32_t i = 0u; i < _state->djin_count; ++i)
    {
        if ( (strlen(_state->djins[i]->name) == _size) &&
             (strncmp(_state->djins[i]->name, _name, _size) == 0) )
        {
            return _state->djins[i];
        }
    }

    return NULL;
}

struct gt_djin*
gt_djin_find(const char* _name,
             size_t      _size)
{
    return gt_djin_find_in(g_state, _name, _size);
}

static struct gt_djin*
gt_internal_djin_of_frame(struct gt_djin_state* _state,
    const struct dj_option_env* _frame)
{
    for (uint32_t i = 0u; i < _state->djin_count; ++i)
    {
        if (&_state->djins[i]->frame == _frame)
        {
            return _state->djins[i];
        }
    }

    return NULL;
}

uint32_t
gt_djin_var(const struct gt_djin* _djin,
            uint32_t              _row)
{
    return D_OPTION_ENV_ID(_djin->frame.depth, _row);
}

int32_t
gt_djin_row_index(const struct gt_djin* _djin,
                  const char*           _name)
{
    for (uint32_t i = 0u; i < _djin->count; ++i)
    {
        if (strcmp(_djin->rows[i].var.name, _name) == 0)
        {
            return (int32_t)i;
        }
    }

    return -1;
}

void
gt_djin_clear(struct gt_djin* _djin)
{
    d_option_env_clear(&_djin->frame);
    gt_internal_djin_bind_program(_djin);

    return;
}

void
gt_djin_clear_source(struct gt_djin* _djin,
                     int32_t         _source)
{
    const uint32_t scopes = _djin->frame.scope_count;

    for (uint32_t s = 0u; s <= scopes; ++s)
    {
        const uint32_t scope = (s == 0u) ? D_OPTION_ENV_GLOBAL
                                         : gt_djin_scope(_djin, (int32_t)s - 1);

        // a scope nothing binds in has nothing to remove
        if ( (s > 0u) &&
             (!d_option_env_scope_is_bound(&_djin->frame, scope)) )
        {
            continue;
        }

        for (uint32_t row = 0u; row < _djin->count; ++row)
        {
            (void)d_option_env_unset_from(&_djin->frame, scope,
                                          gt_djin_var(_djin, row), _source);
        }
    }

    return;
}


//==============================================================================
// 3.  INSTANCES
//==============================================================================

// written in 6.: the scoped bindings of every instance-scoped djin made
// from one source, as a script, and their removal
static void gt_internal_scoped_script(struct gt_djin_state* _state,
    int32_t           _source,
                                      struct gt_strbuf* _out);
static void gt_internal_unbind_scoped(struct gt_djin_state* _state);

// 1 when _names keeps the current list as its start: every scope id stands
static int
gt_internal_extends(struct gt_djin_state* _state,
    const char* const* _names,
    uint32_t           _count)
{
    if (_count < _state->instance_count)
    {
        return 0;
    }

    for (uint32_t i = 0u; i < _state->instance_count; ++i)
    {
        if ( (_names[i] != _state->instances[i]) &&
             (strcmp(_names[i], _state->instances[i]) != 0) )
        {
            return 0;
        }
    }

    return 1;
}

/*
gt_djin_set_instances
  option_env keys a scoped binding by its scope's id, and an instance's
scope id is its place in the list; a setting means the instance's name. So
when the list changes other than by growing at its end -- a template is
loaded, the graph is built again -- every binding in an instance's scope is
written out by name, source by source, unbound, and bound again by name
once the new names stand. A binding naming an instance the new list lacks
is held, with the others like it, and tried again at every change after:
an edit outlives a template that loses its instance for a while (uxoxo's
overlay rule). The resolver is not asked while carrying.
*/
void
gt_djin_set_instances_in(struct gt_djin_state* _state,
    const char* const* _names,
    uint32_t           _count)
{
    struct gt_strbuf carried[GT_INTERNAL_SOURCES];
    size_t           bytes = 1u;

    // the names are copied: a caller's go with its graph, and the frames
    // keep pointing at whatever names they were given
    for (uint32_t i = 0u; i < _count; ++i)
    {
        bytes += strlen(_names[i]) + 1u;
    }

    char*        text  = (char*)malloc(bytes);
    const char** names = (const char**)malloc(sizeof(char*) *
                                              ((_count > 0u) ? _count : 1u));

    if ( (text == NULL) ||
         (names == NULL) )
    {
        free(text);
        free((void*)names);

        return;
    }

    for (uint32_t i = 0u, at = 0u; i < _count; ++i)
    {
        const size_t n = strlen(_names[i]) + 1u;

        memcpy(text + at, _names[i], n);
        names[i] = text + at;
        at      += (uint32_t)n;
    }

    // what was held is tried again whenever the list changes; the rest is
    // carried only when ids move
    const int carry = !gt_internal_extends(_state, names, _count);
    const int retry = carry || (gt_djin_held_in(_state, -1, NULL) > 0u);

    for (int32_t s = D_OPTION_ENV_SOURCE_PROGRAM; retry &&
                                                  (s < GT_INTERNAL_SOURCES);
         ++s)
    {
        gt_strbuf_init(&carried[s]);
        gt_strbuf_append(&carried[s], gt_strbuf_text(&_state->held[s]));
        gt_strbuf_clear(&_state->held[s]);

        if (carry)
        {
            gt_internal_scoped_script(_state, s, &carried[s]);
        }
    }

    if (carry)
    {
        gt_internal_unbind_scoped(_state);
    }

    char*              old_text  = _state->instance_text;
    const char* const* old_names = _state->instances;

    _state->instances      = names;
    _state->instance_count = _count;
    _state->instance_text  = text;

    for (uint32_t i = 0u; i < _state->djin_count; ++i)
    {
        if (_state->djins[i]->scoping == GT_SCOPING_INSTANCES)
        {
            gt_internal_djin_apply_scopes(_state, _state->djins[i]);
        }
    }

    free(old_text);
    free((void*)old_names);

    if (!retry)
    {
        return;
    }

    struct dj_option_env_registry* registry = (_state->djin_count > 0u)
                                                  ? _state->djins[0]->registry
                                                  : NULL;

    _state->carrying = 1;

    for (int32_t s = D_OPTION_ENV_SOURCE_PROGRAM; s < GT_INTERNAL_SOURCES;
         ++s)
    {
        const char* line = gt_strbuf_text(&carried[s]);

        while ( (registry != NULL) &&
                (*line != '\0') )
        {
            const char* end = strchr(line, '\n');
            const size_t n  = (end != NULL) ? (size_t)(end - line)
                                            : strlen(line);
            char         statement[512];

            if ( (n > 0u) &&
                 (n < sizeof(statement)) )
            {
                memcpy(statement, line, n);
                statement[n] = '\0';

                if (gt_settings_put_in(_state, registry, statement, s, NULL,
                                       0u) != GT_OK)
                {
                    gt_strbuf_append(&_state->held[s], statement);
                    gt_strbuf_append(&_state->held[s], "\n");
                }
            }

            line += n + ((end != NULL) ? 1u : 0u);
        }

        gt_strbuf_free(&carried[s]);
    }

    _state->carrying = 0;

    return;
}

void
gt_djin_set_instances(const char* const* _names,
                      uint32_t           _count)
{
    gt_djin_set_instances_in(g_state, _names, _count);
    return;
}

uint32_t
gt_djin_held_in(struct gt_djin_state* _state,
    int32_t           _source,
    struct gt_strbuf* _out)
{
    uint32_t lines = 0u;

    for (int32_t s = D_OPTION_ENV_SOURCE_PROGRAM; s < GT_INTERNAL_SOURCES;
         ++s)
    {
        if ( (_source >= 0) &&
             (_source != s) )
        {
            continue;
        }

        for (const char* p = gt_strbuf_text(&_state->held[s]); *p != '\0'; ++p)
        {
            lines += (*p == '\n') ? 1u : 0u;
        }

        if (_out != NULL)
        {
            gt_strbuf_append(_out, gt_strbuf_text(&_state->held[s]));
        }
    }

    return lines;
}

uint32_t
gt_djin_held(int32_t           _source,
             struct gt_strbuf* _out)
{
    return gt_djin_held_in(g_state, _source, _out);
}

void
gt_djin_drop_held_in(struct gt_djin_state* _state,
    int32_t _source)
{
    for (int32_t s = D_OPTION_ENV_SOURCE_PROGRAM; s < GT_INTERNAL_SOURCES;
         ++s)
    {
        if ( (_source < 0) ||
             (_source == s) )
        {
            gt_strbuf_clear(&_state->held[s]);
        }
    }

    return;
}

void
gt_djin_drop_held(int32_t _source)
{
    gt_djin_drop_held_in(g_state, _source);
    return;
}

const char* const*
gt_djin_instances_in(struct gt_djin_state* _state,
    uint32_t* _count)
{
    if (_count != NULL)
    {
        *_count = _state->instance_count;
    }

    return _state->instances;
}

const char* const*
gt_djin_instances(uint32_t* _count)
{
    return gt_djin_instances_in(g_state, _count);
}

uint32_t
gt_djin_scope(const struct gt_djin* _djin,
              int32_t               _index)
{
    return D_OPTION_ENV_ID(_djin->frame.depth, (uint32_t)_index + 1u);
}

void
gt_djin_set_resolver_in(struct gt_djin_state* _state,
    gt_djin_resolver _resolver,
    void*            _context)
{
    _state->resolver         = _resolver;
    _state->resolver_context = _context;

    return;
}

void
gt_djin_set_resolver(gt_djin_resolver _resolver,
                     void*            _context)
{
    gt_djin_set_resolver_in(g_state, _resolver, _context);
    return;
}


//==============================================================================
// 4.  READING
//==============================================================================

/*
gt_djin_get
  option_env answers for one scope: its binding of highest standing, or the
global one's. A chain asks each of its scopes for the best binding made in
that scope itself -- the first layer whose scope is the one asked -- and
keeps the best of them by standing, the earlier (more specific) on a tie;
then the global binding takes over only by standing strictly higher. With
no binding anywhere the default stands.
*/
int32_t
gt_djin_get(const struct gt_djin*       _djin,
            uint32_t                    _row,
            const int32_t*              _chain,
            uint32_t                    _count,
            struct dj_option_env_value* _value)
{
    const uint32_t var        = gt_djin_var(_djin, _row);
    int32_t        best_place = -1;
    int32_t        best_rank  = -1;

    for (uint32_t k = 0u; k < _count; ++k)
    {
        const int32_t index = _chain[k];

        if ( (index < 0) ||
             ((uint32_t)index >= _djin->frame.scope_count) )
        {
            continue;
        }

        const uint32_t scope = gt_djin_scope(_djin, index);

        if (!d_option_env_scope_is_bound(&_djin->frame, scope))
        {
            continue;
        }

        struct dj_option_env_layer layers[GT_INTERNAL_LAYERS];
        const size_t               n = d_option_env_layers(&_djin->frame, scope,
                                                           var, layers,
                                                           GT_INTERNAL_LAYERS);

        for (size_t j = 0u; (n != (size_t)-1) && (j < n) &&
                            (j < GT_INTERNAL_LAYERS); ++j)
        {
            // djinterp lists the default last, as a layer that binds
            // nothing (since 2026.11.19); only bindings are weighed here
            if ( (layers[j].value.bound) &&
                 (layers[j].scope == scope) )
            {
                // the best binding this scope makes itself
                if (layers[j].value.source > best_rank)
                {
                    best_rank  = layers[j].value.source;
                    best_place = (int32_t)k;
                    *_value    = layers[j].value;
                }

                break;
            }
        }
    }

    struct dj_option_env_value global;

    (void)d_option_env_get(&_djin->frame, D_OPTION_ENV_GLOBAL, var, &global);

    if ( (best_place < 0) ||
         ( (global.bound) &&
           (global.source > best_rank) ) )
    {
        *_value = global;

        return global.bound ? (int32_t)_count : -1;
    }

    return best_place;
}

double
gt_djin_real(const struct gt_djin* _djin,
             uint32_t              _row,
             const int32_t*        _chain,
             uint32_t              _count)
{
    struct dj_option_env_value v;

    (void)gt_djin_get(_djin, _row, _chain, _count, &v);

    return v.real;
}

int64_t
gt_djin_int(const struct gt_djin* _djin,
            uint32_t              _row,
            const int32_t*        _chain,
            uint32_t              _count)
{
    struct dj_option_env_value v;

    (void)gt_djin_get(_djin, _row, _chain, _count, &v);

    return v.integer;
}

int32_t
gt_djin_bool(const struct gt_djin* _djin,
             uint32_t              _row,
             const int32_t*        _chain,
             uint32_t              _count)
{
    return (gt_djin_int(_djin, _row, _chain, _count) != 0) ? 1 : 0;
}

const char*
gt_djin_text(const struct gt_djin* _djin,
             uint32_t              _row,
             const int32_t*        _chain,
             uint32_t              _count)
{
    struct dj_option_env_value v;

    (void)gt_djin_get(_djin, _row, _chain, _count, &v);

    return (v.text != NULL) ? v.text : "";
}

double
gt_djin_named_real(const struct gt_djin* _djin,
                   uint32_t              _row,
                   uint32_t              _scope)
{
    const int32_t chain = (int32_t)_scope;

    return gt_djin_real(_djin, _row, &chain, 1u);
}

const char*
gt_djin_named_text(const struct gt_djin* _djin,
                   uint32_t              _row,
                   uint32_t              _scope)
{
    const int32_t chain = (int32_t)_scope;

    return gt_djin_text(_djin, _row, &chain, 1u);
}

/*
gt_djin_value_text
  As option_env writes a value: a CHOICE or a named INT by name, FLAGS as
names joined by '|' (a name covering every set bit first, as "all" does),
a real by the shortest text that reads back the same.
*/
void
gt_djin_value_text(const struct dj_option_env_var*   _row,
                   const struct dj_option_env_value* _value,
                   char*                             _out,
                   size_t                            _capacity)
{
    if (_capacity == 0u)
    {
        return;
    }

    _out[0] = '\0';

    switch (_row->kind)
    {
        case D_OPTION_ENV_KIND_BOOL:
            snprintf(_out, _capacity, "%s", _value->integer ? "true" : "false");
            break;

        case D_OPTION_ENV_KIND_REAL:
            gt_format_real(_out, _capacity, _value->real);
            break;

        case D_OPTION_ENV_KIND_TEXT:
            snprintf(_out, _capacity, "%s",
                     (_value->text != NULL) ? _value->text : "");
            break;

        case D_OPTION_ENV_KIND_FLAGS:
        {
            size_t  w    = 0u;
            int64_t left = _value->integer;

            // a name that is exactly the value
            for (uint32_t i = 0u; i < _row->name_count; ++i)
            {
                if (_row->names[i].value == left)
                {
                    snprintf(_out, _capacity, "%s", _row->names[i].name);

                    return;
                }
            }

            for (uint32_t i = 0u; (i < _row->name_count) && (left != 0); ++i)
            {
                const int64_t bits = _row->names[i].value;

                if ( (bits != 0) &&
                     ((left & bits) == bits) )
                {
                    const int made = snprintf(_out + w, _capacity - w, "%s%s",
                                              (w > 0u) ? "|" : "",
                                              _row->names[i].name);

                    w    += (made > 0) ? (size_t)made : 0u;
                    left &= ~bits;

                    if (w >= _capacity)
                    {
                        return;
                    }
                }
            }

            if (w == 0u)
            {
                snprintf(_out, _capacity, "0");
            }

            break;
        }

        default:
        {
            // INT and CHOICE: by name where the value has one
            for (uint32_t i = 0u; i < _row->name_count; ++i)
            {
                if (_row->names[i].value == _value->integer)
                {
                    snprintf(_out, _capacity, "%s", _row->names[i].name);

                    return;
                }
            }

            snprintf(_out, _capacity, "%lld", (long long)_value->integer);
            break;
        }
    }

    return;
}


//==============================================================================
// 5.  SETTINGS BY FULL NAME
//==============================================================================

struct gt_internal_name
{
    struct dj_option_env* frame;
    struct gt_djin*       djin;
    uint32_t              var;
    uint32_t              scope;
    int32_t               row;      // -1 when the name names nothing
};

// the name a statement binds, without '-' and space
static void
gt_internal_statement_name(const char*  _statement,
                           const char** _name,
                           size_t*      _size,
                           int*         _unset)
{
    const char* p = _statement;

    while ( (*p == ' ') ||
            (*p == '\t') )
    {
        ++p;
    }

    *_unset = (*p == '-');

    if (*_unset)
    {
        ++p;
    }

    const char* end = p;

    while ( (*end != '\0') &&
            (*end != '=')  &&
            (*end != ' ')  &&
            (*end != '\t') )
    {
        ++end;
    }

    *_name = p;
    *_size = (size_t)(end - p);

    return;
}

static void
gt_internal_resolve_name(struct gt_djin_state* _state,
    struct dj_option_env_registry* _registry,
    const char*                    _name,
    size_t                         _size,
    struct gt_internal_name*       _out)
{
    _out->frame = d_option_env_registry_target(_registry, _name, _size);
    _out->djin  = gt_internal_djin_of_frame(_state, _out->frame);
    _out->row   = -1;
    _out->scope = D_OPTION_ENV_GLOBAL;

    if (_out->djin == NULL)
    {
        return;
    }

    // the frame resolves what follows the djin's name
    const char* dot = (const char*)memchr(_name, '.', _size);

    if (dot == NULL)
    {
        return;
    }

    const size_t            rest = _size - (size_t)(dot + 1 - _name);
    struct dj_option_result r    = d_option_env_resolve(_out->frame, dot + 1,
                                                        rest, &_out->scope);

    if (d_option_result_status(&r) != D_OPTION_STATUS_OK)
    {
        return;
    }

    _out->var = r.payload.value;

    if (D_OPTION_ENV_ID_DEPTH(_out->var) == _out->djin->frame.depth)
    {
        _out->row = (int32_t)D_OPTION_ENV_ID_INDEX(_out->var);
    }

    return;
}

// what a row takes, in words
static void
gt_internal_takes(const struct gt_djin_row* _row,
                  char*                     _out,
                  size_t                    _capacity)
{
    const struct dj_option_env_var* v = &_row->var;
    size_t                          w = 0u;

    switch (v->kind)
    {
        case D_OPTION_ENV_KIND_BOOL:
            snprintf(_out, _capacity, "true or false");
            return;

        case D_OPTION_ENV_KIND_REAL:
            if ( (_row->meta.minimum > -GT_DJIN_UNBOUNDED) ||
                 (_row->meta.maximum < GT_DJIN_UNBOUNDED) )
            {
                snprintf(_out, _capacity, "a number from %g to %g",
                         _row->meta.minimum, _row->meta.maximum);
            }
            else
            {
                snprintf(_out, _capacity, "a number");
            }

            return;

        case D_OPTION_ENV_KIND_TEXT:
            snprintf(_out, _capacity, "%s",
                     (_row->meta.hint == GT_HINT_COLOR) ? "a color, #rrggbb, "
                                                          "or nothing"
                   : (_row->meta.hint == GT_HINT_PIN)   ? "a cell, q,r, or "
                                                          "nothing"
                                                        : "any text");
            return;

        case D_OPTION_ENV_KIND_INT:
            if ( (v->minimum != INT64_MIN) ||
                 (v->maximum != INT64_MAX) )
            {
                w = (size_t)snprintf(_out, _capacity, "a whole number from "
                                     "%lld to %lld", (long long)v->minimum,
                                     (long long)v->maximum);
            }
            else
            {
                w = (size_t)snprintf(_out, _capacity, "a whole number");
            }

            break;

        default:
            w = (size_t)snprintf(_out, _capacity, "%s",
                                 (v->kind == D_OPTION_ENV_KIND_FLAGS)
                                     ? "names joined by |, from"
                                     : "one of");
            break;
    }

    for (uint32_t i = 0u; (i < v->name_count) && (w < _capacity); ++i)
    {
        const int made = snprintf(_out + w, _capacity - w, "%s%s",
                                  (i == 0u) ? " " : ", ", v->names[i].name);

        w += (made > 0) ? (size_t)made : 0u;
    }

    return;
}

// this source's own binding of a variable in a scope, where it has one
static int
gt_internal_own_binding(const struct dj_option_env*  _frame,
                        uint32_t                     _scope,
                        uint32_t                     _var,
                        int32_t                      _source,
                        struct dj_option_env_value*  _value)
{
    struct dj_option_env_layer layers[GT_INTERNAL_LAYERS];
    const size_t               n = d_option_env_layers(_frame, _scope, _var,
                                                       layers,
                                                       GT_INTERNAL_LAYERS);

    for (size_t j = 0u; (n != (size_t)-1) && (j < n) &&
                        (j < GT_INTERNAL_LAYERS); ++j)
    {
        if ( (layers[j].value.bound)              &&
             (layers[j].frame == _frame)          &&
             (layers[j].value.source == _source)  &&
             (layers[j].scope == _scope) )
        {
            *_value = layers[j].value;

            return 1;
        }
    }

    return 0;
}

static int
gt_internal_is_hex(char _c)
{
    return ( (_c >= '0') && (_c <= '9') ) ||
           ( (_c >= 'a') && (_c <= 'f') ) ||
           ( (_c >= 'A') && (_c <= 'F') );
}

/*
gt_internal_value_ok
  What option_env does not check and genterp's meta asks for: a real's range,
a color's form (#rgb or #rrggbb), a pin's (q,r, or nothing).
*/
static int
gt_internal_value_ok(const struct gt_djin_row*         _row,
                     const struct dj_option_env_value* _value,
                     char*                             _why,
                     size_t                            _capacity)
{
    if (_row->var.kind == D_OPTION_ENV_KIND_REAL)
    {
        const double v = _value->real;

        if ( (v != v)                    ||
             (v < _row->meta.minimum)   ||
             (v > _row->meta.maximum) )
        {
            char text[40];

            gt_format_real(text, sizeof(text), v);
            snprintf(_why, _capacity, "takes a number from %g to %g; %s is "
                     "out of range", _row->meta.minimum, _row->meta.maximum,
                     text);

            return 0;
        }

        return 1;
    }

    if (_row->var.kind != D_OPTION_ENV_KIND_TEXT)
    {
        return 1;
    }

    const char*  t = (_value->text != NULL) ? _value->text : "";
    const size_t n = strlen(t);

    // a color, or nothing: an instance's color left to its view
    if ( (_row->meta.hint == GT_HINT_COLOR) &&
         (n > 0u) )
    {
        int ok = (t[0] == '#') && ( (n == 4u) || (n == 7u) );

        for (size_t i = 1u; ok && (i < n); ++i)
        {
            ok = gt_internal_is_hex(t[i]);
        }

        if (!ok)
        {
            snprintf(_why, _capacity, "takes a color, #rrggbb; \"%s\" is not "
                     "one", t);
        }

        return ok;
    }

    if ( (_row->meta.hint == GT_HINT_PIN) &&
         (n > 0u) )
    {
        size_t i     = 0u;
        int    parts = 0;

        for (int k = 0; k < 2; ++k)
        {
            const size_t start = i;

            i += ( (i < n) && (t[i] == '-') ) ? 1u : 0u;

            while ( (i < n) &&
                    (t[i] >= '0') &&
                    (t[i] <= '9') )
            {
                ++i;
            }

            parts += (i > start) && (t[i - 1u] != '-');

            if ( (k == 0) &&
                 (i < n)  &&
                 (t[i] == ',') )
            {
                ++i;
            }
        }

        if ( (parts != 2) ||
             (i != n) )
        {
            snprintf(_why, _capacity, "takes a cell, q,r -- 3,-12 -- or "
                     "nothing; \"%s\" is not one", t);

            return 0;
        }
    }

    return 1;
}

int32_t
gt_settings_put_in(struct gt_djin_state* _state,
    struct dj_option_env_registry* _registry,
    const char*                    _statement,
    int32_t                        _source,
    char*                          _message,
    size_t                         _capacity)
{
    const char* name   = NULL;
    size_t      size   = 0u;
    int         unset  = 0;
    char        text[384];

    gt_internal_statement_name(_statement, &name, &size, &unset);

    if (size == 0u)
    {
        gt_internal_say(_message, _capacity, "no setting is named");

        return GT_ERR_SETTING;
    }

    // the binding this source made before, to give back if the new one is
    // refused by what genterp checks
    struct gt_internal_name    before;
    struct dj_option_env_value previous;
    char                       previous_text[256];
    int                        had = 0;

    gt_internal_resolve_name(_state, _registry, name, size, &before);

    if ( (!unset) &&
         (before.row >= 0) &&
         gt_internal_own_binding(before.frame, before.scope, before.var,
                                 _source, &previous) )
    {
        gt_djin_value_text(&before.djin->rows[before.row].var, &previous,
                           previous_text, sizeof(previous_text));
        had = 1;
    }

    struct dj_option_result r      = d_option_env_registry_put(_registry,
                                                               _statement,
                                                               _source);
    int32_t                 status = d_option_result_status(&r);

    // a scope that does not exist yet may be one the resolver can make
    if ( (status == D_OPTION_STATUS_KEY_ABSENT) &&
         (_state->resolver != NULL) &&
         (!_state->carrying) )
    {
        const char* first = (const char*)memchr(name, '.', size);
        const char* last  = NULL;

        for (const char* p = name + size; p > name; --p)
        {
            if (p[-1] == '.')
            {
                last = p - 1;
                break;
            }
        }

        if ( (first != NULL) &&
             (last != NULL)  &&
             (last > first)  &&
             _state->resolver(first + 1, (size_t)(last - first - 1),
                        _state->resolver_context) )
        {
            r      = d_option_env_registry_put(_registry, _statement, _source);
            status = d_option_result_status(&r);
        }
    }

    struct gt_internal_name resolved;

    gt_internal_resolve_name(_state, _registry, name, size, &resolved);

    if (status != D_OPTION_STATUS_OK)
    {
        char suggestion[160];
        char takes[256];

        switch (status)
        {
            case D_OPTION_STATUS_KEY_ABSENT:
                if (d_option_env_registry_suggest(_registry, name, size,
                                                  suggestion,
                                                  sizeof(suggestion)) > 0u)
                {
                    snprintf(text, sizeof(text),
                             "no setting is named %.*s; did you mean %s?",
                             (int)size, name, suggestion);
                }
                else
                {
                    snprintf(text, sizeof(text), "no setting is named %.*s",
                             (int)size, name);
                }

                break;

            case D_OPTION_STATUS_POLICY_REJECTED:
                snprintf(text, sizeof(text),
                         "%.*s: that value is ruled but not built in this "
                         "build; its knob turns it on", (int)size, name);
                break;

            case D_OPTION_STATUS_INVALID_ARGUMENT:
            case D_OPTION_STATUS_VALUE_TYPE_MISMATCH:
                if (resolved.row >= 0)
                {
                    gt_internal_takes(&resolved.djin->rows[resolved.row], takes,
                                      sizeof(takes));
                    snprintf(text, sizeof(text), "%.*s takes %s", (int)size,
                             name, takes);
                }
                else
                {
                    snprintf(text, sizeof(text), "%.*s: not a value it takes",
                             (int)size, name);
                }

                break;

            default:
                snprintf(text, sizeof(text), "%.*s: %s", (int)size, name,
                         d_option_status_message((enum dj_option_status)
                                                     status));
                break;
        }

        gt_internal_say(_message, _capacity, text);

        return GT_ERR_SETTING;
    }

    // what option_env does not check: a real's range, a color, a pin
    struct dj_option_env_value now;

    if ( (!unset)            &&
         (resolved.row >= 0) &&
         gt_internal_own_binding(resolved.frame, resolved.scope, resolved.var,
                                 _source, &now) )
    {
        char why[256];

        if (!gt_internal_value_ok(&resolved.djin->rows[resolved.row], &now,
                                  why, sizeof(why)))
        {
            const char*  rest = (const char*)memchr(name, '.', size) + 1;
            const size_t left = size - (size_t)(rest - name);

            // give back what this source said before, or nothing
            if (had)
            {
                (void)d_option_env_assign_from(resolved.frame, rest, left,
                                               previous_text,
                                               strlen(previous_text),
                                               _source);
            }
            else
            {
                (void)d_option_env_unset_from(resolved.frame, resolved.scope,
                                              resolved.var, _source);
            }

            snprintf(text, sizeof(text), "%.*s %s", (int)size, name, why);
            gt_internal_say(_message, _capacity, text);

            return GT_ERR_SETTING;
        }
    }

    return GT_OK;
}

int32_t
gt_settings_put(struct dj_option_env_registry* _registry,
                const char*                    _statement,
                int32_t                        _source,
                char*                          _message,
                size_t                         _capacity)
{
    return gt_settings_put_in(g_state, _registry, _statement, _source,
                              _message, _capacity);
}

int32_t
gt_settings_load_in(struct gt_djin_state* _state,
    struct dj_option_env_registry* _registry,
    const char*                    _script,
    int32_t                        _source,
    struct gt_strbuf*              _report)
{
    size_t   at       = 0u;
    uint32_t line     = 1u;
    int32_t  failures = 0;
    char     statement[1024];
    char     message[384];

    if (_script == NULL)
    {
        return 0;
    }

    while (_script[at] != '\0')
    {
        const char c = _script[at];

        // a comment runs to its line's end
        if (c == '#')
        {
            while ( (_script[at] != '\0') &&
                    (_script[at] != '\n') )
            {
                ++at;
            }

            continue;
        }

        if ( (c == ';')  ||
             (c == '\n') ||
             (c == '\r') ||
             (c == ' ')  ||
             (c == '\t') )
        {
            line += (c == '\n') ? 1u : 0u;
            ++at;

            continue;
        }

        const size_t end  = d_option_env_statement_end(_script, at);
        size_t       size = end - at;

        while ( (size > 0u) &&
                ( (_script[at + size - 1u] == ' ') ||
                  (_script[at + size - 1u] == '\t') ||
                  (_script[at + size - 1u] == '\r') ) )
        {
            --size;
        }

        if (size >= sizeof(statement))
        {
            size = sizeof(statement) - 1u;
        }

        memcpy(statement, _script + at, size);
        statement[size] = '\0';

        if ( (size > 0u) &&
             (gt_settings_put_in(_state, _registry, statement, _source, message,
                              sizeof(message)) != GT_OK) )
        {
            ++failures;

            if (_report != NULL)
            {
                gt_strbuf_printf(_report, "line %u: %s\n", (unsigned)line,
                                 message);
            }
        }

        for (size_t i = at; i < end; ++i)
        {
            line += (_script[i] == '\n') ? 1u : 0u;
        }

        at = (end > at) ? end : at + 1u;
    }

    return failures;
}

int32_t
gt_settings_load(struct dj_option_env_registry* _registry,
                 const char*                    _script,
                 int32_t                        _source,
                 struct gt_strbuf*              _report)
{
    return gt_settings_load_in(g_state, _registry, _script, _source, _report);
}

/*
gt_settings_import
  The registry reads the environment itself; what genterp adds is what
option_env does not check -- real ranges, colors, cells -- over every global
binding the environment made.
*/
int32_t
gt_settings_import_in(struct gt_djin_state* _state,
    struct dj_option_env_registry* _registry,
    const char*                    _prefix,
    struct gt_strbuf*              _report)
{
    int32_t refused = 0;

    (void)d_option_env_registry_import(_registry, _prefix);

    for (uint32_t d = 0u; d < _state->djin_count; ++d)
    {
        struct gt_djin* djin = _state->djins[d];

        if (djin->registry != _registry)
        {
            continue;
        }

        for (uint32_t row = 0u; row < djin->count; ++row)
        {
            const struct gt_djin_row*  rw = &djin->rows[row];
            struct dj_option_env_value v;
            char                       why[256];

            if ( gt_internal_own_binding(&djin->frame, D_OPTION_ENV_GLOBAL,
                                         gt_djin_var(djin, row),
                                         D_OPTION_ENV_SOURCE_ENVIRONMENT,
                                         &v) &&
                 (!gt_internal_value_ok(rw, &v, why, sizeof(why))) )
            {
                (void)d_option_env_unset_from(&djin->frame,
                                              D_OPTION_ENV_GLOBAL,
                                              gt_djin_var(djin, row),
                                              D_OPTION_ENV_SOURCE_ENVIRONMENT);
                ++refused;

                if (_report != NULL)
                {
                    gt_strbuf_printf(_report, "environment: %s.%s %s\n",
                                     djin->name, rw->var.name, why);
                }
            }
        }
    }

    return refused;
}

int32_t
gt_settings_import(struct dj_option_env_registry* _registry,
                   const char*                    _prefix,
                   struct gt_strbuf*              _report)
{
    return gt_settings_import_in(g_state, _registry, _prefix, _report);
}

void
gt_settings_explain_in(struct gt_djin_state* _state,
    struct dj_option_env_registry* _registry,
    const char*                    _name,
    struct gt_strbuf*              _out)
{
    struct gt_internal_name resolved;
    const size_t            size = strlen(_name);
    char                    value[256];

    gt_internal_resolve_name(_state, _registry, _name, size, &resolved);

    if (resolved.row < 0)
    {
        char suggestion[160];

        if (d_option_env_registry_suggest(_registry, _name, size, suggestion,
                                          sizeof(suggestion)) > 0u)
        {
            gt_strbuf_printf(_out, "no setting is named %s; did you mean %s?",
                             _name, suggestion);
        }
        else
        {
            gt_strbuf_printf(_out, "no setting is named %s", _name);
        }

        return;
    }

    const struct gt_djin_row*  row = &resolved.djin->rows[resolved.row];
    struct dj_option_env_value v;

    (void)d_option_env_get(resolved.frame, resolved.scope, resolved.var, &v);
    gt_djin_value_text(&row->var, &v, value, sizeof(value));
    gt_strbuf_printf(_out, "%s = %s (%s)", _name, value,
                     v.bound ? gt_internal_source_name(v.source) : "default");

    // what the value in force won over, in the order they would take over
    struct dj_option_env_layer layers[GT_INTERNAL_LAYERS];
    const size_t n = d_option_env_layers(resolved.frame, resolved.scope,
                                         resolved.var, layers,
                                         GT_INTERNAL_LAYERS);

    for (size_t j = 1u; (n != (size_t)-1) && (j < n) &&
                        (j < GT_INTERNAL_LAYERS); ++j)
    {
        // the default is said below, with its knob
        if (!layers[j].value.bound)
        {
            continue;
        }

        gt_djin_value_text(&row->var, &layers[j].value, value, sizeof(value));
        gt_strbuf_printf(_out, "\n  over %s (%s%s)", value,
                         gt_internal_source_name(layers[j].value.source),
                         ( (resolved.scope != D_OPTION_ENV_GLOBAL) &&
                           (layers[j].scope == D_OPTION_ENV_GLOBAL) )
                             ? ", for every instance" : "");
    }

    struct dj_option_env_value dflt;

    memset(&dflt, 0, sizeof(dflt));
    dflt.kind    = row->var.kind;
    dflt.integer = row->var.integer;
    dflt.real    = row->var.real;
    dflt.text    = row->var.text;
    gt_djin_value_text(&row->var, &dflt, value, sizeof(value));

    if (row->var.knob != NULL)
    {
        gt_strbuf_printf(_out, "\n  default %s (%s)", value, row->var.knob);
    }
    else
    {
        gt_strbuf_printf(_out, "\n  default %s", value);
    }

    gt_internal_takes(row, value, sizeof(value));
    gt_strbuf_printf(_out, "\n  takes %s", value);

    if (row->var.help != NULL)
    {
        gt_strbuf_printf(_out, "\n  %s", row->var.help);
    }

    if (row->meta.scoped)
    {
        gt_strbuf_printf(_out, "\n  set it for one instance as %s.<instance>."
                         "%s", resolved.djin->name, row->var.name);
    }

    return;
}

void
gt_settings_explain(struct dj_option_env_registry* _registry,
                    const char*                    _name,
                    struct gt_strbuf*              _out)
{
    gt_settings_explain_in(g_state, _registry, _name, _out);
    return;
}

int32_t
gt_settings_get_in(struct gt_djin_state* _state,
    struct dj_option_env_registry* _registry,
    const char*                    _name,
    struct gt_strbuf*              _out)
{
    struct gt_internal_name resolved;
    char                    value[256];

    gt_internal_resolve_name(_state, _registry, _name, strlen(_name),
                             &resolved);

    if (resolved.row < 0)
    {
        gt_settings_explain_in(_state, _registry, _name, _out);

        return GT_ERR_SETTING;
    }

    struct dj_option_env_value v;

    (void)d_option_env_get(resolved.frame, resolved.scope, resolved.var, &v);
    gt_djin_value_text(&resolved.djin->rows[resolved.row].var, &v, value,
                       sizeof(value));
    gt_strbuf_printf(_out, "%s = %s", _name, value);

    return GT_OK;
}

int32_t
gt_settings_get(struct dj_option_env_registry* _registry,
                const char*                    _name,
                struct gt_strbuf*              _out)
{
    return gt_settings_get_in(g_state, _registry, _name, _out);
}


//==============================================================================
// 6.  EXPORTING
//==============================================================================

static void
gt_internal_json_value(struct gt_strbuf*                 _out,
                       const struct dj_option_env_var*   _row,
                       const struct dj_option_env_value* _value)
{
    char text[256];

    switch (_row->kind)
    {
        case D_OPTION_ENV_KIND_BOOL:
            gt_strbuf_append(_out, _value->integer ? "true" : "false");
            break;

        case D_OPTION_ENV_KIND_REAL:
            gt_strbuf_json_real(_out, _value->real);
            break;

        case D_OPTION_ENV_KIND_INT:
            // a named INT says its name; any other its number
            gt_djin_value_text(_row, _value, text, sizeof(text));

            if ( ( (text[0] >= '0') &&
                   (text[0] <= '9') ) ||
                 (text[0] == '-') )
            {
                gt_strbuf_append(_out, text);
            }
            else
            {
                gt_strbuf_json_string(_out, text);
            }

            break;

        default:
            gt_djin_value_text(_row, _value, text, sizeof(text));
            gt_strbuf_json_string(_out, text);
            break;
    }

    return;
}

void
gt_djin_value_json(const struct dj_option_env_var*   _row,
                   const struct dj_option_env_value* _value,
                   struct gt_strbuf*                 _out)
{
    gt_internal_json_value(_out, _row, _value);

    return;
}

static const char*
gt_internal_kind_name(int32_t _kind)
{
    switch (_kind)
    {
        case D_OPTION_ENV_KIND_BOOL:   return "bool";
        case D_OPTION_ENV_KIND_INT:    return "int";
        case D_OPTION_ENV_KIND_REAL:   return "real";
        case D_OPTION_ENV_KIND_TEXT:   return "text";
        case D_OPTION_ENV_KIND_CHOICE: return "choice";
        case D_OPTION_ENV_KIND_FLAGS:  return "flags";
        default:                       return "unknown";
    }
}

static void
gt_internal_json_names(struct gt_strbuf*                _out,
                       const struct dj_option_env_name* _names,
                       uint32_t                         _count)
{
    gt_strbuf_append(_out, "[");

    for (uint32_t i = 0u; i < _count; ++i)
    {
        gt_strbuf_printf(_out, "%s[", (i > 0u) ? "," : "");
        gt_strbuf_json_string(_out, _names[i].name);
        gt_strbuf_printf(_out, ",%lld]", (long long)_names[i].value);
    }

    gt_strbuf_append(_out, "]");

    return;
}

// a row's GT_ON_* bits as JSON strings: "vertex", "edge", "cell"
static void
gt_internal_json_on(struct gt_strbuf* _out,
                    int32_t           _on)
{
    static const char* const NAMES[] = { "vertex", "edge", "cell" };
    int                      first   = 1;

    for (int32_t b = 0; b < 3; ++b)
    {
        if ((_on & (1 << b)) != 0)
        {
            gt_strbuf_printf(_out, first ? "\"%s\"" : ",\"%s\"", NAMES[b]);
            first = 0;
        }
    }

    return;
}

void
gt_djin_schema_json_in(struct gt_djin_state* _state,
    struct gt_strbuf* _out)
{
    static const char* const STAGES[]   = { "view", "world", "graph" };
    static const char* const SCOPINGS[] = { "none", "instances", "named" };
    static const char* const HINTS[]    = { "", "color", "seed", "angle",
                                            "fraction", "pin", "list" };

    gt_strbuf_append(_out, "[");

    for (uint32_t d = 0u; d < _state->djin_count; ++d)
    {
        const struct gt_djin* djin = _state->djins[d];

        gt_strbuf_append(_out, (d > 0u) ? ",{\"name\":" : "{\"name\":");
        gt_strbuf_json_string(_out, djin->name);
        gt_strbuf_append(_out, ",\"title\":");
        gt_strbuf_json_string(_out, djin->title);
        gt_strbuf_append(_out, ",\"help\":");
        gt_strbuf_json_string(_out, djin->help);
        gt_strbuf_printf(_out, ",\"stage\":\"%s\",\"scoping\":\"%s\","
                         "\"view\":%s,\"scopes\":[",
                         STAGES[djin->stage], SCOPINGS[djin->scoping],
                         djin->viewed ? "true" : "false");

        for (uint32_t s = 0u; (djin->scoping == GT_SCOPING_NAMED) &&
                              (s < djin->scope_count); ++s)
        {
            gt_strbuf_append(_out, (s > 0u) ? "," : "");
            gt_strbuf_json_string(_out, djin->scope_names[s]);
        }

        gt_strbuf_append(_out, "],\"vars\":[");

        for (uint32_t i = 0u; i < djin->count; ++i)
        {
            const struct gt_djin_row*  row = &djin->rows[i];
            struct dj_option_env_value dflt;

            memset(&dflt, 0, sizeof(dflt));
            dflt.kind    = row->var.kind;
            dflt.integer = row->var.integer;
            dflt.real    = row->var.real;
            dflt.text    = row->var.text;

            gt_strbuf_append(_out, (i > 0u) ? ",{\"name\":" : "{\"name\":");
            gt_strbuf_json_string(_out, row->var.name);
            gt_strbuf_printf(_out, ",\"kind\":\"%s\",\"help\":",
                             gt_internal_kind_name(row->var.kind));
            gt_strbuf_json_string(_out, row->var.help);
            gt_strbuf_append(_out, ",\"knob\":");
            gt_strbuf_json_string(_out, row->var.knob);
            gt_strbuf_append(_out, ",\"default\":");
            gt_internal_json_value(_out, &row->var, &dflt);
            gt_strbuf_append(_out, ",\"group\":");
            gt_strbuf_json_string(_out, row->meta.group);
            gt_strbuf_printf(_out, ",\"hint\":\"%s\",\"scoped\":%s,"
                             "\"on\":[", HINTS[row->meta.hint],
                             row->meta.scoped ? "true" : "false");
            gt_internal_json_on(_out, row->meta.scoped);
            gt_strbuf_append(_out, "]");

            if (row->var.kind == D_OPTION_ENV_KIND_REAL)
            {
                gt_strbuf_append(_out, ",\"min\":");
                gt_strbuf_json_real(_out, (row->meta.minimum >
                                           -GT_DJIN_UNBOUNDED)
                                              ? row->meta.minimum
                                              : 0.0 / 0.0);
                gt_strbuf_append(_out, ",\"max\":");
                gt_strbuf_json_real(_out, (row->meta.maximum <
                                           GT_DJIN_UNBOUNDED)
                                              ? row->meta.maximum
                                              : 0.0 / 0.0);
                gt_strbuf_append(_out, ",\"step\":");
                gt_strbuf_json_real(_out, row->meta.step);
            }
            else if ( (row->var.kind == D_OPTION_ENV_KIND_INT) &&
                      (row->var.minimum != INT64_MIN) )
            {
                gt_strbuf_printf(_out, ",\"min\":%lld,\"max\":%lld",
                                 (long long)row->var.minimum,
                                 (long long)row->var.maximum);
            }

            if (row->var.name_count > 0u)
            {
                gt_strbuf_append(_out, ",\"names\":");
                gt_internal_json_names(_out, row->var.names,
                                       row->var.name_count);
            }

            if (row->var.unbuilt_count > 0u)
            {
                gt_strbuf_append(_out, ",\"unbuilt\":");
                gt_internal_json_names(_out, row->var.unbuilt,
                                       row->var.unbuilt_count);
            }

            gt_strbuf_append(_out, "}");
        }

        gt_strbuf_append(_out, "]}");
    }

    gt_strbuf_append(_out, "]");

    return;
}

void
gt_djin_schema_json(struct gt_strbuf* _out)
{
    gt_djin_schema_json_in(g_state, _out);
    return;
}

void
gt_djin_values_json_in(struct gt_djin_state* _state,
    struct gt_strbuf* _out)
{
    gt_strbuf_append(_out, "{");

    for (uint32_t d = 0u; d < _state->djin_count; ++d)
    {
        const struct gt_djin* djin = _state->djins[d];

        gt_strbuf_append(_out, (d > 0u) ? "," : "");
        gt_strbuf_json_string(_out, djin->name);
        gt_strbuf_append(_out, ":{");

        for (uint32_t i = 0u; i < djin->count; ++i)
        {
            struct dj_option_env_value v;

            (void)d_option_env_get(&djin->frame, D_OPTION_ENV_GLOBAL,
                                   gt_djin_var(djin, i), &v);
            gt_strbuf_append(_out, (i > 0u) ? "," : "");
            gt_strbuf_json_string(_out, djin->rows[i].var.name);
            gt_strbuf_append(_out, ":{\"v\":");
            gt_internal_json_value(_out, &djin->rows[i].var, &v);
            gt_strbuf_printf(_out, ",\"s\":\"%s\"}",
                             v.bound ? gt_internal_source_name(v.source)
                                     : "default");
        }

        gt_strbuf_append(_out, "}");
    }

    gt_strbuf_append(_out, "}");

    return;
}

void
gt_djin_values_json(struct gt_strbuf* _out)
{
    gt_djin_values_json_in(g_state, _out);
    return;
}

// calls _fn for every binding djin _djin's own frame makes, in every scope
static void
gt_internal_each_binding(
    const struct gt_djin* _djin,
    void (*_fn)(const struct gt_djin*, uint32_t, uint32_t,
                const struct dj_option_env_layer*, void*),
    void* _context
)
{
    const uint32_t scopes = _djin->frame.scope_count;

    for (uint32_t s = 0u; s <= scopes; ++s)
    {
        const uint32_t scope = (s == 0u) ? D_OPTION_ENV_GLOBAL
                                         : gt_djin_scope(_djin, (int32_t)s - 1);

        if ( (s > 0u) &&
             (!d_option_env_scope_is_bound(&_djin->frame, scope)) )
        {
            continue;
        }

        for (uint32_t row = 0u; row < _djin->count; ++row)
        {
            struct dj_option_env_layer layers[GT_INTERNAL_LAYERS];
            const size_t n = d_option_env_layers(&_djin->frame, scope,
                                                 gt_djin_var(_djin, row),
                                                 layers, GT_INTERNAL_LAYERS);

            for (size_t j = 0u; (n != (size_t)-1) && (j < n) &&
                                (j < GT_INTERNAL_LAYERS); ++j)
            {
                if ( (layers[j].value.bound) &&
                     (layers[j].frame == &_djin->frame) &&
                     (layers[j].scope == scope) )
                {
                    _fn(_djin, s, row, &layers[j], _context);
                }
            }
        }
    }

    return;
}

struct gt_internal_bindings_ctx
{
    struct gt_strbuf* out;
    int32_t           source;  // -1 for every source
    int32_t           first;
    int32_t           script;  // 1 writes a script; 0 JSON
    int32_t           scoped;  // 1 writes only bindings in a scope
};

// a TEXT value that must be quoted to load back
static int
gt_internal_needs_quotes(const char* _text)
{
    if ( (_text == NULL) ||
         (_text[0] == '\0') ||
         (_text[0] == ' ') )
    {
        return 1;
    }

    for (const char* p = _text; *p != '\0'; ++p)
    {
        if ( (*p == ';') || (*p == '#') || (*p == '"') || (*p == '\\') ||
             ((unsigned char)*p < 0x20u) )
        {
            return 1;
        }
    }

    return (_text[strlen(_text) - 1u] == ' ');
}

static void
gt_internal_binding_out(const struct gt_djin*             _djin,
                        uint32_t                          _scope_place,
                        uint32_t                          _row,
                        const struct dj_option_env_layer* _layer,
                        void*                             _context)
{
    struct gt_internal_bindings_ctx* ctx  = (struct gt_internal_bindings_ctx*)
                                                _context;
    const struct dj_option_env_var*  var  = &_djin->rows[_row].var;
    const char*                      sname =
        (_scope_place == 0u)
            ? NULL
            : (_djin->scoping == GT_SCOPING_NAMED)
                  ? _djin->scope_names[_scope_place - 1u]
                  : _djin->state->instances[_scope_place - 1u];
    char                             value[256];

    if ( ( (ctx->source >= 0) &&
           (_layer->value.source != ctx->source) ) ||
         ( ctx->scoped &&
           (_scope_place == 0u) ) )
    {
        return;
    }

    gt_djin_value_text(var, &_layer->value, value, sizeof(value));

    if (ctx->script)
    {
        gt_strbuf_printf(ctx->out, "%s.%s%s%s=", _djin->name,
                         sname ? sname : "", sname ? "." : "", var->name);

        if ( (var->kind == D_OPTION_ENV_KIND_TEXT) &&
             gt_internal_needs_quotes(value) )
        {
            gt_strbuf_append(ctx->out, "\"");

            for (const char* p = value; *p != '\0'; ++p)
            {
                if ( (*p == '"') ||
                     (*p == '\\') )
                {
                    gt_strbuf_append(ctx->out, "\\");
                }

                gt_strbuf_append_n(ctx->out, p, 1u);
            }

            gt_strbuf_append(ctx->out, "\"\n");
        }
        else
        {
            gt_strbuf_printf(ctx->out, "%s\n", value);
        }

        return;
    }

    gt_strbuf_append(ctx->out, ctx->first ? "{\"djin\":" : ",{\"djin\":");
    ctx->first = 0;
    gt_strbuf_json_string(ctx->out, _djin->name);
    gt_strbuf_append(ctx->out, ",\"scope\":");
    gt_strbuf_json_string(ctx->out, sname);
    gt_strbuf_append(ctx->out, ",\"var\":");
    gt_strbuf_json_string(ctx->out, var->name);
    gt_strbuf_append(ctx->out, ",\"v\":");
    gt_internal_json_value(ctx->out, var, &_layer->value);
    gt_strbuf_printf(ctx->out, ",\"s\":\"%s\"}",
                     gt_internal_source_name(_layer->value.source));

    return;
}

void
gt_djin_bindings_json_in(struct gt_djin_state* _state,
    struct gt_strbuf* _out)
{
    struct gt_internal_bindings_ctx ctx = { _out, -1, 1, 0, 0 };

    gt_strbuf_append(_out, "[");

    for (uint32_t d = 0u; d < _state->djin_count; ++d)
    {
        gt_internal_each_binding(_state->djins[d], gt_internal_binding_out,
                                 &ctx);
    }

    gt_strbuf_append(_out, "]");

    return;
}

void
gt_djin_bindings_json(struct gt_strbuf* _out)
{
    gt_djin_bindings_json_in(g_state, _out);
    return;
}

void
gt_djin_script_in(struct gt_djin_state* _state,
    int32_t           _source,
    struct gt_strbuf* _out)
{
    struct gt_internal_bindings_ctx ctx = { _out, _source, 1, 1, 0 };

    for (uint32_t d = 0u; d < _state->djin_count; ++d)
    {
        gt_internal_each_binding(_state->djins[d], gt_internal_binding_out,
                                 &ctx);
    }

    return;
}

void
gt_djin_script(int32_t           _source,
               struct gt_strbuf* _out)
{
    gt_djin_script_in(g_state, _source, _out);
    return;
}

static void
gt_internal_scoped_script(struct gt_djin_state* _state,
    int32_t           _source,
    struct gt_strbuf* _out)
{
    struct gt_internal_bindings_ctx ctx = { _out, _source, 1, 1, 1 };

    for (uint32_t d = 0u; d < _state->djin_count; ++d)
    {
        if (_state->djins[d]->scoping == GT_SCOPING_INSTANCES)
        {
            gt_internal_each_binding(_state->djins[d], gt_internal_binding_out,
                                     &ctx);
        }
    }

    return;
}

static void
gt_internal_unbind_scoped(struct gt_djin_state* _state)
{
    for (uint32_t d = 0u; d < _state->djin_count; ++d)
    {
        struct gt_djin* djin = _state->djins[d];

        if (djin->scoping != GT_SCOPING_INSTANCES)
        {
            continue;
        }

        for (uint32_t s = 0u; s < djin->frame.scope_count; ++s)
        {
            const uint32_t scope = gt_djin_scope(djin, (int32_t)s);

            if (!d_option_env_scope_is_bound(&djin->frame, scope))
            {
                continue;
            }

            for (uint32_t row = 0u; row < djin->count; ++row)
            {
                (void)d_option_env_unset(&djin->frame, scope,
                                         gt_djin_var(djin, row));
            }
        }
    }

    return;
}

void
gt_djin_chain_json_in(struct gt_djin_state* _state,
    const int32_t*    _chain,
    uint32_t          _count,
    int32_t           _on,
    struct gt_strbuf* _out)
{
    int first_djin = 1;

    gt_strbuf_append(_out, "{");

    for (uint32_t d = 0u; d < _state->djin_count; ++d)
    {
        const struct gt_djin* djin = _state->djins[d];
        int                   first = 1;

        if (djin->scoping != GT_SCOPING_INSTANCES)
        {
            continue;
        }

        for (uint32_t i = 0u; i < djin->count; ++i)
        {
            // a row read for none of what the chain is for is not offered
            if ( (!djin->rows[i].meta.scoped) ||
                 ( (_on != 0) &&
                   ((djin->rows[i].meta.scoped & _on) == 0) ) )
            {
                continue;
            }

            struct dj_option_env_value v;
            const int32_t won = gt_djin_get(djin, i, _chain, _count, &v);

            if (first)
            {
                gt_strbuf_append(_out, first_djin ? "" : ",");
                gt_strbuf_json_string(_out, djin->name);
                gt_strbuf_append(_out, ":{");
                first_djin = 0;
            }

            gt_strbuf_append(_out, first ? "" : ",");
            first = 0;
            gt_strbuf_json_string(_out, djin->rows[i].var.name);
            gt_strbuf_append(_out, ":{\"v\":");
            gt_internal_json_value(_out, &djin->rows[i].var, &v);
            gt_strbuf_printf(_out, ",\"s\":\"%s\",\"at\":%d}",
                             (won < 0) ? "default"
                                       : gt_internal_source_name(v.source),
                             (int)won);
        }

        if (!first)
        {
            gt_strbuf_append(_out, "}");
        }
    }

    gt_strbuf_append(_out, "}");

    return;
}

void
gt_djin_chain_json(const int32_t*    _chain,
                   uint32_t          _count,
                   int32_t           _on,
                   struct gt_strbuf* _out)
{
    gt_djin_chain_json_in(g_state, _chain, _count, _on, _out);
    return;
}
