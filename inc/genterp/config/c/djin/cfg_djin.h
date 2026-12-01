/*******************************************************************************
* genterp [config]                                                    cfg_djin.h
*
*   The room genterp's djins have: compile-time only, since a frame's storage
* is static (option_env allocates nothing).
*
*   targets:  djin/djin.h -> GT_DJIN_STORAGE, gt_djin_register
*   requires: cfg_genterp.h
*
*
* path:      /inc/genterp/config/c/djin/cfg_djin.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.11.10
*                                                            revised: 2026.11.10
*******************************************************************************/

#ifndef GENTERP_CONFIG_C_DJIN_CFG_DJIN_H
#define GENTERP_CONFIG_C_DJIN_CFG_DJIN_H 1

/*
TABLE OF CONTENTS
=================
1.  ROOM
    ----
    1.  GT_CFG_DJIN_BINDINGS
    2.  GT_CFG_DJIN_TEXT
    3.  GT_CFG_DJIN_MAX
*/

// genterp
#include "../../cfg_genterp.h"  // root


//==============================================================================
// 1.  ROOM
//==============================================================================

// 1.1.1
// GT_CFG_DJIN_BINDINGS
//   brief: the bindings one djin's frame holds -- one per source, per scope,
// per variable bound. Per-instance customization is bindings, so this is
// how many hexes a world can customize per djin. 32 bytes each.
#ifndef GT_CFG_DJIN_BINDINGS
    #define GT_CFG_DJIN_BINDINGS 2048
#endif

#if (GT_CFG_DJIN_BINDINGS < 64) || (GT_CFG_DJIN_BINDINGS > 1048576)
    #error "GT_CFG_DJIN_BINDINGS must be between 64 and 1048576"
#endif

// 1.1.2
// GT_CFG_DJIN_TEXT
//   brief: the bytes of text a djin's frame keeps for TEXT values bound from
// text (colors, pins, lists). Compacted when full.
#ifndef GT_CFG_DJIN_TEXT
    #define GT_CFG_DJIN_TEXT 32768
#endif

#if (GT_CFG_DJIN_TEXT < 1024)
    #error "GT_CFG_DJIN_TEXT must be at least 1024"
#endif

// 1.1.3
// GT_CFG_DJIN_MAX
//   brief: how many djins genterp keeps track of -- its own and the views'.
// A registry's own limit, djinterp's D_CFG_OPTION_ENV_REGISTRY_DJINS, must
// be at least this.
#ifndef GT_CFG_DJIN_MAX
    #define GT_CFG_DJIN_MAX 32
#endif

#if (GT_CFG_DJIN_MAX < 1) || (GT_CFG_DJIN_MAX > 256)
    #error "GT_CFG_DJIN_MAX must be between 1 and 256"
#endif


#endif  // GENTERP_CONFIG_C_DJIN_CFG_DJIN_H
