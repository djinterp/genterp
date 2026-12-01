/*******************************************************************************
* genterp [tests][ui]                                            scene_tests.cpp
*
*   The scene (inc/genterp/tools/ui/scene.hpp), over a grown world: the map a
* hexagon a cell, each regular and to scale, and every cell picked back from
* its own center; the orbit framed by djinterp's camera, a top a cell, its
* faces far to near, the highest cell picked back through the camera's ray;
* the same list for the same world; and the SVG it writes.
*
*     scene_tests TEMPLATE [SHOTS_DIR]
*
*   With SHOTS_DIR, the map and the orbit are written there as SVG.
*
*
* path:      /tests/genterp/tools/ui/scene_tests.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.11.23
*******************************************************************************/

// std
#include <cmath>    // std::sqrt, std::fabs
#include <cstdio>   // std::printf, std::fopen
#include <string>   // std::string
// genterp
#include "../../../../inc/genterp/tools/cli/session.h"  // gt_cli_session
#include "../../../../inc/genterp/tools/ui/scene.hpp"         // draw_world


namespace
{

int g_passed = 0;
int g_failed = 0;

void
check(const char* _name,
      bool        _ok)
{
    std::printf("  %-52s %s\n", _name, _ok ? "PASS" : "FAIL");
    (_ok ? g_passed : g_failed) += 1;

    return;
}

// a polygon's area by its corners, and its first side's length
double
area_of(const gt::ui::draw_item& _item)
{
    double twice = 0.0;

    for (std::size_t k = 0u; k < _item.points.size(); ++k)
    {
        const auto& a = _item.points[k];
        const auto& b = _item.points[(k + 1u) % _item.points.size()];

        twice += a[0] * b[1] - b[0] * a[1];
    }

    return std::fabs(twice) * 0.5;
}

double
side_of(const gt::ui::draw_item& _item)
{
    const double dx = _item.points[1][0] - _item.points[0][0];
    const double dy = _item.points[1][1] - _item.points[0][1];

    return std::sqrt(dx * dx + dy * dy);
}

void
write(const std::string& _path,
      const std::string& _text)
{
    FILE* out = std::fopen(_path.c_str(), "wb");

    if (out != nullptr)
    {
        std::fputs(_text.c_str(), out);
        std::fclose(out);
    }

    return;
}

}  // namespace


int
main(int    _argc,
     char** _argv)
{
    if (_argc < 2)
    {
        std::fprintf(stderr, "usage: scene_tests TEMPLATE [SHOTS_DIR]\n");

        return 2;
    }

    gt_cli_session session;
    char           message[384];

    if ( (gt_cli_session_init(&session, nullptr, message, sizeof(message)) !=
          GT_OK) ||
         (gt_cli_session_load(&session, _argv[1], message,
                              sizeof(message)) != GT_OK) ||
         (gt_cli_session_bind(&session, nullptr, 0u) != 0) ||
         (gt_cli_session_grow(&session) != GT_OK) )
    {
        std::fprintf(stderr, "scene_tests: %s\n", message);

        return 2;
    }

    const gt_world& world = session.world;
    const gt_cell*  cells = static_cast<const gt_cell*>(world.cells.data);
    const uint32_t  count = world.cells.count;

    std::printf("scene\n");

    // the map
    {
        gt::ui::view map;

        map.how = gt::ui::view::mode::map;

        const gt::ui::draw_list list  = gt::ui::draw_world(world, map);
        uint32_t                hexes = 0u;
        double                  low   = 1.0e300;
        double                  high  = 0.0;

        for (const gt::ui::draw_item& item : list.items)
        {
            if ( (item.what == gt::ui::draw_item::kind::polygon) &&
                 (item.points.size() == 6u) )
            {
                const double s     = side_of(item);
                const double ratio = area_of(item) / (s * s);

                low  = (ratio < low) ? ratio : low;
                high = (ratio > high) ? ratio : high;
                ++hexes;
            }
        }

        check("the map: a hexagon a cell", hexes == count);
        check("each regular: area / side^2 = 3 sqrt(3) / 2, to 1e-9",
              (std::fabs(low - 1.5 * std::sqrt(3.0)) < 1e-9) &&
              (std::fabs(high - 1.5 * std::sqrt(3.0)) < 1e-9));

        // every cell picked back from its own center
        uint32_t back = 0u;

        for (uint32_t i = 0u; i < count; ++i)
        {
            const gt::ui::draw_item& item = list.items[i];
            double                   x    = 0.0;
            double                   y    = 0.0;

            for (const auto& p : item.points)
            {
                x += p[0] / 6.0;
                y += p[1] / 6.0;
            }

            back += (gt::ui::pick(world, map, x, y) ==
                     static_cast<int32_t>(i)) ? 1u : 0u;
        }

        check("every cell picked back from its center", back == count);
        check("a pixel off the world picks nothing",
              gt::ui::pick(world, map, 0.0, 0.0) == -1);

        // the same list twice; the SVG a polygon an item
        const std::string svg = gt::ui::svg_of(list, "map");

        check("the same world draws the same map",
              svg == gt::ui::svg_of(gt::ui::draw_world(world, map), "map"));

        std::size_t polygons = 0u;

        for (std::size_t at = svg.find("<polygon "); at != std::string::npos;
             at = svg.find("<polygon ", at + 1u))
        {
            ++polygons;
        }

        check("its SVG holds a polygon a cell", polygons == count);
        check("and a circle a place",
              svg.find("<circle ") != std::string::npos);

        if (_argc > 2)
        {
            write(std::string(_argv[2]) + "/scene_map.svg", svg);
        }
    }

    // the orbit
    {
        gt::ui::view orbit;

        orbit.how = gt::ui::view::mode::orbit;

        const gt::ui::draw_list list   = gt::ui::draw_world(world, orbit);
        uint32_t                tops   = 0u;
        bool                    inside = true;
        bool                    sorted = true;
        double                  last   = 1.0e300;

        for (const gt::ui::draw_item& item : list.items)
        {
            if (item.what != gt::ui::draw_item::kind::polygon)
            {
                continue;
            }

            tops += (item.points.size() == 6u) ? 1u : 0u;
            sorted = sorted && (item.depth <= last);
            last   = item.depth;

            for (const auto& p : item.points)
            {
                inside = inside && (p[0] >= -1.0) && (p[0] <= list.width + 1) &&
                         (p[1] >= -1.0) && (p[1] <= list.height + 1);
            }
        }

        check("the orbit: a top a cell, all facing the eye", tops == count);
        check("framed by the camera: every corner in the view", inside);
        check("drawn far to near", sorted);

        // the highest cell, picked back through the camera's ray from its
        // top's center
        uint32_t highest = 0u;

        for (uint32_t i = 1u; i < count; ++i)
        {
            highest = (cells[i].height > cells[highest].height) ? i : highest;
        }

        const gt::ui::draw_item* top = nullptr;

        for (const gt::ui::draw_item& item : list.items)
        {
            if ( (item.cell == static_cast<int32_t>(highest)) &&
                 (item.points.size() == 6u) )
            {
                top = &item;
            }
        }

        double x = 0.0;
        double y = 0.0;

        for (std::size_t k = 0u; (top != nullptr) && (k < 6u); ++k)
        {
            x += top->points[k][0] / 6.0;
            y += top->points[k][1] / 6.0;
        }

        const int32_t picked = gt::ui::pick(world, orbit, x, y);

        check("the highest cell picked back through the camera's ray",
              (picked >= 0) &&
              (cells[picked].height == cells[highest].height));

        if (_argc > 2)
        {
            write(std::string(_argv[2]) + "/scene_orbit.svg",
                  gt::ui::svg_of(list, "orbit"));
        }
    }

    gt_cli_session_free(&session);
    std::printf("\npassed: %d   failed: %d\n", g_passed, g_failed);

    return (g_failed == 0) ? 0 : 1;
}
