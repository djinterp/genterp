/*******************************************************************************
* genterp [config][tools]                                              cfg_cli.h
*
*   The knobs of genterp's command line (tools/cli): each the default of one
* row of its djin, `out` -- what a command writes when no option says, and
* how the console answers -- which a run sets again from the user's file,
* the environment (GENTERP_OUT_PREVIEW_WIDTH=100) or the command line
* (--out.preview_width=100). The library reads none of them.
*
*
* path:      /inc/genterp/config/tools/cfg_cli.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.11.22
*******************************************************************************/

#ifndef GENTERP_CONFIG_TOOLS_CFG_CLI_H
#define GENTERP_CONFIG_TOOLS_CFG_CLI_H 1

/*
TABLE OF CONTENTS
=================
1.  OUTPUT
    ------
    1.  GT_CFG_OUT_FORMAT
    2.  GT_CFG_OUT_PREVIEW_WIDTH
    3.  GT_CFG_OUT_ECHO
    4.  GT_CFG_OUT_REGROW
    5.  GT_CFG_OUT_HASH
*/


//==============================================================================
// 1.  OUTPUT
//==============================================================================

// 1.1    GT_CFG_OUT_FORMAT
//------------------------------------------------------------------------------
// 1.1.1
// GT_CFG_OUT_FORMAT
//   brief: what `grow` writes when no option says: 0 a summary, 1 the world
// as JSON, 2 its graph as JSON, 3 a text preview, 4 nothing.
#ifndef GT_CFG_OUT_FORMAT
    #define GT_CFG_OUT_FORMAT 0
#endif

// 1.2    GT_CFG_OUT_PREVIEW_WIDTH
//------------------------------------------------------------------------------
// 1.2.1
// GT_CFG_OUT_PREVIEW_WIDTH
//   brief: a text preview's width, in characters.
#ifndef GT_CFG_OUT_PREVIEW_WIDTH
    #define GT_CFG_OUT_PREVIEW_WIDTH 72
#endif

// 1.3    GT_CFG_OUT_ECHO
//------------------------------------------------------------------------------
// 1.3.1
// GT_CFG_OUT_ECHO
//   brief: 1 when the console writes each line it reads, "> LINE", before
// what the line says back.
#ifndef GT_CFG_OUT_ECHO
    #define GT_CFG_OUT_ECHO 1
#endif

// 1.4    GT_CFG_OUT_REGROW
//------------------------------------------------------------------------------
// 1.4.1
// GT_CFG_OUT_REGROW
//   brief: 1 when a console line that changes a setting grows the world
// again, from the stage it needs.
#ifndef GT_CFG_OUT_REGROW
    #define GT_CFG_OUT_REGROW 1
#endif

// 1.5    GT_CFG_OUT_HASH
//------------------------------------------------------------------------------
// 1.5.1
// GT_CFG_OUT_HASH
//   brief: 1 when a world grown again says its hash: "world 1a2b3c4d".
#ifndef GT_CFG_OUT_HASH
    #define GT_CFG_OUT_HASH 1
#endif


#endif  // GENTERP_CONFIG_TOOLS_CFG_CLI_H
