/*******************************************************************************
* genterp [tests]                                                      harness.c
*
*   The suites as a wasm32 module: the kit's suite whole, the core's suite
* whole, and the pinned worlds one at a time, for a host (run.mjs) to call.
* It is how the same values are held where there is no C library but
* djinterp's wasm module's small one and reals lie in a module's memory.
*   The kit's suite is the kit's own file, compiled in here with its `main`
* given another name. The core's is its own file too, built beside this one
* with its `main` named gt_internal_core_main. This file supplies the one
* thing those files ask of a C library and the wasm32 build has none of:
* nan. And djinterp's intervals, as a limit is held in them.
*
*
* path:      /tests/genterp/wasm/harness.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.11.16
*******************************************************************************/

// std
#include <stddef.h>  // size_t

// what the suites ask of a C library
#include "./host.h"  // nan

// the kit's suite, whole
#define main gt_internal_kit_main
#include "../c/kit/kit_tests.c"
#undef main

// genterp
#include "../../../inc/genterp/c/console/console.h"        // gt_console
#include "../../../inc/genterp/c/core/strbuf.h"            // gt_strbuf
#include "../../../inc/genterp/c/djin/djin.h"              // gt_djin_*
#include "../../../inc/genterp/c/modules/world/records.h"  // the hash
#include "../../../inc/genterp/c/modules/world/stem.h"     // gt_world_stem
#include "../../../inc/genterp/c/session.h"                // the core
#include "../../../inc/genterp/c/world/world.h"            // gt_world


//==============================================================================
// 1.  WHAT THE HOST SUPPLIES, AND WHAT STANDS IN FOR A C LIBRARY
//==============================================================================

// djinterp's small C library has printf, to the host's d_host_write, and
// no nan
double
nan(const char* _tag)
{
    (void)_tag;

    return __builtin_nan("");
}


//==============================================================================
// 2.  THE KIT'S SUITE, AND THE CORE'S
//==============================================================================

// gt_test_kit
//   runs the kit's suite; 0 when nothing failed. Its last line, sent to the
// host, is `passed: N   failed: 0`.
GT_EXPORT(gt_test_kit)
int32_t
gt_test_kit(void)
{
    return (int32_t)gt_internal_kit_main();
}

// gt_test_core
//   runs the core's suite; 0 when nothing failed.
int gt_internal_core_main(void);

GT_EXPORT(gt_test_core)
int32_t
gt_test_core(void)
{
    return (int32_t)gt_internal_core_main();
}


//==============================================================================
// 3.  THE PINNED WORLDS
//==============================================================================

static struct dj_option_env_registry g_registry;
static struct gt_world               g_world;
static struct dj_hash                g_wide;
static const char*                   g_template      = NULL;
static uint32_t                      g_template_size = 0u;

// gt_test_load
//   registers the djins and loads a template; GT_OK, or what failed.
GT_EXPORT(gt_test_load)
int32_t
gt_test_load(const char* _text,
             uint32_t    _size)
{
    char    message[256];
    int32_t status = GT_OK;

    (void)d_option_env_registry_init(&g_registry, "genterp");
    status = gt_register(&g_registry, message, sizeof(message));

    if (status != GT_OK)
    {
        return status;
    }

    gt_world_init(&g_world);
    gt_world_attach(&g_world);
    g_template      = _text;
    g_template_size = _size;

    return gt_world_load(&g_world, _text, (size_t)_size);
}

// gt_test_pin
//   from the defaults, runs console lines (one a line of _lines), builds the
// graph again and generates; the world's hash, or 0 when any step failed.
GT_EXPORT(gt_test_pin)
uint32_t
gt_test_pin(const char* _lines)
{
    struct gt_console console;
    struct gt_strbuf  reply;
    char              line[256];
    size_t            at     = 0u;
    bool              failed = false;

    for (uint32_t d = 0u; d < gt_djin_count(); ++d)
    {
        gt_djin_clear(gt_djin_at(d));
    }

    gt_console_init(&console, &g_registry, &g_world);
    gt_strbuf_init(&reply);

    while (_lines[at] != '\0')
    {
        size_t length = 0u;

        while ( (_lines[at + length] != '\0') &&
                (_lines[at + length] != '\n') )
        {
            ++length;
        }

        if ( (length > 0u) &&
             (length < sizeof(line)) )
        {
            memcpy(line, _lines + at, length);
            line[length] = '\0';

            if (gt_console_run(&console, line, &reply) != GT_CONSOLE_OK)
            {
                failed = true;
            }
        }

        at += length;

        if (_lines[at] == '\n')
        {
            ++at;
        }
    }

    gt_strbuf_free(&reply);

    if ( failed                                 ||
         (gt_world_rebuild(&g_world) != GT_OK)  ||
         (gt_world_generate(&g_world) != GT_OK) ||
         gt_world_refusal(&g_world, NULL, NULL, NULL) )
    {
        return 0u;
    }

    d_hash_start(&g_wide);
    gt_world_hash_records(&g_world, &g_wide);

    return g_world.hash;
}

// gt_test_pin_stem
//   the same world grown through the core, as the stem `world` in a
// session of its own, on the day _day names ("" for the stem's default):
// the instance's hash, or 0 when any step failed. Its 64-bit hash is left
// for gt_test_wide_high and gt_test_wide_low.
GT_EXPORT(gt_test_pin_stem)
uint32_t
gt_test_pin_stem(const char* _lines,
                 const char* _day)
{
    struct gt_session*  session = gt_session_new();
    struct gt_context*  context = NULL;
    struct gt_instance* world   = NULL;
    uint32_t            hash32  = 0u;
    uint64_t            hash64  = 0u;

    if (session == NULL)
    {
        return 0u;
    }

    context = gt_context_new(session, 1u);
    world   = ( (context != NULL) &&
                (gt_session_register(session, gt_world_stem()) == GT_OK) )
                  ? gt_context_add(context, "world", "world", 1u, NULL)
                  : NULL;

    if ( (world == NULL)                                                  ||
         (gt_instance_give_text(world, "template", g_template,
                                g_template_size) != GT_OK)               ||
         (gt_instance_give_text(world, "settings", _lines,
                                strlen(_lines)) != GT_OK)                ||
         ( (_day[0] != '\0') &&
           (gt_instance_set_choice(world, "day", _day) != GT_OK) )       ||
         (gt_context_grow(context) != GT_OK)                              ||
         (gt_instance_hash(world, &hash32, &hash64) != GT_OK) )
    {
        hash32 = 0u;
    }

    d_hash_start(&g_wide);
    g_wide.h64 = hash64;
    gt_session_free(session);

    return hash32;
}

// gt_test_wide_high, gt_test_wide_low
//   the last pinned world's hash in 64 bits, a half each.
GT_EXPORT(gt_test_wide_high)
uint32_t
gt_test_wide_high(void)
{
    return (uint32_t)(d_hash_value64(&g_wide) >> 32);
}

GT_EXPORT(gt_test_wide_low)
uint32_t
gt_test_wide_low(void)
{
    return (uint32_t)(d_hash_value64(&g_wide) & 0xffffffffu);
}


//==============================================================================
// 4.  DJINTERP'S INTERVALS, AS A LIMIT IS HELD IN ONE
//==============================================================================
//   A limit is held as djinterp's math interval (ruling 49 A): a value is
// held by the interval's clamp, a list's item kept by its contains. Each
// answer below is the one the same call gives natively. Writing an interval
// as text is djinterp's math's, over its C library; genterp writes none.

// gt_test_interval
//   djinterp's intervals as genterp holds a limit in them; how many answers
// differ from the native ones (0 when none does).
GT_EXPORT(gt_test_interval)
uint32_t
gt_test_interval(void)
{
    struct dj_interval_dbl  real   = d_interval_make_dbl(2.0, 8.0,
                                                         D_INTERVAL_CLOSED,
                                                         0.0);
    struct dj_interval_imax whole  = d_interval_imax_make(1, 4,
                                                          D_INTERVAL_CLOSED,
                                                          0);
    uint32_t                failed = 0u;

    failed += (d_interval_clamp_dbl(real, 12.0) != 8.0) ? 1u : 0u;
    failed += (d_interval_clamp_dbl(real, 1.5) != 2.0) ? 1u : 0u;
    failed += (d_interval_clamp_dbl(real, 3.25) != 3.25) ? 1u : 0u;
    failed += (!d_interval_contains_dbl(real, 8.0)) ? 1u : 0u;
    failed += (d_interval_contains_dbl(real, 8.000000000000002)) ? 1u : 0u;
    failed += (d_interval_imax_clamp(whole, 9) != 4) ? 1u : 0u;
    failed += (d_interval_imax_clamp(whole, -3) != 1) ? 1u : 0u;
    failed += (!d_interval_imax_contains(whole, 1)) ? 1u : 0u;
    failed += (d_interval_imax_contains(whole, 5)) ? 1u : 0u;

    return failed;
}
