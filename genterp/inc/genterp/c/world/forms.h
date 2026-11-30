/*******************************************************************************
* genterp [c]                                                            forms.h
*
*   A grown world written in the forms other programs read: a map as SVG,
* the land as a mesh (Wavefront OBJ, its colors per vertex), its heights as
* a raster (a 16-bit plain PGM, the range in its header), and its cells as
* a CSV table. Each is written from the cells as they are -- a hex's exact
* corners, its height, its ground's color -- so what another program reads
* is what genterp grew, to a float's precision; nothing is resampled but
* the raster, whose every pixel is the height of the cell it lies in.
*
*   The grid is genterp's: pointy-top hexes of circumradius 1, a cell's
* center at x = sqrt(3) (q + r/2), z = 3r/2 (core/hex.h). A map is seen
* from above, x to the right and z down, as the world's own preview is.
*
*
* path:      /inc/genterp/c/world/forms.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.11.22
*******************************************************************************/

#ifndef GENTERP_C_WORLD_FORMS_H
#define GENTERP_C_WORLD_FORMS_H 1

/*
TABLE OF CONTENTS
=================
1.  FORMS
    -----
    1.  gt_export_form
    2.  gt_export_options
2.  WRITING
    -------
    1.  gt_world_export
    2.  gt_export_form_of
*/

// genterp
#include "../core/strbuf.h"  // gt_strbuf
#include "./world.h"         // gt_world


D_EXTERN_C_BEGIN

//==============================================================================
// 1.  FORMS
//==============================================================================


// 1.1    gt_export_form
//------------------------------------------------------------------------------
// 1.1.1
// gt_export_form
//   enum: what a world is written as.
enum gt_export_form
{
    GT_EXPORT_SVG = 0,  // a map: a polygon a cell, filled with its ground;
                        // roads as lines; places as circles, titled
    GT_EXPORT_OBJ = 1,  // a mesh: a column a cell, from the lowest floor
                        // to its height; colors per vertex
    GT_EXPORT_PGM = 2,  // heights as a raster: plain PGM, 16 bits; the
                        // header says the range the grey levels span
    GT_EXPORT_CSV = 3   // a row a cell: q, r, x, z, height, steep,
                        // mastery, difficulty, biome, flags, color, place
};

// 1.2    gt_export_options
//------------------------------------------------------------------------------
// 1.2.1
// gt_export_options
//   struct: how a form is written; zero is every default.
struct gt_export_options
{
    double scale;   // SVG: pixels a world unit (8); PGM: pixels a unit (4)
    int32_t shade;  // SVG: 1 to tint each cell by its height, and water
                    // blue, as a view does; 0 for its ground as it is
    int32_t places; // SVG: 1 to draw places and roads (the default), -1
                    // for the cells alone
};


//==============================================================================
// 2.  WRITING
//==============================================================================


// 2.1    gt_world_export
//------------------------------------------------------------------------------
/**
 * @brief Writes a grown world in a form.
 *
 * @param[in]  _world    the world, grown.
 * @param[in]  _form     enum gt_export_form.
 * @param[in]  _options  how; null for every default.
 * @param[out] _out      what is written, appended.
 * @return GT_OK; GT_ERR_EMPTY for a world with no cells; GT_ERR_ARGUMENT
 *         for a form there is none of.
 */
int32_t gt_world_export(const struct gt_world*          _world,
                        int32_t                         _form,
                        const struct gt_export_options* _options,
                        struct gt_strbuf*               _out);

// 2.2    gt_export_form_of
//------------------------------------------------------------------------------
// the form a name names -- "svg", "obj", "pgm", "csv" -- or -1
int32_t gt_export_form_of(const char* _name);


D_EXTERN_C_END


#endif  // GENTERP_C_WORLD_FORMS_H
