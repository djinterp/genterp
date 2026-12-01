/*******************************************************************************
* genterp [pins]                                                        module.c
*
*   genterp alone as one WebAssembly module, for the pins: a template loaded,
* console lines run, the world's hash read. It is the least a module needs to
* be checked by run.mjs, and holds nothing of any host -- no view, no djin
* but genterp's own -- so that genterp can check every pin with no hexcourse
* present (HX2).
*
*   It makes the calls genterp's own tool makes
* (src/genterp/tools/genterp/genterp_main.c), in the order that tool makes
* them, and no others: so it builds against any genterp whose tool builds.
* A line's change is generated again before the line returns, as the
* tool's console does.
*
*   Built by build.sh beside this file; its eight exports are the ones
* run.mjs names, under pin_ in place of hc_:
*
*       node run.mjs --wasm OUT/genterp_pins.wasm --prefix pin_
*
*
* path:      /tests/pins/module.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.11.16
*                                                            revised: 2026.11.16
*******************************************************************************/

// std
#include <stddef.h>  // size_t
// djinterp
#include <djinterp/c/option/option_env_registry.h>  // the djin registry
// re_std
#include <re_std/c/cstdint/dstdint.h>  // int32_t, uint32_t
// genterp
#include <genterp/c/console/console.h>  // gt_console
#include <genterp/c/djin/djin.h>        // GT_STAGE_*
#include <genterp/c/world/world.h>      // gt_world, gt_register


static struct dj_option_env_registry g_registry;
static struct gt_world               g_world;
static struct gt_console             g_console;
static struct gt_strbuf              g_reply;
static char                          g_message[384];
static uint32_t                      g_length;
static int                           g_ready;


// the text last returned, and its length kept for pin_length
static const char*
pin_internal_text(const char* _text)
{
    size_t n = 0u;

    while (_text[n] != '\0')
    {
        ++n;
    }

    g_length = (uint32_t)n;

    return _text;
}

/*
pin_init
  Registers genterp's djins and makes an empty world. 0 when ready.
*/
GT_EXPORT(pin_init)
int32_t
pin_init(void)
{
    if (g_ready)
    {
        return GT_OK;
    }

    gt_strbuf_init(&g_reply);
    (void)d_option_env_registry_init(&g_registry, GT_CFG_REGISTRY_NAME);

    const int32_t status = gt_register(&g_registry, g_message,
                                       sizeof(g_message));

    if (status != GT_OK)
    {
        return status;
    }

    gt_world_init(&g_world);
    gt_world_attach(&g_world);
    gt_console_init(&g_console, &g_registry, &g_world);
    g_ready = 1;

    return GT_OK;
}

/*
pin_load
  A template: its graph built and its world generated. 0 when it grew.
*/
GT_EXPORT(pin_load)
int32_t
pin_load(const char* _text,
         uint32_t    _size)
{
    const int32_t status = gt_world_load(&g_world, _text, (size_t)_size);

    return (status != GT_OK) ? status : gt_world_generate(&g_world);
}

/*
pin_run
  One console line. What it changed is generated again before it returns.
0 ok, 1 no such command, 2 failed.
*/
GT_EXPORT(pin_run)
int32_t
pin_run(const char* _line)
{
    gt_strbuf_clear(&g_reply);

    int32_t status = gt_console_run(&g_console, _line, &g_reply);

    if (status != GT_CONSOLE_OK)
    {
        return status;
    }

    int32_t made = GT_OK;

    if (g_console.changed == GT_STAGE_GRAPH)
    {
        made = gt_world_rebuild(&g_world);
        made = (made != GT_OK) ? made : gt_world_generate(&g_world);
    }
    else if (g_console.changed == GT_STAGE_WORLD)
    {
        made = gt_world_generate(&g_world);
    }

    if (made != GT_OK)
    {
        gt_strbuf_printf(&g_reply, "%s%s", (g_reply.length > 0u) ? "\n" : "",
                         g_world.error);
        status = GT_CONSOLE_FAILED;
    }

    return status;
}

// the world's hash
GT_EXPORT(pin_hash)
uint32_t
pin_hash(void)
{
    return g_world.hash;
}

// the last line's reply
GT_EXPORT(pin_reply)
const char*
pin_reply(void)
{
    return pin_internal_text(gt_strbuf_text(&g_reply));
}

// why a load failed
GT_EXPORT(pin_error)
const char*
pin_error(void)
{
    return pin_internal_text(g_world.error);
}

// the length of the text last returned
GT_EXPORT(pin_length)
uint32_t
pin_length(void)
{
    return g_length;
}
