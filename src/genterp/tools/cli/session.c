/*******************************************************************************
* genterp [tools]                                                      session.c
*
*   What a command of genterp's command line, and its window, work on: a
* registry, a world and a console (session.h).
*
*
* path:      /src/genterp/tools/cli/session.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.11.22
*******************************************************************************/

// std
#include <ctype.h>   // toupper, isspace
#include <stdio.h>   // snprintf
#include <stdlib.h>  // malloc, realloc, free, strtol
#include <string.h>  // memset, strlen, strchr, strncmp
// djinterp
#include <djinterp/tools/cli/c/cli_io.h>        // d_cli_read_file
#include <djinterp/tools/cli/c/cli_settings.h>  // d_cli_settings_file
// genterp
#include "../../../../inc/genterp/c/djin/djin.h"               // gt_settings_*
#include "../../../../inc/genterp/config/tools/cfg_cli.h"      // GT_CFG_OUT_*
#include "../../../../inc/genterp/tools/cli/session.h"         // the session


//==============================================================================
// 1.  THE BRAND
//==============================================================================

static const struct gt_cli_brand gt_cli_internal_genterp =
{
    "genterp",
    GT_VERSION_TEXT,
    "grow worlds from templates, by settings from every source",
    "genterp",
    "world"
};

const struct gt_cli_brand*
gt_cli_brand_default(void)
{
    return &gt_cli_internal_genterp;
}

/*
gt_cli_internal_brand
  A brand with every member set: the given one's, or genterp's where it
left one null.
*/
static void
gt_cli_internal_brand(struct gt_cli_brand*       _out,
                      const struct gt_cli_brand* _in)
{
    const struct gt_cli_brand* d = &gt_cli_internal_genterp;

    *_out = *d;

    if (_in == NULL)
    {
        return;
    }

    _out->program = (_in->program != NULL) ? _in->program : d->program;
    _out->version = (_in->version != NULL) ? _in->version : d->version;
    _out->summary = (_in->summary != NULL) ? _in->summary : d->summary;
    _out->title   = (_in->title   != NULL) ? _in->title   : _out->program;
    _out->noun    = (_in->noun    != NULL) ? _in->noun    : d->noun;

    return;
}


//==============================================================================
// 2.  THE PROGRAM'S OWN DJIN
//==============================================================================

#define GT_CLI_OUT_ROWS 5

static const struct dj_option_env_name GT_CLI_OUT_FORMATS[] =
{
    { "summary", GT_CLI_OUT_SUMMARY }, { "json",    GT_CLI_OUT_JSON    },
    { "graph",   GT_CLI_OUT_GRAPH   }, { "preview", GT_CLI_OUT_PREVIEW },
    { "none",    GT_CLI_OUT_NONE    }
};

static const struct gt_djin_row GT_CLI_OUT_TABLE[GT_CLI_OUT_ROWS] =
{
    { D_OPTION_ENV_CHOICE_KNOB("format", GT_CLI_OUT_FORMATS,
          GT_CFG_OUT_FORMAT,
          "what grow writes when no option says: summary, json, graph, "
          "preview or none"),
      GT_META_FIXED("Output", GT_HINT_NONE) },
    { D_OPTION_ENV_INT_RANGE_KNOB("preview_width", GT_CFG_OUT_PREVIEW_WIDTH,
          8, 1000, "a text preview's width, in characters"),
      GT_META_FIXED("Output", GT_HINT_NONE) },
    { D_OPTION_ENV_BOOL_KNOB("echo", GT_CFG_OUT_ECHO,
          "the console writes each line it reads, > LINE, before its reply"),
      GT_META_FIXED("Console", GT_HINT_NONE) },
    { D_OPTION_ENV_BOOL_KNOB("regrow", GT_CFG_OUT_REGROW,
          "a line that changes a setting grows the world again"),
      GT_META_FIXED("Console", GT_HINT_NONE) },
    { D_OPTION_ENV_BOOL_KNOB("hash", GT_CFG_OUT_HASH,
          "a world grown again says its hash"),
      GT_META_FIXED("Console", GT_HINT_NONE) }
};

GT_DJIN_STORAGE(gt_cli_internal_out, GT_CLI_OUT_ROWS);

/*
gt_cli_internal_out_register
  `out`, a view's djin: a change to it grows nothing again.
*/
static int32_t
gt_cli_internal_out_register(struct dj_option_env_registry* _registry,
                             char*                          _message,
                             size_t                         _capacity)
{
    struct gt_djin* djin = &gt_cli_internal_out;

    GT_DJIN_VIEW(gt_cli_internal_out);

    djin->rows        = GT_CLI_OUT_TABLE;
    djin->count       = GT_CLI_OUT_ROWS;
    djin->name        = "out";
    djin->title       = "Output";
    djin->help        = "what the command line writes, and how its console "
                        "answers";
    djin->scope_names = NULL;
    djin->scope_count = 0u;
    djin->program     = NULL;
    djin->stage       = GT_STAGE_VIEW;
    djin->scoping     = GT_SCOPING_NONE;
    djin->viewed      = 1;

    return gt_djin_register(djin, _registry, _message, _capacity);
}

int32_t
gt_cli_out_format_of(const struct gt_cli_session* _session)
{
    (void)_session;

    return (int32_t)gt_djin_int(&gt_cli_internal_out, 0u, NULL, 0u);
}

int32_t
gt_cli_out_preview_width(const struct gt_cli_session* _session)
{
    (void)_session;

    return (int32_t)gt_djin_int(&gt_cli_internal_out, 1u, NULL, 0u);
}

int32_t
gt_cli_out_echo(const struct gt_cli_session* _session)
{
    (void)_session;

    return gt_djin_bool(&gt_cli_internal_out, 2u, NULL, 0u);
}

int32_t
gt_cli_out_regrow(const struct gt_cli_session* _session)
{
    (void)_session;

    return gt_djin_bool(&gt_cli_internal_out, 3u, NULL, 0u);
}

int32_t
gt_cli_out_hash(const struct gt_cli_session* _session)
{
    (void)_session;

    return gt_djin_bool(&gt_cli_internal_out, 4u, NULL, 0u);
}


//==============================================================================
// 3.  MAKING AND RETURNING A SESSION
//==============================================================================

/*
gt_cli_internal_say
  A message into a caller's room, which may be null.
*/
static void
gt_cli_internal_say(char*       _message,
                    size_t      _capacity,
                    const char* _text)
{
    if ( (_message != NULL) &&
         (_capacity > 0u) )
    {
        (void)snprintf(_message, _capacity, "%s", _text);
    }

    return;
}

int32_t
gt_cli_session_init(struct gt_cli_session*     _session,
                    const struct gt_cli_brand* _brand,
                    char*                      _message,
                    size_t                     _capacity)
{
    size_t at = 0u;

    if (_session == NULL)
    {
        return GT_ERR_ARGUMENT;
    }

    memset(_session, 0, sizeof(*_session));
    gt_cli_internal_brand(&_session->brand, _brand);
    gt_strbuf_init(&_session->report);
    gt_strbuf_init(&_session->warnings);

    // the environment's prefix: the program's name upper-cased, each '-' an
    // '_', and an '_': GENTERP_, HEXCOURSE_
    for (const char* c = _session->brand.program;
         (*c != '\0') && (at + 2u < sizeof(_session->prefix));
         ++c)
    {
        _session->prefix[at++] = (*c == '-')
                                     ? '_'
                                     : (char)toupper((unsigned char)*c);
    }

    _session->prefix[at++] = '_';
    _session->prefix[at]   = '\0';

    // the registry, by the program's name where the registry takes it
    {
        struct dj_option_result made =
            d_option_env_registry_init(&_session->registry,
                                       _session->brand.program);

        if (d_option_result_status(&made) != 0)
        {
            (void)d_option_env_registry_init(&_session->registry,
                                             GT_CFG_REGISTRY_NAME);
        }
    }

    int32_t status = gt_register(&_session->registry, _message, _capacity);

    if (status == GT_OK)
    {
        status = gt_cli_internal_out_register(&_session->registry, _message,
                                              _capacity);
    }

    if (status != GT_OK)
    {
        return status;
    }

    gt_world_init(&_session->world);
    gt_world_attach(&_session->world);
    gt_console_init(&_session->console, &_session->registry,
                    &_session->world);

    return GT_OK;
}

void
gt_cli_session_free(struct gt_cli_session* _session)
{
    if (_session == NULL)
    {
        return;
    }

    gt_world_free(&_session->world);
    gt_djin_unregister_all();
    gt_strbuf_free(&_session->report);
    gt_strbuf_free(&_session->warnings);

    for (uint32_t i = 0u; i < _session->taken_count; ++i)
    {
        free(_session->taken[i]);
    }

    free(_session->taken);
    free(_session->path);
    memset(_session, 0, sizeof(*_session));

    return;
}


//==============================================================================
// 4.  TAKING THE COMMAND LINE'S SETTINGS
//==============================================================================

/*
gt_cli_internal_names_djin
  Whether a statement's name is a full name -- it holds a '.' before its
end -- whose first part names a djin registered in the session. A leading
'-' (a removal) is passed over. The name ends at '=', a space or ';'.
*/
static int
gt_cli_internal_names_djin(const char* _text)
{
    const char* at  = _text;
    size_t      dot = 0u;
    size_t      n   = 0u;

    if (*at == '-')
    {
        ++at;
    }

    while ( (at[n] != '\0') &&
            (at[n] != '=') &&
            (at[n] != ';') &&
            (!isspace((unsigned char)at[n])) )
    {
        if ( (at[n] == '.') &&
             (dot == 0u) )
        {
            dot = n;
        }

        ++n;
    }

    return ( (dot > 0u) &&
             (dot + 1u < n) &&
             (gt_djin_find(at, dot) != NULL) );
}

/*
gt_cli_internal_keep
  One statement the command line gave, copied into the session.
*/
static int
gt_cli_internal_keep(struct gt_cli_session* _session,
                     const char*            _text,
                     const char*            _suffix)
{
    const size_t n    = strlen(_text);
    const size_t more = (_suffix != NULL) ? strlen(_suffix) : 0u;
    char*        copy = (char*)malloc(n + more + 1u);

    if (copy == NULL)
    {
        return 0;
    }

    memcpy(copy, _text, n);

    if (more > 0u)
    {
        memcpy(copy + n, _suffix, more);
    }

    copy[n + more] = '\0';

    if (_session->taken_count == _session->taken_room)
    {
        const uint32_t room = (_session->taken_room == 0u)
                                  ? 8u
                                  : _session->taken_room * 2u;
        char**         grown = (char**)realloc(_session->taken,
                                               room * sizeof(char*));

        if (grown == NULL)
        {
            free(copy);

            return 0;
        }

        _session->taken      = grown;
        _session->taken_room = room;
    }

    _session->taken[_session->taken_count++] = copy;

    return 1;
}

int
gt_cli_session_take(struct gt_cli_session* _session,
                    const char*            _statement)
{
    return gt_cli_internal_keep(_session, _statement, NULL);
}

int
gt_cli_take_settings(struct gt_cli_session* _session,
                     int                    _argc,
                     const char* const*     _argv,
                     const char**           _kept)
{
    int kept  = 0;
    int ended = 0;

    for (int i = 0; i < _argc; ++i)
    {
        const char* const a  = _argv[i];
        int               ok = 1;

        if ( (i == 0) ||
             (ended) ||
             (strncmp(a, "--", 2u) != 0) )
        {
            _kept[kept++] = a;

            continue;
        }

        if (strcmp(a, "--") == 0)
        {
            ended         = 1;
            _kept[kept++] = a;

            continue;
        }

        // --set NAME=VALUE
        if ( (strcmp(a, "--set") == 0) &&
             (i + 1 < _argc) &&
             (gt_cli_internal_names_djin(_argv[i + 1])) )
        {
            ok = gt_cli_internal_keep(_session, _argv[++i], NULL);
        }
        // --no-NAME: NAME=false
        else if ( (strncmp(a + 2, "no-", 3u) == 0) &&
                  (strchr(a, '=') == NULL) &&
                  (gt_cli_internal_names_djin(a + 5)) )
        {
            ok = gt_cli_internal_keep(_session, a + 5, "=false");
        }
        // --NAME=VALUE, --NAME
        else if ( (a[2] != '-') &&
                  (gt_cli_internal_names_djin(a + 2)) )
        {
            ok = gt_cli_internal_keep(_session, a + 2, NULL);
        }
        else
        {
            _kept[kept++] = a;
        }

        if (!ok)
        {
            return -1;
        }
    }

    _kept[kept] = NULL;

    return kept;
}


//==============================================================================
// 5.  ITS SOURCES
//==============================================================================

/*
gt_cli_internal_report_load
  A script's refusals, "line N: why", said of its file: "FILE:N: why".
*/
static void
gt_cli_internal_report_load(struct gt_strbuf*       _report,
                            const char*             _file,
                            const struct gt_strbuf* _lines)
{
    const char* at = gt_strbuf_text(_lines);

    while ( (at != NULL) &&
            (*at != '\0') )
    {
        const char* end = strchr(at, '\n');
        const size_t n  = (end != NULL) ? (size_t)(end - at) : strlen(at);

        if (strncmp(at, "line ", 5u) == 0)
        {
            char*      after = NULL;
            const long line  = strtol(at + 5, &after, 10);

            if ( (after != NULL) &&
                 (*after == ':') )
            {
                gt_strbuf_printf(_report, "%s:%ld", _file, line);
                gt_strbuf_append_n(_report, after,
                                   n - (size_t)(after - at));
                gt_strbuf_append(_report, "\n");
                at = (end != NULL) ? end + 1 : at + n;

                continue;
            }
        }

        gt_strbuf_printf(_report, "%s: ", _file);
        gt_strbuf_append_n(_report, at, n);
        gt_strbuf_append(_report, "\n");
        at = (end != NULL) ? end + 1 : at + n;
    }

    return;
}

/*
gt_cli_internal_load
  A script from a file, its refusals said of the file; how many.
*/
static int32_t
gt_cli_internal_load(struct gt_cli_session* _session,
                     const char*            _script,
                     const char*            _file,
                     struct gt_strbuf*      _report)
{
    struct gt_strbuf lines;
    int32_t          refused;

    gt_strbuf_init(&lines);
    refused = gt_settings_load(&_session->registry, _script,
                               D_OPTION_ENV_SOURCE_FILE, &lines);
    gt_cli_internal_report_load(_report, _file, &lines);
    gt_strbuf_free(&lines);

    return refused;
}

/*
gt_cli_internal_own_lines
  The user's file is djinterp's, shared by every program on it: a line
whose statement names no djin of the session's is some other program's,
and is blanked, so the lines kept keep their numbers.
*/
static void
gt_cli_internal_own_lines(char* _text)
{
    char* line = _text;

    while (*line != '\0')
    {
        char* end   = strchr(line, '\n');
        char* first = line;

        while ( (*first == ' ') ||
                (*first == '\t') )
        {
            ++first;
        }

        if ( (*first != '#') &&
             (*first != '\n') &&
             (*first != '\r') &&
             (*first != '\0') &&
             (!gt_cli_internal_names_djin(first)) )
        {
            for (char* c = line; (*c != '\0') && (*c != '\n'); ++c)
            {
                *c = ' ';
            }
        }

        if (end == NULL)
        {
            break;
        }

        line = end + 1;
    }

    return;
}

int32_t
gt_cli_session_bind(struct gt_cli_session* _session,
                    const char* const*     _files,
                    uint32_t               _count)
{
    int32_t refused = 0;
    char    path[1024];
    char*   text    = NULL;
    size_t  size    = 0u;

    // 1. the user's file, where the system names a home for one; one that
    //    is not there is no failure
    const size_t n = d_cli_settings_file(path, sizeof(path));

    if ( (n > 0u) &&
         (n < sizeof(path)) &&
         (d_cli_read_file(path, &text, &size) == 0) )
    {
        gt_cli_internal_own_lines(text);
        (void)gt_cli_internal_load(_session, text, path,
                                   &_session->warnings);
        d_cli_free(text);
        text = NULL;
    }

    // 2. the files a command named, in order
    for (uint32_t i = 0u; i < _count; ++i)
    {
        const int err = d_cli_read_file(_files[i], &text, &size);

        if (err != 0)
        {
            gt_strbuf_printf(&_session->report, "%s: cannot read: %s\n",
                             _files[i], strerror(err));
            ++refused;

            continue;
        }

        refused += gt_cli_internal_load(_session, text, _files[i],
                                        &_session->report);
        d_cli_free(text);
        text = NULL;
    }

    // 3. the environment, under the brand's prefix
    {
        struct gt_strbuf lines;

        gt_strbuf_init(&lines);
        refused += gt_settings_import(&_session->registry, _session->prefix,
                                      &lines);
        gt_strbuf_append(&_session->report, gt_strbuf_text(&lines));
        gt_strbuf_free(&lines);
    }

    // 4. the command line's
    for (uint32_t i = 0u; i < _session->taken_count; ++i)
    {
        char message[384];

        if (gt_settings_put(&_session->registry, _session->taken[i],
                            D_OPTION_ENV_SOURCE_COMMAND_LINE, message,
                            sizeof(message)) != GT_OK)
        {
            gt_strbuf_printf(&_session->report, "--%s: %s\n",
                             _session->taken[i], message);
            ++refused;
        }
    }

    _session->refused += refused;

    return refused;
}


//==============================================================================
// 6.  ITS WORLD
//==============================================================================

int32_t
gt_cli_session_load(struct gt_cli_session* _session,
                    const char*            _path,
                    char*                  _message,
                    size_t                 _capacity)
{
    char*  text = NULL;
    size_t size = 0u;
    char   said[320];

    const int err = d_cli_read_file(_path, &text, &size);

    if (err != 0)
    {
        (void)snprintf(said, sizeof(said), "cannot read '%s': %s",
                       _path, strerror(err));
        gt_cli_internal_say(_message, _capacity, said);

        return GT_ERR_ARGUMENT;
    }

    const int32_t status = gt_world_load(&_session->world, text, size);

    d_cli_free(text);

    if (status != GT_OK)
    {
        (void)snprintf(said, sizeof(said), "%s: %s", _path,
                       _session->world.error);
        gt_cli_internal_say(_message, _capacity, said);

        return status;
    }

    {
        const size_t n    = strlen(_path);
        char*        copy = (char*)malloc(n + 1u);

        if (copy != NULL)
        {
            memcpy(copy, _path, n + 1u);
        }

        free(_session->path);
        _session->path = copy;
    }

    _session->loaded = 1;
    _session->grown  = 0;

    return GT_OK;
}

int32_t
gt_cli_session_grow(struct gt_cli_session* _session)
{
    int32_t status = gt_world_rebuild(&_session->world);

    if (status == GT_OK)
    {
        status = gt_world_generate(&_session->world);
    }

    _session->grown = (status == GT_OK);

    return status;
}


//==============================================================================
// 7.  LINES
//==============================================================================

int32_t
gt_cli_session_line(struct gt_cli_session* _session,
                    const char*            _line,
                    struct gt_strbuf*      _reply)
{
    int32_t status = gt_console_run(&_session->console, _line, _reply);

    if (status == GT_CONSOLE_UNKNOWN)
    {
        gt_strbuf_append(_reply, "no command is named that: help lists "
                                 "them");

        return status;
    }

    if ( (status != GT_CONSOLE_OK) ||
         (_session->console.changed < GT_STAGE_WORLD) ||
         (!_session->loaded) ||
         (!gt_cli_out_regrow(_session)) )
    {
        return status;
    }

    if ( ( (_session->console.changed == GT_STAGE_GRAPH) &&
           (gt_world_rebuild(&_session->world) != GT_OK) ) ||
         (gt_world_generate(&_session->world) != GT_OK) )
    {
        gt_strbuf_printf(_reply, "\n%s", _session->world.error);
        _session->grown = 0;

        return GT_CONSOLE_FAILED;
    }

    _session->grown = 1;

    if (gt_cli_out_hash(_session))
    {
        gt_strbuf_printf(_reply, "\nworld %08x",
                         (unsigned)_session->world.hash);
    }

    return status;
}


//==============================================================================
// 8.  WHAT IT SAYS OF ITSELF
//==============================================================================

/*
gt_cli_internal_quote
  A word for a POSIX shell: as it is when every byte is one a shell leaves
alone, else in single quotes, each quote in it closed, escaped and opened.
*/
static void
gt_cli_internal_quote(struct gt_strbuf* _out,
                      const char*       _word)
{
    int plain = (*_word != '\0');

    for (const char* c = _word; *c != '\0'; ++c)
    {
        if ( (!isalnum((unsigned char)*c)) &&
             (strchr("-_.,:=/+@%", *c) == NULL) )
        {
            plain = 0;

            break;
        }
    }

    if (plain)
    {
        gt_strbuf_append(_out, _word);

        return;
    }

    gt_strbuf_append(_out, "'");

    for (const char* c = _word; *c != '\0'; ++c)
    {
        if (*c == '\'')
        {
            gt_strbuf_append(_out, "'\\''");
        }
        else
        {
            gt_strbuf_append_n(_out, c, 1u);
        }
    }

    gt_strbuf_append(_out, "'");

    return;
}

/*
gt_cli_internal_each_statement
  Each line of a script, written after a lead -- "--" for the command
line's, "set " for the console's -- as one quoted word after `_option`.
*/
static void
gt_cli_internal_each_statement(struct gt_strbuf* _out,
                               const char*       _script,
                               const char*       _option,
                               const char*       _lead)
{
    const char* at = _script;

    while (*at != '\0')
    {
        const char* end = strchr(at, '\n');
        const size_t n  = (end != NULL) ? (size_t)(end - at) : strlen(at);

        if (n > 0u)
        {
            struct gt_strbuf word;

            gt_strbuf_init(&word);
            gt_strbuf_append(&word, _lead);
            gt_strbuf_append_n(&word, at, n);
            gt_strbuf_append(_out, " ");

            if (_option != NULL)
            {
                gt_strbuf_append(_out, _option);
                gt_strbuf_append(_out, " ");
            }

            gt_cli_internal_quote(_out, gt_strbuf_text(&word));
            gt_strbuf_free(&word);
        }

        at = (end != NULL) ? end + 1 : at + n;
    }

    return;
}

void
gt_cli_session_invocation(const struct gt_cli_session* _session,
                          struct gt_strbuf*            _out)
{
    struct gt_strbuf script;

    gt_strbuf_append(_out, _session->brand.program);
    gt_strbuf_append(_out, " grow ");
    gt_cli_internal_quote(_out, (_session->path != NULL) ? _session->path
                                                         : "TEMPLATE");

    // the command line's as --NAME=VALUE; the console's as the lines that
    // set them, so each keeps its standing
    gt_strbuf_init(&script);
    gt_djin_script(D_OPTION_ENV_SOURCE_COMMAND_LINE, &script);
    gt_cli_internal_each_statement(_out, gt_strbuf_text(&script), NULL,
                                   "--");
    gt_strbuf_clear(&script);
    gt_djin_script(D_OPTION_ENV_SOURCE_OVERRIDE, &script);
    gt_cli_internal_each_statement(_out, gt_strbuf_text(&script), "-e",
                                   "set ");
    gt_strbuf_free(&script);

    return;
}

void
gt_cli_session_script(const struct gt_cli_session* _session,
                      struct gt_strbuf*            _out)
{
    (void)_session;

    gt_djin_script(D_OPTION_ENV_SOURCE_COMMAND_LINE, _out);
    gt_djin_script(D_OPTION_ENV_SOURCE_OVERRIDE, _out);

    return;
}
