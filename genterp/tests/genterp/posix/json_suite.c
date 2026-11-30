/*******************************************************************************
* genterp [tests]                                                   json_suite.c
*
*   The JSON kit held to a corpus of other people's cases: every file of
* JSONTestSuite's test_parsing (github.com/nst/JSONTestSuite) is read by
* d_json_parse. A file named y_ must be accepted and one named n_ refused;
* the outcome of each i_ file, which the standard leaves to the parser, is
* printed and judged by nobody. POSIX only (it lists a directory), so no
* rung of the ladder.
*   It fails when a y_ file is refused or an n_ file accepted.
*
*     make json_suite JSONTESTSUITE=<JSONTestSuite>
*
*
* path:      /tests/genterp/posix/json_suite.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.11.17
*******************************************************************************/

// std
#include <dirent.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <genterp/c/kit/json.h>


// GT_JSON_SUITE_NODES
//   the nodes one file may use: more than any file of the corpus needs.
#define GT_JSON_SUITE_NODES 200000u

static struct dj_json_node g_nodes[GT_JSON_SUITE_NODES];


// gt_json_suite_read
//   the whole of the file at `path`, in a buffer the caller frees, and its
// size in `size`; NULL when it cannot be read.
static char*
gt_json_suite_read
(
    const char* _path,
    size_t*     _size
)
{
    FILE*  file;
    char*  text;
    long   length;
    size_t got;

    file = fopen(_path, "rb");

    if (file == NULL)
    {
        return NULL;
    }

    text = NULL;

    if ( (fseek(file, 0, SEEK_END) == 0) &&
         ((length = ftell(file)) >= 0)   &&
         (fseek(file, 0, SEEK_SET) == 0) )
    {
        text = (char*)malloc((size_t)length + 1u);

        if (text != NULL)
        {
            got = fread(text, 1u, (size_t)length, file);

            if (got != (size_t)length)
            {
                free(text);
                text = NULL;
            }
            else
            {
                *_size = got;
            }
        }
    }

    fclose(file);

    return text;
}


int
main
(
    int    _argc,
    char** _argv
)
{
    DIR*                   directory;
    struct dirent*         entry;
    char                   path[4096];
    char*                  text;
    size_t                 size;
    size_t                 at;
    uint32_t               used;
    enum dj_json_status    status;
    unsigned               yes;
    unsigned               no;
    unsigned               either;
    unsigned               wrong;

    if (_argc != 2)
    {
        fprintf(stderr, "usage: json_suite JSONTestSuite/test_parsing\n");

        return 2;
    }

    directory = opendir(_argv[1]);

    if (directory == NULL)
    {
        fprintf(stderr, "json_suite: cannot open %s\n", _argv[1]);

        return 2;
    }

    yes    = 0u;
    no     = 0u;
    either = 0u;
    wrong  = 0u;

    while ((entry = readdir(directory)) != NULL)
    {
        if (entry->d_name[0] == '.')
        {
            continue;
        }

        snprintf(path, sizeof(path), "%s/%s", _argv[1], entry->d_name);

        size = 0u;
        text = gt_json_suite_read(path, &size);

        if (text == NULL)
        {
            printf("UNREAD   %s\n", entry->d_name);
            ++wrong;

            continue;
        }

        used   = 0u;
        at     = 0u;
        status = d_json_parse(text,
                              size,
                              g_nodes,
                              GT_JSON_SUITE_NODES,
                              D_JSON_DEPTH_DEFAULT,
                              0u,
                              &used,
                              &at);

        switch (entry->d_name[0])
        {
            case 'y':
                ++yes;

                if (status != D_JSON_OK)
                {
                    printf("REFUSED  %s (status %d at %lu)\n",
                           entry->d_name,
                           (int)status,
                           (unsigned long)at);
                    ++wrong;
                }

                break;

            case 'n':
                ++no;

                if (status == D_JSON_OK)
                {
                    printf("ACCEPTED %s\n", entry->d_name);
                    ++wrong;
                }

                break;

            default:
                ++either;
                printf("either   %-56s %s\n",
                       entry->d_name,
                       (status == D_JSON_OK) ? "accepted" : "refused");

                break;
        }

        free(text);
    }

    closedir(directory);

    printf("json_suite: %u y, %u n, %u i; %u wrong\n",
           yes,
           no,
           either,
           wrong);

    return (wrong == 0u) ? 0 : 1;
}
