/*******************************************************************************
* genterp [tools]                                                      session.h
*
*   What a command of genterp's command line works on, and what its window
* works on too: a registry with genterp's djins and the program's own, a
* world grown from a template, and a console over them. The window is a
* session as `genterp console` is, drawn: every control it shows runs a
* console line through gt_cli_session_line, as a line typed would, so what
* the window can do the command line can, and the window can say, for any
* world it shows, the command that grows it (gt_cli_session_invocation).
*
*   ITS SOURCES. gt_cli_session_bind binds what a run was given, each from
* its own standing: the user's settings file (djinterp's; only statements
* that name a djin of the session's), the files a command named, the
* environment under the brand's prefix (GENTERP_, or HEXCOURSE_ for a host
* named hexcourse), and the command line's settings gt_cli_take_settings
* took. Each goes through genterp's binding (djin.h), so a real's range, a
* spread and an instance a name makes are checked as the console checks
* them.
*
*
* path:      /inc/genterp/tools/cli/session.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.11.22
*******************************************************************************/

#ifndef GENTERP_TOOLS_CLI_SESSION_H
#define GENTERP_TOOLS_CLI_SESSION_H 1

/*
TABLE OF CONTENTS
=================
1.  THE SESSION
    -----------
    1.  gt_cli_session
    2.  Making and returning one
    3.  Its sources
    4.  Its world
    5.  Lines
    6.  What it says of itself
2.  THE PROGRAM'S OWN DJIN
    ----------------------
    1.  gt_cli_out_format
    2.  Reading it
*/

// djinterp
#include <djinterp/c/option/option_env_registry.h>  // the djin registry
// genterp
#include "../../c/console/console.h"  // gt_console
#include "../../c/core/strbuf.h"      // gt_strbuf
#include "../../c/world/world.h"      // gt_world
#include "./cli.h"                    // gt_cli_brand


D_EXTERN_C_BEGIN

//==============================================================================
// 1.  THE SESSION
//==============================================================================


// 1.1    gt_cli_session
//------------------------------------------------------------------------------
// 1.1.1
// gt_cli_session
//   struct: a registry, a world and a console, and what the session knows of
// where they came from.
struct gt_cli_session
{
    struct dj_option_env_registry registry;
    struct gt_world               world;
    struct gt_console             console;
    struct gt_cli_brand           brand;     // every member set
    char                          prefix[64];// the environment's: GENTERP_
    char*                         path;      // the template's file; or null
    int32_t                       loaded;    // 1 once a template is loaded
    int32_t                       grown;     // 1 once a world is grown
    int32_t                       refused;   // statements the sources
                                             // refused
    struct gt_strbuf              report;    // each refusal, a line
    struct gt_strbuf              warnings;  // each the user's file made,
                                             // a line: the file is every
                                             // program's, so a refusal of
                                             // it warns
    char**                        taken;     // the command line's
                                             // settings, as statements
    uint32_t                      taken_count;
    uint32_t                      taken_room;
};

// 1.2    Making and returning one
//------------------------------------------------------------------------------

/**
 * @brief Makes a session: its registry named for the brand, genterp's
 *        djins and the program's own (`out`) registered in it, a world
 *        attached, and a console over them.
 *
 * @param[out] _session   the session.
 * @param[in]  _brand     its words; null for genterp's own.
 * @param[out] _message   why it failed; may be null.
 * @param[in]  _capacity  its room.
 * @return GT_OK, or the status of what failed.
 */
int32_t gt_cli_session_init(struct gt_cli_session*     _session,
                            const struct gt_cli_brand* _brand,
                            char*                      _message,
                            size_t                     _capacity);

// returns everything a session holds
void    gt_cli_session_free(struct gt_cli_session* _session);

// 1.3    Its sources
//------------------------------------------------------------------------------

/**
 * @brief Binds a run's sources: the user's settings file, `_files` in
 *        order, the environment, and the settings gt_cli_take_settings
 *        took off the command line.
 *
 * @note Each refusal is a line of the session's `report`, "SOURCE: why";
 *       the user's file's are lines of its `warnings`, and are not
 *       counted, as the kit says the file's own.
 *
 * @param[in,out] _session  the session; a template loaded first lets a
 *                          setting name an instance of its world.
 * @param[in]     _files    files of statements; may be null.
 * @param[in]     _count    how many.
 * @return how many statements were refused, a file that could not be read
 *         counting one.
 */
int32_t gt_cli_session_bind(struct gt_cli_session* _session,
                            const char* const*     _files,
                            uint32_t               _count);

// keeps one statement, NAME=VALUE, as though the command line had given it:
// bound by gt_cli_session_bind from COMMAND_LINE. 0 when there was no memory
// to keep it in.
int     gt_cli_session_take(struct gt_cli_session* _session,
                            const char*            _statement);

// 1.4    Its world
//------------------------------------------------------------------------------

/**
 * @brief Reads a template's file and loads it into the session's world.
 *
 * @param[in,out] _session   the session.
 * @param[in]     _path      the file; "-" for standard input.
 * @param[out]    _message   why it failed; may be null.
 * @param[in]     _capacity  its room.
 * @return GT_OK; GT_ERR_ARGUMENT when the file could not be read, the
 *         message saying why; the world's status when the template was
 *         refused.
 */
int32_t gt_cli_session_load(struct gt_cli_session* _session,
                            const char*            _path,
                            char*                  _message,
                            size_t                 _capacity);

// builds the graph again and grows the world from it; GT_OK, or the
// world's status, `world.error` saying why
int32_t gt_cli_session_grow(struct gt_cli_session* _session);

// 1.5    Lines
//------------------------------------------------------------------------------

/**
 * @brief Runs one console line, and grows the world again from the stage
 *        its changes need, as `out.regrow` says.
 *
 * @param[in,out] _session  the session.
 * @param[in]     _line     the line.
 * @param[out]    _reply    what it says back, appended; with `out.hash`, a
 *                          world grown again ends "world HASH".
 * @return enum gt_console_status; GT_CONSOLE_FAILED too when the world
 *         could not be grown again, the reply saying why.
 */
int32_t gt_cli_session_line(struct gt_cli_session* _session,
                            const char*            _line,
                            struct gt_strbuf*      _reply);

// 1.6    What it says of itself
//------------------------------------------------------------------------------

/**
 * @brief The command that grows the session's world as it is: the
 *        program's name, `grow`, the template, and every setting the
 *        command line or the console bound, as --NAME=VALUE, quoted for a
 *        POSIX shell where it needs to be.
 *
 * @param[in]  _session  the session.
 * @param[out] _out      the command, appended.
 */
void gt_cli_session_invocation(const struct gt_cli_session* _session,
                               struct gt_strbuf*            _out);

// the settings the command line and the console bound, as a script that
// loads them back: what a --file reads
void gt_cli_session_script(const struct gt_cli_session* _session,
                           struct gt_strbuf*            _out);


//==============================================================================
// 2.  THE PROGRAM'S OWN DJIN
//==============================================================================


// 2.1    gt_cli_out_format
//------------------------------------------------------------------------------
// 2.1.1
// gt_cli_out_format
//   enum: what `grow` writes when no option says: `out.format`.
enum gt_cli_out_format
{
    GT_CLI_OUT_SUMMARY = 0,
    GT_CLI_OUT_JSON    = 1,
    GT_CLI_OUT_GRAPH   = 2,
    GT_CLI_OUT_PREVIEW = 3,
    GT_CLI_OUT_NONE    = 4
};

// 2.2    Reading it
//------------------------------------------------------------------------------

// `out`'s rows, in force: format, preview_width, echo, regrow, hash
int32_t gt_cli_out_format_of(const struct gt_cli_session* _session);
int32_t gt_cli_out_preview_width(const struct gt_cli_session* _session);
int32_t gt_cli_out_echo(const struct gt_cli_session* _session);
int32_t gt_cli_out_regrow(const struct gt_cli_session* _session);
int32_t gt_cli_out_hash(const struct gt_cli_session* _session);


D_EXTERN_C_END


#endif  // GENTERP_TOOLS_CLI_SESSION_H
