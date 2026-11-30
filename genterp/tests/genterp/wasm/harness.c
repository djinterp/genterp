/*******************************************************************************
* genterp [tests]                                                      harness.c
*
*   The suites as a wasm32 module: the kit's suite whole, the core's suite
* whole, and the pinned worlds one at a time, for a host (run.mjs) to call.
* It is how the same values are held where there is no C library but
* genterp's own and reals lie in a module's memory.
*   The kit's suite is the kit's own file, compiled in here with its `main`
* given another name. The core's is its own file too, built beside this one
* with its `main` named gt_internal_core_main. This file supplies the two
* things those files ask of a C library and the wasm32 build has none of:
* printf, which goes to the host, and nan. And djinterp's intervals, which
* hold a limit, written as text through the C library's sprintf and sscanf.
*
*
* path:      /tests/genterp/wasm/harness.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.11.16
*******************************************************************************/

// std
#include <stdarg.h>  // va_list
#include <stddef.h>  // size_t
#include <stdio.h>   // vsnprintf, sprintf, sscanf
#include <string.h>  // strcmp

// what the suites ask of a C library
#include "./host.h"  // printf, nan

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

// genterp's own library (GT_WASM_LIBC=genterp) has no printf, so the
// harness gives one, over the host's gt_host_write; djinterp's kit has its
// own, over d_host_write
#if !defined(GT_WASM_LIBC_DJINTERP)

// text for the host to show
__attribute__((import_module("env"), import_name("gt_host_write")))
void gt_host_write(const char* _text,
                   int         _length);

int
printf(const char* _format, ...)
{
    char    text[512];
    va_list arguments;
    int     length = 0;

    va_start(arguments, _format);
    length = vsnprintf(text, sizeof(text), _format, arguments);
    va_end(arguments);

    if (length >= (int)sizeof(text))
    {
        length = (int)sizeof(text) - 1;
    }

    if (length > 0)
    {
        gt_host_write(text, length);
    }

    return length;
}

#endif  // !GT_WASM_LIBC_DJINTERP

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
// 4.  DJINTERP'S INTERVALS, AND WHAT THEIR TEXT ASKS OF A C LIBRARY
//==============================================================================
//   A limit is held as djinterp's math interval (ruling 49 A). Its header
// writes a real in the fewest digits that read back as it, with sprintf and
// sscanf, which genterp's wasm C library gives for it. Each answer below is
// glibc's for the same call.

// gt_test_interval
//   djinterp's intervals written as text, and sscanf and sprintf on their
// own; how many answers differ from glibc's (0 when none does).
GT_EXPORT(gt_test_interval)
uint32_t
gt_test_interval(void)
{
    char      text[64];
    double    d      = 0.0;
    float     f      = 0.0f;
    int       n      = 0;
    long long ll     = 0;
    uint32_t  failed = 0u;

    // a 0.1 that is not written 0.10000000000000001 is a sscanf that read
    // the shortest form back
    (void)d_interval_format_dbl(text, sizeof(text),
                                d_interval_make_dbl(0.1, 2.5,
                                                    D_INTERVAL_CLOSED, 0.0));
    failed += (strcmp(text, "[0.1, 2.5]") != 0) ? 1u : 0u;
    (void)d_interval_format_dbl(text, sizeof(text),
                                d_interval_make_dbl(-1e-7, 1.0 / 3.0,
                                                    D_INTERVAL_LEFT_OPEN,
                                                    0.0));
    failed += (strcmp(text, "(-1e-07, 0.3333333333333333]") != 0) ? 1u : 0u;
    (void)d_interval_imax_format(text, sizeof(text),
                                 d_interval_imax_make(-4, 9,
                                                      D_INTERVAL_RIGHT_OPEN,
                                                      0));
    failed += (strcmp(text, "[-4, 9)") != 0) ? 1u : 0u;

    // sscanf: numbers, literals, white space, suppression, the end of text
    failed += ( (sscanf(" 42 , 3.5", "%d , %lg", &n, &d) != 2) ||
                (n != 42) ||
                (d != 3.5) ) ? 1u : 0u;
    failed += (sscanf("x", "%d", &n) != 0) ? 1u : 0u;
    failed += (sscanf("", "%d", &n) != EOF) ? 1u : 0u;
    failed += (sscanf("   ", "%d", &n) != EOF) ? 1u : 0u;
    failed += ( (sscanf("7 9", "%*d %lld", &ll) != 1) ||
                (ll != 9) ) ? 1u : 0u;
    failed += ( (sscanf("1.5e3", "%f", &f) != 1) ||
                (f != 1500.0f) ) ? 1u : 0u;
    failed += ( (sscanf("ff", "%x", &n) != 1) ||
                (n != 255) ) ? 1u : 0u;
    failed += ( (sscanf("50%", "%d%%", &n) != 1) ||
                (n != 50) ) ? 1u : 0u;

    // sprintf: snprintf with no bound
    failed += ( (sprintf(text, "%d-%s", 5, "a") != 3) ||
                (strcmp(text, "5-a") != 0) ) ? 1u : 0u;

    return failed;
}
