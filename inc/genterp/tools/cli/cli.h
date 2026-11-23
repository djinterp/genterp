/*******************************************************************************
* genterp [tools]                                                          cli.h
*
*   genterp's command line: a program on djinterp's CLI kit (djinterp's
* tools/cli), whose commands grow worlds from templates and run genterp's
* console. genterp's library knows nothing of it; it knows the library.
*
*     genterp grow course.uxo --terrain.relief=2 --json=world.json
*     genterp run course.uxo "set feature.hills=4" "get -v feature.hills"
*     genterp get -v terrain.sigma
*     GENTERP_WORLD_SEED=7 genterp grow course.uxo --preview
*     genterp gui course.uxo
*
*   SETTINGS. Every setting of genterp's djins is a runtime option, from the
* three sources the kit reads its own from, each from its own standing so
* the order they arrive in cannot change the outcome: the user's settings
* file (djinterp's, d_cli_settings_file), the environment (the program's
* name upper-cased, then the djin and the row: GENTERP_TERRAIN_SIGMA), and
* the command line (--terrain.sigma=4, --set terrain.sigma=4, --no-X, --X).
* Each is bound through genterp's own layer (djin.h), so a real's range, a
* spread and an instance a name makes are checked as the console checks
* them; a command's --file=FILE adds a file of statements of its own.
*
*   A BRAND. Every word the program says of itself -- its name, its version,
* what it is for, the window's title, the environment's prefix, the
* window's module -- comes from a struct gt_cli_brand, so a host can carry
* the program, or add its commands to a program of its own, under its own
* name and none of genterp's (gt_cli_add_commands).
*
*   COMPATIBILITY. A first operand that names a file, and no command, is
* `grow FILE`: `genterp course.uxo --console`, as the tool before the kit
* took it, runs unchanged.
*
*
* path:      /inc/genterp/tools/cli/cli.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.11.22
*******************************************************************************/

#ifndef GENTERP_TOOLS_CLI_H
#define GENTERP_TOOLS_CLI_H 1

/*
TABLE OF CONTENTS
=================
1.  THE BRAND
    ---------
    1.  gt_cli_brand
    2.  gt_cli_brand_default
2.  THE PROGRAM
    -----------
    1.  gt_cli_main
    2.  gt_cli_add_commands
    3.  gt_cli_ready
    4.  gt_cli_take_settings
*/

// djinterp
#include <djinterp/tools/cli/c/cli_program.h>  // dj_cli_program
// genterp
#include "../../c/genterp.h"  // framework root


struct gt_cli_session;

D_EXTERN_C_BEGIN

//==============================================================================
// 1.  THE BRAND
//==============================================================================


// 1.1    gt_cli_brand
//------------------------------------------------------------------------------
// 1.1.1
// gt_cli_brand
//   struct: every word the program says of itself. A member left null takes
// the default's (gt_cli_brand_default).
struct gt_cli_brand
{
    const char* program;  // its name, and its module's: PROGRAM-gui
    const char* version;  // what --version says
    const char* summary;  // one line: what it is for
    const char* title;    // the window's title
    const char* noun;     // what it grows, as help says it: "world"
};

// 1.2    gt_cli_brand_default
//------------------------------------------------------------------------------
// 1.2.1
// gt_cli_brand_default
//   query: genterp's own: "genterp", its version, "worlds from templates".
const struct gt_cli_brand* gt_cli_brand_default(void);


//==============================================================================
// 2.  THE PROGRAM
//==============================================================================


// 2.1    gt_cli_main
//------------------------------------------------------------------------------
// 2.1.1
// gt_cli_main
/**
 * @brief The whole of a program's main: genterp's settings taken off the
 *        command line, the program made on the kit with genterp's
 *        commands, run, and released.
 *
 * @param[in] _argc   the argument count.
 * @param[in] _argv   the arguments.
 * @param[in] _brand  its words; null for genterp's own.
 * @return the exit status: 0 done and yes, 1 done and no, 2 trouble.
 */
int gt_cli_main(int                        _argc,
                const char* const*         _argv,
                const struct gt_cli_brand* _brand);

// 2.2    gt_cli_add_commands
//------------------------------------------------------------------------------
// 2.2.1
// gt_cli_add_commands
/**
 * @brief genterp's commands, added to a program of the kit's that a host
 *        made: grow, run, console, check, get, settings, bindings, djins,
 *        schema, values and gui.
 *
 * @note The host makes the session (session.h) and takes its settings off
 *       the command line (gt_cli_take_settings) before its program runs;
 *       the session outlives the run.
 *
 * @param[in,out] _program  the program, made with D_CLI_PROGRAM_COMMANDS.
 * @param[in]     _parent   the command to add them under; null for the root.
 * @param[in,out] _session  what the commands work on.
 * @return 0 when every command was made; 2 where one was not.
 */
int gt_cli_add_commands(struct dj_cli_program* _program,
                        struct dj_arg_command* _parent,
                        struct gt_cli_session* _session);

/**
 * @brief Readies a command's session: the template loaded, where one is
 *        named; the run's sources bound -- the files the command's
 *        `--file` named among them -- each refusal said; and the world
 *        grown, when `_grow` is 1 and a template is loaded.
 *
 * @param[in]     _program   the program, which says what went wrong.
 * @param[in]     _command   the command, whose `--file` is read.
 * @param[in,out] _session   the session.
 * @param[in]     _template  the template's file, or null for none.
 * @param[in]     _grow      1 to grow the world.
 * @return 0; 1 when the template was refused or would not grow; 2 when a
 *         source refused a setting or a file could not be read.
 */
int gt_cli_ready(const struct dj_cli_program* _program,
                 const struct dj_arg_command* _command,
                 struct gt_cli_session*       _session,
                 const char*                  _template,
                 int                          _grow);

/**
 * @brief Takes the session's settings off a command line -- --NAME=VALUE,
 *        --NAME, --no-NAME and --set NAME=VALUE, where NAME's first part
 *        names a djin of the session's -- to be bound when a command runs
 *        (gt_cli_session_bind), and keeps every other argument in order.
 *        Never past `--`.
 *
 * @param[in,out] _session  the session, which keeps what is taken.
 * @param[in]     _argc     the argument count.
 * @param[in]     _argv     the arguments, `_argv[0]` the program's path.
 * @param[out]    _kept     receives what is kept, and a NULL; room for
 *                          `_argc + 1`.
 * @return how many were kept; -1 when there was no memory to keep a
 *         setting in.
 */
int gt_cli_take_settings(struct gt_cli_session* _session,
                         int                    _argc,
                         const char* const*     _argv,
                         const char**           _kept);


D_EXTERN_C_END


#endif  // GENTERP_TOOLS_CLI_H
