/*******************************************************************************
* genterp [c]                                                            graph.c
*
*   Building a graph from a template: vertices in document order, so a
* vertex's descendants are the run of indices after it (subtree_end); edges
* resolved by name once every vertex exists; instance names settled by
* lengthening each clashing name until no two agree.
*
*
* path:      /src/genterp/c/graph/graph.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.11.10
*                                                            revised: 2026.11.10
*******************************************************************************/

#include "../../../../inc/genterp/c/graph/graph.h"  // corresponding header

// std
#include <stdio.h>   // snprintf
#include <stdlib.h>  // malloc, free, strtol
#include <string.h>  // strcmp, strlen, memcpy


//==============================================================================
// 1.  HELPERS
//==============================================================================

#define GT_INTERNAL_GRAPH_NAN (0.0 / 0.0)

// whether a type is in a list of names separated by spaces or commas
static int
gt_internal_graph_in_list(const char* _list,
                          const char* _type)
{
    if ( (_list == NULL) ||
         (_type == NULL) )
    {
        return 0;
    }

    const size_t n = strlen(_type);

    for (const char* p = _list; *p != '\0';)
    {
        while ( (*p == ' ') ||
                (*p == ',') )
        {
            ++p;
        }

        const char* start = p;

        while ( (*p != '\0') &&
                (*p != ' ')  &&
                (*p != ',') )
        {
            ++p;
        }

        const size_t len = (size_t)(p - start);

        if ( ( (len == 1u) &&
               (start[0] == '*') ) ||
             ( (len == n) &&
               (strncmp(start, _type, n) == 0) ) )
        {
            return (len > 0u);
        }
    }

    return 0;
}

static int32_t
gt_internal_graph_fail(struct gt_graph* _graph,
                       const char*      _message)
{
    if (_graph->status == GT_OK)
    {
        _graph->status = GT_ERR_GRAPH;
        snprintf(_graph->error, sizeof(_graph->error), "%s", _message);
    }

    return GT_ERR_GRAPH;
}

static struct gt_vertex*
gt_internal_vertex(struct gt_graph* _graph,
                   int32_t          _index)
{
    return (struct gt_vertex*)gt_vec_at(&_graph->vertices, (uint32_t)_index);
}

// a name made into an identifier: other characters become '_', and a
// leading digit gets a 'v' before it
static void
gt_internal_graph_identifier(char*       _out,
                             size_t      _capacity,
                             const char* _text)
{
    size_t w = 0u;

    if ( (_text[0] >= '0') &&
         (_text[0] <= '9') &&
         (w + 1u < _capacity) )
    {
        _out[w++] = 'v';
    }

    for (const char* p = _text; (*p != '\0') && (w + 1u < _capacity); ++p)
    {
        const char c = *p;

        _out[w++] = ( ( (c >= 'a') && (c <= 'z') ) ||
                      ( (c >= 'A') && (c <= 'Z') ) ||
                      ( (c >= '0') && (c <= '9') ) ) ? c : '_';
    }

    _out[w] = '\0';

    return;
}


//==============================================================================
// 2.  BUILDING
//==============================================================================

void
gt_graph_mapping_default(struct gt_graph_mapping* _mapping)
{
    _mapping->area_types     = "region";
    _mapping->site_types     = "unit";
    _mapping->gate_types     = "gate";
    _mapping->edge_types     = "edge";
    _mapping->name_attr      = "name";
    _mapping->title_attr     = "title";
    _mapping->from_attr      = "from";
    _mapping->to_attr        = "to";
    _mapping->tier_attr      = "tier";
    _mapping->roughness_attr = "difficulty";
    _mapping->weight_attr    = "weight";
    _mapping->need_attr      = "need";

    return;
}

struct gt_internal_pending
{
    const struct gt_tnode* node;
    int32_t                container;
};

struct gt_internal_builder
{
    struct gt_graph*               graph;
    const struct gt_graph_mapping* map;
    struct gt_vec                  pending;      // struct gt_internal_pending
    struct gt_vec                  last_child;   // int32_t per vertex
};

static int32_t
gt_internal_graph_walk(struct gt_internal_builder* _b,
                       const struct gt_tnode*      _tnode,
                       int32_t                     _vertex)
{
    struct gt_graph* g          = _b->graph;
    int32_t          site_slots = 0;

    for (const struct gt_tnode* n = _tnode->first; n != NULL; n = n->next)
    {
        if (n->hole)
        {
            continue;
        }

        // an edge is resolved once every vertex exists
        if (gt_internal_graph_in_list(_b->map->edge_types, n->type))
        {
            struct gt_internal_pending* p =
                (struct gt_internal_pending*)gt_vec_push(&_b->pending);

            if (p == NULL)
            {
                return GT_ERR_MEMORY;
            }

            p->node      = n;
            p->container = _vertex;

            continue;
        }

        const int32_t     index  = (int32_t)g->vertices.count;
        struct gt_vertex* v      = (struct gt_vertex*)gt_vec_push(&g->vertices);
        int32_t*          last   = (int32_t*)gt_vec_push(&_b->last_child);

        if ( (v == NULL) ||
             (last == NULL) )
        {
            return GT_ERR_MEMORY;
        }

        *last = -1;

        const struct gt_vertex parent = *gt_internal_vertex(g, _vertex);
        const char*            name   = gt_tnode_attr(n, _b->map->name_attr);
        char                   made[64];

        if (name == NULL)
        {
            snprintf(made, sizeof(made), "%s_%d", n->type,
                     (int)parent.child_count);
            name = made;
        }

        v->node         = n;
        v->type         = n->type;
        v->name         = gt_arena_strdup(&g->arena, name);
        v->index        = index;
        v->parent       = _vertex;
        v->first_child  = -1;
        v->next_sibling = -1;
        v->level        = parent.level + 1;
        v->slot         = -1;
        v->tier         = gt_tnode_real(n, _b->map->tier_attr,
                                        GT_INTERNAL_GRAPH_NAN);
        v->roughness    = gt_tnode_real(n, _b->map->roughness_attr,
                                        GT_INTERNAL_GRAPH_NAN);

        const char* title = gt_tnode_attr(n, _b->map->title_attr);

        v->title = (title != NULL) ? title : v->name;

        // the part it plays: a site's descendants are tiles, whatever their
        // type, since a site cannot hold an area or another site
        if (parent.site >= 0)
        {
            v->role = GT_ROLE_TILE;
        }
        else if (gt_internal_graph_in_list(_b->map->site_types, n->type))
        {
            v->role = GT_ROLE_SITE;
        }
        else if (gt_internal_graph_in_list(_b->map->gate_types, n->type))
        {
            v->role = GT_ROLE_GATE;
        }
        else if (gt_internal_graph_in_list(_b->map->area_types, n->type))
        {
            v->role = GT_ROLE_AREA;
        }
        else
        {
            v->role = GT_ROLE_GROUP;
        }

        v->area = (v->role == GT_ROLE_AREA) ? index : parent.area;
        v->site = (v->role == GT_ROLE_SITE) ? index : parent.site;

        if (parent.role == GT_ROLE_SITE)
        {
            v->slot = site_slots++;
        }

        // a sibling of the same name would make names ambiguous
        for (int32_t s = parent.first_child; s >= 0;
             s = gt_internal_vertex(g, s)->next_sibling)
        {
            if (strcmp(gt_internal_vertex(g, s)->name, v->name) == 0)
            {
                char message[160];

                snprintf(message, sizeof(message),
                         "line %u: \"%s\" holds two vertices named \"%s\"",
                         (unsigned)n->line, parent.name, v->name);

                return gt_internal_graph_fail(g, message);
            }
        }

        // the path, from the outermost name
        const size_t pl = strlen(parent.path);
        const size_t nl = strlen(v->name);
        char*        path = (char*)gt_arena_alloc(&g->arena, pl + nl + 2u);

        if ( (v->name == NULL) ||
             (path == NULL) )
        {
            return GT_ERR_MEMORY;
        }

        memcpy(path, parent.path, pl);

        if (pl > 0u)
        {
            path[pl] = '/';
        }

        memcpy(path + pl + (pl > 0u ? 1u : 0u), v->name, nl + 1u);
        v->path = path;

        // link it among its parent's children
        int32_t* parent_last = (int32_t*)gt_vec_at(&_b->last_child,
                                                   (uint32_t)_vertex);

        if (*parent_last >= 0)
        {
            gt_internal_vertex(g, *parent_last)->next_sibling = index;
        }
        else
        {
            gt_internal_vertex(g, _vertex)->first_child = index;
        }

        *parent_last = index;
        ++gt_internal_vertex(g, _vertex)->child_count;

        const int32_t status = gt_internal_graph_walk(_b, n, index);

        if (status != GT_OK)
        {
            return status;
        }
    }

    return GT_OK;
}

// the index after a vertex's last descendant
static int32_t
gt_internal_subtree_end(const struct gt_graph* _graph,
                        int32_t                _vertex)
{
    const int32_t count = (int32_t)_graph->vertices.count;
    const int32_t level = ((const struct gt_vertex*)gt_vec_at(
                               &_graph->vertices, (uint32_t)_vertex))->level;
    int32_t       end   = _vertex + 1;

    while ( (end < count) &&
            (((const struct gt_vertex*)gt_vec_at(&_graph->vertices,
                                                 (uint32_t)end))->level >
             level) )
    {
        ++end;
    }

    return end;
}

/*
gt_internal_graph_find_below
  The vertex named _name nearest below _within: the least level down, and
there only one. Returns -1 for none and -2 for two at that level.
*/
static int32_t
gt_internal_graph_find_below(const struct gt_graph* _graph,
                             int32_t                _within,
                             const char*            _name,
                             size_t                 _size)
{
    const int32_t end   = gt_internal_subtree_end(_graph, _within);
    int32_t       found = -1;
    int32_t       level = 0x7fffffff;

    for (int32_t i = _within + 1; i < end; ++i)
    {
        const struct gt_vertex* v = (const struct gt_vertex*)gt_vec_at(
                                        &_graph->vertices, (uint32_t)i);

        if ( (strlen(v->name) == _size) &&
             (strncmp(v->name, _name, _size) == 0) )
        {
            if (v->level < level)
            {
                found = i;
                level = v->level;
            }
            else if (v->level == level)
            {
                found = -2;
            }
        }
    }

    return found;
}

static int32_t
gt_internal_graph_resolve(const struct gt_graph* _graph,
                          int32_t                _container,
                          const char*            _text)
{
    const char* slash = strchr(_text, '/');
    size_t      size  = (slash != NULL) ? (size_t)(slash - _text)
                                        : strlen(_text);
    int32_t     at    = -1;

    // the first name: nearest the container, then out
    for (int32_t c = _container; c >= 0;
         c = ((const struct gt_vertex*)gt_vec_at(&_graph->vertices,
                                                 (uint32_t)c))->parent)
    {
        at = gt_internal_graph_find_below(_graph, c, _text, size);

        if (at != -1)
        {
            break;
        }
    }

    // the rest walk down
    while ( (at >= 0) &&
            (slash != NULL) )
    {
        const char* name = slash + 1;

        slash = strchr(name, '/');
        size  = (slash != NULL) ? (size_t)(slash - name) : strlen(name);
        at    = gt_internal_graph_find_below(_graph, at, name, size);
    }

    return at;
}

/*
gt_internal_graph_instances
  Each vertex starts as its own name; any group of equal names lengthens by
one ancestor's name, again and again, until no group remains or a member can
lengthen no further. What is left equal gets "_2", "_3" in document order.
Edges are named from their ends' instances and settled the same way.
*/
static int32_t
gt_internal_graph_instances(struct gt_graph* _graph)
{
    const uint32_t nv    = _graph->vertices.count;
    const uint32_t ne    = _graph->edges.count;
    const uint32_t total = nv + ne;
    int32_t*       depth = (int32_t*)calloc(nv ? nv : 1u, sizeof(int32_t));
    char**         names = (char**)calloc(total ? total : 1u, sizeof(char*));

    if ( (depth == NULL) ||
         (names == NULL) )
    {
        free(depth);
        free(names);

        return GT_ERR_MEMORY;
    }

    char buffer[512];
    char ident[512];

    // vertex names from `depth` ancestors; the root and the outermost group
    // never take part, so a course's name does not prefix everything
    for (int pass = 0; pass < 64; ++pass)
    {
        for (uint32_t i = 1u; i < nv; ++i)
        {
            int32_t chain[64];
            int32_t                 n = 0;

            for (int32_t a = (int32_t)i; (a > 0) && (n <= depth[i]) && (n < 64);
                 a = gt_internal_vertex(_graph, a)->parent)
            {
                chain[n++] = a;
            }

            size_t w = 0u;

            for (int32_t k = n - 1; k >= 0; --k)
            {
                const char* part = gt_internal_vertex(_graph, chain[k])->name;
                const int   room = (int)(sizeof(buffer) - w);
                const int   made = snprintf(buffer + w, (size_t)room, "%s%s",
                                            (k == n - 1) ? "" : "_", part);

                w += (made > 0 && made < room) ? (size_t)made : 0u;
            }

            gt_internal_graph_identifier(ident, sizeof(ident), buffer);
            free(names[i]);
            names[i] = (char*)malloc(strlen(ident) + 1u);

            if (names[i] == NULL)
            {
                break;
            }

            memcpy(names[i], ident, strlen(ident) + 1u);
        }

        // in a clashing group the one shallowest member keeps its name, as an
        // edge's name finds the nearest vertex; every other member that can
        // lengthens
        int changed = 0;

        for (uint32_t i = 1u; i < nv; ++i)
        {
            const int32_t level_i = gt_internal_vertex(_graph,
                                                       (int32_t)i)->level;
            int32_t       clashes = 0;
            int32_t       shallow = 1;  // i is the group's one shallowest

            for (uint32_t j = 1u; j < nv; ++j)
            {
                if ( (i == j)           ||
                     (names[i] == NULL) ||
                     (names[j] == NULL) ||
                     (strcmp(names[i], names[j]) != 0) )
                {
                    continue;
                }

                ++clashes;

                if (gt_internal_vertex(_graph, (int32_t)j)->level <= level_i)
                {
                    shallow = 0;
                }
            }

            if ( (clashes > 0) &&
                 (!shallow)   &&
                 (depth[i] + 1 < level_i) )
            {
                ++depth[i];
                changed = 1;
            }
        }

        if (!changed)
        {
            break;
        }
    }

    names[0] = (char*)malloc(6u);

    if (names[0] != NULL)
    {
        memcpy(names[0], "world", 6u);
    }

    for (uint32_t e = 0u; e < ne; ++e)
    {
        const struct gt_edge* edge = (const struct gt_edge*)gt_vec_at(
                                         &_graph->edges, e);

        snprintf(buffer, sizeof(buffer), "%s_to_%s",
                 names[edge->from] ? names[edge->from] : "v",
                 names[edge->to] ? names[edge->to] : "v");
        names[nv + e] = (char*)malloc(strlen(buffer) + 1u);

        if (names[nv + e] != NULL)
        {
            memcpy(names[nv + e], buffer, strlen(buffer) + 1u);
        }
    }

    // what still clashes is numbered, the first keeping its name
    _graph->instances = (const char**)gt_arena_alloc(&_graph->arena,
                                                     sizeof(char*) *
                                                     (total ? total : 1u));
    int32_t status = (_graph->instances == NULL) ? GT_ERR_MEMORY : GT_OK;

    for (uint32_t i = 0u; (status == GT_OK) && (i < total); ++i)
    {
        if (names[i] == NULL)
        {
            status = GT_ERR_MEMORY;
            break;
        }

        int copies = 1;

        for (uint32_t j = 0u; j < i; ++j)
        {
            if (strcmp(names[j], names[i]) == 0)
            {
                ++copies;
            }
        }

        if (copies > 1)
        {
            snprintf(buffer, sizeof(buffer), "%s_%d", names[i], copies);
        }
        else
        {
            snprintf(buffer, sizeof(buffer), "%s", names[i]);
        }

        _graph->instances[i] = gt_arena_strdup(&_graph->arena, buffer);

        if (_graph->instances[i] == NULL)
        {
            status = GT_ERR_MEMORY;
        }
    }

    for (uint32_t i = 0u; i < total; ++i)
    {
        free(names[i]);
    }

    free(names);
    free(depth);

    if (status != GT_OK)
    {
        return status;
    }

    _graph->instance_count = total;

    for (uint32_t i = 0u; i < nv; ++i)
    {
        gt_internal_vertex(_graph, (int32_t)i)->instance =
            _graph->instances[i];
    }

    for (uint32_t e = 0u; e < ne; ++e)
    {
        ((struct gt_edge*)gt_vec_at(&_graph->edges, e))->instance =
            _graph->instances[nv + e];
    }

    return GT_OK;
}

// whether an edge into _target is one of several ways in
static int32_t
gt_internal_graph_is_alt(const struct gt_graph*         _graph,
                         const struct gt_graph_mapping* _map,
                         int32_t                        _target)
{
    const struct gt_vertex* t    = (const struct gt_vertex*)gt_vec_at(
                                       &_graph->vertices, (uint32_t)_target);
    const char*             need = gt_tnode_attr(t->node, _map->need_attr);

    if ( (need == NULL) ||
         (strcmp(need, "all") == 0) )
    {
        return 0;
    }

    if (strcmp(need, "any") == 0)
    {
        return (t->in_count > 1);
    }

    char*      end = NULL;
    const long n   = strtol(need, &end, 10);

    return ( (end != NULL) &&
             (*end == '\0') &&
             (n < (long)t->in_count) );
}

int32_t
gt_graph_build(struct gt_graph*               _graph,
               const struct gt_template*      _template,
               const struct gt_graph_mapping* _mapping)
{
    if ( (_graph == NULL)    ||
         (_template == NULL) ||
         (_template->root == NULL) ||
         (_mapping == NULL) )
    {
        return GT_ERR_ARGUMENT;
    }

    memset(_graph, 0, sizeof(*_graph));
    gt_arena_init(&_graph->arena, 32u * 1024u);
    gt_vec_init(&_graph->vertices, (uint32_t)sizeof(struct gt_vertex));
    gt_vec_init(&_graph->edges, (uint32_t)sizeof(struct gt_edge));

    struct gt_internal_builder b;

    b.graph = _graph;
    b.map   = _mapping;
    gt_vec_init(&b.pending, (uint32_t)sizeof(struct gt_internal_pending));
    gt_vec_init(&b.last_child, (uint32_t)sizeof(int32_t));

    // the root
    struct gt_vertex* root  = (struct gt_vertex*)gt_vec_push(&_graph->vertices);
    int32_t*          rlast = (int32_t*)gt_vec_push(&b.last_child);
    int32_t           status = GT_OK;

    if ( (root == NULL) ||
         (rlast == NULL) )
    {
        status = GT_ERR_MEMORY;
    }
    else
    {
        *rlast             = -1;
        root->node         = _template->root;
        root->type         = "";
        root->name         = "world";
        root->title        = "world";
        root->path         = "";
        root->parent       = -1;
        root->first_child  = -1;
        root->next_sibling = -1;
        root->role         = GT_ROLE_ROOT;
        root->area         = -1;
        root->site         = -1;
        root->slot         = -1;
        root->tier         = GT_INTERNAL_GRAPH_NAN;
        root->roughness    = GT_INTERNAL_GRAPH_NAN;
        status = gt_internal_graph_walk(&b, _template->root, 0);
    }

    // edges, now that every name exists
    for (uint32_t i = 0u; (status == GT_OK) && (i < b.pending.count); ++i)
    {
        const struct gt_internal_pending* p =
            (const struct gt_internal_pending*)gt_vec_at(&b.pending, i);
        const char* from_text = gt_tnode_attr(p->node, _mapping->from_attr);
        const char* to_text   = gt_tnode_attr(p->node, _mapping->to_attr);
        char        message[192];

        if ( (from_text == NULL) ||
             (to_text == NULL) )
        {
            snprintf(message, sizeof(message),
                     "line %u: an edge needs both %s= and %s=",
                     (unsigned)p->node->line, _mapping->from_attr,
                     _mapping->to_attr);
            status = gt_internal_graph_fail(_graph, message);
            break;
        }

        const int32_t from = gt_internal_graph_resolve(_graph, p->container,
                                                       from_text);
        const int32_t to   = gt_internal_graph_resolve(_graph, p->container,
                                                       to_text);

        if ( (from < 0) ||
             (to < 0) )
        {
            const int         bad_from = (from < 0);
            const char* const which    = bad_from ? from_text : to_text;
            const int32_t     why      = bad_from ? from : to;

            snprintf(message, sizeof(message),
                     "line %u: an edge's %s \"%s\" %s",
                     (unsigned)p->node->line, bad_from ? "from" : "to", which,
                     (why == -2) ? "is ambiguous: give its path, a/b"
                                 : "names no vertex");
            status = gt_internal_graph_fail(_graph, message);
            break;
        }

        if (from == to)
        {
            snprintf(message, sizeof(message),
                     "line %u: an edge from \"%s\" to itself",
                     (unsigned)p->node->line, from_text);
            status = gt_internal_graph_fail(_graph, message);
            break;
        }

        struct gt_edge* e = (struct gt_edge*)gt_vec_push(&_graph->edges);

        if (e == NULL)
        {
            status = GT_ERR_MEMORY;
            break;
        }

        e->node   = p->node;
        e->from   = from;
        e->to     = to;
        e->index  = (int32_t)(_graph->edges.count - 1u);
        e->weight = gt_tnode_real(p->node, _mapping->weight_attr, 1.0);
        ++gt_internal_vertex(_graph, from)->out_count;
        ++gt_internal_vertex(_graph, to)->in_count;
    }

    for (uint32_t i = 0u; (status == GT_OK) && (i < _graph->edges.count); ++i)
    {
        struct gt_edge* e = (struct gt_edge*)gt_vec_at(&_graph->edges, i);

        e->alt = gt_internal_graph_is_alt(_graph, _mapping, e->to);
    }

    if (status == GT_OK)
    {
        status = gt_internal_graph_instances(_graph);
    }

    for (uint32_t i = 0u; (status == GT_OK) && (i < _graph->vertices.count);
         ++i)
    {
        const struct gt_vertex* v = gt_internal_vertex(_graph, (int32_t)i);

        _graph->site_count += (v->role == GT_ROLE_SITE) ? 1u : 0u;
        _graph->gate_count += (v->role == GT_ROLE_GATE) ? 1u : 0u;
        _graph->area_count += (v->role == GT_ROLE_AREA) ? 1u : 0u;
    }

    gt_vec_free(&b.pending);
    gt_vec_free(&b.last_child);

    if ( (status == GT_ERR_MEMORY) &&
         (_graph->status == GT_OK) )
    {
        _graph->status = GT_ERR_MEMORY;
        snprintf(_graph->error, sizeof(_graph->error),
                 "out of memory building the graph");
    }

    return (status == GT_OK) ? GT_OK : _graph->status;
}

void
gt_graph_free(struct gt_graph* _graph)
{
    if (_graph != NULL)
    {
        gt_vec_free(&_graph->vertices);
        gt_vec_free(&_graph->edges);
        gt_arena_release(&_graph->arena);
        _graph->instances      = NULL;
        _graph->instance_count = 0u;
    }

    return;
}


//==============================================================================
// 3.  READING
//==============================================================================

uint32_t
gt_graph_vertex_count(const struct gt_graph* _graph)
{
    return _graph->vertices.count;
}

uint32_t
gt_graph_edge_count(const struct gt_graph* _graph)
{
    return _graph->edges.count;
}

const struct gt_vertex*
gt_graph_vertex(const struct gt_graph* _graph,
                int32_t                _index)
{
    return ( (_index < 0) ||
             ((uint32_t)_index >= _graph->vertices.count) )
               ? NULL
               : (const struct gt_vertex*)gt_vec_at(&_graph->vertices,
                                                    (uint32_t)_index);
}

const struct gt_edge*
gt_graph_edge(const struct gt_graph* _graph,
              int32_t                _index)
{
    return ( (_index < 0) ||
             ((uint32_t)_index >= _graph->edges.count) )
               ? NULL
               : (const struct gt_edge*)gt_vec_at(&_graph->edges,
                                                  (uint32_t)_index);
}

int32_t
gt_graph_find_instance(const struct gt_graph* _graph,
                       const char*            _name)
{
    for (uint32_t i = 0u; i < _graph->vertices.count; ++i)
    {
        if (strcmp(_graph->instances[i], _name) == 0)
        {
            return (int32_t)i;
        }
    }

    return -1;
}
