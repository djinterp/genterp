/*******************************************************************************
* genterp [tools]                                                      genterp.c
*
*   The genterp tool: a world from a template, on the command line. Every
* setting arrives by its full name from any source djinterp knows -- a file
* (--file), the environment (GENTERP_TERRAIN_SIGMA=4), the command line
* (--terrain.sigma=4) -- and the one of highest standing holds, whatever the
* order. --console then reads console lines, each a command a studio's
* control would run, regenerating as settings change.
*
*     genterp course.uxo --preview
*     genterp course.uxo --terrain.relief=2 --water.kind=none --json world.json
*     GENTERP_WORLD_SEED=7 genterp course.uxo --list
*     genterp course.uxo --console < session.txt
*
*
* path:      /tools/genterp.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.11.10
*                                                            revised: 2026.11.10
*******************************************************************************/

// std
#include <stdio.h>   // printf, fopen, fgets
#include <stdlib.h>  // malloc, free, strtol
#include <string.h>  // strcmp, strncmp, strlen
// djinterp
#include <djinterp/c/option/option_env_registry.h>  // the djin registry
// genterp
#include "../inc/genterp/c/console/console.h"  // gt_console
#include "../inc/genterp/c/djin/djin.h"        // gt_settings_*
#include "../inc/genterp/c/world/world.h"      // gt_world


static struct dj_option_env_registry g_registry;

static char*
gt_tool_read(const char* _path,
             size_t*     _size)
{
    FILE* f = fopen(_path, "rb");

    if (f == NULL)
    {
        return NULL;
    }

    fseek(f, 0, SEEK_END);

    const long n = ftell(f);

    fseek(f, 0, SEEK_SET);

    char* text = (n >= 0) ? (char*)malloc((size_t)n + 1u) : NULL;

    if ( (text != NULL) &&
         (fread(text, 1u, (size_t)n, f) != (size_t)n) )
    {
        free(text);
        text = NULL;
    }

    fclose(f);

    if (text != NULL)
    {
        text[n] = '\0';
        *_size  = (size_t)n;
    }

    return text;
}

static void
gt_tool_help(void)
{
    printf("usage: genterp [options] TEMPLATE\n"
           "  generates a world from a template, by the settings in force\n\n"
           "  --NAME=VALUE, --set NAME=VALUE, --NAME, --no-NAME\n"
           "                    a setting, from the command line\n"
           "  --file PATH       settings from a file, statements NAME=VALUE\n"
           "  --preview [W]     a text preview, W characters wide\n"
           "  --json [PATH]     the world as JSON, to PATH or stdout\n"
           "  --list            every setting, its value and its source\n"
           "  --schema          every setting's schema, as JSON\n"
           "  --console         read console lines from stdin ('help')\n"
           "  --help            this\n\n"
           "  the environment binds %s<DJIN>_<NAME>: "
           "%sTERRAIN_SIGMA=4\n", GT_CFG_ENV_PREFIX, GT_CFG_ENV_PREFIX);

    return;
}

/*
gt_tool_setting
  A command-line setting goes through genterp's put, from COMMAND_LINE, so
it is checked as a console one is: real ranges, colors, cells named.
*/
static int
gt_tool_setting(const char* _statement)
{
    char message[384];

    if (gt_settings_put(&g_registry, _statement,
                        D_OPTION_ENV_SOURCE_COMMAND_LINE, message,
                        sizeof(message)) != GT_OK)
    {
        fprintf(stderr, "genterp: %s\n", message);

        return 0;
    }

    return 1;
}

int
main(int    _argc,
     char** _argv)
{
    const char*      template_path = NULL;
    const char*      files[16];
    int              file_count    = 0;
    const char*      json_path     = NULL;
    int              json          = 0;
    int              preview       = 0;
    int              list          = 0;
    int              schema        = 0;
    int              console       = 0;
    const char*      settings[256];
    int              setting_count = 0;
    char             message[384];

    for (int i = 1; i < _argc; ++i)
    {
        const char* a = _argv[i];

        if ( (strcmp(a, "--help") == 0) ||
             (strcmp(a, "-h") == 0) )
        {
            gt_tool_help();

            return 0;
        }
        else if ( (strcmp(a, "--file") == 0) &&
                  (i + 1 < _argc) &&
                  (file_count < 16) )
        {
            files[file_count++] = _argv[++i];
        }
        else if (strcmp(a, "--json") == 0)
        {
            json = 1;

            if ( (i + 1 < _argc) &&
                 (strncmp(_argv[i + 1], "--", 2) != 0) &&
                 (strstr(_argv[i + 1], ".json") != NULL) )
            {
                json_path = _argv[++i];
            }
        }
        else if (strcmp(a, "--preview") == 0)
        {
            preview = 72;

            if ( (i + 1 < _argc) &&
                 (_argv[i + 1][0] >= '0') &&
                 (_argv[i + 1][0] <= '9') )
            {
                preview = (int)strtol(_argv[++i], NULL, 10);
            }
        }
        else if (strcmp(a, "--list") == 0)
        {
            list = 1;
        }
        else if (strcmp(a, "--schema") == 0)
        {
            schema = 1;
        }
        else if (strcmp(a, "--console") == 0)
        {
            console = 1;
        }
        else if ( (strncmp(a, "--", 2) == 0) &&
                  (setting_count < 256) )
        {
            if ( (strcmp(a, "--set") == 0) &&
                 (i + 1 < _argc) )
            {
                settings[setting_count++] = _argv[++i];
            }
            else
            {
                settings[setting_count++] = a + 2;
            }
        }
        else if (template_path == NULL)
        {
            template_path = a;
        }
        else
        {
            fprintf(stderr, "genterp: one template only: %s\n", a);

            return 2;
        }
    }

    // the registry, genterp's djins, a world
    (void)d_option_env_registry_init(&g_registry, GT_CFG_REGISTRY_NAME);

    if (gt_register(&g_registry, message, sizeof(message)) != GT_OK)
    {
        fprintf(stderr, "genterp: %s\n", message);

        return 2;
    }

    if (schema)
    {
        struct gt_strbuf out;

        gt_strbuf_init(&out);
        gt_djin_schema_json(&out);
        printf("%s\n", gt_strbuf_text(&out));
        gt_strbuf_free(&out);

        return 0;
    }

    if (template_path == NULL)
    {
        gt_tool_help();

        return 2;
    }

    size_t size = 0u;
    char*  text = gt_tool_read(template_path, &size);

    if (text == NULL)
    {
        fprintf(stderr, "genterp: cannot read %s\n", template_path);

        return 2;
    }

    struct gt_world world;

    gt_world_init(&world);
    gt_world_attach(&world);

    if (gt_world_load(&world, text, size) != GT_OK)
    {
        fprintf(stderr, "genterp: %s: %s\n", template_path, world.error);
        free(text);
        gt_world_free(&world);

        return 1;
    }

    free(text);

    // the sources, each from its standing: order cannot change the outcome
    int bad = 0;
    struct gt_strbuf report;

    gt_strbuf_init(&report);

    for (int f = 0; f < file_count; ++f)
    {
        size_t fsize = 0u;
        char*  script = gt_tool_read(files[f], &fsize);

        if (script == NULL)
        {
            fprintf(stderr, "genterp: cannot read %s\n", files[f]);
            ++bad;
            continue;
        }

        gt_strbuf_clear(&report);
        bad += gt_settings_load(&g_registry, script, D_OPTION_ENV_SOURCE_FILE,
                                &report);
        fputs(gt_strbuf_text(&report), stderr);
        free(script);
    }

    gt_strbuf_clear(&report);
    bad += gt_settings_import(&g_registry, GT_CFG_ENV_PREFIX, &report);
    fputs(gt_strbuf_text(&report), stderr);

    for (int s = 0; s < setting_count; ++s)
    {
        char statement[1024];

        // --no-NAME is NAME=false
        if (strncmp(settings[s], "no-", 3) == 0)
        {
            snprintf(statement, sizeof(statement), "%s=false",
                     settings[s] + 3);
        }
        else
        {
            snprintf(statement, sizeof(statement), "%s", settings[s]);
        }

        bad += gt_tool_setting(statement) ? 0 : 1;
    }

    gt_strbuf_free(&report);

    if (bad > 0)
    {
        gt_world_free(&world);

        return 2;
    }

    // a graph setting changes the graph itself
    if ( (gt_world_rebuild(&world) != GT_OK) ||
         (gt_world_generate(&world) != GT_OK) )
    {
        fprintf(stderr, "genterp: %s\n", world.error);
        gt_world_free(&world);

        return 1;
    }

    struct gt_strbuf out;
    struct gt_console con;

    gt_strbuf_init(&out);
    gt_console_init(&con, &g_registry, &world);

    if (list)
    {
        (void)gt_console_run(&con, "settings", &out);
        gt_strbuf_append(&out, "\n");
    }

    if (preview > 0)
    {
        gt_console_preview(&world, preview, &out);
    }

    if (json)
    {
        struct gt_strbuf doc;

        gt_strbuf_init(&doc);
        gt_world_json(&world, &doc);

        if (json_path != NULL)
        {
            FILE* f = fopen(json_path, "wb");

            if (f != NULL)
            {
                fputs(gt_strbuf_text(&doc), f);
                fclose(f);
            }
        }
        else
        {
            gt_strbuf_append(&out, gt_strbuf_text(&doc));
            gt_strbuf_append(&out, "\n");
        }

        gt_strbuf_free(&doc);
    }

    if ( (!list) &&
         (!preview) &&
         ( (!json) || (json_path != NULL) ) )
    {
        gt_world_summary(&world, &out);
        gt_strbuf_append(&out, "\n");
    }

    fputs(gt_strbuf_text(&out), stdout);

    // the console: each line a command; a setting's change regenerates
    char line[2048];

    while ( console &&
            (fgets(line, sizeof(line), stdin) != NULL) )
    {
        line[strcspn(line, "\r\n")] = '\0';
        gt_strbuf_clear(&out);
        printf("> %s\n", line);

        const int32_t status = gt_console_run(&con, line, &out);

        if (status == GT_CONSOLE_UNKNOWN)
        {
            printf("no command is named that: help lists them\n");
            continue;
        }

        if ( (status == GT_CONSOLE_OK) &&
             (con.changed >= GT_STAGE_WORLD) )
        {
            if ( ( (con.changed == GT_STAGE_GRAPH) &&
                   (gt_world_rebuild(&world) != GT_OK) ) ||
                 (gt_world_generate(&world) != GT_OK) )
            {
                gt_strbuf_printf(&out, "\n%s", world.error);
            }
            else
            {
                gt_strbuf_printf(&out, "\nworld %08x",
                                 (unsigned)world.hash);
            }
        }

        printf("%s\n", gt_strbuf_text(&out));
    }

    gt_strbuf_free(&out);
    gt_world_free(&world);

    return 0;
}
