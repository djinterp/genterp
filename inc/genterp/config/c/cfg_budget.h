/*******************************************************************************
* genterp [config]                                                  cfg_budget.h
*
*   The defaults of a session's budget rows (PL13 C): the three every
* project shares (`budget.steps`, `budget.bytes`, `budget.output`) and
* genterp's own (`budget.cells`). Each row is bound at run time like any
* other, per session; these are what a session begins with. 0 is no bound.
*   The defaults differ by platform where what is safe differs: in wasm32 a
* world that asks too much traps ("memory access out of bounds", measured
* by hexcourse at 2,766 MB), so there `budget.bytes` begins at 2 GiB, and
* natively at no bound.
*
*   targets:  session.h -> the session's budget rows
*   requires: nothing
*
*
* path:      /inc/genterp/config/c/cfg_budget.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.11.17
*******************************************************************************/

#ifndef GENTERP_CONFIG_C_CFG_BUDGET_H
#define GENTERP_CONFIG_C_CFG_BUDGET_H 1

/*
TABLE OF CONTENTS
=================
1.  THE SHARED BUDGETS
    ------------------
    1.  GT_CFG_BUDGET_STEPS
    2.  GT_CFG_BUDGET_BYTES
    3.  GT_CFG_BUDGET_OUTPUT
2.  GENTERP'S OWN
    -------------
    1.  GT_CFG_BUDGET_CELLS
*/


//==============================================================================
// 1.  THE SHARED BUDGETS
//==============================================================================
//   The rows gameterp and simterp have too, by the same names: a host sets
// one set of limits for everything it loads.

// 1.1
// GT_CFG_BUDGET_STEPS
//   brief: the work one call to gt_context_grow may take, in each stem's
// own steps.
#ifndef GT_CFG_BUDGET_STEPS
    #define GT_CFG_BUDGET_STEPS 0
#endif

// 1.2
// GT_CFG_BUDGET_BYTES
//   brief: the memory a session may hold, checked before each allocation
// the session makes. 2 GiB in wasm32, below what traps; none natively.
#ifndef GT_CFG_BUDGET_BYTES
    #if defined(__wasm32__) || defined(__wasm__)
        #define GT_CFG_BUDGET_BYTES 2147483648
    #else
        #define GT_CFG_BUDGET_BYTES 0
    #endif
#endif

// 1.3
// GT_CFG_BUDGET_OUTPUT
//   brief: the bytes a session's instances may make.
#ifndef GT_CFG_BUDGET_OUTPUT
    #define GT_CFG_BUDGET_OUTPUT 0
#endif

#if (GT_CFG_BUDGET_STEPS < 0) || (GT_CFG_BUDGET_BYTES < 0) || \
    (GT_CFG_BUDGET_OUTPUT < 0)
    #error "a budget's default is 0 for no bound, or a count above 0"
#endif


//==============================================================================
// 2.  GENTERP'S OWN
//==============================================================================

// 2.1
// GT_CFG_BUDGET_CELLS
//   brief: the cells one call to gt_context_grow may make, summed over its
// instances: a world's land cells and its cosmos's facets. A stem that
// makes cells counts them (gt_grow_cells), and refuses before it makes
// more than the budget leaves.
#ifndef GT_CFG_BUDGET_CELLS
    #define GT_CFG_BUDGET_CELLS 0
#endif

#if (GT_CFG_BUDGET_CELLS < 0)
    #error "GT_CFG_BUDGET_CELLS is 0 for no bound, or a count above 0"
#endif


#endif  // GENTERP_CONFIG_C_CFG_BUDGET_H
