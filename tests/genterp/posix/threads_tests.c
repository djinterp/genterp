/*******************************************************************************
* genterp [tests]                                                threads_tests.c
*
*   Worlds grown on threads at once, each over a djin state of its own
* (ruling 12, second stage). Each thread registers the djins in its own
* state and registry, attaches a world in that state, sets one of the
* pinned worlds' lines through its own console, and grows it again and
* again; then grows the same world through a session of its own, as the
* stem `world` (step 4), by turns as the world of 2026-11-13 and, by the
* stem's row `day`, as the world of 2026-11-11, whose code is a copy of
* its own (HX5 C). Every growing must give that pin's hash. No
* thread ever puts a state in use, so nothing it does reads what another
* thread does.
*   It needs POSIX threads, so it is no rung of the ladder; `make
* threads` builds and runs it, and under ThreadSanitizer
* (`make threads TSAN=1`) a race between two worlds is reported as one.
* It prints `passed: N   failed: 0` last.
*
*     out/threads_tests COURSE.uxo
*
*
* path:      /tests/genterp/posix/threads_tests.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.11.17
*******************************************************************************/

// std
#include <pthread.h>  // pthread_create, pthread_join
#include <stdio.h>    // printf, fopen
#include <stdlib.h>   // malloc, free
#include <string.h>   // strlen
// genterp
#include "../../../inc/genterp/c/console/console.h"  // gt_console
#include "../../../inc/genterp/c/core/strbuf.h"      // gt_strbuf
#include "../../../inc/genterp/c/djin/djin.h"        // gt_djin_state
#include "../../../inc/genterp/c/modules/world/stem.h"  // gt_world_stem
#include "../../../inc/genterp/c/session.h"             // the core
#include "../../../inc/genterp/c/world/world.h"      // gt_world


#define GROWINGS 6

// one thread's world: the lines that make it, and the hash they must give
struct job
{
    const char* lines[3];
    uint32_t    hash;  // the world of 2026-11-13's, grown today
    uint32_t    old;   // the world of 2026-11-11's, grown by the stem's day
    int         passed;
    int         failed;
};

static char*  g_text = NULL;
static size_t g_size = 0u;

// read_file
//   a file's bytes, terminated; null when it cannot be read.
static char*
read_file(const char* _path,
          size_t*     _size)
{
    FILE*  f    = fopen(_path, "rb");
    char*  text = NULL;
    long   size = 0;

    if (f == NULL)
    {
        return NULL;
    }

    if ( (fseek(f, 0, SEEK_END) != 0) ||
         ((size = ftell(f)) < 0)      ||
         (fseek(f, 0, SEEK_SET) != 0) )
    {
        fclose(f);

        return NULL;
    }

    text = (char*)malloc((size_t)size + 1u);

    if ( (text != NULL) &&
         (fread(text, 1u, (size_t)size, f) != (size_t)size) )
    {
        free(text);
        text = NULL;
    }

    if (text != NULL)
    {
        text[size] = '\0';
        *_size     = (size_t)size;
    }

    fclose(f);

    return text;
}

// grow
//   one thread: a state, a registry, a world and a console of its own.
static void*
grow(void* _job)
{
    struct job*                   job   = (struct job*)_job;
    struct gt_djin_state*         state = gt_djin_state_new();
    struct dj_option_env_registry registry;
    struct gt_world               world;
    struct gt_console             console;
    struct gt_strbuf              reply;
    char                          message[256];

    if (state == NULL)
    {
        ++job->failed;

        return NULL;
    }

    (void)d_option_env_registry_init(&registry, "genterp");

    if (gt_register_in(state, &registry, message, sizeof(message)) != GT_OK)
    {
        ++job->failed;
        gt_djin_state_free(state);

        return NULL;
    }

    gt_world_init(&world);
    gt_world_attach_in(&world, state);

    if (gt_world_load(&world, g_text, g_size) != GT_OK)
    {
        ++job->failed;
    }

    gt_console_init(&console, &registry, &world);
    gt_strbuf_init(&reply);

    for (int i = 0; (i < 3) && (job->lines[i] != NULL); ++i)
    {
        if (gt_console_run(&console, job->lines[i], &reply) != GT_CONSOLE_OK)
        {
            ++job->failed;
        }
    }

    gt_strbuf_free(&reply);

    for (int n = 0; n < GROWINGS; ++n)
    {
        if ( (gt_world_rebuild(&world) == GT_OK)  &&
             (gt_world_generate(&world) == GT_OK) &&
             (world.hash == job->hash) )
        {
            ++job->passed;
        }
        else
        {
            ++job->failed;
            printf("FAIL: %s gave %08x, not %08x\n",
                   (job->lines[0] != NULL) ? job->lines[0] : "defaults",
                   (unsigned)world.hash, (unsigned)job->hash);
        }
    }

    gt_world_free(&world);
    gt_djin_state_free(state);

    // the same world through the core
    {
        struct gt_session*  session = gt_session_new();
        struct gt_context*  context = NULL;
        struct gt_instance* stem    = NULL;
        char                lines[512];
        size_t              at      = 0u;
        uint32_t            hash    = 0u;

        for (int i = 0; (i < 3) && (job->lines[i] != NULL); ++i)
        {
            const size_t n = strlen(job->lines[i]);

            memcpy(lines + at, job->lines[i], n);
            lines[at + n] = '\n';
            at           += n + 1u;
        }

        context = (session != NULL) ? gt_context_new(session, 1u) : NULL;
        stem    = ( (context != NULL) &&
                    (gt_session_register(session, gt_world_stem()) == GT_OK) )
                      ? gt_context_add(context, "world", "world", 1u, NULL)
                      : NULL;

        if ( (stem == NULL)                                                ||
             (gt_instance_give_text(stem, "template", g_text, g_size)
              != GT_OK)                                                    ||
             (gt_instance_give_text(stem, "settings", lines, at) != GT_OK) )
        {
            ++job->failed;
        }

        // today's world, then the world of 2026-11-11 by its day, by turns
        for (int n = 0; (stem != NULL) && (n < GROWINGS / 2); ++n)
        {
            const int      old  = (n % 2) == 1;
            const uint32_t want = old ? job->old : job->hash;

            (void)gt_instance_set_choice(stem, "day",
                                         old ? "2026-11-11" : "2026-11-13");

            if ( (gt_context_grow(context) == GT_OK)                 &&
                 (gt_instance_hash(stem, &hash, NULL) == GT_OK)      &&
                 (hash == want) )
            {
                ++job->passed;
            }
            else
            {
                ++job->failed;
                printf("FAIL: through the stem, %s gave %08x\n",
                       (job->lines[0] != NULL) ? job->lines[0] : "defaults",
                       (unsigned)hash);
            }
        }

        gt_session_free(session);
    }

    return NULL;
}

int
main(int    _argc,
     char** _argv)
{
    struct job jobs[] =
    {
        { { NULL, NULL, NULL }, 0xc715f102u, 0x3edd878bu, 0, 0 },
        { { "set terrain.sigma=4", NULL, NULL },
          0x2e1c1c3cu, 0x9c53bdfau, 0, 0 },
        { { "set world.seed=99", NULL, NULL },
          0x702aefaau, 0x077a47ebu, 0, 0 },
        { { "set layout.kind=radial", NULL, NULL },
          0x9b0949bau, 0x87172de2u, 0, 0 },
        { { "set layout.kind=spiral", "set world.stages=-decor", NULL },
          0x4e6bb69cu, 0x66f83616u, 0, 0 },
        { { "set cosmos.form=system", "set cosmos.algebra.holder=moon",
            "set cosmos.geometry.tessellation=voxel" },
          0x0d3a7525u, 0x15276ff5u, 0, 0 }
    };
    const int  count  = (int)(sizeof(jobs) / sizeof(jobs[0]));
    pthread_t  threads[sizeof(jobs) / sizeof(jobs[0])];
    int        passed = 0;
    int        failed = 0;

    if (_argc < 2)
    {
        printf("usage: threads_tests COURSE.uxo\n");

        return 2;
    }

    g_text = read_file(_argv[1], &g_size);

    if (g_text == NULL)
    {
        printf("cannot read %s\n", _argv[1]);

        return 2;
    }

    for (int t = 0; t < count; ++t)
    {
        if (pthread_create(&threads[t], NULL, grow, &jobs[t]) != 0)
        {
            ++failed;
        }
    }

    for (int t = 0; t < count; ++t)
    {
        (void)pthread_join(threads[t], NULL);
        passed += jobs[t].passed;
        failed += jobs[t].failed;
    }

    free(g_text);
    printf("threads: %d, each growing its world %d times, and %d through "
           "the core\n", count, GROWINGS, GROWINGS / 2);
    printf("passed: %d   failed: %d\n", passed, failed);

    return (failed == 0) ? 0 : 1;
}
