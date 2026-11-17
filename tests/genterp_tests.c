/*******************************************************************************
* genterp [tests]                                                genterp_tests.c
*
*   genterp's suite: the core (math, randomness, the grid), templates and
* graphs, the djins (knobs, sources and standing, scopes, what genterp
* checks that option_env does not), worlds (determinism, pins, cells,
* stages, kinds), the console, and the twelve worlds whose hashes are held
* as values. It prints `passed: N   failed: 0` last.
*
*     out/genterp_tests tests/data/course.uxo
*
*
* path:      /tests/genterp_tests.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.11.10
*                                                            revised: 2026.11.16
*******************************************************************************/

#define _POSIX_C_SOURCE 200809L  // setenv

// std
#include <stdio.h>   // printf
#include <stdlib.h>  // malloc, free, setenv
#include <math.h>    // nan
#include <string.h>  // strstr, strcmp
// genterp
#include "../inc/genterp/c/console/console.h"  // gt_console
#include "../inc/genterp/c/core/gt_math.h"     // gt_math_*
#include "../inc/genterp/c/core/hex.h"         // gt_hex_*
#include "../inc/genterp/c/core/random.h"      // gt_rng, gt_noise
#include "../inc/genterp/c/djin/djin.h"        // gt_settings_*
#include "../inc/genterp/c/kit/hash.h"         // d_hash_*
#include "../inc/genterp/c/kit/random.h"       // d_random_*
#include "../inc/genterp/c/modules/world/records.h"  // gt_world_table_*
#include "../inc/genterp/c/modules/world/stem.h"     // gt_world_stem
#include "../inc/genterp/c/session.h"                // the core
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

    // the kit's splitmix64 is the old stream's, and its hash the old seeds':
    // what forwards to the kit one day gives the values it gives now
    struct dj_hash salt;
    uint64_t       kit = 42u ^ UINT64_C(0x9e3779b97f4a7c15);

    gt_rng_seed(&a, 42u);

    for (uint32_t d = 0u; d < 8u; ++d)
    {
        CHECK(gt_rng_next(&a) == d_random_splitmix64(&kit));
    }

    d_hash_start(&salt);
    d_hash_bytes(&salt, "terrain", 7u);
    kit = (UINT64_C(0x5eed) ^ d_hash_value64(&salt)) ^
          UINT64_C(0x9e3779b97f4a7c15);
    CHECK(gt_seed_derive(UINT64_C(0x5eed), "terrain") ==
          d_random_splitmix64(&kit));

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
    CHECK(gt_djin_count() == 10u);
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

    uint32_t water = 0u;

    for (uint32_t i = 0u; i < g_world.cells.count; ++i)
    {
        water += (((const struct gt_cell*)gt_vec_at(&g_world.cells, i))->flags &
                  GT_CELL_WATER) ? 1u : 0u;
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
    CHECK(says(&con, "reset", GT_CONSOLE_OK, "10 djins"));
    CHECK(says(&con, "settings water", GT_CONSOLE_OK, "water.kind = island"));
    CHECK(says(&con, "frobnicate", GT_CONSOLE_UNKNOWN, NULL));
    CHECK(says(&con, "set nope.x=1", GT_CONSOLE_FAILED, "no setting"));
    CHECK(says(&con, "help set", GT_CONSOLE_OK, "djin.variable"));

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


//==============================================================================
// 7.  PINS
//==============================================================================

// one pinned world: the console lines that set it, and its hash
struct pin
{
    const char* lines[4];
    uint32_t    hash;  // version 1's, in 32 bits: what every pin has been
    uint64_t    wide;  // the same feed's value in 64 bits
};

// bytes_fnv
//   FNV-1a in 32 and in 64 bits over bytes as they lie in memory: the
// world's hash as it was taken before the field lists.
static void
bytes_fnv(uint32_t*   _hash,
          uint64_t*   _wide,
          const void* _data,
          size_t      _size)
{
    const unsigned char* p = (const unsigned char*)_data;

    for (size_t i = 0u; i < _size; ++i)
    {
        *_hash = (*_hash ^ p[i]) * 16777619u;
        *_wide = (*_wide ^ p[i]) * UINT64_C(1099511628211);
    }

    return;
}

// bytes_hash
//   the world's hash over its tables' bytes as they lie, a cell's instance
// as -1. On a platform whose bytes lie high byte first it is not the
// world's hash, and this gives the world's own, so the check that compares
// them holds there by the field lists alone.
static uint32_t
bytes_hash(const struct gt_world* _world,
           uint64_t*              _wide)
{
    const uint32_t probe = 1u;
    unsigned char  low   = 0u;
    uint32_t       hash  = 2166136261u;
    uint64_t       wide  = UINT64_C(14695981039346656037);

    memcpy(&low, &probe, 1u);

    if (low != 1u)
    {
        struct dj_hash lists;

        d_hash_start(&lists);
        gt_world_hash_version1(_world, &lists);
        *_wide = d_hash_value64(&lists);

        return _world->hash;
    }

    for (uint32_t i = 0u; i < _world->cells.count; ++i)
    {
        struct gt_cell c = *(const struct gt_cell*)gt_vec_at(&_world->cells,
                                                              i);

        c.instance = -1;
        bytes_fnv(&hash, &wide, &c, sizeof(c));
    }

    for (int32_t t = GT_WORLD_TABLE_PLACES; t < GT_WORLD_TABLES_HASHED; ++t)
    {
        const struct gt_vec* rows = gt_world_table_rows(_world, t);

        bytes_fnv(&hash, &wide, rows->data,
                  (size_t)rows->count * rows->element);
    }

    *_wide = wide;

    return hash;
}

// test_tables
//   every table of a world has a name, its rows and a field list that
// covers a row exactly; and a NaN in one is found.
static void
test_tables(void)
{
    int32_t  table = -1;
    uint32_t field = 0u;
    size_t   row   = 0u;

    CHECK(gt_world_tables_check(&table, &field) == (int32_t)D_RECORD_OK);
    CHECK(table == -1);

    clear_all();
    CHECK(gt_world_generate(&g_world) == GT_OK);

    for (int32_t t = 0; t < (int32_t)GT_WORLD_TABLE_COUNT; ++t)
    {
        const struct dj_record* record = gt_world_table_record(t);
        const struct gt_vec*    rows   = gt_world_table_rows(&g_world, t);

        CHECK(gt_world_table_name(t) != NULL);
        CHECK(record != NULL);
        CHECK(rows != NULL);
        CHECK( (record != NULL) &&
               (rows != NULL)   &&
               (record->size == rows->element) );
        CHECK( (record != NULL) &&
               (d_record_check(record, NULL) == D_RECORD_OK) );
    }

    CHECK(gt_world_table_name(-1) == NULL);
    CHECK(gt_world_table_record((int32_t)GT_WORLD_TABLE_COUNT) == NULL);
    CHECK(gt_world_table_rows(&g_world, 99) == NULL);
    CHECK(strcmp(gt_world_table_name(GT_WORLD_TABLE_CELLS), "cells") == 0);
    CHECK(strcmp(gt_world_table_name(GT_WORLD_TABLE_STATIONS),
                 "stations") == 0);
    CHECK(gt_world_table_record(GT_WORLD_TABLE_BODIES)->size == 112u);
    CHECK(gt_world_table_record(GT_WORLD_TABLE_BODIES)->field_count == 28u);

    // a host reads a cell by the list alone
    {
        const struct dj_record* cell =
            gt_world_table_record(GT_WORLD_TABLE_CELLS);
        const struct gt_cell*   c    =
            (const struct gt_cell*)gt_vec_at(&g_world.cells, 7u);
        double                  height = 0.0;
        int64_t                 biome  = 0;

        CHECK(d_field_read_real(&cell->fields[d_record_find(cell, "height")],
                                c, 0u, &height));
        CHECK(height == (double)c->height);
        CHECK(d_field_read_int(&cell->fields[d_record_find(cell, "biome")],
                               c, 0u, &biome));
        CHECK(biome == (int64_t)c->biome);
    }

    // a NaN among what the hash reads is found: its table, row and field
    CHECK(!gt_world_refusal(&g_world, &table, &row, &field));
    {
        struct gt_prop* prop = (struct gt_prop*)gt_vec_at(&g_world.props,
                                                          5u);
        const float     kept = prop->scale;
        struct dj_hash  hash;

        prop->scale = (float)nan("");
        CHECK(gt_world_refusal(&g_world, &table, &row, &field));
        CHECK(table == (int32_t)GT_WORLD_TABLE_PROPS);
        CHECK(row == 5u);
        CHECK(field == d_record_find(
                           gt_world_table_record(GT_WORLD_TABLE_PROPS),
                           "scale"));
        d_hash_start(&hash);
        gt_world_hash_version1(&g_world, &hash);
        CHECK(d_hash_refused(&hash));
        prop->scale = kept;
        CHECK(!gt_world_refusal(&g_world, NULL, NULL, NULL));
    }

    return;
}

// test_states
//   two worlds in one process, each over a state of its own (ruling 12): a
// setting made in one is not seen by the other, and each keeps its own
// across the other's growing.
static void
test_states(void)
{
    struct dj_option_env_registry registry;
    struct gt_console             console;
    struct gt_strbuf              reply;
    struct gt_world               other;
    struct gt_djin_state*         state = gt_djin_state_new();
    struct gt_djin_state*         was   = NULL;
    char                          message[256];

    CHECK(state != NULL);

    if (state == NULL)
    {
        return;
    }

    // the second world, over its own state and registry
    was = gt_djin_state_use(state);
    CHECK(was == NULL);
    CHECK(gt_djin_count() == 0u);
    (void)d_option_env_registry_init(&registry, "genterp");
    CHECK(gt_register(&registry, message, sizeof(message)) == GT_OK);
    CHECK(gt_djin_count() == (uint32_t)GT_DJINS);
    gt_world_init(&other);
    gt_world_attach(&other);
    CHECK(gt_world_load(&other, g_text, g_size) == GT_OK);
    gt_console_init(&console, &registry, &other);
    gt_strbuf_init(&reply);
    CHECK(gt_console_run(&console, "set terrain.sigma=4", &reply)
          == GT_CONSOLE_OK);
    gt_strbuf_free(&reply);
    CHECK(gt_world_rebuild(&other) == GT_OK);
    CHECK(gt_world_generate(&other) == GT_OK);
    CHECK(other.hash == 0x9c53bdfau);

    // the process's own, untouched by it
    CHECK(gt_djin_state_use(NULL) == state);
    clear_all();
    CHECK(gt_world_rebuild(&g_world) == GT_OK);
    CHECK(gt_world_generate(&g_world) == GT_OK);
    CHECK(g_world.hash == 0x3edd878bu);

    // and the second still holds its setting
    (void)gt_djin_state_use(state);
    CHECK(gt_world_generate(&other) == GT_OK);
    CHECK(other.hash == 0x9c53bdfau);

    // each world reads its own state, whichever is in use: the second
    // grown while the first's is in use, and the first while the second's
    // is (ruling 12, second stage)
    (void)gt_djin_state_use(NULL);
    CHECK(gt_world_djins(&other) == state);
    CHECK(gt_world_djins(&g_world) != state);
    CHECK(gt_world_rebuild(&other) == GT_OK);
    CHECK(gt_world_generate(&other) == GT_OK);
    CHECK(other.hash == 0x9c53bdfau);
    (void)gt_djin_state_use(state);
    CHECK(gt_world_rebuild(&g_world) == GT_OK);
    CHECK(gt_world_generate(&g_world) == GT_OK);
    CHECK(g_world.hash == 0x3edd878bu);

    // and a console over a world reads that world's state: a setting made
    // through the first's console, with the second's state in use, reaches
    // the first alone
    {
        struct gt_console own;
        struct gt_strbuf  said;

        gt_console_init(&own, &g_reg, &g_world);
        CHECK(own.djins == gt_world_djins(&g_world));
        gt_strbuf_init(&said);
        CHECK(gt_console_run(&own, "set world.seed=99", &said)
              == GT_CONSOLE_OK);
        gt_strbuf_free(&said);
        CHECK(gt_world_rebuild(&g_world) == GT_OK);
        CHECK(gt_world_generate(&g_world) == GT_OK);
        CHECK(g_world.hash == 0x077a47ebu);
        CHECK(gt_world_generate(&other) == GT_OK);
        CHECK(other.hash == 0x9c53bdfau);
        (void)gt_djin_state_use(NULL);
        clear_all();
        CHECK(gt_world_rebuild(&g_world) == GT_OK);
        CHECK(gt_world_generate(&g_world) == GT_OK);
        CHECK(g_world.hash == 0x3edd878bu);
        (void)gt_djin_state_use(state);
    }

    gt_world_free(&other);
    (void)gt_djin_state_use(NULL);
    gt_djin_state_free(state);

    // and the process's own is whole after the other is gone
    CHECK(gt_djin_count() == (uint32_t)GT_DJINS);
    CHECK(gt_world_generate(&g_world) == GT_OK);
    CHECK(g_world.hash == 0x3edd878bu);

    return;
}

// the twelve pinned worlds: the lines that make each, and its hashes
static const struct pin PINS[] =
{
    { { NULL, NULL, NULL, NULL },                          0x3edd878bu,
      UINT64_C(0x58de7068b6970beb) },
    { { "set terrain.sigma=4", NULL, NULL, NULL },         0x9c53bdfau,
      UINT64_C(0x60c277bb56df507a) },
    { { "set world.seed=99", NULL, NULL, NULL },           0x077a47ebu,
      UINT64_C(0xb9d2bd39a1c1766b) },
    { { "set layout.kind=radial", NULL, NULL, NULL },      0x87172de2u,
      UINT64_C(0x15d0094b6da5ad22) },
    { { "set layout.kind=spiral",
        "set world.stages=-decor", NULL, NULL },           0x66f83616u,
      UINT64_C(0xd6b699a545c10336) },
    { { "set water.kind=lakes",
        "set terrain.ladder=\"tundra swamp|savanna mesa alpine\"",
        NULL, NULL },                                      0xe30a11deu,
      UINT64_C(0xe275a07bf3ad807e) },
    { { "set terrain.algebra.relief=3",
        "set layout.calculus.at=4,-60", NULL, NULL },      0x909b2ba1u,
      UINT64_C(0xdac2934cc58fd821) },
    { { "set terrain.c3_m40.lift=6",
        "set water.c10_m10.state=sea", NULL, NULL },       0x53ec71a9u,
      UINT64_C(0x96f421cdaf14e1a9) },
    { { "set graph.gate_types=nothing",
        "set road.kind=straight", NULL, NULL },            0x6e5119fdu,
      UINT64_C(0xd31be30b9c41c75d) },
    { { "set cosmos.form=system",
        "set cosmos.algebra.holder=moon",
        "set cosmos.geometry.tessellation=voxel", NULL },  0x15276ff5u,
      UINT64_C(0xe1f72ab15bedaff5) },
    { { "set cosmos.form=systems",
        "set cosmos.group=area",
        "set cosmos.tessellation=quad", NULL },            0x74cdca7cu,
      UINT64_C(0x9111dff733c11c1c) },
    { { "set cosmos.tessellation=points",
        "set cosmos.resolution=12",
        "set cosmos.binary=1",
        "set cosmos.star=blue" },                          0xef8a0f3bu,
      UINT64_C(0x66ed21c52a5a7cdb) }
};

// test_pins
//   the twelve worlds whose hashes are held, as values, measured on
// 2026.11.15 under GCC and Clang: the defaults, and eleven sets of console
// lines that between them reach every stage. A change that moves one moves
// a world someone has saved: it is a new version of what grew it, never a
// new value here.
static void
test_pins(void)
{
    const uint32_t    count = (uint32_t)(sizeof(PINS) / sizeof(PINS[0]));
    struct gt_console con;

    for (uint32_t p = 0u; p < count; ++p)
    {
        clear_all();
        gt_console_init(&con, &g_reg, &g_world);

        for (uint32_t l = 0u; (l < 4u) && (PINS[p].lines[l] != NULL); ++l)
        {
            CHECK(says(&con, PINS[p].lines[l], GT_CONSOLE_OK, NULL));
        }

        // as the tool does: the graph again, since a pin may set its djin
        CHECK(gt_world_rebuild(&g_world) == GT_OK);
        CHECK(gt_world_generate(&g_world) == GT_OK);
        CHECK(g_world.hash == PINS[p].hash);

        // the hash by the field lists is the hash of the bytes as they lie,
        // where they lie low byte first; and no real in it is a NaN
        uint64_t bytes_wide = 0u;

        CHECK(bytes_hash(&g_world, &bytes_wide) == g_world.hash);
        CHECK(bytes_wide == PINS[p].wide);
        CHECK(!gt_world_refusal(&g_world, NULL, NULL, NULL));

        // the same feed in 64 bits
        {
            struct dj_hash wide;

            d_hash_start(&wide);
            gt_world_hash_version1(&g_world, &wide);
            CHECK(d_hash_value32(&wide) == PINS[p].hash);
            CHECK(d_hash_value64(&wide) == PINS[p].wide);
            CHECK(!d_hash_refused(&wide));

            if (d_hash_value64(&wide) != PINS[p].wide)
            {
                printf("  pin %u: %016llx\n", (unsigned)p,
                       (unsigned long long)d_hash_value64(&wide));
            }
        }

        if (g_world.hash != PINS[p].hash)
        {
            printf("  pin %u: %08x, held as %08x\n", (unsigned)(p + 1u),
                   (unsigned)g_world.hash, (unsigned)PINS[p].hash);
        }
    }

    // and the defaults again, so nothing a pin set is left behind
    clear_all();
    CHECK(gt_world_rebuild(&g_world) == GT_OK);
    CHECK(gt_world_generate(&g_world) == GT_OK);
    CHECK(g_world.hash == PINS[0].hash);

    return;
}


// test_world_stem
//   the old generator as one stem of the core (step 4): every pinned world
// grown through a session has the hash it has always had, in 32 and in 64
// bits, as an instance's hash and as its context's (ruling 15); and its
// tables are the world's, byte for byte.
static void
test_world_stem(void)
{
    struct gt_session*  session = gt_session_new();
    struct gt_context*  context = gt_context_new(session, 1u);
    struct gt_instance* world   = NULL;
    char                lines[512];
    uint32_t            hash32  = 0u;
    uint64_t            hash64  = 0u;

    CHECK(gt_session_register(session, gt_world_stem()) == GT_OK);
    CHECK(gt_session_stem(session, "world", 0u) == gt_world_stem());
    world = gt_context_add(context, "world", "world", 1u, NULL);
    CHECK(world != NULL);

    // a template must be given
    CHECK(gt_context_grow(context) == GT_ERR_NEED);
    CHECK(strcmp(gt_session_report(session)->what, "template") == 0);
    CHECK(gt_instance_give_text(world, "template", g_text, g_size) == GT_OK);

    for (size_t p = 0u; p < sizeof(PINS) / sizeof(PINS[0]); ++p)
    {
        size_t at = 0u;

        for (int l = 0; (l < 4) && (PINS[p].lines[l] != NULL); ++l)
        {
            const size_t n = strlen(PINS[p].lines[l]);

            memcpy(lines + at, PINS[p].lines[l], n);
            lines[at + n] = '\n';
            at           += n + 1u;
        }

        CHECK(gt_instance_give_text(world, "settings", lines, at) == GT_OK);
        CHECK(gt_context_grow(context) == GT_OK);
        CHECK(gt_instance_hash(world, &hash32, &hash64) == GT_OK);
        CHECK(hash32 == PINS[p].hash);
        CHECK(hash64 == PINS[p].wide);
        CHECK(gt_context_hash(context, &hash32, &hash64) == GT_OK);
        CHECK(hash32 == PINS[p].hash);
        CHECK(hash64 == PINS[p].wide);

        if (hash32 != PINS[p].hash)
        {
            printf("  pin %u through the stem: %08x\n", (unsigned)p,
                   (unsigned)hash32);
        }
    }

    // the defaults again, and the tables against the world's own
    CHECK(gt_instance_give_text(world, "settings", "", 0u) == GT_OK);
    CHECK(gt_context_grow(context) == GT_OK);
    clear_all();
    CHECK(gt_world_rebuild(&g_world) == GT_OK);
    CHECK(gt_world_generate(&g_world) == GT_OK);

    for (int32_t t = 0; t < (int32_t)GT_WORLD_TABLE_COUNT; ++t)
    {
        const struct gt_vec*    rows   = gt_world_table_rows(&g_world, t);
        const struct dj_record* record = NULL;
        size_t                  count  = 0u;
        const void*             made   =
            gt_instance_rows(world, gt_world_table_name(t), &count, &record);

        CHECK(count == rows->count);
        CHECK(record == gt_world_table_record(t));
        if (t != GT_WORLD_TABLE_CELLS)
        {
            CHECK( (count == 0u) ||
                   ( (made != NULL) &&
                     (memcmp(made, rows->data,
                             (size_t)rows->count * rows->element) == 0) ) );

            continue;
        }

        // a cell's instance is the place of a name the world's settings
        // used, which this suite's world has collected from earlier tests;
        // it is no part of the land, and the hash feeds it as -1. Every
        // other field is the same.
        {
            bool same = (made != NULL);

            for (size_t c = 0u; same && (c < count); ++c)
            {
                struct gt_cell a = ((const struct gt_cell*)made)[c];
                struct gt_cell b =
                    *(const struct gt_cell*)gt_vec_at(rows, (uint32_t)c);

                a.instance = -1;
                b.instance = -1;
                same       = (memcmp(&a, &b, sizeof(a)) == 0);
            }

            CHECK(same);
        }
    }

    // budget.cells (PL13 C): the default world's cells and facets exactly
    // grow it with its hash; one fewer is refused by the budget's name,
    // before the land is made, and none is the same; the system of points
    // is refused at its facets
    {
        const uint64_t made = (uint64_t)g_world.cells.count +
                              (uint64_t)g_world.facets.count;

        CHECK(gt_session_set_int(session, "budget.cells", (int64_t)made)
              == GT_OK);
        CHECK(gt_context_grow(context) == GT_OK);
        CHECK(gt_instance_give_text(world, "settings", "", 0u) == GT_OK);
        CHECK(gt_context_grow(context) == GT_OK);
        CHECK(gt_instance_hash(world, &hash32, NULL) == GT_OK);
        CHECK(hash32 == 0x3edd878bu);
        CHECK(gt_session_spent(session, GT_BUDGET_CELLS) == made);

        CHECK(gt_session_set_int(session, "budget.cells",
                                 (int64_t)g_world.cells.count - 1) == GT_OK);
        CHECK(gt_instance_give_text(world, "settings", "", 0u) == GT_OK);
        CHECK(gt_context_grow(context) == GT_ERR_BUDGET);
        CHECK(strcmp(gt_session_report(session)->what, "budget.cells") == 0);
        CHECK(!gt_instance_grown(world));

        CHECK(gt_session_set_int(session, "budget.cells", 5000) == GT_OK);
        CHECK(gt_instance_give_text(world, "settings",
                                    "set cosmos.resolution=512\n", 26u)
              == GT_OK);
        CHECK(gt_context_grow(context) == GT_ERR_BUDGET);
        CHECK(strcmp(gt_session_report(session)->what, "budget.cells") == 0);

        CHECK(gt_session_set_int(session, "budget.cells", 0) == GT_OK);
        CHECK(gt_instance_give_text(world, "settings", "", 0u) == GT_OK);
        CHECK(gt_context_grow(context) == GT_OK);
        CHECK(gt_instance_hash(world, &hash32, NULL) == GT_OK);
        CHECK(hash32 == 0x3edd878bu);
    }

    // a settings line the console refuses is the stem's refusal, by line
    CHECK(gt_instance_give_text(world, "settings",
                                "set terrain.sigma=4\nset terrain.sigma=999\n",
                                42u) == GT_OK);
    CHECK(gt_context_grow(context) == GT_ERR_STEM);
    CHECK(gt_session_report(session)->detail ==
          (int32_t)GT_WORLD_STEM_SETTING);
    CHECK(gt_session_report(session)->amount == 2);
    CHECK(!gt_instance_grown(world));

    // and a template that is not one
    CHECK(gt_instance_give_text(world, "settings", "", 0u) == GT_OK);
    CHECK(gt_instance_give_text(world, "template", "{ nothing", 9u)
          == GT_OK);
    CHECK(gt_context_grow(context) == GT_ERR_STEM);
    CHECK(gt_session_report(session)->detail ==
          (int32_t)GT_WORLD_STEM_TEMPLATE);

    // the process's own djins are untouched by all of it
    CHECK(gt_djin_count() == (uint32_t)GT_DJINS);
    CHECK(gt_world_generate(&g_world) == GT_OK);
    CHECK(g_world.hash == 0x3edd878bu);

    gt_session_free(session);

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
    test_console();
    test_carry();
    test_tables();
    test_states();
    test_pins();
    test_world_stem();

    gt_world_free(&g_world);
    free(g_text);
    printf("passed: %d   failed: %d\n", g_passed, g_failed);

    return (g_failed == 0) ? 0 : 1;
}
