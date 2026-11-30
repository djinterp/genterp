/*******************************************************************************
* genterp [ui]                                                         scene.cpp
*
*   A grown world drawn through djinterp's geometry and render3d
* (scene.hpp).
*
*
* path:      /src/genterp/tools/ui/scene.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.11.23
*******************************************************************************/

// std
#include <algorithm>  // std::stable_sort, std::min, std::max
#include <cmath>      // std::sqrt
#include <cstdio>     // std::snprintf
#include <string>     // std::string
#include <vector>     // std::vector
// djinterp
#include <djinterp/cpp/modules/math/geometry/named_2d.hpp>  // regular_polygon
#include <djinterp/cpp/modules/render/render.hpp>           // camera
// genterp
#include "../../../../inc/genterp/c/core/hex.h"      // gt_hex_from_world
#include "../../../../inc/genterp/c/graph/graph.h"   // gt_vertex
#include "../../../../inc/genterp/tools/ui/scene.hpp"      // draw_world


namespace gt
{
namespace ui
{

namespace
{

namespace dm = ::djinterp::math;
namespace r3 = ::djinterp::render3d;

typedef dm::cartesian<2, double>        car2;
typedef car2::point_type                p2;
typedef dm::linalg::vector<double, 3>   vec3;
typedef dm::regular_polygon<car2, 6>    hexagon;

const double pi = 3.14159265358979323846;

// a cell's hexagon: djinterp's regular hexagon of circumradius 1, turned a
// twelfth, so its corners are genterp's pointy-top grid's (core/hex.h)
hexagon
hex_of(double _x,
       double _z)
{
    return hexagon(p2(_x, _z), 1.0, pi / 6.0);
}

// what the world spans: x and z with every corner, and its heights
struct extent
{
    double x0 =  1.0e300;
    double x1 = -1.0e300;
    double z0 =  1.0e300;
    double z1 = -1.0e300;
    double h0 =  1.0e300;
    double h1 = -1.0e300;
};

extent
extent_of(const gt_world& _world)
{
    const gt_cell* cells = static_cast<const gt_cell*>(_world.cells.data);
    extent         e;

    for (uint32_t i = 0u; i < _world.cells.count; ++i)
    {
        e.x0 = std::min(e.x0, static_cast<double>(cells[i].x) - 1.0);
        e.x1 = std::max(e.x1, static_cast<double>(cells[i].x) + 1.0);
        e.z0 = std::min(e.z0, static_cast<double>(cells[i].z) - 1.0);
        e.z1 = std::max(e.z1, static_cast<double>(cells[i].z) + 1.0);
        e.h0 = std::min(e.h0, static_cast<double>(cells[i].height));
        e.h1 = std::max(e.h1, static_cast<double>(cells[i].height));
    }

    return e;
}

// a color times a factor, each channel held to a byte
uint32_t
scaled(uint32_t _color,
       double   _factor)
{
    auto channel = [&](int _shift)
    {
        const double v = static_cast<double>((_color >> _shift) & 0xffu) *
                         _factor;

        return static_cast<uint32_t>(std::min(255.0, std::max(0.0, v)) + 0.5);
    };

    return (channel(16) << 16) | (channel(8) << 8) | channel(0);
}

// a color mixed toward another
uint32_t
mixed(uint32_t _a,
      uint32_t _b,
      double   _t)
{
    auto channel = [&](int _shift)
    {
        const double a = static_cast<double>((_a >> _shift) & 0xffu);
        const double b = static_cast<double>((_b >> _shift) & 0xffu);

        return static_cast<uint32_t>(a + (b - a) * _t + 0.5);
    };

    return (channel(16) << 16) | (channel(8) << 8) | channel(0);
}

// a cell's color on the map: its ground, tinted by height and water as the
// world's SVG form tints it (world/forms.h)
uint32_t
map_color(const gt_cell& _cell,
          const extent&  _e,
          bool           _shade)
{
    const uint32_t ground = _cell.color & 0xffffffu;

    if (!_shade)
    {
        return ground;
    }

    const double   span = (_e.h1 > _e.h0) ? _e.h1 - _e.h0 : 1.0;
    const uint32_t lit  = scaled(ground, 0.75 + 0.25 *
                                             (_cell.height - _e.h0) / span);

    return ( (_cell.flags & GT_CELL_WATER) != 0u )
               ? mixed(lit, 0x3a6ea5u, 0.6)
               : lit;
}

// the cell a world point lies in, or -1
int32_t
cell_at(const gt_world& _world,
        double          _x,
        double          _z)
{
    const gt_hex hex = gt_hex_from_world(_x, _z);

    return gt_world_cell_at(&_world, hex.q, hex.r);
}

// the map's transform: world to pixels, to scale, centred
struct map_frame
{
    double scale = 1.0;
    double ox    = 0.0;
    double oy    = 0.0;
    extent e;

    std::array<double, 2>
    to_pixel(double _x,
             double _z) const
    {
        return { ox + (_x - e.x0) * scale, oy + (_z - e.z0) * scale };
    }
};

map_frame
map_frame_of(const gt_world& _world,
             const view&     _view)
{
    map_frame f;

    f.e = extent_of(_world);

    const double w = f.e.x1 - f.e.x0;
    const double h = f.e.z1 - f.e.z0;

    f.scale = 0.96 * std::min(_view.width / w, _view.height / h);
    f.ox    = 0.5 * (_view.width - w * f.scale);
    f.oy    = 0.5 * (_view.height - h * f.scale);

    return f;
}

// the orbit's camera, framing the world's columns
struct orbit_frame
{
    r3::camera<double>   camera;
    r3::viewport<double> port;
    extent               e;
    double               floor = 0.0;
    double               lift  = 1.0;
};

orbit_frame
orbit_frame_of(const gt_world& _world,
               const view&     _view)
{
    orbit_frame f;

    f.e     = extent_of(_world);
    f.lift  = _view.lift;
    f.floor = (f.e.h0 - 1.0) * f.lift;
    f.port  = r3::viewport<double>(_view.width, _view.height);
    f.camera.set_viewport(f.port);
    f.camera.m_yaw   = _view.yaw;
    f.camera.m_pitch = _view.pitch;
    f.camera.frame(dm::aabb<3, double>(vec3(f.e.x0, f.floor, f.e.z0),
                                       vec3(f.e.x1, f.e.h1 * f.lift, f.e.z1)),
                   1.02);

    // framed by its bounding sphere, a long world is small in the view:
    // brought in until what it shows of its columns fills nine tenths of
    // the view, and centred, a few times over (the projection is not
    // linear in the distance)
    const gt_cell* cells = static_cast<const gt_cell*>(_world.cells.data);
    const double   slope = 2.0 * std::tan(0.5 * f.camera.m_fov_y);

    for (int pass = 0; pass < 4; ++pass)
    {
        double x0 = 1.0e300;
        double x1 = -1.0e300;
        double y0 = 1.0e300;
        double y1 = -1.0e300;

        for (uint32_t i = 0u; i < _world.cells.count; ++i)
        {
            for (int level = 0; level < 2; ++level)
            {
                const double y = level ? cells[i].height * f.lift : f.floor;

                for (int k = 0; k < 4; ++k)
                {
                    const vec3 s = f.camera.project(
                        vec3(cells[i].x + ((k & 1) ? 1.0 : -1.0), y,
                             cells[i].z + ((k & 2) ? 1.0 : -1.0)), f.port);

                    x0 = std::min(x0, s[0]);
                    x1 = std::max(x1, s[0]);
                    y0 = std::min(y0, s[1]);
                    y1 = std::max(y1, s[1]);
                }
            }
        }

        const double fill = std::max((x1 - x0) / _view.width,
                                     (y1 - y0) / _view.height) / 0.9;

        f.camera.pan((0.5 * (x0 + x1) - 0.5 * _view.width) /
                         _view.height * slope,
                     -(0.5 * (y0 + y1) - 0.5 * _view.height) /
                         _view.height * slope);

        if (fill > 0.0)
        {
            f.camera.zoom(fill);
        }
    }

    return f;
}

// a title for a place: its vertex's
std::string
place_title(const gt_world& _world,
            const gt_place& _place)
{
    const gt_vertex* vertices =
        static_cast<const gt_vertex*>(_world.graph.vertices.data);

    return ( (_place.vertex >= 0) &&
             (static_cast<uint32_t>(_place.vertex) <
              _world.graph.vertices.count) &&
             (vertices[_place.vertex].title != nullptr) )
               ? vertices[_place.vertex].title
               : std::string();
}

// the map
draw_list
draw_map(const gt_world& _world,
         const view&     _view)
{
    const gt_cell*  cells = static_cast<const gt_cell*>(_world.cells.data);
    const map_frame f     = map_frame_of(_world, _view);
    draw_list       out;

    out.width  = _view.width;
    out.height = _view.height;

    for (uint32_t i = 0u; i < _world.cells.count; ++i)
    {
        const hexagon hex = hex_of(cells[i].x, cells[i].z);
        draw_item     item;

        item.fill   = map_color(cells[i], f.e, _view.shade);
        item.stroke = item.fill;
        item.cell   = static_cast<int32_t>(i);

        for (std::size_t k = 0u; k < 6u; ++k)
        {
            const p2 v = hex.vertex(k);

            item.points.push_back(f.to_pixel(v[0], v[1]));
        }

        out.items.push_back(std::move(item));
    }

    if (_view.places)
    {
        const gt_road*  roads  = static_cast<const gt_road*>(_world.roads.data);
        const float*    points = static_cast<const float*>(_world.points.data);
        const gt_place* places =
            static_cast<const gt_place*>(_world.places.data);

        for (uint32_t i = 0u; i < _world.roads.count; ++i)
        {
            draw_item line;

            line.what   = draw_item::kind::polyline;
            line.stroke = 0x3b2f23u;
            line.width  = 1.5;

            for (int32_t p = 0; p < roads[i].point_count; ++p)
            {
                const float* at = &points[3 * (roads[i].first_point + p)];

                line.points.push_back(f.to_pixel(at[0], at[2]));
            }

            out.items.push_back(std::move(line));
        }

        for (uint32_t i = 0u; i < _world.places.count; ++i)
        {
            draw_item dot;

            dot.what   = draw_item::kind::circle;
            dot.points.push_back(f.to_pixel(places[i].x, places[i].z));
            dot.radius = (places[i].gate ? 0.6 : 1.0) * f.scale;
            dot.fill   = 0xffffffu;
            dot.stroke = 0x000000u;
            dot.width  = 1.0;
            dot.cell   = cell_at(_world, places[i].x, places[i].z);
            dot.text   = place_title(_world, places[i]);
            out.items.push_back(std::move(dot));
        }
    }

    return out;
}

// the orbit: a column a cell, its top and the sides higher than the
// neighbour beside them, each kept where it faces the eye, lit, and drawn
// far to near
draw_list
draw_orbit(const gt_world& _world,
           const view&     _view)
{
    const gt_cell*    cells = static_cast<const gt_cell*>(_world.cells.data);
    const orbit_frame f     = orbit_frame_of(_world, _view);
    const vec3        eye   = f.camera.eye();
    const vec3        light = dm::linalg::normalize(vec3(-0.45, 1.0, -0.3));
    draw_list         out;

    out.width  = _view.width;
    out.height = _view.height;

    // a face: its corners projected, its depth their mean, kept when it
    // turns toward the eye
    auto face = [&](const std::vector<vec3>& _corners,
                    const vec3&              _normal,
                    uint32_t                 _color,
                    int32_t                  _cell)
    {
        draw_item item;
        double    depth = 0.0;
        vec3      middle(0.0, 0.0, 0.0);

        for (const vec3& c : _corners)
        {
            middle = middle + c * (1.0 / static_cast<double>(_corners.size()));
        }

        if (dm::linalg::dot(_normal, eye - middle) <= 0.0)
        {
            return;
        }

        for (const vec3& c : _corners)
        {
            const vec3 s = f.camera.project(c, f.port);

            item.points.push_back({ s[0], s[1] });
            depth += s[2];
        }

        const double lit = _view.shade
                               ? 0.55 + 0.45 * std::max(0.0,
                                     dm::linalg::dot(_normal, light))
                               : 1.0;

        item.fill   = scaled(_color, lit);
        item.stroke = item.fill;
        item.depth  = depth / static_cast<double>(_corners.size());
        item.cell   = _cell;
        out.items.push_back(std::move(item));
    };

    for (uint32_t i = 0u; i < _world.cells.count; ++i)
    {
        const gt_cell& cell   = cells[i];
        const hexagon  hex    = hex_of(cell.x, cell.z);
        const double   top    = cell.height * f.lift;
        uint32_t       ground = cell.color & 0xffffffu;

        if ((cell.flags & GT_CELL_WATER) != 0u)
        {
            ground = mixed(ground, 0x3a6ea5u, 0.6);
        }

        std::vector<vec3> corners;

        for (std::size_t k = 0u; k < 6u; ++k)
        {
            const p2 v = hex.vertex(k);

            corners.push_back(vec3(v[0], top, v[1]));
        }

        face(corners, vec3(0.0, 1.0, 0.0), ground, static_cast<int32_t>(i));

        // a side shows only above the neighbour across it
        for (std::size_t k = 0u; k < 6u; ++k)
        {
            const vec3   a   = corners[k];
            const vec3   b   = corners[(k + 1u) % 6u];
            const double mx  = 0.5 * (a[0] + b[0]);
            const double mz  = 0.5 * (a[2] + b[2]);
            const double nx  = 2.0 * mx - cell.x;
            const double nz  = 2.0 * mz - cell.z;
            const int32_t at = cell_at(_world, nx, nz);
            const double under = (at >= 0) ? cells[at].height * f.lift
                                           : f.floor;

            if (under >= top)
            {
                continue;
            }

            const vec3 normal = dm::linalg::normalize(
                                    vec3(mx - cell.x, 0.0, mz - cell.z));

            face({ a, b, vec3(b[0], under, b[2]), vec3(a[0], under, a[2]) },
                 normal, scaled(ground, 0.8), static_cast<int32_t>(i));
        }
    }

    std::stable_sort(out.items.begin(), out.items.end(),
                     [](const draw_item& _a, const draw_item& _b)
                     {
                         return _a.depth > _b.depth;
                     });

    if (_view.places)
    {
        const gt_place* places =
            static_cast<const gt_place*>(_world.places.data);

        for (uint32_t i = 0u; i < _world.places.count; ++i)
        {
            const int32_t at  = cell_at(_world, places[i].x, places[i].z);
            const double  top = (at >= 0) ? cells[at].height * f.lift
                                          : places[i].height * f.lift;
            const vec3    s   = f.camera.project(vec3(places[i].x, top,
                                                      places[i].z), f.port);
            draw_item     dot;

            dot.what   = draw_item::kind::circle;
            dot.points.push_back({ s[0], s[1] });
            dot.radius = places[i].gate ? 2.5 : 4.0;
            dot.fill   = 0xffffffu;
            dot.stroke = 0x000000u;
            dot.width  = 1.0;
            dot.depth  = s[2];
            dot.cell   = at;
            dot.text   = place_title(_world, places[i]);
            out.items.push_back(std::move(dot));
        }
    }

    return out;
}

// a pixel of the orbit: the nearest top the camera's ray meets
int32_t
pick_orbit(const gt_world& _world,
           const view&     _view,
           double          _x,
           double          _y)
{
    const gt_cell*    cells = static_cast<const gt_cell*>(_world.cells.data);
    const orbit_frame f     = orbit_frame_of(_world, _view);
    const auto        ray   = f.camera.pick_ray(_x, _y, f.port);
    int32_t           best  = -1;
    double            near  = 1.0e300;

    if (ray.m_direction[1] == 0.0)
    {
        return -1;
    }

    for (uint32_t i = 0u; i < _world.cells.count; ++i)
    {
        const double t = (cells[i].height * f.lift - ray.m_origin[1]) /
                         ray.m_direction[1];

        if ( (t <= 0.0) ||
             (t >= near) )
        {
            continue;
        }

        const double px = ray.m_origin[0] + t * ray.m_direction[0];
        const double pz = ray.m_origin[2] + t * ray.m_direction[2];

        if (hex_of(cells[i].x, cells[i].z).contains(p2(px, pz)))
        {
            near = t;
            best = static_cast<int32_t>(i);
        }
    }

    return best;
}

// a color as SVG writes it
std::string
hex_color(uint32_t _color)
{
    char out[8];

    std::snprintf(out, sizeof(out), "#%06x", _color & 0xffffffu);

    return out;
}

// text in an SVG element
std::string
escaped(const std::string& _text)
{
    std::string out;

    for (const char c : _text)
    {
        switch (c)
        {
            case '&': out += "&amp;"; break;
            case '<': out += "&lt;";  break;
            case '>': out += "&gt;";  break;
            case '"': out += "&quot;"; break;
            default:  out += c;       break;
        }
    }

    return out;
}

}  // namespace


//==============================================================================
// 2.  DRAWING
//==============================================================================

draw_list
draw_world(const gt_world& _world,
           const view&     _view)
{
    if (_world.cells.count == 0u)
    {
        draw_list none;

        none.width  = _view.width;
        none.height = _view.height;

        return none;
    }

    return (_view.how == view::mode::orbit) ? draw_orbit(_world, _view)
                                            : draw_map(_world, _view);
}

int32_t
pick(const gt_world& _world,
     const view&     _view,
     double          _x,
     double          _y)
{
    if (_world.cells.count == 0u)
    {
        return -1;
    }

    if (_view.how == view::mode::orbit)
    {
        return pick_orbit(_world, _view, _x, _y);
    }

    const map_frame f = map_frame_of(_world, _view);

    return cell_at(_world, f.e.x0 + (_x - f.ox) / f.scale,
                   f.e.z0 + (_y - f.oy) / f.scale);
}

std::string
svg_of(const draw_list&   _list,
       const std::string& _title)
{
    std::string out;
    char        number[64];

    std::snprintf(number, sizeof(number), "%d", _list.width);
    out += "<svg xmlns=\"http://www.w3.org/2000/svg\" width=\"";
    out += number;
    out += "\" height=\"";
    std::snprintf(number, sizeof(number), "%d", _list.height);
    out += number;
    out += "\" viewBox=\"0 0 ";
    std::snprintf(number, sizeof(number), "%d %d", _list.width,
                  _list.height);
    out += number;
    out += "\">\n<title>" + escaped(_title) + "</title>\n";

    for (const draw_item& item : _list.items)
    {
        std::string points;

        for (std::size_t k = 0u; k < item.points.size(); ++k)
        {
            std::snprintf(number, sizeof(number), "%s%.2f,%.2f",
                          (k > 0u) ? " " : "", item.points[k][0],
                          item.points[k][1]);
            points += number;
        }

        switch (item.what)
        {
            case draw_item::kind::polygon:
                out += "<polygon points=\"" + points + "\" fill=\"" +
                       hex_color(item.fill) + "\" stroke=\"" +
                       hex_color(item.stroke) + "\" stroke-width=\"0.5\"/>\n";
                break;

            case draw_item::kind::polyline:
                std::snprintf(number, sizeof(number), "%.2f", item.width);
                out += "<polyline points=\"" + points + "\" fill=\"none\" "
                       "stroke=\"" + hex_color(item.stroke) +
                       "\" stroke-width=\"" + number +
                       "\" stroke-linecap=\"round\"/>\n";
                break;

            case draw_item::kind::circle:
                std::snprintf(number, sizeof(number),
                              "cx=\"%.2f\" cy=\"%.2f\" r=\"%.2f\"",
                              item.points.empty() ? 0.0 : item.points[0][0],
                              item.points.empty() ? 0.0 : item.points[0][1],
                              item.radius);
                out += std::string("<circle ") + number + " fill=\"" +
                       hex_color(item.fill) + "\" stroke=\"" +
                       hex_color(item.stroke) + "\"><title>" +
                       escaped(item.text) + "</title></circle>\n";
                break;

            case draw_item::kind::text:
                std::snprintf(number, sizeof(number),
                              "x=\"%.2f\" y=\"%.2f\"",
                              item.points.empty() ? 0.0 : item.points[0][0],
                              item.points.empty() ? 0.0 : item.points[0][1]);
                out += std::string("<text ") + number + ">" +
                       escaped(item.text) + "</text>\n";
                break;
        }
    }

    out += "</svg>\n";

    return out;
}


}  // namespace ui
}  // namespace gt
