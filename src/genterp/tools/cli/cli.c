/*******************************************************************************
* genterp [tools]                                                          cli.c
*
*   genterp's command line on djinterp's CLI kit (cli.h): its commands, each
* a session (session.h) loaded, bound and grown, and what it writes.
*
*
* path:      /src/genterp/tools/cli/cli.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.11.22
*******************************************************************************/

// std
#include <errno.h>   // ENOMEM
#include <stdio.h>   // fgets, stdin
#include <stdlib.h>  // malloc, free
#include <string.h>  // memcpy, strcmp, strcspn, strlen
// djinterp
#include <djinterp/tools/cli/c/cli.h>  // the kit
// genterp
#include "../../../../inc/genterp/c/djin/djin.h"        // gt_djin_*_json
#include "../../../../inc/genterp/c/world/forms.h"      // gt_world_export
#include "../../../../inc/genterp/tools/cli/cli.h"      // gt_cli_main
#include "../../../../inc/genterp/tools/cli/session.h"  // gt_cli_session


//==============================================================================
// 1.  WHAT EVERY COMMAND DOES
//==============================================================================

/*
gt_cli_internal_text
  An option's values as C strings, copied: `*_count` of them, in an array
freed with gt_cli_internal_drop; null when there are none.
*/
static char**
gt_cli_internal_text(const struct dj_arg_command* _command,
                     const char*                  _name,
                     size_t*                      _count)
{
    size_t                     n      = 0u;
    const struct dj_pack_text* values =
        d_arg_option_values(d_arg_command_option(_command, _name), &n);
    char**                     out    = NULL;

    *_count = 0u;

    if ( (values == NULL) ||
         (n == 0u) )
    {
        return NULL;
    }

    out = (char**)calloc(n, sizeof(char*));

    if (out == NULL)
    {
        return NULL;
    }

    for (size_t i = 0u; i < n; ++i)
    {
        out[i] = (char*)malloc(values[i].length + 1u);

        if (out[i] == NULL)
        {
            continue;
        }

        memcpy(out[i], values[i].data, values[i].length);
        out[i][values[i].length] = '\0';
    }

    *_count = n;

    return out;
}

static void
gt_cli_internal_drop(char** _texts,
                     size_t _count)
{
    for (size_t i = 0u; i < _count; ++i)
    {
        free(_texts[i]);
    }

    free(_texts);

    return;
}

/*
gt_cli_internal_one
  An option's one value, copied, or null; freed with free.
*/
static char*
gt_cli_internal_one(const struct dj_arg_command* _command,
                    const char*                  _name)
{
    size_t n     = 0u;
    char** texts = gt_cli_internal_text(_command, _name, &n);
    char*  one   = NULL;

    if (n > 0u)
    {
        one      = texts[n - 1u];
        texts[n - 1u] = NULL;
    }

    gt_cli_internal_drop(texts, n);

    return one;
}

static int
gt_cli_internal_given(const struct dj_arg_command* _command,
                      const char*                  _name)
{
    return (d_arg_option_count(d_arg_command_option(_command, _name)) > 0u);
}

/*
gt_cli_internal_emit
  Text written whole to a file, or to the standard output for null or "-".
*/
static int
gt_cli_internal_emit(const struct dj_cli_program* _program,
                     const char*                  _path,
                     const struct gt_strbuf*      _text)
{
    const char* path = (_path != NULL) ? _path : "-";

    if (_text->failed)
    {
        return d_cli_file_error(_program, "write", path, ENOMEM);
    }

    const int err = d_cli_write_file(path, gt_strbuf_text(_text),
                                     _text->length);

    return (err != 0) ? d_cli_file_error(_program, "write", path, err)
                      : D_CLI_EXIT_OK;
}

/*
gt_cli_internal_say_lines
  Each line of a report, said as one diagnostic.
*/
static void
gt_cli_internal_say_lines(const struct dj_cli_program* _program,
                          int                          _severity,
                          const struct gt_strbuf*      _lines)
{
    const char* at = gt_strbuf_text(_lines);

    while (*at != '\0')
    {
        const size_t n = strcspn(at, "\n");

        if (n > 0u)
        {
            d_cli_report(_program, _severity, "%.*s", (int)n, at);
        }

        at += n + ((at[n] == '\n') ? 1u : 0u);
    }

    return;
}

/*
gt_cli_ready
  A command's session readied: the template loaded (when one is named), the
run's sources bound -- files named with --file among them -- and the world
grown (when `_grow`). A template refused is 1, as the tool before the kit
had it; a source refused, or a file that cannot be read, is trouble.
*/
int
gt_cli_ready(const struct dj_cli_program* _program,
             const struct dj_arg_command* _command,
             struct gt_cli_session*       _session,
             const char*                  _template,
             int                          _grow)
{
    char    message[384];
    size_t  files_count = 0u;
    char**  files       = gt_cli_internal_text(_command, "--file",
                                               &files_count);
    int32_t status;

    if (_template != NULL)
    {
        status = gt_cli_session_load(_session, _template, message,
                                     sizeof(message));

        if (status != GT_OK)
        {
            gt_cli_internal_drop(files, files_count);
            d_cli_report(_program, (int)D_CLI_SEVERITY_ERROR, "%s",
                         message);

            return (status == GT_ERR_ARGUMENT) ? D_CLI_EXIT_TROUBLE
                                               : D_CLI_EXIT_NO;
        }
    }

    const int32_t refused = gt_cli_session_bind(
                                _session, (const char* const*)files,
                                (uint32_t)files_count);

    gt_cli_internal_drop(files, files_count);
    gt_cli_internal_say_lines(_program, (int)D_CLI_SEVERITY_WARNING,
                              &_session->warnings);
    gt_cli_internal_say_lines(_program, (int)D_CLI_SEVERITY_ERROR,
                              &_session->report);

    if (refused > 0)
    {
        return D_CLI_EXIT_TROUBLE;
    }

    if ( (_grow) &&
         (_session->loaded) &&
         (gt_cli_session_grow(_session) != GT_OK) )
    {
        d_cli_report(_program, (int)D_CLI_SEVERITY_ERROR, "%s: %s",
                     _session->path, _session->world.error);

        return D_CLI_EXIT_NO;
    }

    return D_CLI_EXIT_OK;
}

/*
gt_cli_internal_echo
  One console line run as the console runs it: echoed, when `out.echo`
says, then its reply. Returns the line's status.
*/
static int32_t
gt_cli_internal_echo(struct gt_cli_session* _session,
                     const char*            _line,
                     struct gt_strbuf*      _out)
{
    struct gt_strbuf reply;
    int32_t          status;

    gt_strbuf_init(&reply);

    if (gt_cli_out_echo(_session))
    {
        gt_strbuf_printf(_out, "> %s\n", _line);
    }

    status = gt_cli_session_line(_session, _line, &reply);
    gt_strbuf_append(_out, gt_strbuf_text(&reply));
    gt_strbuf_append(_out, "\n");
    gt_strbuf_free(&reply);

    return status;
}

/*
gt_cli_internal_console_loop
  The console: a line at a time from the standard input, each answered
as it is read, to its end.
*/
static int
gt_cli_internal_console_loop(const struct dj_cli_program* _program,
                             struct gt_cli_session*       _session)
{
    char             line[4096];
    struct gt_strbuf out;
    int              result = D_CLI_EXIT_OK;

    gt_strbuf_init(&out);

    while (fgets(line, sizeof(line), stdin) != NULL)
    {
        line[strcspn(line, "\r\n")] = '\0';
        gt_strbuf_clear(&out);
        (void)gt_cli_internal_echo(_session, line, &out);
        result = gt_cli_internal_emit(_program, NULL, &out);

        if (result != D_CLI_EXIT_OK)
        {
            break;
        }
    }

    gt_strbuf_free(&out);

    return result;
}


//==============================================================================
// 2.  THE COMMANDS
//==============================================================================

/*
gt_cli_internal_grow
  grow TEMPLATE: the world, and what the options ask written of it; with
none, what `out.format` says. -e lines run after it grows, each as the
console runs it, quietly; --console then reads lines from the standard
input.
*/
static int
gt_cli_internal_grow(struct dj_cli_program* _program,
                     struct dj_arg_command* _command,
                     void*                  _context)
{
    struct gt_cli_session* s        = (struct gt_cli_session*)_context;
    char*                  path_in  = gt_cli_internal_one(_command,
                                                          "TEMPLATE");
    char*                  path     = gt_cli_internal_one(_command, "--out");
    int                    result   = gt_cli_ready(_program,
                                                            _command, s,
                                                            path_in, 1);
    struct gt_strbuf       out;

    free(path_in);
    gt_strbuf_init(&out);

    // the lines, in order; one refused is trouble, said with its reply
    if (result == D_CLI_EXIT_OK)
    {
        size_t lines_count = 0u;
        char** lines       = gt_cli_internal_text(_command, "--exec",
                                                  &lines_count);

        for (size_t i = 0u; i < lines_count; ++i)
        {
            struct gt_strbuf reply;

            gt_strbuf_init(&reply);

            if (gt_cli_session_line(s, lines[i], &reply) != GT_CONSOLE_OK)
            {
                d_cli_report(_program, (int)D_CLI_SEVERITY_ERROR,
                             "-e '%s': %s", lines[i], gt_strbuf_text(&reply));
                result = D_CLI_EXIT_TROUBLE;
            }

            gt_strbuf_free(&reply);
        }

        gt_cli_internal_drop(lines, lines_count);
    }

    // a form another program reads, alone
    if ( (result == D_CLI_EXIT_OK) &&
         (gt_cli_internal_given(_command, "--as")) )
    {
        char*                    form    = gt_cli_internal_one(_command,
                                                               "--as");
        char*                    scale   = gt_cli_internal_one(_command,
                                                               "--scale");
        struct gt_export_options options = { 0.0, 0, 0 };
        const int32_t            which   = gt_export_form_of(form);

        options.scale  = (scale != NULL) ? strtod(scale, NULL) : 0.0;
        options.shade  = gt_cli_internal_given(_command, "--shade");
        options.places = gt_cli_internal_given(_command, "--bare") ? -1 : 0;

        if (which < 0)
        {
            result = d_cli_usage_error(_program, _command,
                                       "--as takes svg, obj, pgm or csv: "
                                       "'%s'", form);
        }
        else if ( (options.scale < 0.0) ||
                  ( (scale != NULL) &&
                    (options.scale == 0.0) ) )
        {
            result = d_cli_usage_error(_program, _command,
                                       "--scale takes a number above 0: "
                                       "'%s'", scale);
        }
        else
        {
            (void)gt_world_export(&s->world, which, &options, &out);
            result = gt_cli_internal_emit(_program, path, &out);
        }

        free(form);
        free(scale);
        gt_strbuf_free(&out);
        free(path);

        return result;
    }

    if (result == D_CLI_EXIT_OK)
    {
        const int json    = gt_cli_internal_given(_command, "--json");
        const int graph   = gt_cli_internal_given(_command, "--graph");
        const int preview = gt_cli_internal_given(_command, "--preview");
        const int summary = gt_cli_internal_given(_command, "--summary");
        const int list    = gt_cli_internal_given(_command, "--list");
        const int script  = gt_cli_internal_given(_command, "--script");
        const int invoke  = gt_cli_internal_given(_command, "--command");
        const int any     = json || graph || preview || summary || list ||
                            script || invoke;
        const int format  = any ? -1 : gt_cli_out_format_of(s);

        if ( (summary) ||
             (format == GT_CLI_OUT_SUMMARY) )
        {
            gt_world_summary(&s->world, &out);
            gt_strbuf_append(&out, "\n");
        }

        if (list)
        {
            (void)gt_console_run(&s->console, "settings", &out);
            gt_strbuf_append(&out, "\n");
        }

        if ( (preview) ||
             (format == GT_CLI_OUT_PREVIEW) )
        {
            gt_console_preview(&s->world, gt_cli_out_preview_width(s), &out);
        }

        if ( (graph) ||
             (format == GT_CLI_OUT_GRAPH) )
        {
            gt_world_graph_json(&s->world, &out);
            gt_strbuf_append(&out, "\n");
        }

        if ( (json) ||
             (format == GT_CLI_OUT_JSON) )
        {
            gt_world_json(&s->world, &out);
            gt_strbuf_append(&out, "\n");
        }

        if (script)
        {
            gt_cli_session_script(s, &out);
        }

        if (invoke)
        {
            gt_cli_session_invocation(s, &out);
            gt_strbuf_append(&out, "\n");
        }

        result = gt_cli_internal_emit(_program, path, &out);
    }

    if ( (result == D_CLI_EXIT_OK) &&
         (gt_cli_internal_given(_command, "--console")) )
    {
        result = gt_cli_internal_console_loop(_program, s);
    }

    gt_strbuf_free(&out);
    free(path);

    return result;
}

/*
gt_cli_internal_run
  run TEMPLATE LINE...: each line as the console runs it, echoed and
answered; 1 when a line was refused, 0 when none was.
*/
static int
gt_cli_internal_run(struct dj_cli_program* _program,
                    struct dj_arg_command* _command,
                    void*                  _context)
{
    struct gt_cli_session* s        = (struct gt_cli_session*)_context;
    char*                  path_in  = gt_cli_internal_one(_command,
                                                          "TEMPLATE");
    int                    result   = gt_cli_ready(_program,
                                                            _command, s,
                                                            path_in, 1);
    size_t                 count    = 0u;
    char**                 lines    = gt_cli_internal_text(_command, "LINE",
                                                           &count);
    struct gt_strbuf       out;
    int                    refused  = 0;

    free(path_in);
    gt_strbuf_init(&out);

    for (size_t i = 0u; (result == D_CLI_EXIT_OK) && (i < count); ++i)
    {
        refused |= (gt_cli_internal_echo(s, lines[i], &out) !=
                    GT_CONSOLE_OK);
    }

    if (result == D_CLI_EXIT_OK)
    {
        result = gt_cli_internal_emit(_program, NULL, &out);
    }

    gt_cli_internal_drop(lines, count);
    gt_strbuf_free(&out);

    return ( (result == D_CLI_EXIT_OK) &&
             (refused) ) ? D_CLI_EXIT_NO : result;
}

/*
gt_cli_internal_console
  console [TEMPLATE]: lines from the standard input; without a template,
the settings alone.
*/
static int
gt_cli_internal_console(struct dj_cli_program* _program,
                        struct dj_arg_command* _command,
                        void*                  _context)
{
    struct gt_cli_session* s        = (struct gt_cli_session*)_context;
    char*                  path_in  = gt_cli_internal_one(_command,
                                                          "TEMPLATE");
    int                    result   = gt_cli_ready(_program,
                                                            _command, s,
                                                            path_in, 1);

    free(path_in);

    return (result == D_CLI_EXIT_OK)
               ? gt_cli_internal_console_loop(_program, s)
               : result;
}

/*
gt_cli_internal_check
  check [TEMPLATE...]: the run's settings, then each template grown in turn
by them; a line a template, and 1 when one failed. Without a template, the
settings alone.
*/
static int
gt_cli_internal_check(struct dj_cli_program* _program,
                      struct dj_arg_command* _command,
                      void*                  _context)
{
    struct gt_cli_session* s      = (struct gt_cli_session*)_context;
    size_t                 count  = 0u;
    char**                 paths  = gt_cli_internal_text(_command,
                                                         "TEMPLATE", &count);
    int                    result = gt_cli_ready(_program, _command,
                                                          s, NULL, 0);
    int                    failed = 0;
    struct gt_strbuf       out;

    gt_strbuf_init(&out);

    for (size_t i = 0u; (result == D_CLI_EXIT_OK) && (i < count); ++i)
    {
        char message[384];

        if (gt_cli_session_load(s, paths[i], message, sizeof(message)) !=
            GT_OK)
        {
            gt_strbuf_printf(&out, "%s: no: %s\n", paths[i], message);
            failed = 1;

            continue;
        }

        if (gt_cli_session_grow(s) != GT_OK)
        {
            gt_strbuf_printf(&out, "%s: no: %s\n", paths[i],
                             s->world.error);
            failed = 1;

            continue;
        }

        gt_strbuf_printf(&out, "%s: yes: %d cells, %s %08x\n", paths[i],
                         (int)s->world.cells.count, s->brand.noun,
                         (unsigned)s->world.hash);
    }

    if (result == D_CLI_EXIT_OK)
    {
        if (count == 0u)
        {
            gt_strbuf_append(&out, "settings: yes\n");
        }

        result = gt_cli_internal_emit(_program, NULL, &out);
    }

    gt_cli_internal_drop(paths, count);
    gt_strbuf_free(&out);

    return ( (result == D_CLI_EXIT_OK) &&
             (failed) ) ? D_CLI_EXIT_NO : result;
}

/*
gt_cli_internal_get
  get [-v] NAME...: each setting's value in force; with -v, where it came
from, what it won over, its default, range and help. 1 when a name named
no setting.
*/
static int
gt_cli_internal_get(struct dj_cli_program* _program,
                    struct dj_arg_command* _command,
                    void*                  _context)
{
    struct gt_cli_session* s        = (struct gt_cli_session*)_context;
    char*                  path_in  = gt_cli_internal_one(_command,
                                                          "--template");
    int                    result   = gt_cli_ready(_program,
                                                            _command, s,
                                                            path_in, 0);
    const int              verbose  =
        ( (gt_cli_internal_given(_command, "--explain")) ||
          (d_cli_program_verbosity(_program) > 0) );
    size_t                 count    = 0u;
    char**                 names    = gt_cli_internal_text(_command, "NAME",
                                                           &count);
    struct gt_strbuf       out;
    int                    missing  = 0;

    free(path_in);
    gt_strbuf_init(&out);

    for (size_t i = 0u; (result == D_CLI_EXIT_OK) && (i < count); ++i)
    {
        if (verbose)
        {
            gt_settings_explain(&s->registry, names[i], &out);
        }
        else if (gt_settings_get(&s->registry, names[i], &out) != GT_OK)
        {
            missing = 1;
        }

        gt_strbuf_append(&out, "\n");
    }

    if (result == D_CLI_EXIT_OK)
    {
        result = gt_cli_internal_emit(_program, NULL, &out);
    }

    gt_cli_internal_drop(names, count);
    gt_strbuf_free(&out);

    return ( (result == D_CLI_EXIT_OK) &&
             (missing) ) ? D_CLI_EXIT_NO : result;
}

/*
gt_cli_internal_console_verb
  A command that is one of the console's lines: settings, djins,
instances; with a template when --template names one.
*/
static int
gt_cli_internal_console_verb(struct dj_cli_program* _program,
                             struct dj_arg_command* _command,
                             void*                  _context)
{
    struct gt_cli_session* s        = (struct gt_cli_session*)_context;
    char*                  path_in  = gt_cli_internal_one(_command,
                                                          "--template");
    int                    result   = gt_cli_ready(_program,
                                                            _command, s,
                                                            path_in, 1);
    struct gt_strbuf       out;

    free(path_in);
    gt_strbuf_init(&out);

    if (result == D_CLI_EXIT_OK)
    {
        (void)gt_console_run(&s->console, d_arg_command_name(_command),
                             &out);
        gt_strbuf_append(&out, "\n");
        result = gt_cli_internal_emit(_program, NULL, &out);
    }

    gt_strbuf_free(&out);

    return result;
}

/*
gt_cli_internal_export
  schema, values, bindings: the djins as JSON, what a form or an inspector
is made from.
*/
static int
gt_cli_internal_export(struct dj_cli_program* _program,
                       struct dj_arg_command* _command,
                       void*                  _context)
{
    struct gt_cli_session* s        = (struct gt_cli_session*)_context;
    const char*            name     = d_arg_command_name(_command);
    char*                  path_in  = gt_cli_internal_one(_command,
                                                          "--template");
    char*                  path     = gt_cli_internal_one(_command, "--out");
    int                    result   = gt_cli_ready(_program,
                                                            _command, s,
                                                            path_in, 1);
    struct gt_strbuf       out;

    free(path_in);
    gt_strbuf_init(&out);

    if (result == D_CLI_EXIT_OK)
    {
        if (strcmp(name, "schema") == 0)
        {
            gt_djin_schema_json(&out);
        }
        else if (strcmp(name, "values") == 0)
        {
            gt_djin_values_json(&out);
        }
        else
        {
            gt_djin_bindings_json(&out);
        }

        gt_strbuf_append(&out, "\n");
        result = gt_cli_internal_emit(_program, path, &out);
    }

    gt_strbuf_free(&out);
    free(path);

    return result;
}


//==============================================================================
// 3.  THE WINDOW
//==============================================================================

/*
gt_cli_internal_keep_extra
  Each argument after `gui`, kept as the module is to have it.
*/
struct gt_cli_internal_args
{
    const char** items;
    size_t       count;
    size_t       room;
    int          failed;
};

static int
gt_cli_internal_push(struct gt_cli_internal_args* _args,
                     const char*                  _text,
                     size_t                       _length)
{
    char* copy;

    if (_args->count + 1u >= _args->room)
    {
        const size_t room  = (_args->room == 0u) ? 16u : _args->room * 2u;
        const char** grown = (const char**)realloc((void*)_args->items,
                                                   room * sizeof(char*));

        if (grown == NULL)
        {
            _args->failed = 1;

            return D_ARG_ERROR_OUT_OF_MEMORY;
        }

        _args->items = grown;
        _args->room  = room;
    }

    copy = (char*)malloc(_length + 1u);

    if (copy == NULL)
    {
        _args->failed = 1;

        return D_ARG_ERROR_OUT_OF_MEMORY;
    }

    memcpy(copy, _text, _length);
    copy[_length]                = '\0';
    _args->items[_args->count++] = copy;
    _args->items[_args->count]   = NULL;

    return D_ARG_OK;
}

static int
gt_cli_internal_keep_extra(const struct dj_arg_extra* _extra,
                           void*                      _context)
{
    return gt_cli_internal_push((struct gt_cli_internal_args*)_context,
                                _extra->text.data, _extra->text.length);
}

/*
gt_cli_internal_gui
  gui [ARGS...]: the window's module, PROGRAM-gui, found and loaded as the
kit loads a plugin's (cli_plugin.h) and run with the arguments after
`gui` -- and, after them, the settings the command line gave, as --set
NAME=VALUE, which the kit's own plugin command could not pass: the
command line's settings are taken before any command runs, and a module
has its own copy of everything.
*/
static int
gt_cli_internal_gui(struct dj_cli_program* _program,
                    struct dj_arg_command* _command,
                    void*                  _context)
{
    struct gt_cli_session*      s      = (struct gt_cli_session*)_context;
    struct gt_cli_internal_args args   = { NULL, 0u, 0u, 0 };
    struct dj_arg_buffer        who    = D_ARG_BUFFER_INIT;
    struct dj_arg_buffer        found  = D_ARG_BUFFER_INIT;
    struct dj_arg_buffer        looked = D_ARG_BUFFER_INIT;
    struct dj_arg_buffer        why    = D_ARG_BUFFER_INIT;
    struct dj_cli_module        module = D_CLI_MODULE_INIT;
    char*                       exe    = NULL;
    int                         result = D_CLI_EXIT_TROUBLE;

    if (d_cli_executable_path(_program->parser->program, &exe) == ENOMEM)
    {
        d_cli_report(_program, (int)D_CLI_SEVERITY_ERROR, "out of memory");

        return D_CLI_EXIT_TROUBLE;
    }

    // what the module is run with: its command, its arguments, the
    // command line's settings
    (void)d_cli_command_path(_command, &who);
    (void)gt_cli_internal_push(&args, who.data, who.length);
    (void)d_arg_command_each_remaining(_command, false,
                                       gt_cli_internal_keep_extra, &args);

    for (uint32_t i = 0u; i < s->taken_count; ++i)
    {
        (void)gt_cli_internal_push(&args, "--set", 5u);
        (void)gt_cli_internal_push(&args, s->taken[i], strlen(s->taken[i]));
    }

    if ( (args.failed) ||
         (who.failed) )
    {
        d_cli_report(_program, (int)D_CLI_SEVERITY_ERROR, "out of memory");
    }
    else if (d_cli_plugin_find_with(_program->name, "gui", exe,
                                    (_program->plugin_path != NULL)
                                        ? _program->plugin_path
                                        : d_cli_settings_plugin_path(),
                                    &found, &looked) != D_ARG_OK)
    {
        size_t n = (looked.data != NULL) ? looked.length : 0u;

        while ( (n > 0u) &&
                (looked.data[n - 1u] == '\n') )
        {
            --n;
        }

        d_cli_report(_program, (int)D_CLI_SEVERITY_ERROR,
                     "the window is not installed: no %s-gui module was "
                     "found in:\n%.*s", _program->name, (int)n,
                     (looked.data != NULL) ? looked.data : "");
    }
    else if (d_cli_module_load(&module, found.data, _program->name,
                               _program->version, &why) != D_ARG_OK)
    {
        d_cli_report(_program, (int)D_CLI_SEVERITY_ERROR, "%s: %s",
                     found.data, (why.data != NULL) ? why.data : "refused");
    }
    else
    {
        struct dj_cli_plugin_host host;

        memset(&host, 0, sizeof(host));
        host.abi        = D_CLI_PLUGIN_ABI;
        host.size       = (uint32_t)sizeof(host);
        host.program    = _program->name;
        host.version    = _program->version;
        host.command    = who.data;
        host.executable = exe;
        host.module     = module.path;
        host.verbosity  = _program->verbosity;
        host.colour     = _program->colour;
        host.flags      = _program->flags &
                          (D_CLI_PROGRAM_PARSER_HELP     |
                           D_CLI_PROGRAM_PLAIN_ERRORS    |
                           D_CLI_PROGRAM_ABBREVIATIONS   |
                           D_CLI_PROGRAM_EDITS_TO_OUTPUT |
                           D_CLI_PROGRAM_RESPONSE_FILES);

        result = module.plugin->run(&host, (int)args.count,
                                    (const char* const*)args.items);

        // the module stays loaded until the process ends (cli_plugin.h)
        free(module.path);
    }

    for (size_t i = 0u; i < args.count; ++i)
    {
        free((void*)args.items[i]);
    }

    free((void*)args.items);
    d_arg_buffer_release(&who);
    d_arg_buffer_release(&found);
    d_arg_buffer_release(&looked);
    d_arg_buffer_release(&why);
    d_cli_free(exe);

    return result;
}


//==============================================================================
// 4.  MAKING THE COMMANDS
//==============================================================================

/*
gt_cli_internal_list
  An option any number of whose uses are kept: each use one value.
*/
static struct dj_arg_option*
gt_cli_internal_list(struct dj_arg_command* _command,
                     const char*            _names,
                     const char*            _type,
                     const char*            _description)
{
    struct dj_arg_option* option = d_arg_command_add_option(_command, _names,
                                                            _description);

    if (option != NULL)
    {
        d_arg_option_set_expected_range(option, 1, -1);
        d_arg_option_set_multi_option_policy(option,
                                             (int)D_ARG_MULTI_TAKE_ALL);
        (void)d_arg_option_set_type_name(option, _type);
    }

    return option;
}

static struct dj_arg_option*
gt_cli_internal_value(struct dj_arg_command* _command,
                      const char*            _names,
                      const char*            _type,
                      const char*            _description)
{
    struct dj_arg_option* option = d_arg_command_add_option(_command, _names,
                                                            _description);

    if (option != NULL)
    {
        (void)d_arg_option_set_type_name(option, _type);
    }

    return option;
}

/*
gt_cli_internal_operand
  An operand: required or not, one or any number.
*/
static struct dj_arg_option*
gt_cli_internal_operand(struct dj_arg_command* _command,
                        const char*            _name,
                        const char*            _description,
                        int                    _required,
                        int                    _many)
{
    struct dj_arg_option* option = d_arg_command_add_option(_command, _name,
                                                            _description);

    if (option != NULL)
    {
        if (_many)
        {
            d_arg_option_set_expected_range(option, _required ? 1 : 0, -1);
        }

        d_arg_option_set_required(option, _required ? true : false);
    }

    return option;
}

int
gt_cli_add_commands(struct dj_cli_program* _program,
                    struct dj_arg_command* _parent,
                    struct gt_cli_session* _session)
{
    struct dj_arg_command* c;
    int                    made = 1;
    char                   text[256];

    // grow
    (void)snprintf(text, sizeof(text), "grow a %s from a template, and "
                   "write it", _session->brand.noun);
    c = d_cli_program_add_command(_program, _parent, "grow", text,
                                  gt_cli_internal_grow, _session, NULL);
    made = made && (c != NULL);
    made = made && gt_cli_internal_operand(c, "TEMPLATE",
               "the template: a file, or - for the standard input", 1, 0);
    made = made && gt_cli_internal_list(c, "-f,--file", "FILE",
               "read settings from FILE: NAME=VALUE statements, a line or "
               "a ';' each");
    made = made && gt_cli_internal_list(c, "-e,--exec", "LINE",
               "run LINE as the console runs it, once grown: set, unset, "
               "reset, generate");
    made = made && gt_cli_internal_value(c, "-o,--out", "FILE",
               "write to FILE, whole or not at all, not the standard output");
    made = made && d_arg_command_add_flag(c, "--summary",
               "a summary: its cells, extent and counts");
    made = made && d_arg_command_add_flag(c, "--json",
               "everything grown, as JSON");
    made = made && d_arg_command_add_flag(c, "--graph",
               "the graph grown from, as JSON");
    made = made && d_arg_command_add_flag(c, "--preview",
               "a text preview, out.preview_width wide");
    made = made && d_arg_command_add_flag(c, "--list",
               "every setting, its value and its source");
    made = made && d_arg_command_add_flag(c, "--script",
               "the settings the command line and -e bound, as a file to "
               "read back with --file");
    made = made && d_arg_command_add_flag(c, "--command",
               "the command that grows it again");
    made = made && d_arg_command_add_flag(c, "--console",
               "then read console lines from the standard input");
    made = made && gt_cli_internal_value(c, "-a,--as", "FORM",
               "write it as FORM alone: svg (a map), obj (a mesh), pgm "
               "(heights, 16 bits) or csv (a row a cell)");
    made = made && gt_cli_internal_value(c, "--scale", "N",
               "svg: pixels a world unit (8); pgm: pixels a unit (4)");
    made = made && d_arg_command_add_flag(c, "--shade",
               "svg: each cell tinted by its height");
    made = made && d_arg_command_add_flag(c, "--bare",
               "svg: the cells alone, no roads or places");

    // run
    c = d_cli_program_add_command(_program, _parent, "run",
                                  "grow, then run console lines, each "
                                  "echoed and answered",
                                  gt_cli_internal_run, _session, NULL);
    made = made && (c != NULL);
    made = made && gt_cli_internal_operand(c, "TEMPLATE", "the template", 1,
                                           0);
    made = made && gt_cli_internal_operand(c, "LINE",
               "a console line: 'set terrain.sigma=4', 'world', 'help'", 0,
               1);
    made = made && gt_cli_internal_list(c, "-f,--file", "FILE",
               "read settings from FILE");

    // console
    c = d_cli_program_add_command(_program, _parent, "console",
                                  "read console lines from the standard "
                                  "input, each answered as it is read",
                                  gt_cli_internal_console, _session, NULL);
    made = made && (c != NULL);
    made = made && gt_cli_internal_operand(c, "TEMPLATE",
               "the template; without one, settings alone", 0, 0);
    made = made && gt_cli_internal_list(c, "-f,--file", "FILE",
               "read settings from FILE");

    // check
    c = d_cli_program_add_command(_program, _parent, "check",
                                  "check the settings, and grow each "
                                  "template by them: 1 when one fails",
                                  gt_cli_internal_check, _session, NULL);
    made = made && (c != NULL);
    made = made && gt_cli_internal_operand(c, "TEMPLATE", "the templates",
                                           0, 1);
    made = made && gt_cli_internal_list(c, "-f,--file", "FILE",
               "read settings from FILE");

    // get
    c = d_cli_program_add_command(_program, _parent, "get",
                                  "each setting's value in force; -v, why",
                                  gt_cli_internal_get, _session, NULL);
    made = made && (c != NULL);
    made = made && gt_cli_internal_operand(c, "NAME",
               "a setting's full name: terrain.sigma, "
               "terrain.algebra.relief", 1, 1);
    made = made && d_arg_command_add_flag(c, "-x,--explain",
               "where it came from, what it won over, its default, range "
               "and help; as -v");
    made = made && gt_cli_internal_value(c, "-t,--template", "FILE",
               "a template whose instances the names may name");
    made = made && gt_cli_internal_list(c, "-f,--file", "FILE",
               "read settings from FILE");

    // the console's own listings
    {
        static const char* const listings[3][2] =
        {
            { "settings",  "every setting, its value and its source" },
            { "djins",     "the djins: each one's rows and what reads them" },
            { "instances", "the instances a setting may be scoped by" }
        };

        for (int i = 0; i < 3; ++i)
        {
            c = d_cli_program_add_command(_program, _parent, listings[i][0],
                                          listings[i][1],
                                          gt_cli_internal_console_verb,
                                          _session, NULL);
            made = made && (c != NULL);
            made = made && gt_cli_internal_value(c, "-t,--template", "FILE",
                       "a template, grown first");
            made = made && gt_cli_internal_list(c, "-f,--file", "FILE",
                       "read settings from FILE");
        }
    }

    // the djins as JSON
    {
        static const char* const exports[3][2] =
        {
            { "schema",   "every djin, its rows and their meta, as JSON: "
                          "what a settings form is made from" },
            { "values",   "every value in force and its source, as JSON" },
            { "bindings", "every binding any source made, as JSON" }
        };

        for (int i = 0; i < 3; ++i)
        {
            c = d_cli_program_add_command(_program, _parent, exports[i][0],
                                          exports[i][1],
                                          gt_cli_internal_export, _session,
                                          NULL);
            made = made && (c != NULL);
            made = made && gt_cli_internal_value(c, "-t,--template", "FILE",
                       "a template, grown first");
            made = made && gt_cli_internal_value(c, "-o,--out", "FILE",
                       "write to FILE");
            made = made && gt_cli_internal_list(c, "-f,--file", "FILE",
                       "read settings from FILE");
        }
    }

    // gui: every argument after it is the module's
    (void)snprintf(text, sizeof(text), "open the %s workbench: a window over "
                   "the same commands", _session->brand.noun);
    c = d_cli_program_add_command(_program, _parent, "gui", text,
                                  gt_cli_internal_gui, _session, NULL);
    made = made && (c != NULL);

    if (c != NULL)
    {
        d_arg_command_set_fallthrough(c, false);
        (void)d_arg_command_set_help_flag(c, NULL, NULL);
        d_arg_command_set_prefix_command(c, (int)D_ARG_PREFIX_ON);
    }

    return made ? D_CLI_EXIT_OK : D_CLI_EXIT_TROUBLE;
}


//==============================================================================
// 5.  THE PROGRAM
//==============================================================================

/*
gt_cli_internal_is_command
  Whether a word names one of genterp's commands, or the kit's own.
*/
static int
gt_cli_internal_is_command(const char* _word)
{
    static const char* const names[] =
    {
        "grow", "run", "console", "check", "get", "settings", "djins",
        "instances", "schema", "values", "bindings", "gui", "help",
        "completion"
    };

    for (size_t i = 0u; i < sizeof(names) / sizeof(names[0]); ++i)
    {
        if (strcmp(_word, names[i]) == 0)
        {
            return 1;
        }
    }

    return 0;
}

/*
gt_cli_internal_legacy
  The tool before the kit took `genterp TEMPLATE [options]`: where the first
operand names no command, `grow` goes before it, and the old options are
grow's -- --console, --list and --file are as they were; --json PATH is
--json -o PATH; --preview W is --preview and out.preview_width=W; --schema
is the schema command. Returns the new count, the arguments rewritten in
`_out`, which has room for twice `_argc` and a NULL.
*/
static int
gt_cli_internal_legacy(struct gt_cli_session* _session,
                       int                    _argc,
                       const char**           _argv,
                       const char**           _out)
{
    int first = 0;
    int n     = 0;

    for (int i = 1; i < _argc; ++i)
    {
        if (strcmp(_argv[i], "--") == 0)
        {
            break;
        }

        if (_argv[i][0] != '-')
        {
            first = i;

            break;
        }

        // the old options that took a value
        if ( (strcmp(_argv[i], "--file") == 0) ||
             (strcmp(_argv[i], "-f") == 0) )
        {
            ++i;
        }
    }

    // a command, or no operand: as it is
    if ( (first == 0) ||
         (gt_cli_internal_is_command(_argv[first])) )
    {
        for (int i = 0; i < _argc; ++i)
        {
            _out[n++] = _argv[i];
        }

        // `genterp --schema`, alone
        if ( (first == 0) &&
             (_argc == 2) &&
             (strcmp(_argv[1], "--schema") == 0) )
        {
            _out[1] = "schema";
        }

        _out[n] = NULL;

        return n;
    }

    _out[n++] = _argv[0];
    _out[n++] = "grow";

    for (int i = 1; i < _argc; ++i)
    {
        const char* a = _argv[i];

        if ( (strcmp(a, "--json") == 0) &&
             (i + 1 < _argc) &&
             (strncmp(_argv[i + 1], "--", 2u) != 0) &&
             (strstr(_argv[i + 1], ".json") != NULL) )
        {
            _out[n++] = "--json";
            _out[n++] = "-o";
            _out[n++] = _argv[++i];
        }
        else if ( (strcmp(a, "--preview") == 0) &&
                  (i + 1 < _argc) &&
                  (_argv[i + 1][0] >= '0') &&
                  (_argv[i + 1][0] <= '9') )
        {
            char statement[64];

            (void)snprintf(statement, sizeof(statement),
                           "out.preview_width=%s", _argv[++i]);
            _out[n++] = "--preview";

            if (!gt_cli_session_take(_session, statement))
            {
                return -1;
            }
        }
        else if (strcmp(a, "--schema") == 0)
        {
            continue;
        }
        else
        {
            _out[n++] = a;
        }
    }

    _out[n] = NULL;

    return n;
}

int
gt_cli_main(int                        _argc,
            const char* const*         _argv,
            const struct gt_cli_brand* _brand)
{
    struct gt_cli_session session;
    struct dj_arg_parser  parser;
    struct dj_cli_program program;
    char                  message[384];
    const char**          kept     = NULL;
    const char**          argv     = NULL;
    int                   count    = 0;
    int                   result   = D_CLI_EXIT_TROUBLE;

    if (gt_cli_session_init(&session, _brand, message, sizeof(message)) !=
        GT_OK)
    {
        fprintf(stderr, "%s: error: %s\n",
                (_brand && _brand->program) ? _brand->program : "genterp",
                message);
        gt_cli_session_free(&session);

        return D_CLI_EXIT_TROUBLE;
    }

    kept = (const char**)malloc(((size_t)_argc + 1u) * sizeof(char*));
    argv = (const char**)malloc(((size_t)_argc * 2u + 3u) * sizeof(char*));

    if ( (kept != NULL) &&
         (argv != NULL) )
    {
        count = gt_cli_take_settings(&session, _argc, _argv, kept);
        count = (count >= 0)
                    ? gt_cli_internal_legacy(&session, count, kept, argv)
                    : -1;
    }

    if (count < 0)
    {
        fprintf(stderr, "%s: error: out of memory\n", session.brand.program);
    }
    else
    {
        (void)d_arg_parser_init(&parser, session.brand.summary,
                                session.brand.program);
        (void)d_cli_program_init(&program, &parser, session.brand.program,
                                 session.brand.version,
                                 D_CLI_PROGRAM_COMMANDS);

        if (gt_cli_add_commands(&program, NULL, &session) == D_CLI_EXIT_OK)
        {
            result = d_cli_program_run(&program, count, argv);
        }

        d_cli_program_release(&program);
        d_arg_parser_release(&parser);
    }

    free((void*)kept);
    free((void*)argv);
    gt_cli_session_free(&session);

    return result;
}
