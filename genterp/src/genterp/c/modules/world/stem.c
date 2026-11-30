/*******************************************************************************
* genterp [c/modules/world]                                               stem.c
*
*   The stem `world`, version 1: the old generator wrapped whole.
*
*
* path:      /src/genterp/c/modules/world/stem.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.11.17
*******************************************************************************/

#include "../../../../../inc/genterp/c/modules/world/stem.h"

// std
#include <stdio.h>   // snprintf
#include <stdlib.h>  // malloc, free
#include <string.h>  // memcpy
// genterp
#include "../../../../../inc/genterp/c/console/console.h"        // gt_console
#include "../../../../../inc/genterp/c/core/strbuf.h"            // gt_strbuf
#include "../../../../../inc/genterp/c/djin/djin.h"              // state
#include "../../../../../inc/genterp/c/modules/world/day_2026_11_11.h"  // a day
#include "../../../../../inc/genterp/c/modules/world/records.h"  // tables
#include "../../../../../inc/genterp/c/session.h"                // budgets
#include "../../../../../inc/genterp/c/world/world.h"            // gt_world


// the longest settings line
#define GT_INTERNAL_STEM_LINE 1024u

static const struct gt_need GT_INTERNAL_WORLD_NEEDS[] =
{
    { "template", GT_SHAPE_TEXT, NULL, 1 },
    { "settings", GT_SHAPE_TEXT, NULL, 0 }
};

// what one growing holds, given back before it returns
struct gt_internal_stem_work
{
    struct dj_option_env_registry registry;
    struct gt_world               world;
    struct gt_console             console;
    struct gt_strbuf              reply;
    char                          line[GT_INTERNAL_STEM_LINE];
};

// gt_internal_stem_settings
//   runs each line of _text through the world's console; GT_OK, or the
// refusal of the first line refused.
static int32_t
gt_internal_stem_settings(struct gt_grow*               _grow,
                          struct gt_internal_stem_work* _work,
                          const char*                   _text,
                          size_t                        _length)
{
    size_t  at     = 0u;
    int64_t number = 0;

    while (at < _length)
    {
        size_t size = 0u;

        while ( ((at + size) < _length) &&
                (_text[at + size] != '\n') )
        {
            ++size;
        }

        ++number;

        // a line too long to hold, or one the console refuses
        if (size >= GT_INTERNAL_STEM_LINE)
        {
            return gt_grow_refuse(_grow, GT_WORLD_STEM_SETTING, "settings",
                                  number);
        }

        memcpy(_work->line, _text + at, size);
        _work->line[size] = '\0';

        if ( (size > 0u) &&
             (gt_console_run(&_work->console, _work->line, &_work->reply)
              != GT_CONSOLE_OK) )
        {
            return gt_grow_refuse(_grow, GT_WORLD_STEM_SETTING, "settings",
                                  number);
        }

        gt_strbuf_clear(&_work->reply);
        at += size + 1u;
    }

    return GT_OK;
}

// gt_internal_stem_grow_in
//   grows the world in a state already made, and gives its tables.
static int32_t
gt_internal_stem_grow_in(struct gt_grow*               _grow,
                         struct gt_djin_state*         _state,
                         struct gt_internal_stem_work* _work)
{
    size_t      length   = 0u;
    size_t      given    = 0u;
    const char* tmpl     = gt_grow_need_text(_grow, "template", &length);
    const char* settings = gt_grow_need_text(_grow, "settings", &given);
    char        message[256];
    int32_t     status   = GT_OK;
    uint64_t    room     = 0u;
    uint64_t    limit    = 0u;
    int         bounded  = 0;

    (void)d_option_env_registry_init(&_work->registry, "genterp");
    status = gt_register_in(_state, &_work->registry, message,
                            sizeof(message));

    if (status != GT_OK)
    {
        return gt_grow_refuse(_grow, GT_WORLD_STEM_REGISTER, "register",
                              status);
    }

    gt_world_attach_in(&_work->world, _state);
    status = gt_world_load(&_work->world, tmpl, length);

    if (status != GT_OK)
    {
        return gt_grow_refuse(_grow, GT_WORLD_STEM_TEMPLATE, "template",
                              status);
    }

    gt_console_init(&_work->console, &_work->registry, &_work->world);

    if (settings != NULL)
    {
        status = gt_internal_stem_settings(_grow, _work, settings, given);

        if (status != GT_OK)
        {
            return status;
        }
    }

    // budget.cells: the old generator cannot count as it goes, so each of
    // its stages is bounded by what the budget leaves, before it begins
    room = gt_grow_room(_grow, GT_BUDGET_CELLS);

    if (room == 0u)
    {
        return gt_grow_cells(_grow, 1u);
    }

    limit = (uint64_t)gt_djin_int(gt_world_djin(&_work->world,
                                                GT_DJIN_WORLD),
                                  GT_WORLD_CELL_LIMIT,
                                  NULL,
                                  0u);
    bounded = (room < limit);

    if (bounded)
    {
        (void)snprintf(_work->line, sizeof(_work->line),
                       "set world.cell_limit=%llu",
                       (unsigned long long)room);
        gt_strbuf_clear(&_work->reply);

        if (gt_console_run(&_work->console, _work->line, &_work->reply) !=
            GT_CONSOLE_OK)
        {
            return gt_grow_refuse(_grow, GT_WORLD_STEM_SETTING, "settings",
                                  0);
        }
    }

    status = gt_world_rebuild(&_work->world);

    if (status == GT_OK)
    {
        status = gt_world_generate(&_work->world);
    }

    // a stage that met a limit the budget set is the budget's refusal
    if ( bounded &&
         (status == GT_ERR_CAPACITY) )
    {
        return gt_grow_cells(_grow, room + 1u);
    }

    if (status != GT_OK)
    {
        return gt_grow_refuse(_grow, GT_WORLD_STEM_GROW, "world", status);
    }

    // the cells made, land and facets together
    status = gt_grow_cells(_grow,
                           (uint64_t)_work->world.cells.count +
                           (uint64_t)_work->world.facets.count);

    if (status != GT_OK)
    {
        return status;
    }

    // a step a cell
    status = gt_grow_spend(_grow, (uint64_t)_work->world.cells.count);

    for (int32_t t = 0;
         (status == GT_OK) && (t < (int32_t)GT_WORLD_TABLE_COUNT);
         ++t)
    {
        const struct gt_vec* rows = gt_world_table_rows(&_work->world, t);
        const size_t         size = (size_t)rows->count * rows->element;
        void*                into = NULL;

        if (rows->count == 0u)
        {
            continue;
        }

        into = gt_grow_rows(_grow, GT_WORLD_GIFTS[t].name, rows->count,
                            NULL);

        if (into == NULL)
        {
            // the core's report says which budget, or that memory ran out
            status = GT_ERR_BUDGET;
        }
        else
        {
            memcpy(into, rows->data, size);
        }
    }

    return status;
}

// gt_internal_stem_grow
//   a state, a registry and a world for this growing alone; or the world of
// 2026-11-11, grown by its own day.
static int32_t
gt_internal_stem_grow(struct gt_grow* _grow,
                      const void*     _rows)
{
    const struct gt_world_stem_rows* rows =
        (const struct gt_world_stem_rows*)_rows;
    struct gt_djin_state*         state = NULL;
    struct gt_internal_stem_work* work  = NULL;
    int32_t                       status = GT_ERR_MEMORY;

    if ( (rows != NULL) &&
         (rows->day == (int32_t)GT_WORLD_DAY_2026_11_11) )
    {
        return gt_day_2026_11_11_world_stem()->grow(_grow, NULL);
    }

    state = gt_djin_state_new();
    work  = (struct gt_internal_stem_work*)malloc(sizeof(*work));

    if ( (state != NULL) &&
         (work != NULL) )
    {
        gt_world_init(&work->world);
        gt_strbuf_init(&work->reply);
        status = gt_internal_stem_grow_in(_grow, state, work);
        gt_strbuf_free(&work->reply);
        gt_world_free(&work->world);
    }

    free(work);

    // null would empty the process's own
    if (state != NULL)
    {
        gt_djin_state_free(state);
    }

    return status;
}

// the days, in the order of enum gt_world_day
static const char* const GT_INTERNAL_WORLD_DAYS[] =
{
    "2026-11-13", "2026-11-11"
};

static const struct dj_row GT_INTERNAL_WORLD_ROWS[] =
{
    D_ROW_CHOICE_NAMED("day", struct gt_world_stem_rows, day, D_FIELD_I32,
                       GT_INTERNAL_WORLD_DAYS, 0, "World",
                       "which world: each named by the day of the genterp "
                       "that grew it")
};

static const struct gt_stem GT_INTERNAL_WORLD_STEM =
{
    "world", 1u, GT_INTERNAL_WORLD_ROWS, 1u,
    (uint32_t)sizeof(struct gt_world_stem_rows),
    GT_INTERNAL_WORLD_NEEDS, 2u,
    GT_WORLD_GIFTS, (uint32_t)GT_WORLD_TABLE_COUNT,
    gt_internal_stem_grow, NULL, gt_world_hash_tables
};

const struct gt_stem*
gt_world_stem(void)
{
    return &GT_INTERNAL_WORLD_STEM;
}
