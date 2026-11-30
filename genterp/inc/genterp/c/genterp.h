/*******************************************************************************
* genterp [c]                                                          genterp.h
*
*   genterp's framework root: generating worlds from a graph and parameters.
*   genterp is djinterp's sister project, and djinterp powers it: every
* parameter of every stage of generation is a row of a djin -- an option_env
* frame in a djin registry -- whose default is a GT_CFG_* knob, so a build
* sets the defaults and a file, the environment, the command line or a
* console overrides them, each binding saying where it came from. A stage
* reads its parameters through the djin machinery (djin/djin.h), per
* instance where a parameter can vary over the world: one region's relief,
* one site's position, one cell's height.
*
*   THE PIPELINE. A template (template/template.h, uxoxo's text form) is read
* into a graph (graph/graph.h): vertices, edges, and which vertex holds which.
* The graph's mapping is a djin too: which element types are areas, sites,
* tiles and gates, and which attributes carry the weights a world is shaped
* by. world/world.h runs the stages over it -- layout, terrain, water,
* biome, road, decor, route -- each optional, each a djin of its own, and
* hands back plain arrays any renderer can draw. genterp draws nothing.
*
*   DETERMINISM. A world is a function of the template, the settings in force
* and nothing else: genterp computes its transcendental functions itself
* (core/gt_math.h), seeds every random stream from the settings, and never
* lets a sort or a hash table's order reach the result.
*
*
* path:      /inc/genterp/c/genterp.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.11.10
*                                                            revised: 2026.11.10
*******************************************************************************/

#ifndef GENTERP_C_GENTERP_H
#define GENTERP_C_GENTERP_H 1

/*
TABLE OF CONTENTS
=================
1.  ROOT
    ----
    1.  Version
         1.  GT_VERSION_MAJOR
         2.  GT_VERSION_MINOR
         3.  GT_VERSION_TEXT
    2.  Status
         1.  gt_status
    3.  Exporting
         1.  GT_EXPORT
*/

// std
#include <stddef.h>  // size_t, NULL
// djinterp
#include <djinterp/c/djinterp.h>  // framework root
// genterp
#include "../config/cfg_genterp.h"  // GT_CFG_* root knobs


//==============================================================================
// 1.  ROOT
//==============================================================================


// 1.1    Version
//------------------------------------------------------------------------------
// 1.1.1
// GT_VERSION_MAJOR
//   constant: genterp's major version.
#define GT_VERSION_MAJOR 0

// 1.1.2
// GT_VERSION_MINOR
//   constant: genterp's minor version.
#define GT_VERSION_MINOR 1

// 1.1.3
// GT_VERSION_TEXT
//   constant: the version as text.
#define GT_VERSION_TEXT "0.1"

// 1.2    Status
//------------------------------------------------------------------------------
// 1.2.1
// gt_status
//   enum: what a genterp operation that can fail reports. Settings report in
// djinterp's own vocabulary (dj_option_result); everything else in this one.
enum gt_status
{
    GT_OK            = 0,  // done
    GT_ERR_ARGUMENT  = 1,  // a null pointer, a value out of range
    GT_ERR_MEMORY    = 2,  // an allocation failed
    GT_ERR_PARSE     = 3,  // a template that does not read
    GT_ERR_GRAPH     = 4,  // a graph that cannot be built: a name twice, an
                           // edge to nothing
    GT_ERR_CAPACITY  = 5,  // more than a knob allows
    GT_ERR_SETTING   = 6,  // a setting refused (see the djin's result)
    GT_ERR_EMPTY     = 7,  // nothing to generate from
    // the core's (session.h): each is a key, with its fields in a gt_report
    GT_ERR_BUDGET    = 8,  // a budget ran out: what is the budget's row
    GT_ERR_NAME      = 9,  // a name that is empty, misformed or taken
    GT_ERR_UNKNOWN   = 10, // no stem, instance, row, need or gift so named
    GT_ERR_ROW       = 11, // a row refused a value: detail is its
                           // dj_row_status
    GT_ERR_NEED      = 12, // a need its stem must have, unmet; or met by a
                           // thing of another shape or record
    GT_ERR_CYCLE     = 13, // instances that need each other in a ring
    GT_ERR_SCHEMA    = 14, // a stem whose rows or gifts do not check:
                           // detail says how
    GT_ERR_ARTIFACT  = 15, // what a stem made does not check: detail is its
                           // dj_tables_status, with table, row and field
    GT_ERR_STEM      = 16, // a stem refused to grow: detail is its own
    GT_ERR_STATE     = 17  // asked of an instance that is not grown
};

// 1.3    Exporting
//------------------------------------------------------------------------------
// 1.3.1
// GT_EXPORT
//   macro: marks a function a wasm32 build exports under its own name; empty
// elsewhere.
#if defined(__wasm__)
    #define GT_EXPORT(name) __attribute__((export_name(#name)))
#else
    #define GT_EXPORT(name)
#endif


#endif  // GENTERP_C_GENTERP_H
