/*******************************************************************************
* genterp [tests]                                                genterp_tests.c
*
*   genterp's suite: the core (math, randomness, the grid), templates and
* graphs, the djins (knobs, sources and standing, scopes, what genterp
* checks that option_env does not), worlds (determinism, pins, cells,
* stages, kinds) and the console. It prints `passed: N   failed: 0` last.
*
*     out/genterp_tests tests/data/course.uxo
*
*
* path:      /tests/genterp_tests.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.11.10
*                                                            revised: 2026.11.10
*******************************************************************************/

#define _POSIX_C_SOURCE 200809L  // setenv

// std
#include <stdio.h>   // printf
#include <stdlib.h>  // malloc, free, setenv
#include <string.h>  // strstr, strcmp
// genterp
#include "../inc/genterp/c/console/console.h"  // gt_console
#include "../inc/genterp/c/core/gt_math.h"     // gt_math_*
#include "../inc/genterp/c/core/hex.h"         // gt_hex_*
#include "../inc/genterp/c/core/random.h"      // gt_rng, gt_noise
#include "../inc/genterp/c/djin/djin.h"        // gt_settings_*
#include "../inc/genterp/c/world/world.h"      // gt_world
#include "../inc/genterp/config/c/world/cfg_terrain.h"  // the knobs


#define GT_INTERNAL_TEST_CHAIN 32u

static int g_passed = 0;
static int g_failed = 0;

#define CHECK(cond)                                                            \
    do                                                                         \
    {                                                                          \
        if (cond)                                                              \
        {                                                                      \
            ++g_passed;                                                        \
        }                                                                      \
        else                                                                   \
        {                                                                      \
            ++g_failed;                                                        \
            printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond);             \
        }                                                                      \
    } while (0)

static struct dj_option_env_registry g_reg;
static struct gt_world               g_world;
static char*                         g_text;
static size_t                        g_size;

static char*
read_file(const char* _path,
          size_t*     _size)
{
    FILE* f = fopen(_path, "rb");

    if (f == NULL)
    {
        return NULL;
    }

    fseek(f, 0, SEEK_END);

    const long n = ftell(f);

    fseek(f, 0, SEEK_SET);

    char* t = (char*)malloc((size_t)n + 1u);

    if ( (t != NULL) &&
         (fread(t, 1u, (size_t)n, f) == (size_t)n) )
    {
        t[n]   = '\0';
        *_size = (size_t)n;
    }

    fclose(f);

    return t;
}

static int
put(const char* _statement,
    int32_t     _source)
{
    char message[384];

    return gt_settings_put(&g_reg, _statement, _source, message,
                           sizeof(message)) == GT_OK;
}

static int
put_says(const char* _statement,
         const char* _part)
{
    char message[384] = "";

    (void)gt_settings_put(&g_reg, _statement, D_OPTION_ENV_SOURCE_OVERRIDE,
                          message, sizeof(message));

    return strstr(message, _part) != NULL;
}

static double
real_of(int32_t        _djin,
        uint32_t       _row,
        const int32_t* _chain,
        uint32_t       _n)
{
    return gt_djin_real(gt_genterp_djin(_djin), _row, _chain, _n);
}

static void
clear_all(void)
{
    for (uint32_t d = 0u; d < gt_djin_count(); ++d)
    {
        gt_djin_clear(gt_djin_at(d));
    }

    return;
}

static int32_t
vertex_named(const char* _instance)
{
    return gt_graph_find_instance(&g_world.graph, _instance);
}


//==============================================================================
// 1.  CORE
//==============================================================================

static void
test_core(void)
{
    // the inverse functions, against the platform's
    for (int k = -40; k <= 40; ++k)
    {
        const double x = (double)k * 0.137;
        const double y = (double)(k % 7) * 0.61 - 1.3;

        CHECK(fabs(gt_math_atan(x) - atan(x)) <= 1e-15 * (1.0 + fabs(x)));
        CHECK(fabs(gt_math_atan2(y, x) - atan2(y, x)) <= 1e-14);
        CHECK( (fabs(x) > 1.0) ||
               (fabs(gt_math_acos(x) - acos(x)) <= 1e-14) );
    }

    CHECK(gt_math_acos(1.5) == 0.0);
    CHECK(fabs(gt_math_atan2(0.0, -1.0) - GT_MATH_PI) < 1e-15);

    // noise in three dimensions: bounded, and the same for the same seed
    {
        struct gt_noise noise;
        double          lo = 0.0;
        double          hi = 0.0;

        gt_noise_init(&noise, 99u);

        for (int k = 0; k < 2000; ++k)
        {
            const double v = gt_noise_perlin3(&noise, k * 0.173, k * 0.071,
                                              k * -0.113);

            lo = (v < lo) ? v : lo;
            hi = (v > hi) ? v : hi;
        }

        CHECK( (lo > -1.1) && (hi < 1.1) && (hi - lo > 0.5) );
        CHECK(gt_noise_fbm3(&noise, 1.5, 2.5, 3.5, 5, 2.0, 0.5) ==
              gt_noise_fbm3(&noise, 1.5, 2.5, 3.5, 5, 2.0, 0.5));
    }

    // portable math agrees with the values it must
    CHECK(gt_math_abs(gt_math_exp(1.0) - 2.718281828459045) < 1e-15);
    CHECK(gt_math_abs(gt_math_log(10.0) - 2.302585092994046) < 1e-15);
    CHECK(gt_math_abs(gt_math_sin(GT_MATH_PI / 6.0) - 0.5) < 1e-15);
    CHECK(gt_math_abs(gt_math_cos(GT_MATH_PI / 3.0) - 0.5) < 1e-15);
    CHECK(gt_math_abs(gt_math_pow(2.0, 10.0) - 1024.0) < 1e-9);
    CHECK(gt_math_exp(-800.0) == 0.0);
    CHECK(gt_math_pow(-2.0, 3.0) == -8.0);

    // a stream is its seed's
    struct gt_rng a;
    struct gt_rng b;

    gt_rng_seed(&a, 42u);
    gt_rng_seed(&b, 42u);
    CHECK(gt_rng_next(&a) == gt_rng_next(&b));
    CHECK(gt_seed_derive(7u, "terrain") != gt_seed_derive(7u, "decor"));
    CHECK(gt_seed_derive(7u, "terrain") == gt_seed_derive(7u, "terrain"));

    struct gt_noise n1;
    struct gt_noise n2;

    gt_noise_init(&n1, 99u);
    gt_noise_init(&n2, 99u);
    CHECK(gt_noise_fbm(&n1, 3.7, -1.2, 4, 2.0, 0.5) ==
          gt_noise_fbm(&n2, 3.7, -1.2, 4, 2.0, 0.5));

    // the grid
    struct gt_hex ring[37];

    CHECK(gt_hex_spiral(2, -3, 3, ring, 37u) == 37u);
    CHECK( (ring[0].q == 2) && (ring[0].r == -3) );
    CHECK(gt_hex_distance(ring[36].q, ring[36].r, 2, -3) == 3);
    CHECK(gt_hex_radius_for(7u) == 1);
    CHECK(gt_hex_radius_for(8u) == 2);

    double x = 0.0;
    double z = 0.0;

    gt_hex_to_world(-7, 12, &x, &z);

    const struct gt_hex back = gt_hex_from_world(x + 0.3, z - 0.2);

    CHECK( (back.q == -7) && (back.r == 12) );

    return;
}


//==============================================================================
// 2.  TEMPLATES AND GRAPHS
//==============================================================================

static int32_t
graph_of(const char* _text,
         char*       _error,
         size_t      _capacity)
{
    struct gt_template      t;
    struct gt_graph         g;
    struct gt_graph_mapping m;

    gt_graph_mapping_default(&m);

    int32_t status = gt_template_read(&t, _text, strlen(_text));

    if (status == GT_OK)
    {
        status = gt_graph_build(&g, &t, &m);
        snprintf(_error, _capacity, "%s", g.error);
        gt_graph_free(&g);
    }
    else
    {
        snprintf(_error, _capacity, "%s", t.error);
    }

    gt_template_free(&t);

    return status;
}

static void
test_graph(void)
{
    char error[256];

    // the course
    CHECK(g_world.loaded == 1);
    CHECK(gt_graph_vertex_count(&g_world.graph) == 218u);
    CHECK(gt_graph_edge_count(&g_world.graph) == 51u);
    CHECK(g_world.graph.site_count == 26u);
    CHECK(g_world.graph.gate_count == 1u);
    CHECK(g_world.graph.area_count == 5u);

    // the shallowest of a name keeps it; the rest lengthen
    CHECK(vertex_named("fractions") >= 0);
    CHECK(vertex_named("strategies_fractions") >= 0);
    CHECK(vertex_named("counting_checkpoint") >= 0);
    CHECK(gt_graph_vertex(&g_world.graph,
                          vertex_named("fractions"))->role == GT_ROLE_SITE);
    CHECK(gt_graph_vertex(&g_world.graph,
                          vertex_named("crossroads"))->role == GT_ROLE_GATE);

    // ways in: limits needs 2 of 3, so its edges are alternatives
    int alts = 0;

    for (uint32_t e = 0u; e < gt_graph_edge_count(&g_world.graph); ++e)
    {
        alts += gt_graph_edge(&g_world.graph, (int32_t)e)->alt;
    }

    CHECK(alts == 5);

    // templates that do not read, and graphs that cannot be built
    CHECK(graph_of("a {\n  b name=x\n", error, sizeof(error)) ==
          GT_ERR_PARSE);
    CHECK(strstr(error, "line 3") != NULL);
    CHECK(graph_of("a title=\"open", error, sizeof(error)) == GT_ERR_PARSE);
    CHECK(graph_of("c { unit name=a { x name=k } unit name=b { x name=k }\n"
                   "edge from=k to=a }", error, sizeof(error)) ==
          GT_ERR_GRAPH);
    CHECK(strstr(error, "ambiguous") != NULL);
    CHECK(graph_of("c { unit name=a { x name=k } unit name=b { x name=k }\n"
                   "edge from=a/k to=b }", error, sizeof(error)) == GT_OK);
    CHECK(graph_of("c { unit name=a edge from=a to=zz }", error,
                   sizeof(error)) == GT_ERR_GRAPH);
    CHECK(strstr(error, "names no vertex") != NULL);
    CHECK(graph_of("c { unit name=a unit name=a }", error, sizeof(error)) ==
          GT_ERR_GRAPH);
    CHECK(graph_of("c { unit name=a edge from=a to=a }", error,
                   sizeof(error)) == GT_ERR_GRAPH);
    CHECK(graph_of("c { region name=r { unit name=a lesson name=b } # hi\n"
                   "  ?slot }", error, sizeof(error)) == GT_OK);

    return;
}


//==============================================================================
// 3.  DJINS
//==============================================================================

static void
test_djins(void)
{
    const struct gt_djin* T = gt_genterp_djin(GT_DJIN_TERRAIN);
    struct gt_strbuf      out;

    gt_strbuf_init(&out);
    clear_all();

    // registered, their defaults the knobs
    CHECK(gt_djin_count() == 12u);
    CHECK(real_of(GT_DJIN_TERRAIN, GT_TERRAIN_SIGMA, NULL, 0u) ==
          GT_CFG_TERRAIN_SIGMA);
    CHECK(strcmp(T->rows[GT_TERRAIN_SIGMA].var.knob,
                 "GT_CFG_TERRAIN_SIGMA") == 0);

    // standing, not order: the console over the command line over the
    // environment over a file
    CHECK(put("terrain.sigma=4", D_OPTION_ENV_SOURCE_OVERRIDE));
    CHECK(put("terrain.sigma=5", D_OPTION_ENV_SOURCE_FILE));
    setenv("GENTERP_TERRAIN_SIGMA", "7", 1);
    CHECK(gt_settings_import(&g_reg, "GENTERP_", NULL) == 0);
    CHECK(real_of(GT_DJIN_TERRAIN, GT_TERRAIN_SIGMA, NULL, 0u) == 4.0);
    CHECK(put("-terrain.sigma", D_OPTION_ENV_SOURCE_OVERRIDE));
    CHECK(real_of(GT_DJIN_TERRAIN, GT_TERRAIN_SIGMA, NULL, 0u) == 7.0);
    CHECK(put("-terrain.sigma", D_OPTION_ENV_SOURCE_ENVIRONMENT));
    CHECK(real_of(GT_DJIN_TERRAIN, GT_TERRAIN_SIGMA, NULL, 0u) == 5.0);

    gt_settings_explain(&g_reg, "terrain.sigma", &out);
    CHECK(strstr(gt_strbuf_text(&out), "(file)") != NULL);
    CHECK(strstr(gt_strbuf_text(&out), "GT_CFG_TERRAIN_SIGMA") != NULL);
    gt_strbuf_clear(&out);

    // what genterp checks: a refusal gives back what was there
    CHECK(put("terrain.sigma=9", D_OPTION_ENV_SOURCE_OVERRIDE));
    CHECK(put_says("terrain.sigma=999", "out of range"));
    CHECK(real_of(GT_DJIN_TERRAIN, GT_TERRAIN_SIGMA, NULL, 0u) == 9.0);
    CHECK(put_says("biome.forest.ground=red", "takes a color"));
    CHECK(put_says("layout.linear.at=3,x", "takes a cell"));
    CHECK(put_says("terrain.biome=volcanic", "not built"));
    CHECK(put_says("terrain.sigam=3", "did you mean terrain.sigma"));
    CHECK(put_says("layout.kind=force", "not built"));
    unsetenv("GENTERP_TERRAIN_SIGMA");
    setenv("GENTERP_TERRAIN_CURVE", "99", 1);
    CHECK(gt_settings_import(&g_reg, "GENTERP_", NULL) == 1);
    CHECK(real_of(GT_DJIN_TERRAIN, GT_TERRAIN_CURVE, NULL, 0u) ==
          GT_CFG_TERRAIN_CURVE);
    unsetenv("GENTERP_TERRAIN_CURVE");

    // the biome table, bound by the program from its knobs
    const struct gt_djin* B = gt_genterp_djin(GT_DJIN_BIOME);

    CHECK(gt_djin_named_real(B, GT_BIOME_TREE, GT_BIOME_FOREST) == 0.72);
    CHECK(strcmp(gt_djin_named_text(B, GT_BIOME_GROUND, GT_BIOME_DESERT),
                 "#e6c98c") == 0);
    CHECK(put("biome.forest.tree=0.9", D_OPTION_ENV_SOURCE_FILE));
    CHECK(gt_djin_named_real(B, GT_BIOME_TREE, GT_BIOME_FOREST) == 0.9);

    // instances: the most specific of equal standing; the highest standing
    // over all
    const int32_t linear = vertex_named("linear");
    const int32_t expr   = vertex_named("expressions");
    int32_t       chain[32];
    uint32_t      n      = gt_world_vertex_chain(&g_world, linear, chain, 32u);

    CHECK(put("terrain.algebra.relief=3", D_OPTION_ENV_SOURCE_FILE));
    CHECK(put("terrain.linear.relief=5", D_OPTION_ENV_SOURCE_FILE));
    CHECK(real_of(GT_DJIN_TERRAIN, GT_TERRAIN_RELIEF, chain, n) == 5.0);
    n = gt_world_vertex_chain(&g_world, expr, chain, 32u);
    CHECK(real_of(GT_DJIN_TERRAIN, GT_TERRAIN_RELIEF, chain, n) == 3.0);
    CHECK(put("terrain.relief=2", D_OPTION_ENV_SOURCE_OVERRIDE));
    CHECK(real_of(GT_DJIN_TERRAIN, GT_TERRAIN_RELIEF, chain, n) == 2.0);

    // a cell's scope is made when a setting names it
    CHECK(put("terrain.c3_m5.lift=4", D_OPTION_ENV_SOURCE_OVERRIDE));
    CHECK(gt_world_cell_instance(&g_world, 3, -5, 0) >= 0);
    CHECK(put_says("terrain.c3_x5.lift=4", "no setting"));

    // a script of the console's bindings loads them back
    gt_djin_script(D_OPTION_ENV_SOURCE_OVERRIDE, &out);
    CHECK(strstr(gt_strbuf_text(&out), "terrain.linear.relief") == NULL);
    CHECK(strstr(gt_strbuf_text(&out), "terrain.c3_m5.lift=4") != NULL);

    char* script = (char*)malloc(out.length + 1u);

    memcpy(script, gt_strbuf_text(&out), out.length + 1u);

    for (uint32_t d = 0u; d < gt_djin_count(); ++d)
    {
        gt_djin_clear_source(gt_djin_at(d), D_OPTION_ENV_SOURCE_OVERRIDE);
    }

    CHECK(real_of(GT_DJIN_TERRAIN, GT_TERRAIN_SIGMA, NULL, 0u) == 5.0);
    CHECK(gt_settings_load(&g_reg, script, D_OPTION_ENV_SOURCE_OVERRIDE,
                           NULL) == 0);
    CHECK(real_of(GT_DJIN_TERRAIN, GT_TERRAIN_SIGMA, NULL, 0u) == 9.0);
    free(script);

    // a file with a bad line costs that line
    gt_strbuf_clear(&out);
    CHECK(gt_settings_load(&g_reg, "decor.density=2\nbogus.x=1\n"
                           "water.margin=6 # comment\n",
                           D_OPTION_ENV_SOURCE_FILE, &out) == 1);
    CHECK(strstr(gt_strbuf_text(&out), "line 2") != NULL);
    CHECK(real_of(GT_DJIN_WATER, GT_WATER_MARGIN, NULL, 0u) == 6.0);

    // the exports a form is made from
    gt_strbuf_clear(&out);
    gt_djin_schema_json(&out);
    CHECK(gt_strbuf_text(&out)[0] == '[');
    CHECK(strstr(gt_strbuf_text(&out), "\"knob\":\"GT_CFG_TERRAIN_SIGMA\"") !=
          NULL);
    gt_strbuf_clear(&out);
    gt_djin_bindings_json(&out);
    CHECK(strstr(gt_strbuf_text(&out), "\"scope\":\"algebra\"") != NULL);

    gt_strbuf_free(&out);
    clear_all();

    return;
}


//==============================================================================
// 4.  WORLDS
//==============================================================================

static const struct gt_place*
place_named(const char* _instance)
{
    const int32_t v = vertex_named(_instance);

    return (const struct gt_place*)gt_vec_at(&g_world.places,
                                             (uint32_t)g_world.place_of[v]);
}

static void
test_worlds(void)
{
    clear_all();
    CHECK(gt_world_generate(&g_world) == GT_OK);

    const uint32_t first = g_world.hash;

    CHECK(g_world.places.count == 27u);
    CHECK(g_world.areas.count == 5u);
    CHECK(g_world.cells.count > 1000u);
    CHECK(g_world.roads.count > 30u);
    CHECK(g_world.props.count > 100u);
    CHECK(g_world.routes.count == g_world.roads.count);

    // the same settings make the same world
    CHECK(gt_world_generate(&g_world) == GT_OK);
    CHECK(g_world.hash == first);
    CHECK(put("world.seed=7", D_OPTION_ENV_SOURCE_OVERRIDE));
    CHECK(gt_world_generate(&g_world) == GT_OK);
    CHECK(g_world.hash != first);
    CHECK(put("-world.seed", D_OPTION_ENV_SOURCE_OVERRIDE));
    CHECK(gt_world_generate(&g_world) == GT_OK);
    CHECK(g_world.hash == first);

    // height follows mastery: the summit stands above the start
    CHECK(place_named("ftc")->height > place_named("counting")->height + 5.0f);
    CHECK(place_named("counting")->rank == 0);
    CHECK(place_named("ftc")->rank == 12);

    // the ladder: tier 1 alternates, the top is alpine
    CHECK(((const struct gt_area*)gt_vec_at(&g_world.areas, 1u))->biome ==
          GT_BIOME_FOREST);
    CHECK(((const struct gt_area*)gt_vec_at(&g_world.areas, 2u))->biome ==
          GT_BIOME_DESERT);
    CHECK(put("terrain.geometry.biome=mesa", D_OPTION_ENV_SOURCE_OVERRIDE));
    CHECK(gt_world_generate(&g_world) == GT_OK);
    CHECK(((const struct gt_area*)gt_vec_at(&g_world.areas, 2u))->biome ==
          GT_BIOME_MESA);

    // a pin, a cell's lift, water, stages
    CHECK(put("layout.ftc.at=2,-100", D_OPTION_ENV_SOURCE_OVERRIDE));
    CHECK(put("terrain.c0_m20.lift=6", D_OPTION_ENV_SOURCE_OVERRIDE));
    CHECK(gt_world_generate(&g_world) == GT_OK);
    CHECK( (place_named("ftc")->q == 2) && (place_named("ftc")->r == -100) );

    const int32_t cell = gt_world_cell_at(&g_world, 0, -20);

    CHECK(cell >= 0);
    CHECK( (cell >= 0) &&
           (((const struct gt_cell*)gt_vec_at(&g_world.cells,
                                              (uint32_t)cell))->flags &
            GT_CELL_EDITED) );
    CHECK(put("water.kind=none", D_OPTION_ENV_SOURCE_OVERRIDE));
    CHECK(put("world.stages=-decor", D_OPTION_ENV_SOURCE_OVERRIDE));
    CHECK(gt_world_generate(&g_world) == GT_OK);
    CHECK(g_world.props.count == 0u);

    // no sea: lakes and rivers are the features'
    uint32_t water = 0u;

    for (uint32_t i = 0u; i < g_world.cells.count; ++i)
    {
        const uint32_t f = ((const struct gt_cell*)gt_vec_at(&g_world.cells,
                                                             i))->flags;

        water += ( (f & GT_CELL_WATER) &&
                   !(f & (GT_CELL_LAKE | GT_CELL_RIVER)) ) ? 1u : 0u;
    }

    CHECK(water == 0u);

    // every layout kind and direction generates
    const char* kinds[] = { "layout.kind=radial", "layout.kind=spiral",
                            "layout.kind=grid", "layout.direction=east",
                            "water.kind=lakes", "road.kind=straight" };

    for (size_t k = 0u; k < sizeof(kinds) / sizeof(kinds[0]); ++k)
    {
        CHECK(put(kinds[k], D_OPTION_ENV_SOURCE_OVERRIDE));
        CHECK(gt_world_generate(&g_world) == GT_OK);
    }

    // too small a world says so; the limit is an unsigned 32-bit count
    CHECK(put("world.cell_limit=200", D_OPTION_ENV_SOURCE_OVERRIDE));
    CHECK(gt_world_generate(&g_world) == GT_ERR_CAPACITY);
    CHECK(strstr(g_world.error, "cell_limit") != NULL);
    CHECK(put("world.cell_limit=4294967295", D_OPTION_ENV_SOURCE_OVERRIDE));
    CHECK(!put("world.cell_limit=4294967296", D_OPTION_ENV_SOURCE_OVERRIDE));
    CHECK(!put("world.cell_limit=0", D_OPTION_ENV_SOURCE_OVERRIDE));
    CHECK(gt_djin_int(gt_genterp_djin(GT_DJIN_WORLD), GT_WORLD_CELL_LIMIT,
                      NULL, 0u) == 4294967295LL);

    clear_all();
    CHECK(gt_world_generate(&g_world) == GT_OK);
    CHECK(g_world.hash == first);

    // the graph's mapping is a djin too
    CHECK(put("graph.site_types=nothing", D_OPTION_ENV_SOURCE_OVERRIDE));
    CHECK(put("graph.gate_types=nothing", D_OPTION_ENV_SOURCE_OVERRIDE));
    CHECK(gt_world_rebuild(&g_world) == GT_OK);
    CHECK(gt_world_generate(&g_world) == GT_ERR_EMPTY);
    clear_all();
    CHECK(gt_world_rebuild(&g_world) == GT_OK);
    CHECK(gt_world_generate(&g_world) == GT_OK);
    CHECK(g_world.hash == first);

    return;
}


//==============================================================================
// 5.  THE CONSOLE
//==============================================================================

static int
says(struct gt_console* _con,
     const char*        _line,
     int32_t            _status,
     const char*        _part)
{
    struct gt_strbuf out;

    gt_strbuf_init(&out);

    const int32_t status = gt_console_run(_con, _line, &out);
    const int     ok     = (status == _status) &&
                           ( (_part == NULL) ||
                             (strstr(gt_strbuf_text(&out), _part) != NULL) );

    if (!ok)
    {
        printf("  console: %s -> %d: %s\n", _line, (int)status,
               gt_strbuf_text(&out));
    }

    gt_strbuf_free(&out);

    return ok;
}

static const struct gt_body*
body_at(int32_t _index)
{
    return (const struct gt_body*)gt_vec_at(&g_world.bodies,
                                            (uint32_t)_index);
}

static uint32_t
bodies_of(int32_t  _kind,
          uint32_t _flags)
{
    uint32_t n = 0u;

    for (uint32_t b = 0u; b < g_world.bodies.count; ++b)
    {
        const struct gt_body* body = body_at((int32_t)b);

        n += ( ( (_kind < 0) || (body->kind == _kind) ) &&
               ((body->flags & _flags) == _flags) ) ? 1u : 0u;
    }

    return n;
}

// every place landed; every tile on a facet of its own, marked with it
static int
landed(void)
{
    if (g_world.landings.count != g_world.places.count)
    {
        return 0;
    }

    for (uint32_t l = 0u; l < g_world.landings.count; ++l)
    {
        const struct gt_landing* landing = (const struct gt_landing*)
                                           gt_vec_at(&g_world.landings, l);

        for (int32_t k = 0; (k < landing->slot_count) && !landing->orbit;
             ++k)
        {
            const int32_t f = *(const int32_t*)gt_vec_at(
                                  &g_world.landing_slots,
                                  (uint32_t)(landing->first_slot + k));
            const struct gt_facet* facet = (f >= 0)
                                         ? (const struct gt_facet*)gt_vec_at(
                                               &g_world.facets, (uint32_t)f)
                                         : NULL;

            if ( (!facet) ||
                 (facet->place != landing->place) ||
                 (facet->slot != k) ||
                 (facet->body != landing->body) ||
                 !(facet->flags & GT_FACET_TILE) )
            {
                return 0;
            }
        }
    }

    return 1;
}

static void
test_cosmos(void)
{
    char name[128];

    clear_all();
    CHECK(gt_world_generate(&g_world) == GT_OK);

    // the planet: one world holds the course, about one star or a pair
    const uint32_t first = g_world.hash;

    CHECK(bodies_of(GT_BODY_CORE, 0u) == 1u);
    CHECK(bodies_of(GT_BODY_STAR, 0u) >= 1u);
    CHECK(bodies_of(-1, GT_BODY_COURSE) == 1u);
    CHECK(g_world.home >= 0);
    CHECK(body_at(g_world.home)->flags & GT_BODY_HOME);
    CHECK(gt_world_body_name(&g_world, g_world.home, name,
                             sizeof(name)) > 0u);
    CHECK(strcmp(name, "Mathematics") == 0);
    CHECK(body_at(g_world.home)->facet_count ==
          10 * body_at(g_world.home)->resolution *
               body_at(g_world.home)->resolution + 2);
    CHECK(landed());
    CHECK(g_world.lanes.count == g_world.roads.count);
    CHECK(g_world.asteroids.count > 0u);

    uint32_t course = 0u;
    uint32_t round  = 0u;

    for (uint32_t i = 0u; i < g_world.facets.count; ++i)
    {
        const struct gt_facet* f = (const struct gt_facet*)gt_vec_at(
                                       &g_world.facets, i);
        const double           r = sqrt((double)f->x * f->x +
                                        (double)f->y * f->y +
                                        (double)f->z * f->z);

        course += (f->flags & GT_FACET_COURSE) ? 1u : 0u;
        round  += (fabs(r - 1.0) < 1e-5) ? 1u : 0u;
    }

    CHECK(course > 1000u);
    CHECK(round == g_world.facets.count);

    // the same settings make the same cosmos
    CHECK(gt_world_generate(&g_world) == GT_OK);
    CHECK(g_world.hash == first);

    // the tessellations, at a frequency of 8
    CHECK(put("cosmos.resolution=8", D_OPTION_ENV_SOURCE_OVERRIDE));
    CHECK(gt_world_generate(&g_world) == GT_OK);
    CHECK(body_at(g_world.home)->facet_count == 642);
    CHECK(put("cosmos.tessellation=quad", D_OPTION_ENV_SOURCE_OVERRIDE));
    CHECK(gt_world_generate(&g_world) == GT_OK);
    CHECK(body_at(g_world.home)->facet_count == 384);
    CHECK(landed());
    CHECK(put("cosmos.tessellation=points", D_OPTION_ENV_SOURCE_OVERRIDE));
    CHECK(gt_world_generate(&g_world) == GT_OK);
    CHECK(body_at(g_world.home)->facet_count == 642);
    CHECK(put("cosmos.tessellation=voxel", D_OPTION_ENV_SOURCE_OVERRIDE));
    CHECK(gt_world_generate(&g_world) == GT_OK);

    const struct gt_facet* voxel = (const struct gt_facet*)gt_vec_at(
                                       &g_world.facets, (uint32_t)body_at(
                                           g_world.home)->first_facet);

    CHECK( (voxel->axis >= 0) && (voxel->axis < 6) &&
           (voxel->corner_count == 0) );
    CHECK(landed());
    CHECK(put("-cosmos.tessellation", D_OPTION_ENV_SOURCE_OVERRIDE));
    CHECK(put("-cosmos.resolution", D_OPTION_ENV_SOURCE_OVERRIDE));

    // a system: a world for each area; the gate in orbit; lanes through
    // space between worlds
    CHECK(put("cosmos.form=system", D_OPTION_ENV_SOURCE_OVERRIDE));
    CHECK(gt_world_generate(&g_world) == GT_OK);
    CHECK(bodies_of(-1, GT_BODY_COURSE) == 5u);
    CHECK(landed());

    uint32_t orbits = 0u;
    uint32_t space  = 0u;

    for (uint32_t l = 0u; l < g_world.landings.count; ++l)
    {
        orbits += ((const struct gt_landing*)gt_vec_at(&g_world.landings,
                                                       l))->orbit ? 1u : 0u;
    }

    for (uint32_t l = 0u; l < g_world.lanes.count; ++l)
    {
        space += (((const struct gt_lane*)gt_vec_at(&g_world.lanes,
                                                    l))->point_count == 0)
                     ? 1u : 0u;
    }

    CHECK(orbits == 1u);
    CHECK(space > 0u);

    // an area on a moon of the world before it
    CHECK(put("cosmos.algebra.holder=moon", D_OPTION_ENV_SOURCE_OVERRIDE));
    CHECK(gt_world_generate(&g_world) == GT_OK);

    int32_t algebra = -1;

    for (uint32_t b = 0u; b < g_world.bodies.count; ++b)
    {
        (void)gt_world_body_name(&g_world, (int32_t)b, name, sizeof(name));
        algebra = (strcmp(name, "Forest of Algebra") == 0) ? (int32_t)b
                                                           : algebra;
    }

    CHECK( (algebra >= 0) &&
           (body_at(algebra)->kind == GT_BODY_MOON) &&
           (body_at(body_at(algebra)->parent)->area == 0) );
    CHECK(landed());

    // systems: one for each tier, or as many as asked
    CHECK(put("cosmos.form=systems", D_OPTION_ENV_SOURCE_OVERRIDE));
    CHECK(gt_world_generate(&g_world) == GT_OK);
    CHECK(bodies_of(GT_BODY_CORE, 0u) == 4u);
    CHECK(put("cosmos.group=count", D_OPTION_ENV_SOURCE_OVERRIDE));
    CHECK(put("cosmos.systems=2", D_OPTION_ENV_SOURCE_OVERRIDE));
    CHECK(gt_world_generate(&g_world) == GT_OK);
    CHECK(bodies_of(GT_BODY_CORE, 0u) == 2u);
    CHECK(landed());

    // the cell limit holds the cosmos too, and says so
    CHECK(put("world.cell_limit=5000", D_OPTION_ENV_SOURCE_OVERRIDE));
    CHECK(gt_world_generate(&g_world) == GT_ERR_CAPACITY);
    CHECK(strstr(g_world.error, "facets") != NULL);
    CHECK(put("-world.cell_limit", D_OPTION_ENV_SOURCE_OVERRIDE));

    // without the stage, no cosmos
    CHECK(put("world.stages=-cosmos", D_OPTION_ENV_SOURCE_OVERRIDE));
    CHECK(gt_world_generate(&g_world) == GT_OK);
    CHECK( (g_world.bodies.count == 0u) && (g_world.home == -1) );

    clear_all();
    CHECK(gt_world_generate(&g_world) == GT_OK);
    CHECK(g_world.hash == first);

    return;
}

static void
test_console(void)
{
    struct gt_console con;

    clear_all();
    gt_console_init(&con, &g_reg, &g_world);

    CHECK(says(&con, "set terrain.sigma 5", GT_CONSOLE_OK,
               "terrain.sigma = 5"));
    CHECK(con.changed == GT_STAGE_WORLD);
    CHECK(says(&con, "get -v terrain.sigma", GT_CONSOLE_OK, "(console)"));
    CHECK(says(&con, "set graph.site_types=unit", GT_CONSOLE_OK, NULL));
    CHECK(con.changed == GT_STAGE_GRAPH);
    CHECK(says(&con, "set terrain.sigma=0", GT_CONSOLE_FAILED,
               "out of range"));
    CHECK(says(&con, "get terrain.sigma", GT_CONSOLE_OK, "= 5"));
    CHECK(says(&con, "set terrain.algebra.lift=2", GT_CONSOLE_OK, NULL));
    CHECK(says(&con, "bindings console", GT_CONSOLE_OK,
               "terrain.algebra.lift=2"));
    CHECK(says(&con, "unset terrain.sigma", GT_CONSOLE_OK, "= 6"));
    CHECK(says(&con, "generate", GT_CONSOLE_OK, "hash"));
    CHECK(says(&con, "preview 40", GT_CONSOLE_OK, "~"));
    CHECK(says(&con, "instances checkpoint", GT_CONSOLE_OK,
               "linear_checkpoint"));
    CHECK(says(&con, "djins", GT_CONSOLE_OK, "terrain"));
    CHECK(says(&con, "reset", GT_CONSOLE_OK, "12 djins"));
    CHECK(says(&con, "settings water", GT_CONSOLE_OK, "water.kind = island"));
    CHECK(says(&con, "frobnicate", GT_CONSOLE_UNKNOWN, NULL));
    CHECK(says(&con, "set nope.x=1", GT_CONSOLE_FAILED, "no setting"));
    CHECK(says(&con, "help set", GT_CONSOLE_OK, "djin.variable"));

    clear_all();

    return;
}


//==============================================================================
// 5a. PATHS
//==============================================================================

// whether two hexes touch
static int
touching(const int32_t* _a,
         const int32_t* _b)
{
    return gt_hex_distance(_a[0], _a[1], _b[0], _b[1]) == 1;
}

static const int32_t*
slot_hex(int32_t _place,
         int32_t _slot)
{
    const struct gt_place* p = (const struct gt_place*)gt_vec_at(
                                   &g_world.places, (uint32_t)_place);

    return (const int32_t*)gt_vec_at(&g_world.slot_hexes,
                                     (uint32_t)(p->first_slot + _slot));
}

// whether a hex is one of a place's
static int
in_footprint(int32_t        _place,
             const int32_t* _h)
{
    const struct gt_place* p = (const struct gt_place*)gt_vec_at(
                                   &g_world.places, (uint32_t)_place);

    for (int32_t k = 0; k < p->slot_count; ++k)
    {
        const int32_t* s = slot_hex(_place, k);

        if ( (s[0] == _h[0]) &&
             (s[1] == _h[1]) )
        {
            return 1;
        }
    }

    return 0;
}

// every trail a chain from the footprint it leaves to the one it reaches
static int
trails_chained(void)
{
    for (uint32_t t = 0u; t < g_world.trails.count; ++t)
    {
        const struct gt_trail* tr = (const struct gt_trail*)gt_vec_at(
                                        &g_world.trails, t);
        const int32_t from[2] = { tr->from_q, tr->from_r };
        const int32_t to[2]   = { tr->to_q, tr->to_r };

        if ( (tr->from >= 0) &&
             !in_footprint(tr->from, from) &&
             (tr->kind != GT_TRAIL_SPUR) )
        {
            return 0;
        }

        if ( (tr->to >= 0) &&
             !in_footprint(tr->to, to) )
        {
            return 0;
        }

        if (tr->hex_count == 0)
        {
            if ( (tr->to >= 0) &&
                 !touching(from, to) )
            {
                return 0;
            }

            continue;
        }

        const int32_t* first = (const int32_t*)gt_vec_at(
                                   &g_world.trail_hexes,
                                   (uint32_t)tr->first_hex);
        const int32_t* last  = (const int32_t*)gt_vec_at(
                                   &g_world.trail_hexes,
                                   (uint32_t)(tr->first_hex +
                                              tr->hex_count - 1));

        if ( !touching(from, first) ||
             ( (tr->to >= 0) &&
               !touching(last, to) ) )
        {
            return 0;
        }

        for (int32_t i = 0; i + 1 < tr->hex_count; ++i)
        {
            if (!touching((const int32_t*)gt_vec_at(
                              &g_world.trail_hexes,
                              (uint32_t)(tr->first_hex + i)),
                          (const int32_t*)gt_vec_at(
                              &g_world.trail_hexes,
                              (uint32_t)(tr->first_hex + i + 1))))
            {
                return 0;
            }
        }
    }

    return 1;
}

// how many trails of a kind
static uint32_t
trails_of(int32_t _kind)
{
    uint32_t n = 0u;

    for (uint32_t t = 0u; t < g_world.trails.count; ++t)
    {
        n += (((const struct gt_trail*)gt_vec_at(&g_world.trails, t))->kind ==
              _kind) ? 1u : 0u;
    }

    return n;
}

// whether every hex the layout planned -- footprints and trails -- is
// reached from the first by steps between touching hexes
static int
plan_connected(void)
{
    const uint32_t    ns = g_world.slot_hexes.count;
    const uint32_t    n  = ns + g_world.trail_hexes.count;
    int32_t*          q  = (int32_t*)malloc(sizeof(int32_t) * (n + 1u) * 3u);
    struct gt_hex_map at;
    uint32_t          reached = 0u;

    if ( (q == NULL) ||
         (gt_hex_map_init(&at, n * 2u + 16u) != GT_OK) )
    {
        free(q);

        return 0;
    }

    int32_t* r    = q + n + 1u;
    int32_t* seen = r + n + 1u;

    for (uint32_t i = 0u; i < n; ++i)
    {
        const int32_t* h = (i < ns) ? (const int32_t*)gt_vec_at(
                                          &g_world.slot_hexes, i)
                                    : (const int32_t*)gt_vec_at(
                                          &g_world.trail_hexes, i - ns);

        q[i]    = h[0];
        r[i]    = h[1];
        seen[i] = 0;
        gt_hex_map_put(&at, h[0], h[1], (int32_t)i);
    }

    // breadth first from the first hex, through the queue in seen order
    int32_t* queue = (int32_t*)malloc(sizeof(int32_t) * (n + 1u));
    uint32_t head  = 0u;
    uint32_t tail  = 0u;

    if ( (queue != NULL) &&
         (n > 0u) )
    {
        queue[tail++] = 0;
        seen[0]       = 1;

        while (head < tail)
        {
            const int32_t i = queue[head++];

            ++reached;

            for (int32_t d = 0; d < 6; ++d)
            {
                const int32_t j = gt_hex_map_get(
                                      &at, q[i] + GT_HEX_DIRECTIONS[d][0],
                                      r[i] + GT_HEX_DIRECTIONS[d][1]);

                if ( (j >= 0) &&
                     !seen[j] )
                {
                    seen[j]       = 1;
                    queue[tail++] = j;
                }
            }
        }
    }

    // a hex listed twice (a junction) counts once
    uint32_t distinct = 0u;

    for (uint32_t i = 0u; i < n; ++i)
    {
        distinct += (gt_hex_map_get(&at, q[i], r[i]) == (int32_t)i) ? 1u : 0u;
    }

    free(queue);
    free(q);
    gt_hex_map_free(&at);

    return reached == distinct;
}

// whether every footprint of more than one hex that a chain shape makes is
// one: each slot beside the next
static int
footprints_chained(void)
{
    for (uint32_t p = 0u; p < g_world.places.count; ++p)
    {
        const struct gt_place* pl = (const struct gt_place*)gt_vec_at(
                                        &g_world.places, p);

        if (pl->gate)
        {
            continue;
        }

        for (int32_t k = 0; k + 1 < pl->slot_count; ++k)
        {
            if (!touching(slot_hex((int32_t)p, k),
                          slot_hex((int32_t)p, k + 1)))
            {
                return 0;
            }
        }
    }

    return 1;
}

static void
test_paths(void)
{
    clear_all();
    CHECK(gt_world_generate(&g_world) == GT_OK);

    // any layout: footprints are planned, a slot a hex
    CHECK(g_world.slot_hexes.count == g_world.slots.count);
    CHECK(g_world.trails.count == 0u);
    CHECK( (place_named("counting")->q == slot_hex(
                                              g_world.place_of[
                                                  vertex_named("counting")],
                                              0)[0]) );

    // coils: the hexagon as one chain
    CHECK(put("path.footprint=coil", D_OPTION_ENV_SOURCE_OVERRIDE));
    CHECK(gt_world_generate(&g_world) == GT_OK);
    CHECK(footprints_chained());

    // lines in a layered layout: chains too, with room kept for them
    CHECK(put("path.footprint=line", D_OPTION_ENV_SOURCE_OVERRIDE));
    CHECK(gt_world_generate(&g_world) == GT_OK);
    CHECK(footprints_chained());
    CHECK(place_named("counting")->slot_count == 7);

    // the sketch: one chain, every hex beside the next
    clear_all();
    CHECK(put("layout.kind=trail", D_OPTION_ENV_SOURCE_OVERRIDE));
    CHECK(put("path.footprint=trail", D_OPTION_ENV_SOURCE_OVERRIDE));
    CHECK(put("path.gap=0", D_OPTION_ENV_SOURCE_OVERRIDE));
    CHECK(put("path.linearity=1", D_OPTION_ENV_SOURCE_OVERRIDE));
    CHECK(put("path.cross=none", D_OPTION_ENV_SOURCE_OVERRIDE));
    CHECK(gt_world_generate(&g_world) == GT_OK);
    CHECK(g_world.trails.count == g_world.places.count - 1u);
    CHECK(trails_of(GT_TRAIL_TRUNK) == g_world.places.count - 1u);
    CHECK(footprints_chained());
    CHECK(trails_chained());
    CHECK(plan_connected());

    // footprints are plazas; trails are trails
    uint32_t plazas = 0u;

    for (uint32_t i = 0u; i < g_world.slots.count; ++i)
    {
        const int32_t c = ((const int32_t*)g_world.slots.data)[i];

        plazas += ( (c >= 0) &&
                    (((const struct gt_cell*)gt_vec_at(
                          &g_world.cells, (uint32_t)c))->flags &
                     GT_CELL_PLAZA) ) ? 1u : 0u;
    }

    CHECK(plazas == g_world.slots.count);

    const uint32_t sketch = g_world.hash;

    CHECK(gt_world_generate(&g_world) == GT_OK);
    CHECK(g_world.hash == sketch);

    // a place forced down a side path
    CHECK(put("path.negatives.branch=side", D_OPTION_ENV_SOURCE_OVERRIDE));
    CHECK(gt_world_generate(&g_world) == GT_OK);
    CHECK(trails_of(GT_TRAIL_SIDE) >= 1u);
    CHECK(trails_chained());

    // the defaults: gaps of trail, forks, cross paths, junctions
    clear_all();
    CHECK(put("layout.kind=trail", D_OPTION_ENV_SOURCE_OVERRIDE));
    CHECK(gt_world_generate(&g_world) == GT_OK);
    CHECK(trails_chained());
    CHECK(plan_connected());
    CHECK(trails_of(GT_TRAIL_CROSS) >= 1u);

    uint32_t trail_cells = 0u;
    int      apart       = 1;

    for (uint32_t i = 0u; i < g_world.cells.count; ++i)
    {
        const struct gt_cell* c = (const struct gt_cell*)gt_vec_at(
                                      &g_world.cells, i);

        trail_cells += (c->flags & GT_CELL_TRAIL) ? 1u : 0u;
        apart        = apart && ( !(c->flags & GT_CELL_TRAIL) ||
                                  !(c->flags & GT_CELL_PLAZA) );
    }

    CHECK(trail_cells > 0u);
    CHECK(apart);

    // every edge between places has a road, along its trail
    uint32_t edges = 0u;

    for (uint32_t e = 0u; e < gt_graph_edge_count(&g_world.graph); ++e)
    {
        const struct gt_edge* edge = gt_graph_edge(&g_world.graph, (int32_t)e);

        edges += ( (g_world.place_of[edge->from] >= 0) &&
                   (g_world.place_of[edge->to] >= 0) ) ? 1u : 0u;
    }

    CHECK(g_world.roads.count == edges);

    // linear: no side paths; branching: some
    CHECK(put("path.linearity=1", D_OPTION_ENV_SOURCE_OVERRIDE));
    CHECK(gt_world_generate(&g_world) == GT_OK);
    CHECK(trails_of(GT_TRAIL_SIDE) == 0u);
    CHECK(put("path.linearity=0", D_OPTION_ENV_SOURCE_OVERRIDE));
    CHECK(gt_world_generate(&g_world) == GT_OK);
    CHECK(trails_of(GT_TRAIL_SIDE) >= 3u);
    CHECK(trails_chained());
    CHECK(plan_connected());

    // loops and spurs
    CHECK(put("path.shortcuts=2", D_OPTION_ENV_SOURCE_OVERRIDE));
    CHECK(put("path.spurs=3", D_OPTION_ENV_SOURCE_OVERRIDE));
    CHECK(gt_world_generate(&g_world) == GT_OK);
    CHECK(trails_of(GT_TRAIL_SHORTCUT) == 2u);
    CHECK(trails_of(GT_TRAIL_SPUR) == 3u);
    CHECK(trails_chained());

    // a site's own edges make a branch: its hexes touch, each its parent's
    CHECK(put("path.footprint=branch", D_OPTION_ENV_SOURCE_OVERRIDE));
    CHECK(gt_world_generate(&g_world) == GT_OK);
    CHECK(trails_chained());

    {
        // linear/strategies' siblings: twostep beside onestep, bothsides
        // and fractions both beside twostep
        const int32_t          p  = g_world.place_of[vertex_named("linear")];
        const struct gt_place* pl = (const struct gt_place*)gt_vec_at(
                                        &g_world.places, (uint32_t)p);
        int                    together = 1;

        for (int32_t k = 1; k < pl->slot_count; ++k)
        {
            int beside = 0;

            for (int32_t j = 0; (j < k) && !beside; ++j)
            {
                beside = touching(slot_hex(p, k), slot_hex(p, j));
            }

            together = together && beside;
        }

        CHECK(together);
    }

    // a cross path that keeps around its crossings still arrives
    CHECK(put("path.crossing=around", D_OPTION_ENV_SOURCE_OVERRIDE));
    CHECK(put("path.cross=trail", D_OPTION_ENV_SOURCE_OVERRIDE));
    CHECK(gt_world_generate(&g_world) == GT_OK);
    CHECK(trails_chained());

    // pinned, the place stands where it is told, joined by a trail
    CHECK(put("layout.negatives.at=30,-30", D_OPTION_ENV_SOURCE_OVERRIDE));
    CHECK(gt_world_generate(&g_world) == GT_OK);
    CHECK(trails_chained());
    CHECK(in_footprint(g_world.place_of[vertex_named("negatives")],
                       (const int32_t[2]){ 30, -30 }));

    clear_all();

    return;
}


//==============================================================================
// 5b. FEATURES
//==============================================================================

static const struct gt_cell*
cell_of(int32_t _c)
{
    return (const struct gt_cell*)gt_vec_at(&g_world.cells, (uint32_t)_c);
}

static float
level_of(int32_t _c)
{
    return ((const float*)g_world.levels.data)[_c];
}

static uint32_t
features_of(int32_t _kind)
{
    uint32_t n = 0u;

    for (uint32_t f = 0u; f < g_world.features.count; ++f)
    {
        n += (((const struct gt_feature*)gt_vec_at(&g_world.features,
                                                    f))->kind == _kind)
                 ? 1u : 0u;
    }

    return n;
}

static uint32_t
cells_flagged(uint32_t _flags)
{
    uint32_t n = 0u;

    for (uint32_t i = 0u; i < g_world.cells.count; ++i)
    {
        n += (cell_of((int32_t)i)->flags & _flags) ? 1u : 0u;
    }

    return n;
}

// whether the water and the course hold: water at or above its floor, dry
// ground at its own height, no feature on a footprint, a trail only under
// a bridge, a lake held by its shores, a river never climbing
static int
waters_hold(void)
{
    for (uint32_t i = 0u; i < g_world.cells.count; ++i)
    {
        const struct gt_cell* c     = cell_of((int32_t)i);
        const float           level = level_of((int32_t)i);
        const int32_t         f     = ((const int32_t*)
                                           g_world.cell_features.data)[i];

        if ( (c->flags & GT_CELL_WATER) &&
             (level < c->height - 1e-4f) )
        {
            printf("  water below its floor: cell %u\n", (unsigned)i);
            return 0;
        }

        if ( !(c->flags & (GT_CELL_WATER | GT_CELL_LAVA | GT_CELL_BRIDGE)) &&
             (level != c->height) )
        {
            printf("  dry cell %u's level %g is not its height %g (%x)\n",
                   (unsigned)i, (double)level, (double)c->height,
                   (unsigned)c->flags);
            return 0;
        }

        if ( (f >= 0) &&
             (c->flags & GT_CELL_PLAZA) )
        {
            printf("  a feature on footprint cell %u\n", (unsigned)i);
            return 0;
        }

        if ( (c->flags & GT_CELL_BRIDGE) &&
             (c->flags & GT_CELL_RIVER) &&
             (c->flags & GT_CELL_TRAIL) &&
             (level > c->height - 0.4f) )
        {
            printf("  a bridge's deck in the water: cell %u\n", (unsigned)i);
            return 0;
        }

        if (c->flags & GT_CELL_LAKE)
        {
            for (int32_t d = 0; d < 6; ++d)
            {
                const int32_t j = gt_world_cell_at(
                                      &g_world, c->q + GT_HEX_DIRECTIONS[d][0],
                                      c->r + GT_HEX_DIRECTIONS[d][1]);

                if ( (j >= 0) &&
                     !(cell_of(j)->flags & (GT_CELL_WATER | GT_CELL_LAVA)) &&
                     (cell_of(j)->height < level - 0.13f) )
                {
                    printf("  lake cell %u spills to %d (%g < %g, %x)\n",
                           (unsigned)i, (int)j, (double)cell_of(j)->height,
                           (double)level, (unsigned)cell_of(j)->flags);
                    return 0;
                }
            }
        }
    }

    for (uint32_t f = 0u; f < g_world.features.count; ++f)
    {
        const struct gt_feature* ft = (const struct gt_feature*)gt_vec_at(
                                          &g_world.features, f);
        float                    last = 1e30f;

        if (ft->kind != GT_FK_RIVER)
        {
            continue;
        }

        for (int32_t k = 0; k < ft->cell_count; ++k)
        {
            const int32_t c = ((const int32_t*)g_world.feature_cells.data)
                                  [ft->first_cell + k];

            if (!(cell_of(c)->flags & GT_CELL_RIVER))
            {
                continue;
            }

            if (level_of(c) > last + 1e-4f)
            {
                printf("  river %u climbs at cell %d: %g after %g (hash %08x)"
                       "\n", (unsigned)f, (int)c, (double)level_of(c),
                       (double)last, (unsigned)g_world.hash);

                for (int32_t m = 0; m < ft->cell_count; ++m)
                {
                    const int32_t x = ((const int32_t*)
                                           g_world.feature_cells.data)
                                          [ft->first_cell + m];

                    printf("    %d (%d,%d) %x h %g level %g\n", (int)x,
                           (int)cell_of(x)->q, (int)cell_of(x)->r,
                           (unsigned)cell_of(x)->flags,
                           (double)cell_of(x)->height, (double)level_of(x));
                }

                return 0;
            }

            last = level_of(c);
        }
    }

    return 1;
}

static void
test_features(void)
{
    char name[96];

    clear_all();
    CHECK(gt_world_generate(&g_world) == GT_OK);
    CHECK(g_world.features.count > 0u);
    CHECK(g_world.levels.count == g_world.cells.count);
    CHECK(g_world.cell_features.count == g_world.cells.count);
    CHECK(waters_hold());
    CHECK(gt_world_feature_name(&g_world, 0, name, sizeof(name)) > 3u);
    CHECK(strcmp(gt_feature_kind_name(GT_FK_GLACIER), "glacier") == 0);

    // the course's own ground is the same with or without the wilds
    const uint32_t nslots = g_world.slots.count;
    float*         before = (float*)malloc(sizeof(float) * (nslots + 1u));

    for (uint32_t i = 0u; i < nslots; ++i)
    {
        const int32_t c = ((const int32_t*)g_world.slots.data)[i];

        before[i] = (c >= 0) ? cell_of(c)->height : 0.0f;
    }

    CHECK(put("world.stages=-feature", D_OPTION_ENV_SOURCE_OVERRIDE));
    CHECK(gt_world_generate(&g_world) == GT_OK);
    CHECK(g_world.features.count == 0u);
    CHECK(cells_flagged(GT_CELL_RIVER | GT_CELL_LAKE | GT_CELL_ICE) == 0u);

    int same = (g_world.slots.count == nslots);

    for (uint32_t i = 0u; same && (i < nslots); ++i)
    {
        const int32_t c = ((const int32_t*)g_world.slots.data)[i];

        same = (c < 0) || (cell_of(c)->height == before[i]);
    }

    CHECK(same);
    free(before);

    // each kind, asked for by count in every area
    static const char* const ASK[] =
    {
        "feature.valleys=1", "feature.ridges=1", "feature.canyons=1",
        "feature.mesas=1", "feature.buttes=1", "feature.plateaus=1",
        "feature.hills=2", "feature.peaks=1", "feature.volcanoes=1",
        "feature.dunes=1", "feature.craters=2", "feature.lakes=2",
        "feature.ponds=2", "feature.marshes=1", "feature.glaciers=1",
        "feature.rivers=3"
    };

    clear_all();
    CHECK(put("feature.density=0", D_OPTION_ENV_SOURCE_OVERRIDE));
    CHECK(gt_world_generate(&g_world) == GT_OK);
    CHECK(g_world.features.count == 0u);

    for (size_t k = 0u; k < sizeof(ASK) / sizeof(ASK[0]); ++k)
    {
        CHECK(put(ASK[k], D_OPTION_ENV_SOURCE_OVERRIDE));
    }

    CHECK(put("water.kind=none", D_OPTION_ENV_SOURCE_OVERRIDE));
    CHECK(gt_world_generate(&g_world) == GT_OK);

    for (int32_t kind = 0; kind < GT_FK_KINDS; ++kind)
    {
        if (kind == GT_FK_ISLAND)
        {
            continue;
        }

        if (features_of(kind) == 0u)
        {
            printf("  no %s made\n", gt_feature_kind_name(kind));
        }

        CHECK(features_of(kind) > 0u);
    }

    CHECK(cells_flagged(GT_CELL_RIVER) > 0u);
    CHECK(cells_flagged(GT_CELL_LAKE) > 0u);
    CHECK(cells_flagged(GT_CELL_ICE) > 0u);
    CHECK(cells_flagged(GT_CELL_MARSH) > 0u);
    CHECK(cells_flagged(GT_CELL_LAVA) > 0u);
    CHECK(waters_hold());

    const uint32_t many = g_world.hash;

    CHECK(gt_world_generate(&g_world) == GT_OK);
    CHECK(g_world.hash == many);

    // a feature's own seed moves them; the course stays
    CHECK(put("feature.seed=99", D_OPTION_ENV_SOURCE_OVERRIDE));
    CHECK(gt_world_generate(&g_world) == GT_OK);
    CHECK(g_world.hash != many);
    CHECK(waters_hold());

    // islands off a coast
    clear_all();
    CHECK(put("feature.islands=2", D_OPTION_ENV_SOURCE_OVERRIDE));
    CHECK(gt_world_generate(&g_world) == GT_OK);
    CHECK(features_of(GT_FK_ISLAND) > 0u);

    // on a trail: rivers pass under bridges
    clear_all();
    CHECK(put("layout.kind=trail", D_OPTION_ENV_SOURCE_OVERRIDE));
    CHECK(put("feature.rivers=4", D_OPTION_ENV_SOURCE_OVERRIDE));
    CHECK(gt_world_generate(&g_world) == GT_OK);
    CHECK(waters_hold());

    // ridges along the areas' borders
    CHECK(put("feature.ridge_borders=true", D_OPTION_ENV_SOURCE_OVERRIDE));
    CHECK(gt_world_generate(&g_world) == GT_OK);
    CHECK(features_of(GT_FK_RIDGE) > 0u);

    clear_all();

    return;
}


//==============================================================================
// 6.  CARRYING
//==============================================================================

// terrain.relief for a vertex of world _w, read through its chain
static double
relief_in(const struct gt_world* _w,
          const char*            _instance)
{
    int32_t        chain[GT_INTERNAL_TEST_CHAIN];
    const int32_t  v = gt_graph_find_instance(&_w->graph, _instance);
    const uint32_t n = (v >= 0) ? gt_world_vertex_chain(_w, v, chain,
                                                        GT_INTERNAL_TEST_CHAIN)
                                : 0u;

    return real_of(GT_DJIN_TERRAIN, GT_TERRAIN_RELIEF, chain, n);
}

static void
test_carry(void)
{
    static const char BEFORE[] =
        "c { region name=r1 { unit name=a { lesson name=x } }\n"
        "    region name=r2 { unit name=b { lesson name=y } } }\n";
    // a region before both: every instance moves
    static const char MOVED[] =
        "c { region name=r0 { unit name=z }\n"
        "    region name=r2 { unit name=b { lesson name=y } }\n"
        "    region name=r1 { unit name=a { lesson name=x } } }\n";
    static const char LOST[] =
        "c { region name=r1 { unit name=a { lesson name=x } } }\n";
    struct gt_world   w;

    clear_all();
    gt_world_init(&w);
    gt_world_attach(&w);
    CHECK(gt_world_load(&w, BEFORE, sizeof(BEFORE) - 1u) == GT_OK);
    CHECK(put("terrain.b.relief=3", D_OPTION_ENV_SOURCE_OVERRIDE));
    CHECK(put("terrain.r1.relief=2", D_OPTION_ENV_SOURCE_FILE));
    CHECK(relief_in(&w, "b") == 3.0);
    CHECK(relief_in(&w, "a") == 2.0);

    // bindings follow their instances' names, not their places
    CHECK(gt_world_load(&w, MOVED, sizeof(MOVED) - 1u) == GT_OK);
    CHECK(relief_in(&w, "b") == 3.0);
    CHECK(relief_in(&w, "a") == 2.0);
    CHECK(relief_in(&w, "z") == GT_CFG_TERRAIN_RELIEF);
    CHECK(gt_djin_held(-1, NULL) == 0u);

    // an instance lost is held, by source, until it is back
    CHECK(gt_world_load(&w, LOST, sizeof(LOST) - 1u) == GT_OK);
    CHECK(gt_djin_held(D_OPTION_ENV_SOURCE_OVERRIDE, NULL) == 1u);
    CHECK(gt_djin_held(D_OPTION_ENV_SOURCE_FILE, NULL) == 0u);
    CHECK(relief_in(&w, "a") == 2.0);
    CHECK(gt_world_load(&w, BEFORE, sizeof(BEFORE) - 1u) == GT_OK);
    CHECK(gt_djin_held(-1, NULL) == 0u);
    CHECK(relief_in(&w, "b") == 3.0);

    // the console's own binding still wins over the file's, as it did
    CHECK(put("terrain.r2.relief=5", D_OPTION_ENV_SOURCE_FILE));
    CHECK(relief_in(&w, "b") == 3.0);

    gt_djin_drop_held(-1);
    clear_all();
    gt_world_free(&w);
    gt_world_attach(&g_world);
    CHECK(gt_world_rebuild(&g_world) == GT_OK);

    return;
}


int
main(int    _argc,
     char** _argv)
{
    char message[256];

    if (_argc < 2)
    {
        printf("usage: genterp_tests COURSE.uxo\n");

        return 2;
    }

    g_text = read_file(_argv[1], &g_size);

    if (g_text == NULL)
    {
        printf("cannot read %s\n", _argv[1]);

        return 2;
    }

    (void)d_option_env_registry_init(&g_reg, "genterp");

    if (gt_register(&g_reg, message, sizeof(message)) != GT_OK)
    {
        printf("register: %s\n", message);

        return 2;
    }

    gt_world_init(&g_world);
    gt_world_attach(&g_world);

    if (gt_world_load(&g_world, g_text, g_size) != GT_OK)
    {
        printf("load: %s\n", g_world.error);

        return 2;
    }

    test_core();
    test_graph();
    test_djins();
    test_worlds();
    test_cosmos();
    test_paths();
    test_features();
    test_console();
    test_carry();

    gt_world_free(&g_world);
    free(g_text);
    printf("passed: %d   failed: %d\n", g_passed, g_failed);

    return (g_failed == 0) ? 0 : 1;
}
