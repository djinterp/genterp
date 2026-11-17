/*******************************************************************************
* genterp [c]                                                          console.h
*
*   genterp's console: the text face of every setting and of generation.
* uxoxo's rule holds here: every feature has two faces, a set of commands and
* the UI interactions that stand for them, and a UI acts only by running the
* line its interaction stands for. A host -- the genterp tool, a browser
* studio -- runs lines here; a line this console does not know it reports
* as unknown (GT_CONSOLE_UNKNOWN), so the host can run its own.
*
*     set NAME=VALUE        bind, from the console (option_env's OVERRIDE)
*     unset NAME            remove the console's binding
*     get [-v] NAME         the value in force; -v: where from, over what
*     settings [DJIN]       every row and its value
*     bindings [SOURCE]     every binding, as a script that loads back
*     djins                 the djins
*     instances [TEXT]      the instances settings can name
*     reset [DJIN]          remove every console binding
*     generate              generate the world again
*     world                 what was generated
*     preview               a rough look at it, in text
*     help [COMMAND]
*
*
* path:      /inc/genterp/c/modules/world/day_2026_11_11/console.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.11.10
*                                                            revised: 2026.11.10
*******************************************************************************/

#ifndef GENTERP_C_MODULES_WORLD_DAY_2026_11_11_CONSOLE_H
#define GENTERP_C_MODULES_WORLD_DAY_2026_11_11_CONSOLE_H 1

#include "names.h"  // the day's names, apart from today's

/*
TABLE OF CONTENTS
=================
1.  THE CONSOLE
    -----------
    1.  gt_console_status
    2.  gt_console
    3.  Running lines
*/

// djinterp
#include <djinterp/c/option/option_env_registry.h>  // the djin registry
// genterp
#include "../../../genterp.h"         // framework root
#include "../../../core/strbuf.h"     // gt_strbuf
#include "world.h"     // gt_world
// re_std
#include <re_std/c/cstdint/dstdint.h>  // int32_t


D_EXTERN_C_BEGIN


//==============================================================================
// 1.  THE CONSOLE
//==============================================================================


// 1.1    gt_console_status
//------------------------------------------------------------------------------
// 1.1.1
// gt_console_status
//   enum: how a line went.
enum gt_console_status
{
    GT_CONSOLE_OK      = 0,  // done
    GT_CONSOLE_UNKNOWN = 1,  // not a command of this console's: the host's?
    GT_CONSOLE_FAILED  = 2   // a command of its own, refused: the reply says
                             // why
};

// 1.2    gt_console
//------------------------------------------------------------------------------
// 1.2.1
// gt_console
//   struct: what a console runs against, and what its last line changed.
struct gt_console
{
    struct dj_option_env_registry* registry;
    struct gt_world*               world;
    struct gt_djin_state*          djins;    // its world's, or the state in
                                             // use when it was made
    int32_t                        source;   // what `set` binds from:
                                             // OVERRIDE
    int32_t                        changed;  // -1, or the enum gt_stage the
                                             // last line's changes need
};

// 1.3    Running lines
//------------------------------------------------------------------------------

// a console over a registry and a world
void    gt_console_init(struct gt_console*             _console,
                        struct dj_option_env_registry* _registry,
                        struct gt_world*               _world);

/**
 * @brief Runs one line.
 *
 * @param[in,out] _console  the console; `changed` says what the line needs
 *                          done again: GT_STAGE_GRAPH, _WORLD, _VIEW, or -1.
 * @param[in]     _line     the line.
 * @param[out]    _reply    what it says back, appended.
 * @return enum gt_console_status.
 */
int32_t gt_console_run(struct gt_console* _console,
                       const char*        _line,
                       struct gt_strbuf*  _reply);

// the stage a setting's djin needs done again when it changes, or -1 for a
// name that is no setting
int32_t gt_console_stage_of(struct dj_option_env_registry* _registry,
                            const char*                    _name);
// the same, of a named state (djin.h, gt_djin_state)
int32_t gt_console_stage_of_in(struct gt_djin_state*          _state,
                               struct dj_option_env_registry* _registry,
                               const char*                    _name);

// a text preview of a world: one character a cell, row by row
void    gt_console_preview(const struct gt_world* _world,
                           int32_t                _width,
                           struct gt_strbuf*      _out);


D_EXTERN_C_END


#endif  // GENTERP_C_MODULES_WORLD_DAY_2026_11_11_CONSOLE_H
