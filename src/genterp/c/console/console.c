/*******************************************************************************
* genterp [c]                                                          console.c
*
*   The console's commands. A line is a verb and its words; `set` takes the
* rest of the line as one statement, so a quoted value keeps its spaces.
*
*
* path:      /src/genterp/c/console/console.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.11.10
*                                                            revised: 2026.11.10
*******************************************************************************/

#include "../../../../inc/genterp/c/console/console.h"  // corresponding header

// std
#include <stdio.h>   // snprintf
#include <stdlib.h>  // strtol
#include <string.h>  // strlen, strncmp, strstr, memcpy
// genterp
#include "../../../../inc/genterp/c/core/hex.h"   // gt_hex_from_world
#include "../../../../inc/genterp/c/djin/djin.h"  // gt_settings_*


//==============================================================================
// 1.  WORDS
//==============================================================================

// the next word of a line, and where the rest starts
static size_t
gt_internal_word(const char*  _line,
                 size_t       _at,
                 const char** _word,
                 size_t*      _size)
{
    while ( (_line[_at] == ' ') ||
            (_line[_at] == '\t') )
    {
        ++_at;
    }

    *_word = _line + _at;

    const size_t start = _at;

    while ( (_line[_at] != '\0') &&
            (_line[_at] != ' ')  &&
            (_line[_at] != '\t') )
    {
        ++_at;
    }

    *_size = _at - start;

    while ( (_line[_at] == ' ') ||
            (_line[_at] == '\t') )
    {
        ++_at;
    }

    return _at;
}

static int
gt_internal_is(const char* _word,
               size_t      _size,
               const char* _name)
{
    return (strlen(_name) == _size) && (strncmp(_word, _name, _size) == 0);
}

// a source by name: program, file, environment, command_line (or cli),
// console (or override); -1 for none
static int32_t
gt_internal_source_of(const char* _word,
                      size_t      _size)
{
    if (gt_internal_is(_word, _size, "program"))
    {
        return D_OPTION_ENV_SOURCE_PROGRAM;
    }

    if (gt_internal_is(_word, _size, "file"))
    {
        return D_OPTION_ENV_SOURCE_FILE;
    }

    if ( gt_internal_is(_word, _size, "environment") ||
         gt_internal_is(_word, _size, "env") )
    {
        return D_OPTION_ENV_SOURCE_ENVIRONMENT;
    }

    if ( gt_internal_is(_word, _size, "command_line") ||
         gt_internal_is(_word, _size, "cli") )
    {
        return D_OPTION_ENV_SOURCE_COMMAND_LINE;
    }

    if ( gt_internal_is(_word, _size, "console") ||
         gt_internal_is(_word, _size, "override") )
    {
        return D_OPTION_ENV_SOURCE_OVERRIDE;
    }

    return -1;
}

int32_t
gt_console_stage_of_in(struct gt_djin_state*          _state,
                       struct dj_option_env_registry* _registry,
                    const char*                    _name)
{
    size_t size = 0u;

    while ( (_name[size] != '\0') &&
            (_name[size] != '=')  &&
            (_name[size] != ' ') )
    {
        ++size;
    }

    const struct dj_option_env* frame = d_option_env_registry_target(
                                            _registry, _name, size);

    for (uint32_t i = 0u; i < gt_djin_count_in(_state); ++i)
    {
        if (&gt_djin_at_in(_state, i)->frame == frame)
        {
            return gt_djin_at_in(_state, i)->stage;
        }
    }

    return -1;
}

int32_t
gt_console_stage_of(struct dj_option_env_registry* _registry,
                    const char*                    _name)
{
    return gt_console_stage_of_in(gt_djin_state_current(), _registry, _name);
}


//==============================================================================
// 2.  COMMANDS
//==============================================================================

static const char* const GT_CONSOLE_HELP[][2] =
{
    { "set",       "set NAME=VALUE: bind a setting from the console. A name "
                   "is djin.variable, or djin.instance.variable for one "
                   "instance (terrain.algebra.relief=2)." },
    { "unset",     "unset NAME: remove the console's binding; the next "
                   "source's value, or the default, holds again." },
    { "get",       "get [-v] NAME: the value in force; -v says where it came "
                   "from, what it won over, its default and its knob." },
    { "settings",  "settings [DJIN]: every setting and its value." },
    { "bindings",  "bindings [SOURCE]: every binding a source made, as a "
                   "script that loads back. Sources: program, file, "
                   "environment, command_line, console." },
    { "djins",     "djins: the djins, each a frame of settings." },
    { "instances", "instances [TEXT]: the instances a setting can name: "
                   "vertices, edges, and cells (c4_m12 is q=4, r=-12)." },
    { "reset",     "reset [DJIN]: remove every console binding." },
    { "generate",  "generate: generate the world again." },
    { "world",     "world: what was generated." },
    { "preview",   "preview [WIDTH]: a rough look at the world, in text." },
    { "help",      "help [COMMAND]: this." }
};

#define GT_INTERNAL_COMMANDS                                                   \
    (sizeof(GT_CONSOLE_HELP) / sizeof(GT_CONSOLE_HELP[0]))

// what a source holds for instances the template lacks, as comments: they
// bind again when a template has them
static void
gt_internal_held(struct gt_djin_state* _state,
                 int32_t               _source,
                 struct gt_strbuf*     _reply)
{
    struct gt_strbuf held;

    gt_strbuf_init(&held);

    if (gt_djin_held_in(_state, _source, &held) > 0u)
    {
        const char* line = gt_strbuf_text(&held);

        gt_strbuf_append(_reply, "# held until the template has their "
                                 "instances:\n");

        while (*line != '\0')
        {
            const char*  end = strchr(line, '\n');
            const size_t n   = (end != NULL) ? (size_t)(end - line)
                                             : strlen(line);

            gt_strbuf_printf(_reply, "#   %.*s\n", (int)n, line);
            line += n + ((end != NULL) ? 1u : 0u);
        }
    }

    gt_strbuf_free(&held);

    return;
}

static void
gt_internal_changed(struct gt_console* _console,
                    int32_t            _stage)
{
    if (_stage > _console->changed)
    {
        _console->changed = _stage;
    }

    return;
}

static int32_t
gt_internal_cmd_set(struct gt_console* _console,
                    const char*        _rest,
                    struct gt_strbuf*  _reply,
                    int                _unset)
{
    char   statement[1024];
    char   message[384];
    size_t w = 0u;

    if (*_rest == '\0')
    {
        gt_strbuf_append(_reply, _unset ? "unset what? unset NAME"
                                        : "set what? set NAME=VALUE");

        return GT_CONSOLE_FAILED;
    }

    if (_unset)
    {
        statement[w++] = '-';
    }

    // "set name value" reads as "set name=value"
    for (const char* p = _rest; (*p != '\0') && (w + 2u < sizeof(statement));
         ++p)
    {
        statement[w++] = *p;
    }

    statement[w] = '\0';

    if ( (!_unset) &&
         (strchr(statement, '=') == NULL) )
    {
        char* space = strchr(statement, ' ');

        if (space != NULL)
        {
            *space = '=';
        }
    }

    const int32_t stage  = gt_console_stage_of_in(_console->djins,
                                                  _console->registry,
                                                  statement +
                                                      (_unset ? 1 : 0));
    const int32_t status = gt_settings_put_in(_console->djins,
                                              _console->registry, statement,
                                              _console->source, message,
                                              sizeof(message));

    if (status != GT_OK)
    {
        gt_strbuf_append(_reply, message);

        return GT_CONSOLE_FAILED;
    }

    gt_internal_changed(_console, stage);

    // say what holds now
    char name[512];
    w = 0u;

    for (const char* p = statement + (_unset ? 1 : 0);
         (*p != '\0') && (*p != '=') && (w + 1u < sizeof(name)); ++p)
    {
        name[w++] = *p;
    }

    name[w] = '\0';
    (void)gt_settings_get_in(_console->djins, _console->registry, name, _reply);

    return GT_CONSOLE_OK;
}

static void
gt_internal_cmd_settings(struct gt_console* _console,
                         const char*        _djin,
                         size_t             _size,
                         struct gt_strbuf*  _reply)
{
    int first = 1;

    for (uint32_t d = 0u; d < gt_djin_count_in(_console->djins); ++d)
    {
        const struct gt_djin* djin = gt_djin_at_in(_console->djins, d);

        if ( (_size > 0u) &&
             (!gt_internal_is(_djin, _size, djin->name)) )
        {
            continue;
        }

        for (uint32_t i = 0u; i < djin->count; ++i)
        {
            struct dj_option_env_value v;
            char                       value[256];

            (void)d_option_env_get(&djin->frame, D_OPTION_ENV_GLOBAL,
                                   gt_djin_var(djin, i), &v);
            gt_djin_value_text(&djin->rows[i].var, &v, value, sizeof(value));
            gt_strbuf_printf(_reply, "%s%s.%s = %s (%s)", first ? "" : "\n",
                             djin->name, djin->rows[i].var.name, value,
                             !v.bound ? "default"
                             : (v.source == D_OPTION_ENV_SOURCE_OVERRIDE)
                                 ? "console"
                                 : d_option_env_source_name(v.source));
            first = 0;
        }
    }

    if (first)
    {
        gt_strbuf_printf(_reply, "no djin is named %.*s", (int)_size, _djin);
    }

    (void)_console;

    return;
}

int32_t
gt_console_run(struct gt_console* _console,
               const char*        _line,
               struct gt_strbuf*  _reply)
{
    const char* verb = NULL;
    size_t      size = 0u;
    const char* arg  = NULL;
    size_t      arg_size = 0u;
    const size_t rest = gt_internal_word(_line, 0u, &verb, &size);

    _console->changed = -1;

    if ( (size == 0u) ||
         (verb[0] == '#') )
    {
        return GT_CONSOLE_OK;
    }

    if (gt_internal_is(verb, size, "set"))
    {
        return gt_internal_cmd_set(_console, _line + rest, _reply, 0);
    }

    if (gt_internal_is(verb, size, "unset"))
    {
        return gt_internal_cmd_set(_console, _line + rest, _reply, 1);
    }

    if ( gt_internal_is(verb, size, "get") ||
         gt_internal_is(verb, size, "describe") )
    {
        size_t at      = gt_internal_word(_line, rest, &arg, &arg_size);
        int    verbose = gt_internal_is(verb, size, "describe");

        if (gt_internal_is(arg, arg_size, "-v"))
        {
            verbose = 1;
            at      = gt_internal_word(_line, at, &arg, &arg_size);
        }

        if (arg_size == 0u)
        {
            gt_strbuf_append(_reply, "get what? get [-v] NAME");

            return GT_CONSOLE_FAILED;
        }

        char name[512];

        snprintf(name, sizeof(name), "%.*s", (int)arg_size, arg);

        if (verbose)
        {
            gt_settings_explain_in(_console->djins, _console->registry,
                                   name, _reply);

            return GT_CONSOLE_OK;
        }

        return (gt_settings_get_in(_console->djins, _console->registry,
                                   name, _reply) == GT_OK)
                   ? GT_CONSOLE_OK : GT_CONSOLE_FAILED;
    }

    if (gt_internal_is(verb, size, "settings"))
    {
        (void)gt_internal_word(_line, rest, &arg, &arg_size);
        gt_internal_cmd_settings(_console, arg, arg_size, _reply);

        return GT_CONSOLE_OK;
    }

    if (gt_internal_is(verb, size, "bindings"))
    {
        (void)gt_internal_word(_line, rest, &arg, &arg_size);

        if (arg_size > 0u)
        {
            const int32_t source = gt_internal_source_of(arg, arg_size);

            if (source < 0)
            {
                gt_strbuf_printf(_reply, "no source is named %.*s: program, "
                                 "file, environment, command_line or console",
                                 (int)arg_size, arg);

                return GT_CONSOLE_FAILED;
            }

            gt_djin_script_in(_console->djins, source, _reply);
            gt_internal_held(_console->djins, source, _reply);

            return GT_CONSOLE_OK;
        }

        static const char* const NAMES[] = { "", "program", "file",
                                             "environment", "command line",
                                             "console" };

        for (int32_t s = D_OPTION_ENV_SOURCE_PROGRAM;
             s <= D_OPTION_ENV_SOURCE_OVERRIDE; ++s)
        {
            gt_strbuf_printf(_reply, "# %s\n", NAMES[s]);
            gt_djin_script_in(_console->djins, s, _reply);
            gt_internal_held(_console->djins, s, _reply);
        }

        return GT_CONSOLE_OK;
    }

    if (gt_internal_is(verb, size, "djins"))
    {
        static const char* const SCOPINGS[] = { "", ", per instance",
                                                ", per named scope" };

        for (uint32_t d = 0u; d < gt_djin_count_in(_console->djins); ++d)
        {
            const struct gt_djin* djin = gt_djin_at_in(_console->djins, d);

            gt_strbuf_printf(_reply, "%s%-8s %u settings%s: %s",
                             (d > 0u) ? "\n" : "", djin->name,
                             (unsigned)djin->count, SCOPINGS[djin->scoping],
                             djin->help);
        }

        return GT_CONSOLE_OK;
    }

    if (gt_internal_is(verb, size, "instances"))
    {
        uint32_t           count = 0u;
        const char* const* names = gt_djin_instances_in(_console->djins,
                                                        &count);
        uint32_t           shown = 0u;

        (void)gt_internal_word(_line, rest, &arg, &arg_size);

        for (uint32_t i = 0u; i < count; ++i)
        {
            char want[128];

            snprintf(want, sizeof(want), "%.*s", (int)arg_size, arg);

            if ( (arg_size > 0u) &&
                 (strstr(names[i], want) == NULL) )
            {
                continue;
            }

            if (shown < 400u)
            {
                gt_strbuf_printf(_reply, "%s%s", shown ? " " : "", names[i]);
            }

            ++shown;
        }

        gt_strbuf_printf(_reply, "%s(%u)", shown ? "\n" : "",
                         (unsigned)shown);

        return GT_CONSOLE_OK;
    }

    if (gt_internal_is(verb, size, "reset"))
    {
        (void)gt_internal_word(_line, rest, &arg, &arg_size);

        uint32_t cleared = 0u;

        for (uint32_t d = 0u; d < gt_djin_count_in(_console->djins); ++d)
        {
            struct gt_djin* djin = gt_djin_at_in(_console->djins, d);

            if ( (arg_size > 0u) &&
                 (!gt_internal_is(arg, arg_size, djin->name)) )
            {
                continue;
            }

            gt_djin_clear_source(djin, _console->source);
            gt_internal_changed(_console, djin->stage);
            ++cleared;
        }

        // a reset of everything forgets what was held for lost instances
        if (arg_size == 0u)
        {
            gt_djin_drop_held_in(_console->djins, _console->source);
        }

        if (cleared == 0u)
        {
            gt_strbuf_printf(_reply, "no djin is named %.*s", (int)arg_size,
                             arg);

            return GT_CONSOLE_FAILED;
        }

        gt_strbuf_printf(_reply, "console bindings removed from %u djin%s",
                         (unsigned)cleared, (cleared == 1u) ? "" : "s");

        return GT_CONSOLE_OK;
    }

    if ( gt_internal_is(verb, size, "generate") ||
         gt_internal_is(verb, size, "regen") )
    {
        if (gt_world_generate(_console->world) != GT_OK)
        {
            gt_strbuf_append(_reply, _console->world->error);

            return GT_CONSOLE_FAILED;
        }

        gt_world_summary(_console->world, _reply);

        return GT_CONSOLE_OK;
    }

    if (gt_internal_is(verb, size, "world"))
    {
        gt_world_summary(_console->world, _reply);

        return GT_CONSOLE_OK;
    }

    if (gt_internal_is(verb, size, "preview"))
    {
        (void)gt_internal_word(_line, rest, &arg, &arg_size);

        const long width = (arg_size > 0u) ? strtol(arg, NULL, 10) : 72;

        gt_console_preview(_console->world,
                           (int32_t)((width < 20) ? 20
                                     : (width > 400) ? 400 : width),
                           _reply);

        return GT_CONSOLE_OK;
    }

    if (gt_internal_is(verb, size, "help"))
    {
        (void)gt_internal_word(_line, rest, &arg, &arg_size);

        for (size_t i = 0u; i < GT_INTERNAL_COMMANDS; ++i)
        {
            if ( (arg_size == 0u) ||
                 gt_internal_is(arg, arg_size, GT_CONSOLE_HELP[i][0]) )
            {
                gt_strbuf_printf(_reply, "%s%s", (i > 0u && arg_size == 0u)
                                                     ? "\n" : "",
                                 GT_CONSOLE_HELP[i][1]);
            }
        }

        return GT_CONSOLE_OK;
    }

    return GT_CONSOLE_UNKNOWN;
}

void
gt_console_init(struct gt_console*             _console,
                struct dj_option_env_registry* _registry,
                struct gt_world*               _world)
{
    _console->registry = _registry;
    _console->world    = _world;
    _console->djins    = (_world != NULL) ? gt_world_djins(_world)
                                          : gt_djin_state_current();
    _console->source   = D_OPTION_ENV_SOURCE_OVERRIDE;
    _console->changed  = -1;

    return;
}


//==============================================================================
// 3.  PREVIEW
//==============================================================================

void
gt_console_preview(const struct gt_world* _world,
                   int32_t                _width,
                   struct gt_strbuf*      _out)
{
    static const char BIOMES[] = "pfdhatsvmV";

    if (_world->cells.count == 0u)
    {
        gt_strbuf_append(_out, "nothing generated yet: generate");

        return;
    }

    const double span = (double)(_world->max_x - _world->min_x) + 12.0;
    const double dx   = span / (double)_width;
    const double dz   = dx * 1.9;
    char         line[512];

    for (double z = (double)_world->min_z - 4.0;
         z <= (double)_world->max_z + 4.0; z += dz)
    {
        int32_t k = 0;

        for (double x = (double)_world->min_x - 6.0;
             (k < _width) && (k < 510); x += dx, ++k)
        {
            const struct gt_hex h = gt_hex_from_world(x, z);
            const int32_t       i = gt_world_cell_at(_world, h.q, h.r);
            const struct gt_cell* c = (i < 0) ? NULL
                                              : (const struct gt_cell*)
                                                    gt_vec_at(&_world->cells,
                                                              (uint32_t)i);

            // a place's first hex is its letter; trails ':', a bridge
            // 'H', rivers 'w', lakes 'o', ice '^', lava '!', marsh ','
            line[k] = (c == NULL)                    ? ' '
                    : (c->flags & GT_CELL_BRIDGE)    ? 'H'
                    : (c->flags & GT_CELL_RIVER)     ? 'w'
                    : (c->flags & GT_CELL_LAKE)      ? 'o'
                    : (c->flags & GT_CELL_WATER)     ? '~'
                    : (c->flags & GT_CELL_PLAZA)     ? ( (c->slot == 0)
                                                           ? (char)('A' +
                                                               c->place % 26)
                                                           : '#' )
                    : (c->flags & GT_CELL_ROAD)      ? '='
                    : (c->flags & GT_CELL_TRAIL)     ? ':'
                    : (c->flags & GT_CELL_LAVA)      ? '!'
                    : (c->flags & GT_CELL_ICE)       ? '^'
                    : (c->flags & GT_CELL_MARSH)     ? ','
                    : (c->flags & GT_CELL_SNOW)      ? '*'
                    : (c->flags & GT_CELL_SAND)      ? '.'
                                                     : BIOMES[c->biome % 10];
        }

        while ( (k > 0) &&
                (line[k - 1] == ' ') )
        {
            --k;
        }

        line[k] = '\0';
        gt_strbuf_printf(_out, "%s\n", line);
    }

    return;
}
