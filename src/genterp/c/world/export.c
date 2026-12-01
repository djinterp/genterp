/*******************************************************************************
* genterp [c]                                                           export.c
*
*   A world as JSON. Cells and props are written as columns, one array a
* field, which is smaller than a record each and what a typed-array reader
* wants anyway; reals to three places.
*
*
* path:      /src/genterp/c/world/export.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.11.10
*                                                            revised: 2026.11.12
*******************************************************************************/

#include "./world_internal.h"  // the world

// std
#include <stdio.h>  // snprintf


// a real to three places, trailing zeros dropped
static void
gt_internal_json_short(struct gt_strbuf* _out,
                       double            _v)
{
    char   text[48];
    int    n = snprintf(text, sizeof(text), "%.3f", _v);

    while ( (n > 1) &&
            (text[n - 1] == '0') )
    {
        text[--n] = '\0';
    }

    if ( (n > 1) &&
         (text[n - 1] == '.') )
    {
        text[--n] = '\0';
    }

    if ( (text[0] == '-') &&
         (text[1] == '0') &&
         (text[2] == '\0') )
    {
        gt_strbuf_append(_out, "0");

        return;
    }

    gt_strbuf_append(_out, text);

    return;
}

#define GT_INTERNAL_COLUMN(name, vec, type, field, real)                       \
    do                                                                         \
    {                                                                          \
        gt_strbuf_append(_out, "\"" name "\":[");                              \
                                                                               \
        for (uint32_t i = 0u; i < (vec).count; ++i)                            \
        {                                                                      \
            const type* e = (const type*)gt_vec_at(&(vec), i);                 \
                                                                               \
            gt_strbuf_append(_out, (i > 0u) ? "," : "");                       \
                                                                               \
            if (real)                                                          \
            {                                                                  \
                gt_internal_json_short(_out, (double)e->field);                \
            }                                                                  \
            else                                                               \
            {                                                                  \
                gt_strbuf_printf(_out, "%lld", (long long)e->field);           \
            }                                                                  \
        }                                                                      \
                                                                               \
        gt_strbuf_append(_out, "]");                                           \
    } while (0)

void
gt_world_json(const struct gt_world* _world,
              struct gt_strbuf*      _out)
{
    const struct gt_graph* g = &_world->graph;

    gt_strbuf_printf(_out, "{\"generation\":%u,\"hash\":\"%08x\","
                     "\"extent\":{\"min_x\":", (unsigned)_world->generation,
                     (unsigned)_world->hash);
    gt_internal_json_short(_out, (double)_world->min_x);
    gt_strbuf_append(_out, ",\"max_x\":");
    gt_internal_json_short(_out, (double)_world->max_x);
    gt_strbuf_append(_out, ",\"min_z\":");
    gt_internal_json_short(_out, (double)_world->min_z);
    gt_strbuf_append(_out, ",\"max_z\":");
    gt_internal_json_short(_out, (double)_world->max_z);
    gt_strbuf_append(_out, ",\"max_height\":");
    gt_internal_json_short(_out, (double)_world->max_height);

    // cells, as columns
    gt_strbuf_append(_out, "},\"cells\":{");
    GT_INTERNAL_COLUMN("q", _world->cells, struct gt_cell, q, 0);
    gt_strbuf_append(_out, ",");
    GT_INTERNAL_COLUMN("r", _world->cells, struct gt_cell, r, 0);
    gt_strbuf_append(_out, ",");
    GT_INTERNAL_COLUMN("height", _world->cells, struct gt_cell, height, 1);
    gt_strbuf_append(_out, ",");
    GT_INTERNAL_COLUMN("flags", _world->cells, struct gt_cell, flags, 0);
    gt_strbuf_append(_out, ",");
    GT_INTERNAL_COLUMN("biome", _world->cells, struct gt_cell, biome, 0);
    gt_strbuf_append(_out, ",");
    GT_INTERNAL_COLUMN("color", _world->cells, struct gt_cell, color, 0);
    gt_strbuf_append(_out, ",");
    GT_INTERNAL_COLUMN("place", _world->cells, struct gt_cell, place, 0);
    gt_strbuf_append(_out, ",");
    GT_INTERNAL_COLUMN("slot", _world->cells, struct gt_cell, slot, 0);
    gt_strbuf_append(_out, ",");
    GT_INTERNAL_COLUMN("area", _world->cells, struct gt_cell, area, 0);

    // each cell's water level and feature
    gt_strbuf_append(_out, ",\"level\":[");

    for (uint32_t i = 0u; i < _world->levels.count; ++i)
    {
        gt_strbuf_append(_out, (i > 0u) ? "," : "");
        gt_internal_json_short(_out,
                               (double)((const float*)_world->levels.data)[i]);
    }

    gt_strbuf_append(_out, "],\"feature\":[");

    for (uint32_t i = 0u; i < _world->cell_features.count; ++i)
    {
        gt_strbuf_printf(_out, "%s%d", (i > 0u) ? "," : "",
                         (int)((const int32_t*)_world->cell_features.data)[i]);
    }

    gt_strbuf_append(_out, "]");

    // places
    gt_strbuf_append(_out, "},\"places\":[");

    for (uint32_t p = 0u; p < _world->places.count; ++p)
    {
        const struct gt_place* pl = (const struct gt_place*)gt_vec_at(
                                        &_world->places, p);

        gt_strbuf_append(_out, (p > 0u) ? ",{\"name\":" : "{\"name\":");
        gt_strbuf_json_string(_out, gt_graph_vertex(g, pl->vertex)->instance);
        gt_strbuf_printf(_out, ",\"vertex\":%d,\"q\":%d,\"r\":%d,\"height\":",
                         (int)pl->vertex, (int)pl->q, (int)pl->r);
        gt_internal_json_short(_out, (double)pl->height);
        gt_strbuf_printf(_out, ",\"radius\":%d,\"rank\":%d,\"area\":%d,"
                         "\"gate\":%s,\"biome\":", (int)pl->radius,
                         (int)pl->rank, (int)pl->area,
                         pl->gate ? "true" : "false");
        gt_strbuf_json_string(_out, gt_biome_name(pl->biome));
        gt_strbuf_append(_out, ",\"slots\":[");

        for (int32_t k = 0; k < pl->slot_count; ++k)
        {
            gt_strbuf_printf(_out, "%s%d", (k > 0) ? "," : "",
                             (int)*(const int32_t*)gt_vec_at(
                                 &_world->slots,
                                 (uint32_t)(pl->first_slot + k)));
        }

        gt_strbuf_append(_out, "]}");
    }

    // roads, each with its points
    gt_strbuf_append(_out, "],\"roads\":[");

    for (uint32_t r = 0u; r < _world->roads.count; ++r)
    {
        const struct gt_road* road = (const struct gt_road*)gt_vec_at(
                                         &_world->roads, r);

        gt_strbuf_printf(_out, "%s{\"edge\":%d,\"from\":%d,\"to\":%d,"
                         "\"alt\":%s,\"points\":[", (r > 0u) ? "," : "",
                         (int)road->edge, (int)road->from, (int)road->to,
                         road->alt ? "true" : "false");

        for (int32_t k = 0; k < road->point_count; ++k)
        {
            const float* pt = (const float*)gt_vec_at(
                                  &_world->points,
                                  (uint32_t)(road->first_point + k));

            for (int j = 0; j < 3; ++j)
            {
                gt_strbuf_append(_out, ( (k > 0) || (j > 0) ) ? "," : "");
                gt_internal_json_short(_out, (double)pt[j]);
            }
        }

        gt_strbuf_append(_out, "]}");
    }

    // props, as columns
    gt_strbuf_append(_out, "],\"props\":{");
    GT_INTERNAL_COLUMN("type", _world->props, struct gt_prop, type, 0);
    gt_strbuf_append(_out, ",");
    GT_INTERNAL_COLUMN("x", _world->props, struct gt_prop, x, 1);
    gt_strbuf_append(_out, ",");
    GT_INTERNAL_COLUMN("y", _world->props, struct gt_prop, y, 1);
    gt_strbuf_append(_out, ",");
    GT_INTERNAL_COLUMN("z", _world->props, struct gt_prop, z, 1);
    gt_strbuf_append(_out, ",");
    GT_INTERNAL_COLUMN("scale", _world->props, struct gt_prop, scale, 1);
    gt_strbuf_append(_out, ",");
    GT_INTERNAL_COLUMN("rotation", _world->props, struct gt_prop, rotation,
                       1);

    // areas
    gt_strbuf_append(_out, "},\"areas\":[");

    for (uint32_t a = 0u; a < _world->areas.count; ++a)
    {
        const struct gt_area* area = (const struct gt_area*)gt_vec_at(
                                         &_world->areas, a);

        gt_strbuf_append(_out, (a > 0u) ? ",{\"name\":" : "{\"name\":");
        gt_strbuf_json_string(_out, gt_graph_vertex(g, area->vertex)->instance);
        gt_strbuf_append(_out, ",\"biome\":");
        gt_strbuf_json_string(_out, gt_biome_name(area->biome));
        gt_strbuf_append(_out, ",\"tier\":");
        gt_internal_json_short(_out, (double)area->tier);
        gt_strbuf_append(_out, "}");
    }

    // routes and stations
    gt_strbuf_append(_out, "],\"routes\":[");

    for (uint32_t r = 0u; r < _world->routes.count; ++r)
    {
        const struct gt_route* route = (const struct gt_route*)gt_vec_at(
                                           &_world->routes, r);

        gt_strbuf_printf(_out, "%s{\"edge\":%d,\"from\":%d,\"to\":%d,"
                         "\"line\":%d,\"offset\":%d,\"points\":[",
                         (r > 0u) ? "," : "", (int)route->edge,
                         (int)route->from, (int)route->to, (int)route->line,
                         (int)route->offset);

        for (int32_t k = 0; k < route->point_count; ++k)
        {
            const float* pt = (const float*)gt_vec_at(
                                  &_world->route_points,
                                  (uint32_t)(route->first_point + k));

            gt_strbuf_append(_out, (k > 0) ? "," : "");
            gt_internal_json_short(_out, (double)pt[0]);
            gt_strbuf_append(_out, ",");
            gt_internal_json_short(_out, (double)pt[1]);
        }

        gt_strbuf_append(_out, "]}");
    }

    gt_strbuf_append(_out, "],\"stations\":[");

    for (uint32_t s = 0u; s < _world->stations.count; ++s)
    {
        const float* st = (const float*)gt_vec_at(&_world->stations, s);

        gt_strbuf_append(_out, (s > 0u) ? "," : "");
        gt_internal_json_short(_out, (double)st[0]);
        gt_strbuf_append(_out, ",");
        gt_internal_json_short(_out, (double)st[1]);
    }

    // the cosmos: bodies with their names, facets and asteroids as
    // columns, landings and lanes
    gt_strbuf_printf(_out, "],\"cosmos\":{\"home\":%d,\"bodies\":[",
                     (int)_world->home);

    for (uint32_t b = 0u; b < _world->bodies.count; ++b)
    {
        const struct gt_body* body = (const struct gt_body*)gt_vec_at(
                                         &_world->bodies, b);
        char                  name[128];

        (void)gt_world_body_name(_world, (int32_t)b, name, sizeof(name));
        gt_strbuf_printf(_out, "%s{\"name\":", (b > 0u) ? "," : "");
        gt_strbuf_json_string(_out, name);
        gt_strbuf_printf(_out, ",\"kind\":%d,\"type\":%d,\"parent\":%d,"
                         "\"system\":%d,\"area\":%d,\"flags\":%u,"
                         "\"tessellation\":%d,\"resolution\":%d,"
                         "\"first_facet\":%d,\"facet_count\":%d,"
                         "\"radius\":",
                         (int)body->kind, (int)body->type, (int)body->parent,
                         (int)body->system, (int)body->area,
                         (unsigned)body->flags, (int)body->tessellation,
                         (int)body->resolution, (int)body->first_facet,
                         (int)body->facet_count);
        gt_internal_json_short(_out, (double)body->radius);
        gt_strbuf_append(_out, ",\"orbit\":");
        gt_internal_json_short(_out, (double)body->orbit);
        gt_strbuf_append(_out, ",\"period\":");
        gt_internal_json_short(_out, (double)body->period);
        gt_strbuf_append(_out, ",\"day\":");
        gt_internal_json_short(_out, (double)body->day);
        gt_strbuf_printf(_out, ",\"color\":\"#%06x\"}",
                         (unsigned)body->color);
    }

    gt_strbuf_append(_out, "],\"facets\":{");
    GT_INTERNAL_COLUMN("body", _world->facets, struct gt_facet, body, 0);
    gt_strbuf_append(_out, ",");
    GT_INTERNAL_COLUMN("x", _world->facets, struct gt_facet, x, 1);
    gt_strbuf_append(_out, ",");
    GT_INTERNAL_COLUMN("y", _world->facets, struct gt_facet, y, 1);
    gt_strbuf_append(_out, ",");
    GT_INTERNAL_COLUMN("z", _world->facets, struct gt_facet, z, 1);
    gt_strbuf_append(_out, ",");
    GT_INTERNAL_COLUMN("height", _world->facets, struct gt_facet, height, 1);
    gt_strbuf_append(_out, ",");
    GT_INTERNAL_COLUMN("place", _world->facets, struct gt_facet, place, 0);
    gt_strbuf_append(_out, ",");
    GT_INTERNAL_COLUMN("slot", _world->facets, struct gt_facet, slot, 0);
    gt_strbuf_append(_out, ",");
    GT_INTERNAL_COLUMN("flags", _world->facets, struct gt_facet, flags, 0);
    gt_strbuf_append(_out, ",");
    GT_INTERNAL_COLUMN("color", _world->facets, struct gt_facet, color, 0);
    gt_strbuf_append(_out, "},\"landings\":[");

    for (uint32_t l = 0u; l < _world->landings.count; ++l)
    {
        const struct gt_landing* landing = (const struct gt_landing*)
                                           gt_vec_at(&_world->landings, l);

        gt_strbuf_printf(_out, "%s{\"place\":%d,\"body\":%d,\"facet\":%d,"
                         "\"orbit\":%s}", (l > 0u) ? "," : "",
                         (int)landing->place, (int)landing->body,
                         (int)landing->facet,
                         landing->orbit ? "true" : "false");
    }

    gt_strbuf_append(_out, "],\"lanes\":[");

    for (uint32_t l = 0u; l < _world->lanes.count; ++l)
    {
        const struct gt_lane* lane = (const struct gt_lane*)gt_vec_at(
                                         &_world->lanes, l);

        gt_strbuf_printf(_out, "%s{\"edge\":%d,\"from\":%d,\"to\":%d,"
                         "\"from_body\":%d,\"to_body\":%d,\"points\":%d}",
                         (l > 0u) ? "," : "", (int)lane->edge,
                         (int)lane->from, (int)lane->to,
                         (int)lane->from_body, (int)lane->to_body,
                         (int)lane->point_count);
    }

    gt_strbuf_printf(_out, "],\"asteroids\":%u}",
                     (unsigned)_world->asteroids.count);

    // the layout's trails, as hexes
    static const char* const TRAIL_KINDS[GT_TRAIL_KINDS] =
    {
        "trunk", "side", "cross", "shortcut", "spur", "through"
    };

    gt_strbuf_append(_out, ",\"trails\":[");

    for (uint32_t t = 0u; t < _world->trails.count; ++t)
    {
        const struct gt_trail* tr = (const struct gt_trail*)gt_vec_at(
                                        &_world->trails, t);

        gt_strbuf_printf(_out, "%s{\"from\":%d,\"to\":%d,\"edge\":%d,"
                         "\"kind\":\"%s\",\"hexes\":[",
                         (t > 0u) ? "," : "", (int)tr->from, (int)tr->to,
                         (int)tr->edge,
                         ( (tr->kind >= 0) && (tr->kind < GT_TRAIL_KINDS) )
                             ? TRAIL_KINDS[tr->kind] : "?");

        for (int32_t i = 0; i < tr->hex_count; ++i)
        {
            const int32_t* h = (const int32_t*)gt_vec_at(
                                   &_world->trail_hexes,
                                   (uint32_t)(tr->first_hex + i));

            gt_strbuf_printf(_out, "%s[%d,%d]", (i > 0) ? "," : "",
                             (int)h[0], (int)h[1]);
        }

        gt_strbuf_append(_out, "]}");
    }

    // the wilds' features, named
    gt_strbuf_append(_out, "],\"features\":[");

    for (uint32_t k = 0u; k < _world->features.count; ++k)
    {
        const struct gt_feature* f = (const struct gt_feature*)gt_vec_at(
                                         &_world->features, k);
        char                     name[96];

        gt_world_feature_name(_world, (int32_t)k, name, sizeof(name));
        gt_strbuf_printf(_out, "%s{\"kind\":\"%s\",\"name\":",
                         (k > 0u) ? "," : "",
                         gt_feature_kind_name(f->kind)
                             ? gt_feature_kind_name(f->kind) : "?");
        gt_strbuf_json_string(_out, name);
        gt_strbuf_printf(_out, ",\"cell\":%d,\"end\":%d,\"area\":%d,"
                         "\"cells\":%d,\"size\":", (int)f->cell,
                         (int)f->end, (int)f->area, (int)f->cell_count);
        gt_internal_json_short(_out, (double)f->size);
        gt_strbuf_append(_out, ",\"level\":");
        gt_internal_json_short(_out, (double)f->level);
        gt_strbuf_append(_out, "}");
    }

    gt_strbuf_append(_out, "]}");

    return;
}
