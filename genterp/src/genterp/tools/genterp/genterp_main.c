/*******************************************************************************
* genterp [tools]                                                 genterp_main.c
*
*   The genterp program: genterp's command line (inc/genterp/tools/cli/cli.h),
* under genterp's own name. A host carries the same program under its own
* by calling gt_cli_main with a brand of its own.
*
*     genterp grow course.uxo --preview
*     genterp grow course.uxo --terrain.relief=2 --water.kind=none --json
*     GENTERP_WORLD_SEED=7 genterp settings
*     genterp run course.uxo "set feature.hills=4" world
*     genterp gui course.uxo
*
*
* path:      /src/genterp/tools/genterp/genterp_main.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.11.10
*                                                            revised: 2026.11.30
*******************************************************************************/

// genterp
#include "../../../../inc/genterp/tools/cli/cli.h"  // gt_cli_main


int
main(int    _argc,
     char** _argv)
{
    return gt_cli_main(_argc, (const char* const*)_argv, NULL);
}
