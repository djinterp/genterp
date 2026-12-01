/*******************************************************************************
* genterp [c]                                                            forms.c
*
*   A grown world in the forms other programs read (forms.h).
*
*
* path:      /src/genterp/c/world/forms.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.11.22
*******************************************************************************/

// std
#include <string.h>  // strcmp
// genterp
#include "../../../../inc/genterp/c/core/hex.h"        // gt_hex_from_world
#include "../../../../inc/genterp/c/graph/graph.h"     // gt_vertex
#include "../../../../inc/genterp/c/world/forms.h"     // gt_world_export


//==============================================================================
// 1.  THE GRID
//==============================================================================

// a pointy-top hex's corners about its center, circumradius 1: from the
// lower right, counter-clockwise as x right and z down are seen from above
static const double GT_EXPORT_CORNER[6][2] =
{
    {  0.86602540378443865,  0.5 }, {  0.0,  1.0 },
    { -0.86602540378443865,  0.5 }, { -0.86602540378443865, -0.5 },
    {  0.0, -1.0 },                 {  0.86602540378443865, -0.5 }
};

/*
gt_internal_export_cells
  The world's cells, and how many.
*/
static const struct gt_cell*
gt_internal_export_cells(const struct gt_world* _world,
                         uint32_t*              _count)
{
    *_count = _world->cells.count;

    return (const struct gt_cell*)_world->cells.data;
}

/*
gt_internal_export_extent
  The cells' extent, corners included, and their heights' range.
*/
static void
gt_internal_export_extent(const struct gt_cell* _cells,
                          uint32_t              _count,
                          double                _box[4],
                          double                _heights[2])
{
    _box[0] = _box[1] = 1.0e300;
    _box[2] = _box[3] = -1.0e300;
    _heights[0] = 1.0e300;
    _heights[1] = -1.0e300;

    for (uint32_t i = 0u; i < _count; ++i)
    {
        const double x = _cells[i].x;
        const double z = _cells[i].z;
        const double h = _cells[i].height;

        _box[0]     = (x - 1.0 < _box[0]) ? x - 1.0 : _box[0];
        _box[1]     = (z - 1.0 < _box[1]) ? z - 1.0 : _box[1];
        _box[2]     = (x + 1.0 > _box[2]) ? x + 1.0 : _box[2];
        _box[3]     = (z + 1.0 > _box[3]) ? z + 1.0 : _box[3];
        _heights[0] = (h < _heights[0]) ? h : _heights[0];
        _heights[1] = (h > _heights[1]) ? h : _heights[1];
    }

    return;
}

/*
gt_internal_export_rgb
  A color's three channels.
*/
static void
gt_internal_export_rgb(uint32_t _color,
                       double   _rgb[3])
{
    _rgb[0] = (double)((_color >> 16) & 0xffu) / 255.0;
    _rgb[1] = (double)((_color >> 8) & 0xffu) / 255.0;
    _rgb[2] = (double)(_color & 0xffu) / 255.0;

    return;
}


/*
gt_internal_export_xml
  Text in an XML element: &, < and > written as entities.
*/
static void
gt_internal_export_xml(struct gt_strbuf* _out,
                       const char*       _text)
{
    for (const char* c = _text; (c != NULL) && (*c != '\0'); ++c)
    {
        switch (*c)
        {
            case '&': gt_strbuf_append(_out, "&amp;"); break;
            case '<': gt_strbuf_append(_out, "&lt;");  break;
            case '>': gt_strbuf_append(_out, "&gt;");  break;
            default:  gt_strbuf_append_n(_out, c, 1u); break;
        }
    }

    return;
}


//==============================================================================
// 2.  THE FORMS
//==============================================================================

/*
gt_internal_export_svg
  A polygon a cell; roads as polylines; places as circles titled with their
names. Coordinates are world units times the scale, the box's corner at 0.
*/
static void
gt_internal_export_svg(const struct gt_world*          _world,
                       const struct gt_export_options* _options,
                       struct gt_strbuf*               _out)
{
    uint32_t              count  = 0u;
    const struct gt_cell* cells  = gt_internal_export_cells(_world, &count);
    const double          scale  = (_options->scale > 0.0) ? _options->scale
                                                           : 8.0;
    double                box[4];
    double                heights[2];

    gt_internal_export_extent(cells, count, box, heights);

    const double width  = (box[2] - box[0]) * scale;
    const double height = (box[3] - box[1]) * scale;
    const double span   = (heights[1] > heights[0])
                              ? heights[1] - heights[0]
                              : 1.0;

    gt_strbuf_printf(_out,
                     "<svg xmlns=\"http://www.w3.org/2000/svg\" "
                     "width=\"%.0f\" height=\"%.0f\" "
                     "viewBox=\"0 0 %.3f %.3f\">\n"
                     "<desc>world %08x: %u cells, heights %.3f..%.3f, "
                     "%.3f pixels a unit</desc>\n<g stroke-width=\"0.5\">\n",
                     width, height, width, height, (unsigned)_world->hash,
                     (unsigned)count, heights[0], heights[1], scale);

    for (uint32_t i = 0u; i < count; ++i)
    {
        const struct gt_cell* c = &cells[i];
        double                rgb[3];
        unsigned              fill;

        gt_internal_export_rgb(c->color, rgb);

        // a cell tinted by its height, the lowest at three quarters and
        // the highest whole, and water by its water, as a view tints them
        if (_options->shade)
        {
            const double t = 0.75 + 0.25 * ((double)c->height - heights[0]) /
                                    span;

            rgb[0] *= t;
            rgb[1] *= t;
            rgb[2] *= t;

            if ((c->flags & GT_CELL_WATER) != 0u)
            {
                rgb[0] = rgb[0] * 0.4 + 0.6 * (58.0 / 255.0);
                rgb[1] = rgb[1] * 0.4 + 0.6 * (110.0 / 255.0);
                rgb[2] = rgb[2] * 0.4 + 0.6 * (165.0 / 255.0);
            }
        }

        fill = ((unsigned)(rgb[0] * 255.0 + 0.5) << 16) |
               ((unsigned)(rgb[1] * 255.0 + 0.5) << 8)  |
               (unsigned)(rgb[2] * 255.0 + 0.5);

        gt_strbuf_append(_out, "<polygon points=\"");

        for (int k = 0; k < 6; ++k)
        {
            gt_strbuf_printf(_out, "%s%.3f,%.3f", (k > 0) ? " " : "",
                             ((double)c->x + GT_EXPORT_CORNER[k][0] - box[0]) *
                                 scale,
                             ((double)c->z + GT_EXPORT_CORNER[k][1] - box[1]) *
                                 scale);
        }

        gt_strbuf_printf(_out, "\" fill=\"#%06x\" stroke=\"#%06x\"/>\n",
                         fill, fill);
    }

    gt_strbuf_append(_out, "</g>\n");

    if (_options->places >= 0)
    {
        const struct gt_road*  roads  = (const struct gt_road*)
                                            _world->roads.data;
        const float*           points = (const float*)_world->points.data;
        const struct gt_place* places = (const struct gt_place*)
                                            _world->places.data;
        const struct gt_vertex* vertices =
            (const struct gt_vertex*)_world->graph.vertices.data;

        gt_strbuf_append(_out, "<g fill=\"none\" stroke=\"#3b2f23\" "
                               "stroke-width=\"1.5\" "
                               "stroke-linecap=\"round\">\n");

        for (uint32_t i = 0u; i < _world->roads.count; ++i)
        {
            const struct gt_road* road = &roads[i];

            gt_strbuf_append(_out, "<polyline points=\"");

            for (int32_t p = 0; p < road->point_count; ++p)
            {
                const float* at = &points[3 * (road->first_point + p)];

                gt_strbuf_printf(_out, "%s%.3f,%.3f", (p > 0) ? " " : "",
                                 ((double)at[0] - box[0]) * scale,
                                 ((double)at[2] - box[1]) * scale);
            }

            gt_strbuf_append(_out, "\"/>\n");
        }

        gt_strbuf_append(_out, "</g>\n<g fill=\"#ffffff\" stroke=\"#000000\" "
                               "stroke-width=\"1\">\n");

        for (uint32_t i = 0u; i < _world->places.count; ++i)
        {
            const struct gt_place*  place  = &places[i];
            const struct gt_vertex* vertex =
                ( (place->vertex >= 0) &&
                  ((uint32_t)place->vertex < _world->graph.vertices.count) )
                    ? &vertices[place->vertex]
                    : NULL;

            gt_strbuf_printf(_out, "<circle cx=\"%.3f\" cy=\"%.3f\" "
                                   "r=\"%.3f\"><title>",
                             ((double)place->x - box[0]) * scale,
                             ((double)place->z - box[1]) * scale,
                             (place->gate ? 0.6 : 1.0) * scale);
            gt_internal_export_xml(_out, (vertex != NULL) ? vertex->title : "");
            gt_strbuf_append(_out, "</title></circle>\n");
        }

        gt_strbuf_append(_out, "</g>\n");
    }

    gt_strbuf_append(_out, "</svg>\n");

    return;
}

/*
gt_internal_export_obj
  A column a cell: its top a hexagon at its height, its six sides down to
a floor one unit below the lowest cell, each vertex colored with the cell's
ground. Vertices are not shared between cells, so each column stands whole.
*/
static void
gt_internal_export_obj(const struct gt_world* _world,
                       struct gt_strbuf*      _out)
{
    uint32_t              count = 0u;
    const struct gt_cell* cells = gt_internal_export_cells(_world, &count);
    double                box[4];
    double                heights[2];

    gt_internal_export_extent(cells, count, box, heights);

    const double floor_y = heights[0] - 1.0;

    gt_strbuf_printf(_out,
                     "# world %08x: %u cells, a column each; y up, heights "
                     "%.9g..%.9g; vertex colors after x y z\n"
                     "o world_%08x\n",
                     (unsigned)_world->hash, (unsigned)count, heights[0],
                     heights[1], (unsigned)_world->hash);

    for (uint32_t i = 0u; i < count; ++i)
    {
        const struct gt_cell* c = &cells[i];
        double                rgb[3];

        gt_internal_export_rgb(c->color, rgb);

        // the top's six corners, then the floor's
        for (int level = 0; level < 2; ++level)
        {
            for (int k = 0; k < 6; ++k)
            {
                gt_strbuf_printf(_out, "v %.9g %.9g %.9g %.4f %.4f %.4f\n",
                                 (double)c->x + GT_EXPORT_CORNER[k][0],
                                 (level == 0) ? (double)c->height : floor_y,
                                 (double)c->z + GT_EXPORT_CORNER[k][1],
                                 rgb[0], rgb[1], rgb[2]);
            }
        }
    }

    for (uint32_t i = 0u; i < count; ++i)
    {
        const unsigned long top = 1ul + 12ul * (unsigned long)i;
        const unsigned long bot = top + 6ul;

        // the top, its normal up: as seen from above, x right and z down,
        // the corners turn clockwise, which is counter-clockwise from +y
        gt_strbuf_printf(_out, "f %lu %lu %lu %lu %lu %lu\n", top + 5ul,
                         top + 4ul, top + 3ul, top + 2ul, top + 1ul, top);

        // each side, its normal out
        for (unsigned long k = 0ul; k < 6ul; ++k)
        {
            const unsigned long n = (k + 1ul) % 6ul;

            gt_strbuf_printf(_out, "f %lu %lu %lu %lu\n", top + k, top + n,
                             bot + n, bot + k);
        }
    }

    return;
}

/*
gt_internal_export_pgm
  Heights as a raster, a pixel each 1/scale units: each pixel is the height
of the cell its center lies in, mapped linearly from the range the header
names onto 1..65535; a pixel in no cell is 0.
*/
static void
gt_internal_export_pgm(const struct gt_world*          _world,
                       const struct gt_export_options* _options,
                       struct gt_strbuf*               _out)
{
    uint32_t              count = 0u;
    const struct gt_cell* cells = gt_internal_export_cells(_world, &count);
    const double          scale = (_options->scale > 0.0) ? _options->scale
                                                          : 4.0;
    double                box[4];
    double                heights[2];

    gt_internal_export_extent(cells, count, box, heights);

    const int32_t width  = (int32_t)((box[2] - box[0]) * scale + 0.5);
    const int32_t height = (int32_t)((box[3] - box[1]) * scale + 0.5);
    const double  span   = (heights[1] > heights[0])
                               ? heights[1] - heights[0]
                               : 1.0;

    gt_strbuf_printf(_out,
                     "P2\n# world %08x: heights %.9g..%.9g as 1..65535; 0 "
                     "is no cell\n# %.9g pixels a unit; the top left at x "
                     "%.9g, z %.9g\n%d %d\n65535\n",
                     (unsigned)_world->hash, heights[0], heights[1], scale,
                     box[0], box[1], (int)width, (int)height);

    for (int32_t y = 0; y < height; ++y)
    {
        for (int32_t x = 0; x < width; ++x)
        {
            const double        wx   = box[0] + ((double)x + 0.5) / scale;
            const double        wz   = box[1] + ((double)y + 0.5) / scale;
            const struct gt_hex hex  = gt_hex_from_world(wx, wz);
            const int32_t       at   = gt_world_cell_at(_world, hex.q, hex.r);
            unsigned            grey = 0u;

            if (at >= 0)
            {
                grey = 1u + (unsigned)(((double)cells[at].height -
                                        heights[0]) / span * 65534.0 + 0.5);
            }

            gt_strbuf_printf(_out, (x + 1 < width) ? "%u " : "%u\n", grey);
        }
    }

    return;
}

/*
gt_internal_export_csv
  A row a cell, under a header naming each column.
*/
static void
gt_internal_export_csv(const struct gt_world* _world,
                       struct gt_strbuf*      _out)
{
    uint32_t              count = 0u;
    const struct gt_cell* cells = gt_internal_export_cells(_world, &count);

    gt_strbuf_append(_out, "q,r,x,z,height,steep,mastery,difficulty,biome,"
                           "flags,color,place,instance\n");

    for (uint32_t i = 0u; i < count; ++i)
    {
        const struct gt_cell* c = &cells[i];

        gt_strbuf_printf(_out, "%d,%d,%.9g,%.9g,%.9g,%.9g,%.9g,%.9g,%s,%u,"
                               "#%06x,%d,",
                         (int)c->q, (int)c->r, (double)c->x, (double)c->z,
                         (double)c->height, (double)c->steep,
                         (double)c->mastery, (double)c->difficulty,
                         gt_biome_name(c->biome), (unsigned)c->flags,
                         (unsigned)(c->color & 0xffffffu), (int)c->place);
        gt_strbuf_append(_out, (c->instance >= 0)
                                   ? gt_world_instance(_world, c->instance)
                                   : "");
        gt_strbuf_append(_out, "\n");
    }

    return;
}


//==============================================================================
// 3.  WRITING
//==============================================================================

int32_t
gt_world_export(const struct gt_world*          _world,
                int32_t                         _form,
                const struct gt_export_options* _options,
                struct gt_strbuf*               _out)
{
    struct gt_export_options none = { 0.0, 0, 0 };
    const struct gt_export_options* options = (_options != NULL) ? _options
                                                                 : &none;

    if ( (_world == NULL) ||
         (_out == NULL) )
    {
        return GT_ERR_ARGUMENT;
    }

    if (_world->cells.count == 0u)
    {
        return GT_ERR_EMPTY;
    }

    switch (_form)
    {
        case GT_EXPORT_SVG:
            gt_internal_export_svg(_world, options, _out);

            return GT_OK;

        case GT_EXPORT_OBJ:
            gt_internal_export_obj(_world, _out);

            return GT_OK;

        case GT_EXPORT_PGM:
            gt_internal_export_pgm(_world, options, _out);

            return GT_OK;

        case GT_EXPORT_CSV:
            gt_internal_export_csv(_world, _out);

            return GT_OK;

        default:
            return GT_ERR_ARGUMENT;
    }
}

int32_t
gt_export_form_of(const char* _name)
{
    static const char* const names[4] = { "svg", "obj", "pgm", "csv" };

    for (int32_t i = 0; (_name != NULL) && (i < 4); ++i)
    {
        if (strcmp(_name, names[i]) == 0)
        {
            return i;
        }
    }

    return -1;
}
