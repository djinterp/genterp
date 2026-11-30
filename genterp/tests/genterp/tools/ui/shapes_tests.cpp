/*******************************************************************************
* genterp [tests][ui]                                           shapes_tests.cpp
*
*   djinterp's geometry, checked for what genterp and the shape DSL would draw
* with it: each shape the DSL names that djinterp names too, measured by
* djinterp and by a formula written here apart from it; djinterp's measures
* by integration against its own closed forms; and genterp's hex -- a
* pointy-top hexagon of circumradius 1 (core/hex.h) -- as djinterp's regular
* hexagon turned a twelfth, corner for corner with the corners genterp
* writes (world/forms.c).
*
*     shapes_tests
*
*
* path:      /tests/genterp/tools/ui/shapes_tests.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.11.23
*******************************************************************************/

// std
#include <cmath>    // std::sqrt, std::sin, std::fabs
#include <cstdio>   // std::printf
// djinterp
#include <djinterp/cpp/modules/math/geometry/measure_2d.hpp>  // area
#include <djinterp/cpp/modules/math/geometry/named_2d.hpp>    // circle ...
#include <djinterp/cpp/modules/math/geometry/named_3d.hpp>    // sphere ...
#include <djinterp/cpp/modules/math/geometry/platonic.hpp>    // meshes
#include <djinterp/cpp/modules/math/geometry/shape_2d.hpp>    // polygon
#include <djinterp/cpp/modules/math/geometry/star_2d.hpp>     // stars


namespace
{

namespace dm = ::djinterp::math;

typedef dm::cartesian<2, double> car2;
typedef dm::cartesian<3, double> car3;
typedef car2::point_type         p2;
typedef car3::point_type         p3;

const double pi = 3.14159265358979323846;

int g_passed = 0;
int g_failed = 0;

// check
//   one comparison, printed: what djinterp says, what the formula says, and
// how far apart, relative.
void
check(const char* _what,
      double      _djinterp,
      double      _formula,
      double      _tolerance)
{
    const double scale = (std::fabs(_formula) > 1.0) ? std::fabs(_formula)
                                                     : 1.0;
    const double apart = std::fabs(_djinterp - _formula) / scale;
    const bool   ok    = (apart <= _tolerance);

    std::printf("  %-46s %20.15g %20.15g  %.1e %s\n", _what, _djinterp,
                _formula, apart, ok ? "PASS" : "FAIL");
    (ok ? g_passed : g_failed) += 1;

    return;
}

// the regular n-gon of circumradius r: area and perimeter
double ngon_area(int _n, double _r)
{
    return 0.5 * _n * _r * _r * std::sin(2.0 * pi / _n);
}

double ngon_perimeter(int _n, double _r)
{
    return 2.0 * _n * _r * std::sin(pi / _n);
}

}  // namespace


int
main()
{
    const p2 o2(0, 0);
    const p3 o3(0, 0, 0);

    std::printf("the DSL's shapes that djinterp names: djinterp, the formula"
                "\n");

    // 2D
    {
        const dm::circle<car2>    c(o2, 1.5);
        const dm::ellipse<car2>   e(o2, 3, 2, 0.7);
        const dm::rectangle<car2> r(o2, 4, 2.5);
        const dm::square<car2>    s(o2, 3);
        const dm::triangle<car2>  t(o2, p2(4, 0), p2(1, 3));

        check("circle r 1.5: area", c.closed_form_area(), pi * 2.25, 1e-15);
        check("circle r 1.5: perimeter", c.closed_form_perimeter(), 3.0 * pi,
              1e-15);
        check("ellipse 3 by 2, turned: area", e.closed_form_area(), 6.0 * pi,
              1e-15);
        check("rectangle 4 by 2.5: area", r.closed_form_area(), 10.0, 1e-15);
        check("rectangle 4 by 2.5: perimeter", r.closed_form_perimeter(),
              13.0, 1e-15);
        check("square 3: area", s.closed_form_area(), 9.0, 1e-15);
        check("triangle (0,0) (4,0) (1,3): area", t.closed_form_area(), 6.0,
              1e-15);
        check("triangle (0,0) (4,0) (1,3): perimeter",
              t.closed_form_perimeter(),
              4.0 + std::sqrt(10.0) + std::sqrt(18.0), 1e-15);

        const dm::regular_polygon<car2, 5> pentagon(o2, 2);
        const dm::regular_polygon<car2, 6> hexagon(o2, 2);
        const dm::regular_polygon<car2, 8> octagon(o2, 2);

        check("pentagon r 2: area", pentagon.closed_form_area(),
              ngon_area(5, 2), 1e-15);
        check("pentagon r 2: perimeter", pentagon.closed_form_perimeter(),
              ngon_perimeter(5, 2), 1e-15);
        check("hexagon r 2: area", hexagon.closed_form_area(),
              6.0 * std::sqrt(3.0), 1e-15);
        check("hexagon r 2: perimeter", hexagon.closed_form_perimeter(), 12.0,
              1e-15);
        check("octagon r 2: area", octagon.closed_form_area(),
              8.0 * std::sqrt(2.0), 1e-15);

        // star(5): outer radius 2, inner 1 -- ten triangles of sides 2 and
        // 1 about an angle of pi/5
        const dm::n_pointed_star<car2, 5> star(o2, 2, 1);

        check("star(5) radii 2 and 1: area", star.closed_form_area(),
              5.0 * 2.0 * 1.0 * std::sin(pi / 5.0), 1e-14);
        check("star(5) radii 2 and 1: perimeter",
              star.closed_form_perimeter(),
              10.0 * std::sqrt(5.0 - 4.0 * std::cos(pi / 5.0)), 1e-14);
    }

    // 3D
    {
        const dm::cube<car3>      cube(o3, 2);
        const dm::box<car3>       box(o3, 1, 2, 3);
        const dm::sphere<car3>    sphere(o3, 2);
        const dm::cone<car3>      cone(o3, 1, 3);
        const dm::cylinder<car3>  cylinder(o3, 1, 2);
        const dm::torus<car3>     torus(o3, 3, 1);
        const dm::ellipsoid<car3> ellipsoid(o3, 1, 2, 3);

        check("cube 2: volume", cube.closed_form_volume(), 8.0, 1e-15);
        check("cube 2: surface", cube.closed_form_surface_area(), 24.0,
              1e-15);
        check("box3d 1 2 3: volume", box.closed_form_volume(), 6.0, 1e-15);
        check("sphere r 2: volume", sphere.closed_form_volume(),
              32.0 * pi / 3.0, 1e-15);
        check("sphere r 2: surface", sphere.closed_form_surface_area(),
              16.0 * pi, 1e-15);
        check("cone r 1 h 3: volume", cone.closed_form_volume(), pi, 1e-15);
        check("cone r 1 h 3: surface", cone.closed_form_surface_area(),
              pi * (1.0 + std::sqrt(10.0)), 1e-15);
        check("cylinder3d r 1 h 2: volume", cylinder.closed_form_volume(),
              2.0 * pi, 1e-15);
        check("cylinder3d r 1 h 2: surface",
              cylinder.closed_form_surface_area(), 6.0 * pi, 1e-15);
        check("torus R 3 r 1: volume", torus.closed_form_volume(),
              2.0 * pi * pi * 3.0, 1e-15);
        check("torus R 3 r 1: surface", torus.closed_form_surface_area(),
              4.0 * pi * pi * 3.0, 1e-15);
        check("ellipsoid 1 2 3: volume", ellipsoid.closed_form_volume(),
              8.0 * pi, 1e-15);

        // prism(6) and a square pyramid, circumradius 1, height 3
        const dm::regular_prism<car3, 6>   prism(o3, 1, 3);
        const dm::regular_pyramid<car3, 4> pyramid(o3, 1, 3);

        check("prism(6) r 1 h 3: volume", prism.closed_form_volume(),
              3.0 * ngon_area(6, 1), 1e-15);
        check("pyramid(4) r 1 h 3: volume", pyramid.closed_form_volume(),
              ngon_area(4, 1), 1e-15);

        // the platonic solids, circumradius 1: edge from the radius, volume
        // from the edge
        const double a4  = std::sqrt(8.0 / 3.0);
        const double a8  = std::sqrt(2.0);
        const double a20 = 4.0 / std::sqrt(10.0 + 2.0 * std::sqrt(5.0));
        const double a12 = 4.0 / (std::sqrt(3.0) * (1.0 + std::sqrt(5.0)));

        check("tetrahedron R 1: volume",
              dm::tetrahedron_mesh<double>().closed_form_volume(),
              a4 * a4 * a4 / (6.0 * std::sqrt(2.0)), 1e-14);
        check("octahedron R 1: volume",
              dm::octahedron_mesh<double>().closed_form_volume(),
              std::sqrt(2.0) / 3.0 * a8 * a8 * a8, 1e-14);
        check("icosahedron R 1: volume",
              dm::icosahedron_mesh<double>().closed_form_volume(),
              5.0 * (3.0 + std::sqrt(5.0)) / 12.0 * a20 * a20 * a20, 1e-14);
        check("dodecahedron R 1: volume",
              dm::dodecahedron_mesh<double>().closed_form_volume(),
              (15.0 + 7.0 * std::sqrt(5.0)) / 4.0 * a12 * a12 * a12, 1e-14);
    }

    // djinterp against itself: a circle's area by Green's theorem over its
    // arc, and a hexagon's by its corners as a polygon
    std::printf("\ndjinterp's integration, against its closed forms\n");
    {
        const dm::circle<car2> c(p2(1, 2), 3);

        // central differences of step 2 pi / 16384 under the integral: the
        // method's own error, about 1e-7 of the area, not a closed form's
        check("circle r 3: area by Green's theorem",
              dm::area_green(dm::arc<car2>(p2(1, 2), 3, 0, 2.0 * pi)),
              c.closed_form_area(), 1e-7);

        const dm::regular_polygon<car2, 6>      hexagon(o2, 1, pi / 6.0);
        dm::polygon<car2, 6>::vertex_array      v;

        for (std::size_t i = 0u; i < 6u; ++i)
        {
            v[i] = hexagon.vertex(i);
        }

        check("hexagon r 1: area of its corners",
              dm::area(dm::polygon<car2, 6>(v)), hexagon.closed_form_area(),
              1e-15);
    }

    // genterp's hex is djinterp's regular hexagon turned pi/6: the corners
    // world/forms.c writes, from the lower right, as x right and z down
    std::printf("\ngenterp's hex as djinterp's hexagon, turned a twelfth\n");
    {
        static const double corner[6][2] =
        {
            {  0.86602540378443865,  0.5 }, {  0.0,  1.0 },
            { -0.86602540378443865,  0.5 }, { -0.86602540378443865, -0.5 },
            {  0.0, -1.0 },                 {  0.86602540378443865, -0.5 }
        };
        const dm::regular_polygon<car2, 6> hex(p2(3.5, -1.25), 1, pi / 6.0);
        double                             worst = 0.0;

        for (std::size_t i = 0u; i < 6u; ++i)
        {
            const p2 v = hex.vertex(i);

            worst = std::fmax(worst, std::fabs(v[0] - (3.5 + corner[i][0])));
            worst = std::fmax(worst, std::fabs(v[1] - (-1.25 + corner[i][1])));
        }

        check("the six corners, the largest difference", worst, 0.0, 1e-15);
        check("its area: 3 sqrt(3) / 2", hex.closed_form_area(),
              1.5 * std::sqrt(3.0), 1e-15);
        check("a neighbour's center inside it? (no: 0)",
              hex.contains(p2(3.5 + std::sqrt(3.0), -1.25)) ? 1.0 : 0.0, 0.0,
              0.0);
        check("a point an apothem less a hair east (yes: 1)",
              hex.contains(p2(3.5 + 0.86, -1.25)) ? 1.0 : 0.0, 1.0, 0.0);
    }

    std::printf("\npassed: %d   failed: %d\n", g_passed, g_failed);

    return (g_failed == 0) ? 0 : 1;
}
