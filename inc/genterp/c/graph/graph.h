/*******************************************************************************
* genterp [c]                                                            graph.h
*
*   What a world is generated from: a graph of vertices and edges, where a
* vertex may hold others -- a course's units hold their lessons, a lesson
* cluster its lessons. It is built from a template by a mapping that says
* which element types play which part:
*
*     area   a region of the world sharing one biome (a course's region)
*     site   a vertex the world gives ground to: a footprint of cells, one per
*            child, the concentric hexes of a unit (a course's unit)
*     tile   a vertex inside a site: one cell of its footprint, or, deeper,
*            a cell of a cell (a lesson, a skill cluster)
*     gate   a vertex with no ground of its own where paths meet
*     edge   an element naming two vertices, `from` and `to`
*     group  anything else: a container (the course itself)
*
*   Weights are for the world alone: a vertex's tier (how high it stands) and
* roughness (how rugged its ground is), an edge's weight. Nothing else of a
* template's meaning reaches genterp; a course's rules -- what unlocks what
* -- are its own.
*
*   INSTANCES. Every vertex and edge has an instance name: an identifier,
* unique in the graph, that a djin can use as a scope, so one site's or one
* edge's settings can differ from the rest ("terrain.algebra.relief=2"). It
* is the shortest run of names, from the vertex up, that no other vertex
* shares, joined by '_': "counting_checkpoint" where many units have a
* "checkpoint".
*
*
* path:      /inc/genterp/c/graph/graph.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.11.10
*                                                            revised: 2026.11.10
*******************************************************************************/

#ifndef GENTERP_C_GRAPH_H
#define GENTERP_C_GRAPH_H 1

/*
TABLE OF CONTENTS
=================
1.  THE GRAPH
    ---------
    1.  gt_role
    2.  gt_vertex
    3.  gt_edge
    4.  gt_graph_mapping
    5.  gt_graph
2.  BUILDING AND READING
    --------------------
    1.  Building
    2.  Reading
*/

// genterp
#include "../genterp.h"            // framework root
#include "../core/arena.h"         // gt_arena, gt_vec
#include "../template/template.h"  // gt_template, gt_tnode
// re_std
#include <re_std/c/cstdint/dstdint.h>  // int32_t, uint32_t


D_EXTERN_C_BEGIN


//==============================================================================
// 1.  THE GRAPH
//==============================================================================


// 1.1    gt_role
//------------------------------------------------------------------------------
// 1.1.1
// gt_role
//   enum: the part a vertex plays in a world.
enum gt_role
{
    GT_ROLE_ROOT  = 0,  // the document itself
    GT_ROLE_GROUP = 1,
    GT_ROLE_AREA  = 2,
    GT_ROLE_SITE  = 3,
    GT_ROLE_GATE  = 4,
    GT_ROLE_TILE  = 5
};

// 1.2    gt_vertex
//------------------------------------------------------------------------------
// 1.2.1
// gt_vertex
//   struct: one vertex. Indices are into the graph's vertices; -1 is none.
struct gt_vertex
{
    const struct gt_tnode* node;          // its element
    const char*            type;          // its element type
    const char*            name;          // its name attribute, or made up
    const char*            title;         // its title attribute, or its name
    const char*            path;          // names from the outermost, '/'
    const char*            instance;      // its identifier: a djin scope
    double                 tier;          // a weight, or NaN for none given
    double                 roughness;     // a weight, or NaN for none given
    int32_t                parent;
    int32_t                first_child;
    int32_t                next_sibling;
    int32_t                child_count;
    int32_t                level;         // the root is 0
    int32_t                role;          // enum gt_role
    int32_t                area;          // the area it is in, or itself
    int32_t                site;          // the site it is in, or itself
    int32_t                slot;          // a site's child: its place among
                                          // the site's children; else -1
    int32_t                in_count;      // edges in
    int32_t                out_count;     // edges out
    int32_t                index;
};

// 1.3    gt_edge
//------------------------------------------------------------------------------
// 1.3.1
// gt_edge
//   struct: one edge.
struct gt_edge
{
    const struct gt_tnode* node;
    const char*            instance;  // its identifier: a djin scope
    double                 weight;    // a weight, 1 when none is given
    int32_t                from;
    int32_t                to;
    int32_t                alt;       // 1 when its target needs fewer than
                                      // all of its edges in: one way of
                                      // several
    int32_t                index;
};

// 1.4    gt_graph_mapping
//------------------------------------------------------------------------------
// 1.4.1
// gt_graph_mapping
//   struct: which element types and attributes mean what. Type lists are
// names separated by spaces or commas; "*" matches any type.
struct gt_graph_mapping
{
    const char* area_types;      // "region"
    const char* site_types;      // "unit"
    const char* gate_types;      // "gate"
    const char* edge_types;      // "edge"
    const char* name_attr;       // "name"
    const char* title_attr;      // "title"
    const char* from_attr;       // "from"
    const char* to_attr;         // "to"
    const char* tier_attr;       // "tier"
    const char* roughness_attr;  // "difficulty"
    const char* weight_attr;     // "weight"
    const char* need_attr;       // "need": a target needing fewer than all
                                 // of its edges makes them alternatives
};

// 1.5    gt_graph
//------------------------------------------------------------------------------
// 1.5.1
// gt_graph
//   struct: a built graph. Vertex 0 is the root; the rest are in document
// order, so a vertex's children follow it.
struct gt_graph
{
    struct gt_arena arena;
    struct gt_vec   vertices;        // struct gt_vertex
    struct gt_vec   edges;           // struct gt_edge
    const char**    instances;       // every vertex's, then every edge's;
                                     // the root's is "world"
    uint32_t        instance_count;
    uint32_t        site_count;
    uint32_t        gate_count;
    uint32_t        area_count;
    int32_t         status;
    char            error[192];
};


//==============================================================================
// 2.  BUILDING AND READING
//==============================================================================


// 2.1    Building
//------------------------------------------------------------------------------

// the mapping a course template uses
void    gt_graph_mapping_default(struct gt_graph_mapping* _mapping);

/**
 * @brief Builds a graph from a read template.
 *
 * @note An edge's ends are names: a bare name is the nearest vertex of that
 *       name inside the edge's container, then inside the container's
 *       container, and so on out; a name with '/' walks down from there.
 *       Two vertices of one name at the same distance are ambiguous, which
 *       is an error.
 *
 * @param[out] _graph     the graph; free it with gt_graph_free, built or not.
 * @param[in]  _template  the template; it must outlive the graph.
 * @param[in]  _mapping   the mapping.
 * @return GT_OK; GT_ERR_GRAPH with error set; GT_ERR_MEMORY.
 */
int32_t gt_graph_build(struct gt_graph*               _graph,
                       const struct gt_template*      _template,
                       const struct gt_graph_mapping* _mapping);

// gives a graph's memory back
void    gt_graph_free(struct gt_graph* _graph);

// 2.2    Reading
//------------------------------------------------------------------------------

// how many vertices and edges
uint32_t                gt_graph_vertex_count(const struct gt_graph* _graph);
uint32_t                gt_graph_edge_count(const struct gt_graph* _graph);
// a vertex or an edge by index
const struct gt_vertex* gt_graph_vertex(const struct gt_graph* _graph,
                                        int32_t                _index);
const struct gt_edge*   gt_graph_edge(const struct gt_graph* _graph,
                                      int32_t                _index);
// the vertex with an instance name, or -1
int32_t                 gt_graph_find_instance(const struct gt_graph* _graph,
                                               const char*            _name);


D_EXTERN_C_END


#endif  // GENTERP_C_GRAPH_H
