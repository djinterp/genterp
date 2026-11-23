/*******************************************************************************
* genterp [ui]                                                         scene.hpp
*
*   A grown world drawn, through djinterp's math and render: each cell a
* regular hexagon of djinterp's geometry (named_2d's, turned a twelfth to
* genterp's pointy-top grid), each road a polyline, each place a circle; seen
* from above (the map), or as columns from an orbit camera of djinterp's
* render3d (the view), each column's faces projected, turned away or kept,
* lit, and ordered far to near. What comes out is a draw list -- polygons,
* lines, circles and words in pixels, each with the cell it is of -- which
* any surface can draw: an SVG (svg_of), and uxoxo's canvas when it has one
* (decision 47).
*
*   PICKING. pick() is the cell under a pixel: on the map, the hex the pixel
* lies in; in the view, the nearest top the camera's ray through the pixel
* meets (render3d's pick_ray), so a click can choose an element to set alone.
*
*   It reads the world and nothing else, and draws the same list for the same
* world and view.
*
*
* path:      /inc/genterp/tools/ui/scene.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.11.23
*******************************************************************************/

#ifndef GENTERP_TOOLS_UI_SCENE_HPP
#define GENTERP_TOOLS_UI_SCENE_HPP 1

/*
TABLE OF CONTENTS
=================
1.  THE DRAW LIST
    -------------
    1.  draw_item
    2.  draw_list
2.  DRAWING
    -------
    1.  view
    2.  draw_world
    3.  pick
    4.  svg_of
*/

// std
#include <array>    // std::array
#include <cstdint>  // uint32_t
#include <string>   // std::string
#include <vector>   // std::vector
// genterp
#include "../../c/world/world.h"  // gt_world


namespace gt
{
namespace ui
{

//==============================================================================
// 1.  THE DRAW LIST
//==============================================================================


// 1.1    draw_item
//------------------------------------------------------------------------------
// 1.1.1
// draw_item
//   struct: one thing to draw, in pixels, x right and y down.
struct draw_item
{
    enum class kind
    {
        polygon,   // filled, its outline its fill unless `stroke` says
        polyline,  // stroked
        circle,    // `points[0]` its center, `radius` its size
        text       // `points[0]` where it begins
    };

    kind                               what   = kind::polygon;
    std::vector<std::array<double, 2>> points;
    double                             radius = 0.0;
    uint32_t                           fill   = 0u;      // 0xRRGGBB
    uint32_t                           stroke = 0u;      // 0xRRGGBB
    double                             width  = 0.0;     // a stroke's
    double                             depth  = 0.0;     // larger is farther
    int32_t                            cell   = -1;      // what it is of
    std::string                        text;             // a word, a title
};

// 1.2    draw_list
//------------------------------------------------------------------------------
// 1.2.1
// draw_list
//   struct: what a world is drawn as, in the order to draw it.
struct draw_list
{
    int                    width  = 0;
    int                    height = 0;
    std::vector<draw_item> items;
};


//==============================================================================
// 2.  DRAWING
//==============================================================================


// 2.1    view
//------------------------------------------------------------------------------
// 2.1.1
// view
//   struct: how a world is seen.
struct view
{
    enum class mode
    {
        map,   // from above, every cell a hexagon, to scale
        orbit  // columns, from djinterp's orbit camera
    };

    mode   how    = mode::map;
    int    width  = 1000;
    int    height = 800;
    double yaw    = 0.6;    // orbit: radians about the vertical
    double pitch  = 0.75;   // orbit: radians above the horizon
    double lift   = 1.0;    // orbit: heights times this
    bool   shade  = true;   // map: tinted by height, water blue; orbit: lit
    bool   places = true;   // roads and places over the cells
};

// 2.2    draw_world
//------------------------------------------------------------------------------
// the world as a view sees it; empty where it has no cells
draw_list draw_world(const gt_world& _world,
                     const view&     _view);

// 2.3    pick
//------------------------------------------------------------------------------
// the cell under a pixel of the view, or -1
int32_t pick(const gt_world& _world,
             const view&     _view,
             double          _x,
             double          _y);

// 2.4    svg_of
//------------------------------------------------------------------------------
// a draw list as an SVG document, titled
std::string svg_of(const draw_list&   _list,
                   const std::string& _title);


}  // namespace ui
}  // namespace gt


#endif  // GENTERP_TOOLS_UI_SCENE_HPP
