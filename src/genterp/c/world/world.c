/*******************************************************************************
* genterp [c]                                                            world.c
*
*   A world's lifecycle: loading a template into a graph, the instances that
* settings can name, the chains a stage reads settings through, running the
* stages, and describing what came out.
*
*
* path:      /src/genterp/c/world/world.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.11.10
*                                                            revised: 2026.11.10
*******************************************************************************/

#include "./world_internal.h"  // corresponding header, and the stages

// std
#include <stdio.h>   // snprintf
#include <stdlib.h>  // malloc, free, strtol
#include <string.h>  // memcpy, memset, strlen, strcmp, strncmp
// genterp
#include "../../../../inc/genterp/c/core/random.h"  // gt_seed_derive
#include "../../../../inc/genterp/c/modules/world/records.h"  // the hash


//==============================================================================
// 1.  HELPERS
//==============================================================================

int32_t
gt_internal_world_fail(struct gt_world* _world,
                       int32_t          _status,
                       const char*      _message)
{
    _world->status = _status;
    snprintf(_world->error, sizeof(_world->error), "%s", _message);

    return _status;
}

uint64_t
gt_internal_stage_seed(const struct gt_djin* _djin,
                       uint32_t              _row,
                       uint64_t              _world_seed,
                       const char*           _salt)
{
    const int64_t own = gt_djin_int(_djin, _row, NULL, 0u);

    return gt_seed_derive((own < 0) ? _world_seed : (uint64_t)own, _salt);
}

static int
gt_internal_hex_digit(char _c)
{
    return ( (_c >= '0') && (_c <= '9') ) ? _c - '0'
         : ( (_c >= 'a') && (_c <= 'f') ) ? _c - 'a' + 10
         : ( (_c >= 'A') && (_c <= 'F') ) ? _c - 'A' + 10
                                          : -1;
}

uint32_t
gt_internal_color(const char* _text,
                  uint32_t    _fallback)
{
    if ( (_text == NULL) ||
         (_text[0] != '#') )
    {
        return _fallback;
    }

    const size_t n = strlen(_text);
    uint32_t     v = 0u;

    if ( (n != 7u) &&
         (n != 4u) )
    {
        return _fallback;
    }

    for (size_t i = 1u; i < n; ++i)
    {
        const int d = gt_internal_hex_digit(_text[i]);

        if (d < 0)
        {
            return _fallback;
        }

        // #rgb doubles each digit
        v = (n == 4u) ? (v << 8) | (uint32_t)(d * 17) : (v << 4) | (uint32_t)d;
    }

    return v;
}

int32_t
gt_internal_place_of(const struct gt_world* _world,
                     int32_t                _vertex)
{
    if ( (_vertex < 0) ||
         ((uint32_t)_vertex >= _world->place_of_count) )
    {
        return -1;
    }

    if (_world->place_of[_vertex] >= 0)
    {
        return _world->place_of[_vertex];
    }

    const struct gt_vertex* v = gt_graph_vertex(&_world->graph, _vertex);

    return ( (v != NULL) &&
             (v->site >= 0) ) ? _world->place_of[v->site] : -1;
}

uint32_t
gt_internal_place_chain(const struct gt_world* _world,
                        int32_t                _place,
                        int32_t*               _chain)
{
    const struct gt_place* p = (const struct gt_place*)gt_vec_at(
                                   &_world->places, (uint32_t)_place);

    return gt_world_vertex_chain(_world, p->vertex, _chain, GT_INTERNAL_CHAIN);
}


//==============================================================================
// 2.  LIFECYCLE
//==============================================================================

void
gt_world_init(struct gt_world* _world)
{
    memset(_world, 0, sizeof(*_world));
    gt_vec_init(&_world->instances, (uint32_t)sizeof(const char*));
    gt_arena_init(&_world->instance_text, 4096u);
    (void)gt_hex_map_init(&_world->cell_instances, 64u);
    gt_vec_init(&_world->cells, (uint32_t)sizeof(struct gt_cell));
    gt_vec_init(&_world->places, (uint32_t)sizeof(struct gt_place));
    gt_vec_init(&_world->slots, (uint32_t)sizeof(int32_t));
    gt_vec_init(&_world->roads, (uint32_t)sizeof(struct gt_road));
    gt_vec_init(&_world->points, (uint32_t)(3u * sizeof(float)));
    gt_vec_init(&_world->props, (uint32_t)sizeof(struct gt_prop));
    gt_vec_init(&_world->areas, (uint32_t)sizeof(struct gt_area));
    gt_vec_init(&_world->routes, (uint32_t)sizeof(struct gt_route));
    gt_vec_init(&_world->route_points, (uint32_t)(2u * sizeof(float)));
    gt_vec_init(&_world->stations, (uint32_t)(2u * sizeof(float)));
    gt_vec_init(&_world->bodies, (uint32_t)sizeof(struct gt_body));
    gt_vec_init(&_world->facets, (uint32_t)sizeof(struct gt_facet));
    gt_vec_init(&_world->corners, (uint32_t)(3u * sizeof(float)));
    gt_vec_init(&_world->landings, (uint32_t)sizeof(struct gt_landing));
    gt_vec_init(&_world->landing_slots, (uint32_t)sizeof(int32_t));
    gt_vec_init(&_world->lanes, (uint32_t)sizeof(struct gt_lane));
    gt_vec_init(&_world->lane_points, (uint32_t)(4u * sizeof(float)));
    gt_vec_init(&_world->asteroids, (uint32_t)sizeof(struct gt_asteroid));
    gt_vec_init(&_world->slot_hexes, (uint32_t)(2u * sizeof(int32_t)));
    gt_vec_init(&_world->trails, (uint32_t)sizeof(struct gt_trail));
    gt_vec_init(&_world->trail_hexes, (uint32_t)(2u * sizeof(int32_t)));
    gt_vec_init(&_world->levels, (uint32_t)sizeof(float));
    gt_vec_init(&_world->cell_features, (uint32_t)sizeof(int32_t));
    gt_vec_init(&_world->features, (uint32_t)sizeof(struct gt_feature));
    gt_vec_init(&_world->feature_cells, (uint32_t)sizeof(int32_t));
    gt_vec_init(&_world->feature_keys, (uint32_t)sizeof(int32_t));
    _world->home = -1;
    (void)gt_hex_map_init(&_world->index, 4096u);

    return;
}

static void
gt_internal_world_unload(struct gt_world* _world)
{
    if (_world->loaded)
    {
        gt_graph_free(&_world->graph);
    }

    gt_template_free(&_world->tmpl);
    free(_world->text);
    _world->text   = NULL;
    _world->loaded = 0;

    return;
}

void
gt_world_free(struct gt_world* _world)
{
    gt_internal_world_unload(_world);
    gt_vec_free(&_world->instances);
    gt_arena_release(&_world->instance_text);
    gt_hex_map_free(&_world->cell_instances);
    gt_vec_free(&_world->cells);
    gt_vec_free(&_world->places);
    gt_vec_free(&_world->slots);
    gt_vec_free(&_world->roads);
    gt_vec_free(&_world->points);
    gt_vec_free(&_world->props);
    gt_vec_free(&_world->areas);
    gt_vec_free(&_world->routes);
    gt_vec_free(&_world->route_points);
    gt_vec_free(&_world->stations);
    gt_vec_free(&_world->bodies);
    gt_vec_free(&_world->facets);
    gt_vec_free(&_world->corners);
    gt_vec_free(&_world->landings);
    gt_vec_free(&_world->landing_slots);
    gt_vec_free(&_world->lanes);
    gt_vec_free(&_world->lane_points);
    gt_vec_free(&_world->asteroids);
    gt_vec_free(&_world->slot_hexes);
    gt_vec_free(&_world->trails);
    gt_vec_free(&_world->trail_hexes);
    gt_vec_free(&_world->levels);
    gt_vec_free(&_world->cell_features);
    gt_vec_free(&_world->features);
    gt_vec_free(&_world->feature_cells);
    gt_vec_free(&_world->feature_keys);
    gt_hex_map_free(&_world->index);
    free(_world->place_of);
    _world->place_of = NULL;

    return;
}


//==============================================================================
// 3.  INSTANCES
//==============================================================================

// the instance list: the graph's names, then the cells', given to the djins
static void
gt_internal_world_publish(struct gt_world* _world)
{
    gt_djin_set_instances_in(gt_world_djins(_world),
                             (const char* const*)_world->instances.data,
                             _world->instances.count);

    return;
}

// "c12_m30": cell q = 12, r = -30; 1 when _name is one
static int
gt_internal_cell_name(const char* _name,
                      size_t      _size,
                      int32_t*    _q,
                      int32_t*    _r)
{
    size_t  i     = 1u;
    int32_t parts[2];

    if ( (_size < 4u) ||
         (_name[0] != 'c') )
    {
        return 0;
    }

    for (int k = 0; k < 2; ++k)
    {
        const int negative = (i < _size) && (_name[i] == 'm');
        int32_t   value    = 0;
        size_t    digits   = 0u;

        i += negative ? 1u : 0u;

        while ( (i < _size) &&
                (_name[i] >= '0') &&
                (_name[i] <= '9') &&
                (digits < 7u) )
        {
            value = value * 10 + (_name[i] - '0');
            ++i;
            ++digits;
        }

        if (digits == 0u)
        {
            return 0;
        }

        parts[k] = negative ? -value : value;

        if (k == 0)
        {
            if ( (i >= _size) ||
                 (_name[i] != '_') )
            {
                return 0;
            }

            ++i;
        }
    }

    *_q = parts[0];
    *_r = parts[1];

    return (i == _size);
}

int32_t
gt_world_cell_instance(struct gt_world* _world,
                       int32_t          _q,
                       int32_t          _r,
                       int32_t          _make)
{
    const int32_t have = gt_hex_map_get(&_world->cell_instances, _q, _r);

    if ( (have >= 0) ||
         (!_make) )
    {
        return have;
    }

    char name[40];

    snprintf(name, sizeof(name), "c%s%ld_%s%ld", (_q < 0) ? "m" : "",
             (long)((_q < 0) ? -_q : _q), (_r < 0) ? "m" : "",
             (long)((_r < 0) ? -_r : _r));

    char*        copy  = gt_arena_strdup(&_world->instance_text, name);
    const char** slot  = (const char**)gt_vec_push(&_world->instances);
    const int32_t index = (int32_t)_world->instances.count - 1;

    if ( (copy == NULL) ||
         (slot == NULL) ||
         (gt_hex_map_put(&_world->cell_instances, _q, _r, index) != GT_OK) )
    {
        return -1;
    }

    *slot = copy;
    gt_internal_world_publish(_world);

    // a cell generated before it was named reads its own scope from now on:
    // a view's setting for it needs no generation to be seen
    const int32_t cell = gt_hex_map_get(&_world->index, _q, _r);

    if (cell >= 0)
    {
        ((struct gt_cell*)gt_vec_at(&_world->cells, (uint32_t)cell))->instance =
            index;
    }

    return index;
}

int32_t
gt_world_find_instance(const struct gt_world* _world,
                       const char*            _name)
{
    for (uint32_t i = 0u; (_name != NULL) && (i < _world->instances.count);
         ++i)
    {
        if (strcmp(*(const char* const*)gt_vec_at(&_world->instances, i),
                   _name) == 0)
        {
            return (int32_t)i;
        }
    }

    return -1;
}

/*
gt_internal_feature_key_name
  Whether a name is a feature's key: a kind's name, '_', an area's
instance, '_', a place from 1 -- "volcano_algebra_2".
*/
static int
gt_internal_feature_key_name(const struct gt_world* _world,
                             const char*            _name,
                             size_t                 _size)
{
    char   area[128];
    size_t digits = 0u;
    size_t last   = _size;

    while ( (last > 0u) &&
            (_name[last - 1u] >= '0') &&
            (_name[last - 1u] <= '9') )
    {
        --last;
        ++digits;
    }

    if ( (digits == 0u) ||
         (digits > 4u) ||
         (_name[last] == '0') ||
         (last < 2u) ||
         (_name[last - 1u] != '_') )
    {
        return 0;
    }

    for (int32_t k = 0; k < GT_FK_KINDS; ++k)
    {
        const char*  kind = gt_feature_kind_name(k);
        const size_t n    = strlen(kind);

        if ( (n + 2u >= last) ||
             (strncmp(_name, kind, n) != 0) ||
             (_name[n] != '_') )
        {
            continue;
        }

        const size_t area_size = last - 1u - (n + 1u);

        if (area_size >= sizeof(area))
        {
            return 0;
        }

        memcpy(area, _name + n + 1u, area_size);
        area[area_size] = '\0';

        // an area of the graph: there before any world is grown from it
        const int32_t vertex = gt_world_find_instance(_world, area);

        return ( (vertex > 0) &&
                 ((uint32_t)vertex < _world->graph.vertices.count) &&
                 (gt_graph_vertex(&_world->graph, vertex)->role ==
                  GT_ROLE_AREA) ) ? 1 : 0;
    }

    return 0;
}

static int32_t
gt_internal_world_resolver(const char* _name,
                           size_t      _size,
                           void*       _context)
{
    struct gt_world* w = (struct gt_world*)_context;
    int32_t          q = 0;
    int32_t          r = 0;

    if (gt_internal_cell_name(_name, _size, &q, &r))
    {
        return (gt_world_cell_instance(w, q, r, 1) >= 0) ? 1 : 0;
    }

    // a feature's key: an instance from now on, as a cell's name becomes
    if ( (_size < 128u) &&
         gt_internal_feature_key_name(w, _name, _size) )
    {
        char         name[128];
        const char** slot = NULL;
        char*        copy = NULL;

        memcpy(name, _name, _size);
        name[_size] = '\0';

        if (gt_world_find_instance(w, name) >= 0)
        {
            return 0;
        }

        copy = gt_arena_strdup(&w->instance_text, name);
        slot = (const char**)gt_vec_push(&w->instances);

        if ( (copy == NULL) ||
             (slot == NULL) )
        {
            return 0;
        }

        *slot = copy;
        gt_internal_world_publish(w);

        return 1;
    }

    return 0;
}

void
gt_world_attach(struct gt_world* _world)
{
    gt_world_attach_in(_world, gt_djin_state_current());

    return;
}

void
gt_world_attach_in(struct gt_world*      _world,
                   struct gt_djin_state* _state)
{
    _world->djins = _state;
    gt_djin_set_resolver_in(_world->djins, gt_internal_world_resolver,
                            _world);
    gt_internal_world_publish(_world);

    return;
}

struct gt_djin_state*
gt_world_djins(const struct gt_world* _world)
{
    return (_world->djins != NULL) ? _world->djins : gt_djin_state_current();
}

struct gt_djin*
gt_world_djin(const struct gt_world* _world,
              int32_t                _id)
{
    return gt_genterp_djin_in(gt_world_djins(_world), _id);
}

const char*
gt_world_instance(const struct gt_world* _world,
                  int32_t                _index)
{
    return ( (_index < 0) ||
             ((uint32_t)_index >= _world->instances.count) )
               ? NULL
               : *(const char* const*)gt_vec_at(&_world->instances,
                                                (uint32_t)_index);
}

uint32_t
gt_world_instance_count(const struct gt_world* _world)
{
    return _world->instances.count;
}


//==============================================================================
// 4.  LOADING
//==============================================================================

static void
gt_internal_world_mapping(const struct gt_world*   _world,
                          struct gt_graph_mapping* _mapping)
{
    const struct gt_djin* g = gt_world_djin(_world, GT_DJIN_GRAPH);

    _mapping->area_types     = gt_djin_text(g, GT_GRAPH_AREA_TYPES, NULL, 0u);
    _mapping->site_types     = gt_djin_text(g, GT_GRAPH_SITE_TYPES, NULL, 0u);
    _mapping->gate_types     = gt_djin_text(g, GT_GRAPH_GATE_TYPES, NULL, 0u);
    _mapping->edge_types     = gt_djin_text(g, GT_GRAPH_EDGE_TYPES, NULL, 0u);
    _mapping->name_attr      = gt_djin_text(g, GT_GRAPH_NAME_ATTR, NULL, 0u);
    _mapping->title_attr     = gt_djin_text(g, GT_GRAPH_TITLE_ATTR, NULL, 0u);
    _mapping->from_attr      = gt_djin_text(g, GT_GRAPH_FROM_ATTR, NULL, 0u);
    _mapping->to_attr        = gt_djin_text(g, GT_GRAPH_TO_ATTR, NULL, 0u);
    _mapping->tier_attr      = gt_djin_text(g, GT_GRAPH_TIER_ATTR, NULL, 0u);
    _mapping->roughness_attr = gt_djin_text(g, GT_GRAPH_ROUGHNESS_ATTR, NULL,
                                            0u);
    _mapping->weight_attr    = gt_djin_text(g, GT_GRAPH_WEIGHT_ATTR, NULL, 0u);
    _mapping->need_attr      = gt_djin_text(g, GT_GRAPH_NEED_ATTR, NULL, 0u);

    return;
}

/*
gt_internal_world_instances
  The graph's instances first, then every cell named before, in the order
they were named: a cell's instance index changes when the graph does, but
its name does not, and settings name it by name.
*/
static int32_t
gt_internal_world_instances(struct gt_world* _world)
{
    // keep the cells' names, in order
    const uint32_t old_graph = _world->graph_instances;
    const uint32_t old_count = _world->instances.count;
    const uint32_t cells     = (old_count > old_graph) ? old_count - old_graph
                                                       : 0u;
    const char**   kept      = (const char**)malloc(sizeof(char*) *
                                                    (cells ? cells : 1u));

    if (kept == NULL)
    {
        return GT_ERR_MEMORY;
    }

    for (uint32_t i = 0u; i < cells; ++i)
    {
        kept[i] = *(const char**)gt_vec_at(&_world->instances, old_graph + i);
    }

    gt_vec_clear(&_world->instances);
    gt_hex_map_clear(&_world->cell_instances);

    for (uint32_t i = 0u; i < _world->graph.instance_count; ++i)
    {
        const char** slot = (const char**)gt_vec_push(&_world->instances);

        if (slot == NULL)
        {
            free(kept);

            return GT_ERR_MEMORY;
        }

        *slot = _world->graph.instances[i];
    }

    _world->graph_instances = _world->graph.instance_count;

    for (uint32_t i = 0u; i < cells; ++i)
    {
        int32_t      q    = 0;
        int32_t      r    = 0;
        const char** slot = (const char**)gt_vec_push(&_world->instances);

        if (slot == NULL)
        {
            free(kept);

            return GT_ERR_MEMORY;
        }

        *slot = kept[i];

        if (gt_internal_cell_name(kept[i], strlen(kept[i]), &q, &r))
        {
            (void)gt_hex_map_put(&_world->cell_instances, q, r,
                                 (int32_t)_world->instances.count - 1);
        }
    }

    free(kept);
    gt_internal_world_publish(_world);

    return GT_OK;
}

int32_t
gt_world_rebuild(struct gt_world* _world)
{
    struct gt_graph_mapping mapping;

    if (_world->text == NULL)
    {
        return gt_internal_world_fail(_world, GT_ERR_EMPTY,
                                      "no template is loaded");
    }

    if (_world->loaded)
    {
        gt_graph_free(&_world->graph);
        _world->loaded = 0;
    }

    gt_internal_world_mapping(_world, &mapping);

    const int32_t status = gt_graph_build(&_world->graph, &_world->tmpl,
                                          &mapping);

    if (status != GT_OK)
    {
        gt_graph_free(&_world->graph);

        return gt_internal_world_fail(_world, status, _world->graph.error);
    }

    _world->loaded = 1;
    _world->status = GT_OK;

    return gt_internal_world_instances(_world);
}

int32_t
gt_world_load(struct gt_world* _world,
              const char*      _text,
              size_t           _size)
{
    gt_internal_world_unload(_world);

    _world->text = (char*)malloc(_size + 1u);

    if (_world->text == NULL)
    {
        return gt_internal_world_fail(_world, GT_ERR_MEMORY,
                                      "out of memory keeping the template");
    }

    memcpy(_world->text, _text, _size);
    _world->text[_size] = '\0';

    const int32_t status = gt_template_read(&_world->tmpl, _world->text,
                                            _size);

    if (status != GT_OK)
    {
        char message[256];

        snprintf(message, sizeof(message), "the template does not read: %s",
                 _world->tmpl.error);
        gt_template_free(&_world->tmpl);
        free(_world->text);
        _world->text = NULL;

        return gt_internal_world_fail(_world, status, message);
    }

    return gt_world_rebuild(_world);
}


//==============================================================================
// 5.  CHAINS
//==============================================================================

uint32_t
gt_world_vertex_chain(const struct gt_world* _world,
                      int32_t                _vertex,
                      int32_t*               _chain,
                      uint32_t               _capacity)
{
    uint32_t n = 0u;

    // the root is the world itself: its instance is the global scope's
    for (int32_t v = _vertex; (v > 0) && (n < _capacity);
         v = gt_graph_vertex(&_world->graph, v)->parent)
    {
        _chain[n++] = v;
    }

    return n;
}

uint32_t
gt_world_cell_chain(const struct gt_world* _world,
                    int32_t                _cell,
                    int32_t*               _chain,
                    uint32_t               _capacity)
{
    const struct gt_cell* c = (const struct gt_cell*)gt_vec_at(&_world->cells,
                                                               (uint32_t)
                                                               _cell);
    uint32_t              n = 0u;

    if ( (c->instance >= 0) &&
         (n < _capacity) )
    {
        _chain[n++] = c->instance;
    }

    int32_t vertex = -1;

    // a footprint's cell: its tile, then its site; any other: its area
    if (c->place >= 0)
    {
        const struct gt_place*  p    = (const struct gt_place*)gt_vec_at(
                                           &_world->places,
                                           (uint32_t)c->place);
        const struct gt_vertex* site = gt_graph_vertex(&_world->graph,
                                                       p->vertex);

        vertex = p->vertex;

        for (int32_t k = site->first_child; k >= 0;
             k = gt_graph_vertex(&_world->graph, k)->next_sibling)
        {
            if (gt_graph_vertex(&_world->graph, k)->slot == c->slot)
            {
                vertex = k;
                break;
            }
        }
    }
    else if (c->area >= 0)
    {
        vertex = ((const struct gt_area*)gt_vec_at(&_world->areas,
                                                   (uint32_t)c->area))->vertex;
    }

    if (vertex >= 0)
    {
        n += gt_world_vertex_chain(_world, vertex, _chain + n, _capacity - n);
    }

    return n;
}

uint32_t
gt_world_edge_chain(const struct gt_world* _world,
                    int32_t                _edge,
                    int32_t*               _chain,
                    uint32_t               _capacity)
{
    const struct gt_edge* e = gt_graph_edge(&_world->graph, _edge);
    uint32_t              n = 0u;

    if ( (e == NULL) ||
         (_capacity == 0u) )
    {
        return 0u;
    }

    _chain[n++] = (int32_t)gt_graph_vertex_count(&_world->graph) + _edge;

    return n + gt_world_vertex_chain(_world, e->to, _chain + n, _capacity - n);
}

int32_t
gt_world_cell_at(const struct gt_world* _world,
                 int32_t                _q,
                 int32_t                _r)
{
    return gt_hex_map_get(&_world->index, _q, _r);
}


//==============================================================================
// 6.  GENERATING
//==============================================================================

static void
gt_internal_world_clear(struct gt_world* _world)
{
    gt_vec_clear(&_world->cells);
    gt_vec_clear(&_world->places);
    gt_vec_clear(&_world->slots);
    gt_vec_clear(&_world->roads);
    gt_vec_clear(&_world->points);
    gt_vec_clear(&_world->props);
    gt_vec_clear(&_world->areas);
    gt_vec_clear(&_world->routes);
    gt_vec_clear(&_world->route_points);
    gt_vec_clear(&_world->stations);
    gt_vec_clear(&_world->bodies);
    gt_vec_clear(&_world->facets);
    gt_vec_clear(&_world->corners);
    gt_vec_clear(&_world->landings);
    gt_vec_clear(&_world->landing_slots);
    gt_vec_clear(&_world->lanes);
    gt_vec_clear(&_world->lane_points);
    gt_vec_clear(&_world->asteroids);
    gt_vec_clear(&_world->slot_hexes);
    gt_vec_clear(&_world->trails);
    gt_vec_clear(&_world->trail_hexes);
    gt_vec_clear(&_world->levels);
    gt_vec_clear(&_world->cell_features);
    gt_vec_clear(&_world->features);
    gt_vec_clear(&_world->feature_cells);
    gt_vec_clear(&_world->feature_keys);
    _world->home = -1;
    gt_hex_map_clear(&_world->index);
    _world->min_x      = 0.0f;
    _world->max_x      = 0.0f;
    _world->min_z      = 0.0f;
    _world->max_z      = 0.0f;
    _world->max_height = 0.0f;
    _world->hash       = 0u;

    return;
}

int32_t
gt_world_generate(struct gt_world* _world)
{
    if (!_world->loaded)
    {
        return gt_internal_world_fail(_world, GT_ERR_EMPTY,
                                      "no template is loaded");
    }

    const struct gt_djin* wd     = gt_world_djin(_world, GT_DJIN_WORLD);
    const uint64_t        seed   = (uint64_t)gt_djin_int(wd, GT_WORLD_SEED,
                                                         NULL, 0u);
    const int32_t         stages = (int32_t)gt_djin_int(wd, GT_WORLD_STAGES,
                                                        NULL, 0u);

    gt_internal_world_clear(_world);
    _world->status   = GT_OK;
    _world->error[0] = '\0';

    // a spread is drawn under the world's seed: the same world, the same
    // draws (djin.h)
    gt_djin_set_seed_in(gt_world_djins(_world), seed);

    // every stage stands on the layout
    int32_t status = gt_internal_layout(_world, seed);

    if ( (status == GT_OK) &&
         (stages & GT_STAGE_TERRAIN_BIT) )
    {
        status = gt_internal_terrain(_world, seed, stages);
    }

    if ( (status == GT_OK) &&
         (stages & GT_STAGE_TERRAIN_BIT) &&
         (stages & GT_STAGE_ROAD_BIT) )
    {
        status = gt_internal_roads(_world);
    }

    if ( (status == GT_OK) &&
         (stages & GT_STAGE_TERRAIN_BIT) &&
         (stages & GT_STAGE_DECOR_BIT) )
    {
        status = gt_internal_decor(_world, seed);
    }

    if ( (status == GT_OK) &&
         (stages & GT_STAGE_ROUTE_BIT) )
    {
        status = gt_internal_routes(_world);
    }

    // the cosmos wraps whatever land there is onto its worlds
    if ( (status == GT_OK) &&
         (stages & GT_STAGE_COSMOS_BIT) )
    {
        status = gt_internal_cosmos(_world, seed);
    }

    if (status != GT_OK)
    {
        return status;
    }

    // extent, over land, and the places
    int first = 1;

    for (uint32_t i = 0u; i < _world->places.count; ++i)
    {
        const struct gt_place* p = (const struct gt_place*)gt_vec_at(
                                       &_world->places, i);

        if (first)
        {
            _world->min_x = _world->max_x = p->x;
            _world->min_z = _world->max_z = p->z;
            first         = 0;
        }

        _world->min_x = (p->x < _world->min_x) ? p->x : _world->min_x;
        _world->max_x = (p->x > _world->max_x) ? p->x : _world->max_x;
        _world->min_z = (p->z < _world->min_z) ? p->z : _world->min_z;
        _world->max_z = (p->z > _world->max_z) ? p->z : _world->max_z;
    }

    for (uint32_t i = 0u; i < _world->cells.count; ++i)
    {
        const struct gt_cell* c = (const struct gt_cell*)gt_vec_at(
                                      &_world->cells, i);

        if (c->flags & GT_CELL_WATER)
        {
            continue;
        }

        _world->min_x = (c->x < _world->min_x) ? c->x : _world->min_x;
        _world->max_x = (c->x > _world->max_x) ? c->x : _world->max_x;
        _world->min_z = (c->z < _world->min_z) ? c->z : _world->min_z;
        _world->max_z = (c->z > _world->max_z) ? c->z : _world->max_z;
        _world->max_height = (c->height > _world->max_height)
                                 ? c->height : _world->max_height;
    }

    // version 1's hash: thirteen of the world's tables, each row by its
    // field list (modules/world/records.h)
    struct dj_hash hash;

    d_hash_start(&hash);
    gt_world_hash_records(_world, &hash);
    _world->hash = d_hash_value32(&hash);
    ++_world->generation;

    return GT_OK;
}


//==============================================================================
// 7.  DESCRIBING
//==============================================================================

void
gt_world_summary(const struct gt_world* _world,
                 struct gt_strbuf*      _out)
{
    uint32_t land  = 0u;
    uint32_t water = 0u;
    uint32_t road  = 0u;
    uint32_t trail = 0u;
    uint32_t river = 0u;

    for (uint32_t i = 0u; i < _world->cells.count; ++i)
    {
        const struct gt_cell* c = (const struct gt_cell*)gt_vec_at(
                                      &_world->cells, i);

        water += (c->flags & GT_CELL_WATER) ? 1u : 0u;
        land  += (c->flags & GT_CELL_WATER) ? 0u : 1u;
        road  += (c->flags & GT_CELL_ROAD) ? 1u : 0u;
        trail += (c->flags & GT_CELL_TRAIL) ? 1u : 0u;
        river += (c->flags & GT_CELL_RIVER) ? 1u : 0u;
    }

    uint32_t worlds = 0u;
    uint32_t course = 0u;

    for (uint32_t i = 0u; i < _world->bodies.count; ++i)
    {
        const struct gt_body* b = (const struct gt_body*)gt_vec_at(
                                      &_world->bodies, i);

        worlds += (b->facet_count > 0) ? 1u : 0u;
        course += (b->flags & GT_BODY_COURSE) ? 1u : 0u;
    }

    gt_strbuf_printf(_out,
                     "cells %u (land %u, water %u, road %u, trail %u, river "
                     "%u); places %u; trails %u; features %u; "
                     "roads %u; props %u; areas %u; routes %u\n"
                     "cosmos: bodies %u (worlds %u, holding the course %u); "
                     "facets %u; lanes %u; asteroids %u\n"
                     "extent x %.1f..%.1f, z %.1f..%.1f; highest %.2f; "
                     "hash %08x",
                     (unsigned)_world->cells.count, (unsigned)land,
                     (unsigned)water, (unsigned)road, (unsigned)trail,
                     (unsigned)river,
                     (unsigned)_world->places.count,
                     (unsigned)_world->trails.count,
                     (unsigned)_world->features.count,
                     (unsigned)_world->roads.count,
                     (unsigned)_world->props.count,
                     (unsigned)_world->areas.count,
                     (unsigned)_world->routes.count,
                     (unsigned)_world->bodies.count, (unsigned)worlds,
                     (unsigned)course, (unsigned)_world->facets.count,
                     (unsigned)_world->lanes.count,
                     (unsigned)_world->asteroids.count,
                     (double)_world->min_x, (double)_world->max_x,
                     (double)_world->min_z, (double)_world->max_z,
                     (double)_world->max_height, (unsigned)_world->hash);

    return;
}

void
gt_world_graph_json(const struct gt_world* _world,
                    struct gt_strbuf*      _out)
{
    static const char* const ROLES[] = { "root", "group", "area", "site",
                                         "gate", "tile" };
    const struct gt_graph*   g       = &_world->graph;

    if (!_world->loaded)
    {
        gt_strbuf_append(_out, "null");

        return;
    }

    gt_strbuf_append(_out, "{\"vertices\":[");

    for (uint32_t i = 0u; i < gt_graph_vertex_count(g); ++i)
    {
        const struct gt_vertex* v = gt_graph_vertex(g, (int32_t)i);

        gt_strbuf_append(_out, (i > 0u) ? ",{\"type\":" : "{\"type\":");
        gt_strbuf_json_string(_out, v->type);
        gt_strbuf_append(_out, ",\"name\":");
        gt_strbuf_json_string(_out, v->name);
        gt_strbuf_append(_out, ",\"title\":");
        gt_strbuf_json_string(_out, v->title);
        gt_strbuf_append(_out, ",\"path\":");
        gt_strbuf_json_string(_out, v->path);
        gt_strbuf_append(_out, ",\"instance\":");
        gt_strbuf_json_string(_out, v->instance);
        gt_strbuf_printf(_out, ",\"role\":\"%s\",\"parent\":%d,\"level\":%d,"
                         "\"area\":%d,\"site\":%d,\"slot\":%d,\"line\":%u,"
                         "\"place\":%d,\"attrs\":{",
                         ROLES[v->role], (int)v->parent, (int)v->level,
                         (int)v->area, (int)v->site, (int)v->slot,
                         (unsigned)v->node->line,
                         (i < _world->place_of_count) ? (int)_world->place_of[i]
                                                      : -1);

        for (uint32_t a = 0u; a < v->node->attr_count; ++a)
        {
            gt_strbuf_append(_out, (a > 0u) ? "," : "");
            gt_strbuf_json_string(_out, v->node->attrs[a].key);
            gt_strbuf_append(_out, ":");
            gt_strbuf_json_string(_out, v->node->attrs[a].value);
        }

        gt_strbuf_append(_out, "}}");
    }

    gt_strbuf_append(_out, "],\"edges\":[");

    for (uint32_t i = 0u; i < gt_graph_edge_count(g); ++i)
    {
        const struct gt_edge* e = gt_graph_edge(g, (int32_t)i);

        gt_strbuf_printf(_out, "%s{\"from\":%d,\"to\":%d,\"alt\":%s,"
                         "\"weight\":", (i > 0u) ? "," : "", (int)e->from,
                         (int)e->to, e->alt ? "true" : "false");
        gt_strbuf_json_real(_out, e->weight);
        gt_strbuf_append(_out, ",\"instance\":");
        gt_strbuf_json_string(_out, e->instance);
        gt_strbuf_append(_out, "}");
    }

    gt_strbuf_printf(_out, "],\"instances\":%u}",
                     (unsigned)_world->instances.count);

    return;
}
