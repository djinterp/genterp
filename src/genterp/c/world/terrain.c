/*******************************************************************************
* genterp [c]                                                          terrain.c
*
*   The terrain, water and biome stages: the land itself.
*
*   FIELDS. Every place carries weights -- its mastery (how far into the
* course it is), its difficulty, its biome's roughness and ridge share -- and
* every cell reads them blended by a Gaussian over `terrain.sigma` cells, so
* land between two places is a mix of both. Height is a curve of mastery;
* relief is noise whose amplitude follows difficulty and roughness. A place
* stands on a plateau whose edge blends into the land around it.
*
*   CELLS. Candidates are taken around every hex the layout planned -- its
* footprints and its trails -- more beyond the last rank where the range
* climbs, breadth first, so each knows the nearest planned hex. The coast
* follows the plan: a cell is land when it is near enough, the distance
* wandering with noise. Each cell's biome is the nearest place's, by a
* warped distance so borders wander. Settings scoped to a cell's instance
* (terrain.c4_m2.lift) apply last.
*   TRAILS climb evenly from the plateau they leave to the one they reach,
* bent toward the ground's own height by path.follow; land near a trail
* blends into it as land near a plateau does.
*   FEATURES (feature.c) then shape the wilds; water keeps its level in
* `levels`, so a lake or a river stands above the sea.
*
*   COLOR. A cell's color is its biome's ground mixed by noise, cliff where
* it is steep, lighter with height. Water, sand, snow and plazas are flags:
* a view paints them as it likes.
*
*
* path:      /src/genterp/c/world/terrain.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.11.10
*                                                            revised: 2026.11.12
*******************************************************************************/

#include "./world_internal.h"  // the stages

// std
#include <stdlib.h>  // malloc, calloc, free
#include <string.h>  // strlen, strncmp
// genterp
#include "../../../../inc/genterp/c/core/gt_math.h"  // gt_math_*
#include "../../../../inc/genterp/c/core/hex.h"      // gt_hex_*
#include "../../../../inc/genterp/c/core/random.h"   // gt_noise, gt_hash01


//==============================================================================
// 1.  WHAT THE STAGE READS
//==============================================================================

struct gt_internal_terrain
{
    // terrain
    double          sigma2;      // 2 sigma^2, in cells^2
    double          base;
    double          rise;
    double          curve;
    double          step;
    double          frequency;
    int32_t         octaves;
    double          lacunarity;
    double          gain;
    double          relief_base;
    double          relief_difficulty;
    double          ridge;
    double          ridge_frequency;
    double          plateau_blend;
    double          plateau_keep;
    double          summit_rise;
    double          summit_reach;
    double          warp;
    double          warp_frequency;
    double          cliff;
    double          snow;
    double          snow_jitter;
    // water
    int32_t         water_kind;
    double          margin;
    double          coast_warp;
    double          coast_frequency;
    double          depth;
    double          shelf;
    double          beach;
    double          lake;
    int32_t         extent;
    // the noise, and the places' weights
    struct gt_noise noise;
    uint32_t        seed32;
    uint32_t        n;
    double*         px;
    double*         pz;
    double*         m;
    double*         d;
    double*         rough;
    double*         ridge_share;
    double*         ph;
    int32_t*        biome;
};

struct gt_internal_fields
{
    double m;
    double d;
    double rough;
    double ridge;
};

// the blend of every place's weights at a point
static struct gt_internal_fields
gt_internal_fields_at(const struct gt_internal_terrain* _t,
                      double                            _x,
                      double                            _z)
{
    struct gt_internal_fields f  = { 0.0, 0.0, 0.0, 0.0 };
    double                    ws = 0.0;

    for (uint32_t i = 0u; i < _t->n; ++i)
    {
        const double dx = (_x - _t->px[i]) / GT_MATH_SQRT3;
        const double dz = (_z - _t->pz[i]) / GT_MATH_SQRT3;
        const double w  = gt_math_exp(-(dx * dx + dz * dz) / _t->sigma2) +
                          1e-12;

        ws      += w;
        f.m     += w * _t->m[i];
        f.d     += w * _t->d[i];
        f.rough += w * _t->rough[i];
        f.ridge += w * _t->ridge_share[i];
    }

    f.m     /= ws;
    f.d     /= ws;
    f.rough /= ws;
    f.ridge /= ws;

    return f;
}

static double
gt_internal_base_height(const struct gt_internal_terrain* _t,
                        double                            _m)
{
    return _t->base + _t->rise * gt_math_pow(gt_math_max(_m, 0.0), _t->curve);
}

static double
gt_internal_raw_height(const struct gt_internal_terrain* _t,
                       double                            _x,
                       double                            _z,
                       const struct gt_internal_fields*  _f)
{
    const double amp = (_t->relief_base + _f->d * _t->relief_difficulty) *
                       _f->rough;
    double       h   = gt_internal_base_height(_t, _f->m);

    h += gt_noise_fbm(&_t->noise, _x * _t->frequency, _z * _t->frequency,
                      _t->octaves, _t->lacunarity, _t->gain) * amp * 1.25;

    if (_f->ridge > 0.0)
    {
        h += _f->ridge *
             gt_noise_ridged(&_t->noise, _x * _t->ridge_frequency + 7.1,
                             _z * _t->ridge_frequency - 3.3, _t->octaves,
                             _t->lacunarity, _t->gain) *
             amp * _t->ridge;
    }

    return h;
}

// the first biome a build has, for a ladder that names nothing built
static int32_t
gt_internal_first_biome(void)
{
    for (int32_t b = 0; b < GT_BIOMES; ++b)
    {
        if (gt_biome_built(b))
        {
            return b;
        }
    }

    return 0;
}

/*
gt_internal_ladder
  terrain.ladder names tier 0's biome first; "a|b" alternatives go to the
regions of that tier in turn. A tier past the ladder's end takes its last
rung; a name that is not a built biome is passed over.
*/
static int32_t
gt_internal_ladder(const char* _ladder,
                   int32_t     _tier,
                   int32_t     _turn)
{
    const char* rungs[16];
    size_t      sizes[16];
    int32_t     count = 0;
    const char* p     = _ladder;

    while ( (p != NULL) &&
            (*p != '\0') &&
            (count < 16) )
    {
        while (*p == ' ')
        {
            ++p;
        }

        if (*p == '\0')
        {
            break;
        }

        rungs[count] = p;

        while ( (*p != '\0') &&
                (*p != ' ') )
        {
            ++p;
        }

        sizes[count] = (size_t)(p - rungs[count]);
        ++count;
    }

    if (count == 0)
    {
        return gt_internal_first_biome();
    }

    const int32_t rung = (_tier < 0) ? 0 : (_tier >= count) ? count - 1
                                                            : _tier;
    const char*   r    = rungs[rung];
    const size_t  size = sizes[rung];
    int32_t       alts = 1;

    for (size_t i = 0u; i < size; ++i)
    {
        alts += (r[i] == '|') ? 1 : 0;
    }

    // the alternative this region takes, then its name
    int32_t     want  = (_turn < 0 ? 0 : _turn) % alts;
    const char* start = r;

    for (size_t i = 0u; (i < size) && (want > 0); ++i)
    {
        if (r[i] == '|')
        {
            --want;
            start = r + i + 1;
        }
    }

    size_t n = 0u;

    while ( (start + n < r + size) &&
            (start[n] != '|') )
    {
        ++n;
    }

    for (int32_t b = 0; b < GT_BIOMES; ++b)
    {
        const char* name = gt_biome_name(b);

        if ( gt_biome_built(b)          &&
             (strlen(name) == n)        &&
             (strncmp(name, start, n) == 0) )
        {
            return b;
        }
    }

    return gt_internal_first_biome();
}

static void
gt_internal_rgb(uint32_t _color,
                double*  _rgb)
{
    _rgb[0] = (double)((_color >> 16) & 255u) / 255.0;
    _rgb[1] = (double)((_color >> 8) & 255u) / 255.0;
    _rgb[2] = (double)(_color & 255u) / 255.0;

    return;
}

static void
gt_internal_mix(double*       _out,
                const double* _a,
                const double* _b,
                double        _t)
{
    for (int i = 0; i < 3; ++i)
    {
        _out[i] = _a[i] + (_b[i] - _a[i]) * _t;
    }

    return;
}

static uint32_t
gt_internal_pack(const double* _rgb)
{
    uint32_t c = 0u;

    for (int i = 0; i < 3; ++i)
    {
        const double v = gt_math_clamp01(_rgb[i]) * 255.0 + 0.5;

        c = (c << 8) | (uint32_t)v;
    }

    return c;
}


//==============================================================================
// 2.  THE STAGE
//==============================================================================

static void
gt_internal_terrain_free(struct gt_internal_terrain* _t)
{
    free(_t->px);
    free(_t->pz);
    free(_t->m);
    free(_t->d);
    free(_t->rough);
    free(_t->ridge_share);
    free(_t->ph);
    free(_t->biome);

    return;
}

int32_t
gt_internal_terrain(struct gt_world* _world,
                    uint64_t         _seed,
                    int32_t          _stages)
{
    const struct gt_djin*      T  = gt_world_djin(_world, GT_DJIN_TERRAIN);
    const struct gt_djin*      W  = gt_world_djin(_world, GT_DJIN_WATER);
    const struct gt_djin*      B  = gt_world_djin(_world, GT_DJIN_BIOME);
    const struct gt_djin*      L  = gt_world_djin(_world, GT_DJIN_LAYOUT);
    const struct gt_djin*      WD = gt_world_djin(_world, GT_DJIN_WORLD);
    const struct gt_graph*     g  = &_world->graph;
    struct gt_internal_terrain t;
    int32_t                    chain[GT_INTERNAL_CHAIN];

    memset(&t, 0, sizeof(t));

    const double sigma = gt_djin_real(T, GT_TERRAIN_SIGMA, NULL, 0u);

    t.sigma2            = 2.0 * sigma * sigma;
    t.base              = gt_djin_real(T, GT_TERRAIN_BASE, NULL, 0u);
    t.rise              = gt_djin_real(T, GT_TERRAIN_RISE, NULL, 0u);
    t.curve             = gt_djin_real(T, GT_TERRAIN_CURVE, NULL, 0u);
    t.step              = gt_djin_real(T, GT_TERRAIN_STEP, NULL, 0u);
    t.frequency         = gt_djin_real(T, GT_TERRAIN_FREQUENCY, NULL, 0u);
    t.octaves           = (int32_t)gt_djin_int(T, GT_TERRAIN_OCTAVES, NULL,
                                               0u);
    t.lacunarity        = gt_djin_real(T, GT_TERRAIN_LACUNARITY, NULL, 0u);
    t.gain              = gt_djin_real(T, GT_TERRAIN_GAIN, NULL, 0u);
    t.relief_base       = gt_djin_real(T, GT_TERRAIN_RELIEF_BASE, NULL, 0u);
    t.relief_difficulty = gt_djin_real(T, GT_TERRAIN_RELIEF_DIFFICULTY, NULL,
                                       0u);
    t.ridge             = gt_djin_real(T, GT_TERRAIN_RIDGE, NULL, 0u);
    t.ridge_frequency   = gt_djin_real(T, GT_TERRAIN_RIDGE_FREQUENCY, NULL,
                                       0u);
    t.plateau_blend     = gt_djin_real(T, GT_TERRAIN_PLATEAU_BLEND, NULL, 0u);
    t.plateau_keep      = gt_djin_real(T, GT_TERRAIN_PLATEAU_KEEP, NULL, 0u);
    t.summit_rise       = gt_djin_real(T, GT_TERRAIN_SUMMIT_RISE, NULL, 0u);
    t.summit_reach      = gt_djin_real(T, GT_TERRAIN_SUMMIT_REACH, NULL, 0u);
    t.warp              = gt_djin_real(T, GT_TERRAIN_WARP, NULL, 0u);
    t.warp_frequency    = gt_djin_real(T, GT_TERRAIN_WARP_FREQUENCY, NULL, 0u);
    t.cliff             = gt_djin_real(T, GT_TERRAIN_CLIFF, NULL, 0u);
    t.snow              = gt_djin_real(T, GT_TERRAIN_SNOW, NULL, 0u);
    t.snow_jitter       = gt_djin_real(T, GT_TERRAIN_SNOW_JITTER, NULL, 0u);
    t.water_kind        = (_stages & GT_STAGE_WATER_BIT)
                              ? (int32_t)gt_djin_int(W, GT_WATER_KIND, NULL, 0u)
                              : 1;
    t.margin            = gt_djin_real(W, GT_WATER_MARGIN, NULL, 0u);
    t.coast_warp        = gt_djin_real(W, GT_WATER_WARP, NULL, 0u);
    t.coast_frequency   = gt_djin_real(W, GT_WATER_FREQUENCY, NULL, 0u);
    t.depth             = gt_djin_real(W, GT_WATER_DEPTH, NULL, 0u);
    t.shelf             = gt_djin_real(W, GT_WATER_SHELF, NULL, 0u);
    t.beach             = gt_djin_real(W, GT_WATER_BEACH, NULL, 0u);
    t.lake              = gt_djin_real(W, GT_WATER_LAKE, NULL, 0u);
    t.extent            = (int32_t)gt_djin_int(W, GT_WATER_EXTENT, NULL, 0u);

    const uint64_t seed       = gt_internal_stage_seed(T, GT_TERRAIN_SEED,
                                                       _seed, "terrain");
    const int32_t  biomes_on  = (_stages & GT_STAGE_BIOME_BIT) ? 1 : 0;
    const int32_t  direction  = (int32_t)gt_djin_int(L, GT_LAYOUT_DIRECTION,
                                                     NULL, 0u);
    const double   depth_step = gt_djin_real(L, GT_LAYOUT_DEPTH_STEP, NULL,
                                             0u);
    const uint32_t limit      = (uint32_t)gt_djin_int(WD, GT_WORLD_CELL_LIMIT,
                                                      NULL, 0u);
    const char*    ladder     = gt_djin_text(T, GT_TERRAIN_LADDER, NULL, 0u);

    gt_noise_init(&t.noise, seed);
    t.seed32 = (uint32_t)(seed >> 32);

    // the biome table, as colors
    double ground[GT_BIOMES][3];
    double ground_alt[GT_BIOMES][3];
    double ground_light[GT_BIOMES][3];
    double cliff_rgb[GT_BIOMES][3];

    for (uint32_t b = 0u; b < GT_BIOMES; ++b)
    {
        gt_internal_rgb(gt_internal_color(gt_djin_named_text(B,
                                              GT_BIOME_GROUND, b), 0x8fa070u),
                        ground[b]);
        gt_internal_rgb(gt_internal_color(gt_djin_named_text(B,
                                              GT_BIOME_GROUND_ALT, b),
                                          0x7f9062u),
                        ground_alt[b]);
        gt_internal_rgb(gt_internal_color(gt_djin_named_text(B,
                                              GT_BIOME_GROUND_LIGHT, b),
                                          0xa3b083u),
                        ground_light[b]);
        gt_internal_rgb(gt_internal_color(gt_djin_named_text(B,
                                              GT_BIOME_CLIFF, b), 0x8a8478u),
                        cliff_rgb[b]);
    }

    // areas: their biomes, by setting or by the ladder, and their ranks
    struct gt_area*  areas  = (struct gt_area*)_world->areas.data;
    struct gt_place* places = (struct gt_place*)_world->places.data;
    const uint32_t   na     = _world->areas.count;
    const uint32_t   np     = _world->places.count;
    double           max_tier = 0.0;

    for (uint32_t a = 0u; a < na; ++a)
    {
        const uint32_t n    = gt_world_vertex_chain(_world, areas[a].vertex,
                                                    chain, GT_INTERNAL_CHAIN);
        const int64_t  set  = gt_djin_int(T, GT_TERRAIN_BIOME, chain, n);
        int32_t        turn = 0;

        for (uint32_t b = 0u; b < a; ++b)
        {
            turn += (gt_math_round((double)areas[b].tier) ==
                     gt_math_round((double)areas[a].tier)) ? 1 : 0;
        }

        areas[a].biome = !biomes_on   ? gt_internal_first_biome()
                       : (set >= 0)   ? (int32_t)set
                                      : gt_internal_ladder(
                                            ladder,
                                            gt_math_round(
                                                (double)areas[a].tier),
                                            turn);
        max_tier = gt_math_max(max_tier, (double)areas[a].tier);
    }

    // the places' weights
    t.n           = np;
    t.px          = (double*)calloc(np, sizeof(double));
    t.pz          = (double*)calloc(np, sizeof(double));
    t.m           = (double*)calloc(np, sizeof(double));
    t.d           = (double*)calloc(np, sizeof(double));
    t.rough       = (double*)calloc(np, sizeof(double));
    t.ridge_share = (double*)calloc(np, sizeof(double));
    t.ph          = (double*)calloc(np, sizeof(double));
    t.biome       = (int32_t*)calloc(np, sizeof(int32_t));

    if ( (t.px == NULL) || (t.pz == NULL) || (t.m == NULL) ||
         (t.d == NULL) || (t.rough == NULL) || (t.ridge_share == NULL) ||
         (t.ph == NULL) || (t.biome == NULL) )
    {
        gt_internal_terrain_free(&t);

        return gt_internal_world_fail(_world, GT_ERR_MEMORY,
                                      "out of memory shaping the terrain");
    }

    const double tier_span = gt_djin_real(T, GT_TERRAIN_TIER_SPAN, NULL, 0u);

    for (uint32_t p = 0u; p < np; ++p)
    {
        const struct gt_vertex* v = gt_graph_vertex(g, places[p].vertex);
        const uint32_t          n = gt_internal_place_chain(_world, (int32_t)p,
                                                            chain);
        int32_t                 lo = 0x7fffffff;
        int32_t                 hi = -1;

        // where it stands in its area's ranks, 0 to 1
        for (uint32_t o = 0u; o < np; ++o)
        {
            if (places[o].area == places[p].area)
            {
                lo = (places[o].rank < lo) ? places[o].rank : lo;
                hi = (places[o].rank > hi) ? places[o].rank : hi;
            }
        }

        const double f    = (hi > lo) ? (double)(places[p].rank - lo) /
                                        (double)(hi - lo)
                                      : 0.5;
        const double tier = (places[p].area >= 0)
                                ? (double)areas[places[p].area].tier
                                : 0.0;

        t.px[p] = (double)places[p].x;
        t.pz[p] = (double)places[p].z;
        t.m[p]  = (tier + tier_span * f) /
                  gt_math_max(max_tier + tier_span, 1e-9);

        // difficulty: a binding, else the template's weight, else default
        struct dj_option_env_value dv;
        const int32_t won = gt_djin_get(T, GT_TERRAIN_DIFFICULTY, chain, n,
                                        &dv);

        t.d[p] = (won >= 0)                       ? dv.real
               : (v->roughness == v->roughness)   ? v->roughness
                                                  : dv.real;

        const int64_t own = gt_djin_int(T, GT_TERRAIN_BIOME, chain, n);

        t.biome[p] = !biomes_on               ? gt_internal_first_biome()
                   : (own >= 0)               ? (int32_t)own
                   : (places[p].area >= 0)    ? areas[places[p].area].biome
                                              : gt_internal_ladder(
                                                    ladder, 0, 0);

        t.rough[p] = gt_djin_named_real(B, GT_BIOME_ROUGHNESS,
                                        (uint32_t)t.biome[p]) *
                     gt_djin_real(T, GT_TERRAIN_RELIEF, chain, n);
        t.ridge_share[p] = gt_djin_named_real(B, GT_BIOME_RIDGE,
                                              (uint32_t)t.biome[p]);
        places[p].mastery    = (float)t.m[p];
        places[p].difficulty = (float)t.d[p];
        places[p].biome      = t.biome[p];
    }

    // plateaus: the land's height there, flattened, plus any lift
    for (uint32_t p = 0u; p < np; ++p)
    {
        const uint32_t                  n = gt_internal_place_chain(
                                                _world, (int32_t)p, chain);
        const struct gt_internal_fields f = gt_internal_fields_at(&t, t.px[p],
                                                                  t.pz[p]);
        const double                    h = gt_math_lerp(
                                                gt_internal_base_height(&t,
                                                                        f.m),
                                                gt_internal_raw_height(
                                                    &t, t.px[p], t.pz[p], &f),
                                                t.plateau_keep);

        t.ph[p] = gt_math_max(0.75, gt_math_quantize(h, t.step)) +
                  gt_djin_real(T, GT_TERRAIN_LIFT, chain, n);
        t.ph[p] = gt_math_max(0.25, t.ph[p]);
        places[p].height = (float)t.ph[p];
    }

    // the course's direction, and how far along it the last rank stands
    const double ux = (direction == 1) ? 1.0 : (direction == 3) ? -1.0 : 0.0;
    const double uz = (direction == 0) ? -1.0 : (direction == 2) ? 1.0 : 0.0;
    double       summit = -1e300;

    for (uint32_t p = 0u; p < np; ++p)
    {
        summit = gt_math_max(summit, t.px[p] * ux + t.pz[p] * uz);
    }

    // the plan: every footprint's hexes at its plateau's height, and every
    // trail's, climbing from the place it leaves to the one it reaches
    const struct gt_djin* PD     = gt_world_djin(_world, GT_DJIN_PATH);
    const double          follow = gt_djin_real(PD, GT_PATH_FOLLOW, NULL, 0u);
    const uint32_t        nslot  = _world->slot_hexes.count;
    const uint32_t        nplan  = nslot + _world->trail_hexes.count;
    int32_t*              plan_q     = (int32_t*)malloc(sizeof(int32_t) *
                                                        (nplan + 1u) * 3u);
    double*               plan_h     = (double*)malloc(sizeof(double) *
                                                       (nplan + 1u));
    struct gt_hex_map     plan_index;
    struct gt_hex_map     seen;
    int32_t               status = GT_OK;

    if ( (plan_q == NULL) ||
         (plan_h == NULL) ||
         (gt_hex_map_init(&plan_index, nplan * 2u + 64u) != GT_OK) )
    {
        free(plan_q);
        free(plan_h);
        gt_internal_terrain_free(&t);

        return gt_internal_world_fail(_world, GT_ERR_MEMORY,
                                      "out of memory shaping the terrain");
    }

    int32_t* plan_r     = plan_q + (nplan + 1u);
    int32_t* plan_owner = plan_r + (nplan + 1u);
    uint32_t planned    = 0u;

    for (uint32_t p = 0u; (p < np) && (status == GT_OK); ++p)
    {
        for (int32_t k = 0; k < places[p].slot_count; ++k)
        {
            const int32_t* h = (const int32_t*)gt_vec_at(
                                   &_world->slot_hexes,
                                   (uint32_t)(places[p].first_slot + k));

            if (gt_hex_map_get(&plan_index, h[0], h[1]) >= 0)
            {
                continue;
            }

            plan_q[planned]     = h[0];
            plan_r[planned]     = h[1];
            plan_owner[planned] = (int32_t)p;
            plan_h[planned]     = t.ph[p];

            if (gt_hex_map_put(&plan_index, h[0], h[1], (int32_t)planned) !=
                GT_OK)
            {
                status = GT_ERR_MEMORY;
                break;
            }

            ++planned;
        }
    }

    for (uint32_t k = 0u; (k < _world->trails.count) && (status == GT_OK);
         ++k)
    {
        const struct gt_trail* tr   = (const struct gt_trail*)gt_vec_at(
                                          &_world->trails, k);
        const double           from = (tr->from >= 0) ? t.ph[tr->from] : 1.0;
        const double           to   = (tr->to >= 0) ? t.ph[tr->to] : from;

        for (int32_t i = 0; i < tr->hex_count; ++i)
        {
            const int32_t* h = (const int32_t*)gt_vec_at(
                                   &_world->trail_hexes,
                                   (uint32_t)(tr->first_hex + i));

            // a hex two trails share is the first one's
            if (gt_hex_map_get(&plan_index, h[0], h[1]) >= 0)
            {
                continue;
            }

            double x = 0.0;
            double z = 0.0;

            gt_hex_to_world(h[0], h[1], &x, &z);

            const struct gt_internal_fields fl = gt_internal_fields_at(&t, x,
                                                                       z);
            const double even   = gt_math_lerp(from, to,
                                               (double)(i + 1) /
                                               (double)(tr->hex_count + 1));
            const double lay    = gt_math_clamp(
                                      gt_internal_raw_height(&t, x, z, &fl),
                                      even - 2.5, even + 2.5);

            plan_q[planned]     = h[0];
            plan_r[planned]     = h[1];
            plan_owner[planned] = ( (tr->to >= 0) &&
                                    (2 * i >= tr->hex_count) ) ? tr->to
                                                               : tr->from;
            plan_owner[planned] = (plan_owner[planned] >= 0)
                                      ? plan_owner[planned] : 0;
            plan_h[planned]     = gt_math_max(0.25,
                                      gt_math_quantize(
                                          gt_math_lerp(even, lay, follow),
                                          t.step));

            if (gt_hex_map_put(&plan_index, h[0], h[1], (int32_t)planned) !=
                GT_OK)
            {
                status = GT_ERR_MEMORY;
                break;
            }

            ++planned;
        }
    }

    /*
      candidates: every hex within reach of the plan, breadth first, so each
      knows its nearest planned hex and how far it is; the plan near the
      summit reaches farther, for the range beyond it
    */
    struct gt_vec candidates;   // int32_t q, r, distance, nearest plan hex
    struct gt_vec queue;        // the same, as the search goes

    gt_vec_init(&candidates, (uint32_t)(4u * sizeof(int32_t)));
    gt_vec_init(&queue, (uint32_t)(4u * sizeof(int32_t)));

    if ( (status == GT_OK) &&
         (gt_hex_map_init(&seen, 4096u) != GT_OK) )
    {
        status = GT_ERR_MEMORY;
    }

    for (int32_t pass = 0; (pass < 2) && (status == GT_OK); ++pass)
    {
        const int32_t     reach = 10 + ((pass == 1) ? (int32_t)t.summit_reach
                                                    : 0);
        struct gt_hex_map local;

        if ( (pass == 1) &&
             (t.summit_reach <= 0.0) )
        {
            break;
        }

        if (gt_hex_map_init(&local, 4096u) != GT_OK)
        {
            status = GT_ERR_MEMORY;
            break;
        }

        gt_vec_clear(&queue);

        for (uint32_t i = 0u; (i < planned) && (status == GT_OK); ++i)
        {
            double x = 0.0;
            double z = 0.0;

            gt_hex_to_world(plan_q[i], plan_r[i], &x, &z);

            if ( (pass == 1) &&
                 ((summit - (x * ux + z * uz)) / GT_MATH_SQRT3 >=
                  depth_step * 1.3) )
            {
                continue;
            }

            int32_t* e = (int32_t*)gt_vec_push(&queue);

            if ( (e == NULL) ||
                 (gt_hex_map_put(&local, plan_q[i], plan_r[i], 1) != GT_OK) )
            {
                status = GT_ERR_MEMORY;
                break;
            }

            e[0] = plan_q[i];
            e[1] = plan_r[i];
            e[2] = 0;
            e[3] = (int32_t)i;
        }

        for (uint32_t head = 0u; (head < queue.count) && (status == GT_OK);
             ++head)
        {
            int32_t at[4];

            memcpy(at, gt_vec_at(&queue, head), sizeof(at));

            if (gt_hex_map_get(&seen, at[0], at[1]) < 0)
            {
                int32_t* c = (int32_t*)gt_vec_push(&candidates);

                if ( (c == NULL) ||
                     (gt_hex_map_put(&seen, at[0], at[1],
                                     (int32_t)candidates.count - 1) !=
                      GT_OK) )
                {
                    status = GT_ERR_MEMORY;
                    break;
                }

                memcpy(c, at, sizeof(at));

                if (candidates.count > limit)
                {
                    status = GT_ERR_CAPACITY;
                    break;
                }
            }

            if (at[2] >= reach)
            {
                continue;
            }

            for (int32_t k = 0; k < 6; ++k)
            {
                const int32_t nq = at[0] + GT_HEX_DIRECTIONS[k][0];
                const int32_t nr = at[1] + GT_HEX_DIRECTIONS[k][1];

                if (gt_hex_map_get(&local, nq, nr) >= 0)
                {
                    continue;
                }

                int32_t* e = (int32_t*)gt_vec_push(&queue);

                if ( (e == NULL) ||
                     (gt_hex_map_put(&local, nq, nr, 1) != GT_OK) )
                {
                    status = GT_ERR_MEMORY;
                    break;
                }

                e[0] = nq;
                e[1] = nr;
                e[2] = at[2] + 1;
                e[3] = at[3];
            }
        }

        gt_hex_map_free(&local);
    }

    gt_vec_free(&queue);
    gt_hex_map_free(&seen);

    if (status != GT_OK)
    {
        gt_vec_free(&candidates);
        gt_hex_map_free(&plan_index);
        free(plan_q);
        free(plan_h);
        gt_internal_terrain_free(&t);

        return gt_internal_world_fail(
                   _world, status,
                   (status == GT_ERR_CAPACITY)
                       ? "the world needs more cells than world.cell_limit "
                         "allows: raise it, or shrink the layout"
                       : "out of memory shaping the terrain");
    }

    // every candidate becomes a cell, or open sea a view draws as ocean
    for (uint32_t i = 0u; i < candidates.count; ++i)
    {
        const int32_t* h = (const int32_t*)gt_vec_at(&candidates, i);

        if (gt_hex_map_get(&_world->index, h[0], h[1]) >= 0)
        {
            continue;
        }

        double x = 0.0;
        double z = 0.0;

        gt_hex_to_world(h[0], h[1], &x, &z);

        // the nearest planned hex, and its place
        const int32_t near      = h[3];
        const int32_t best      = plan_owner[near];
        const int32_t best_edge = h[2];
        const double  target    = plan_h[near];

        const double beyond = gt_math_max(0.0, ((x * ux + z * uz) - summit) /
                                               GT_MATH_SQRT3);
        const double margin = t.margin + gt_math_min(t.summit_reach * 0.77,
                                                     beyond * 0.95);
        const double coast  = (double)best_edge +
                              gt_noise_fbm(&t.noise,
                                           x * t.coast_frequency + 11.3,
                                           z * t.coast_frequency - 4.7, 3,
                                           2.03, 0.5) * t.coast_warp;
        const int32_t cell_instance = gt_world_cell_instance(_world, h[0],
                                                             h[1], 0);
        int32_t      land   = (t.water_kind != 0)  ||
                              (best_edge <= 1)     ||
                              (coast < margin);
        uint32_t     flags  = 0u;

        // a cell's own water setting
        if (cell_instance >= 0)
        {
            const int64_t state = gt_djin_int(W, GT_WATER_STATE,
                                              &cell_instance, 1u);

            if (state != 0)
            {
                land   = (state == 1);
                flags |= GT_CELL_EDITED;
            }
        }

        // open sea past the extent kept is no cell at all
        if ( (!land) &&
             (coast - margin > (double)t.extent) )
        {
            continue;
        }

        const struct gt_internal_fields f = gt_internal_fields_at(&t, x, z);
        double                          height;

        if (land)
        {
            height = gt_internal_raw_height(&t, x, z, &f) +
                     beyond * t.summit_rise *
                     (0.55 + 0.9 * gt_noise_ridged(&t.noise, x * 0.08 - 2.0,
                                                   z * 0.08 + 9.0, 3, 2.03,
                                                   0.5));

            if (t.water_kind == 0)
            {
                height = gt_math_lerp(0.35, height,
                                      gt_math_smoothstep(0.0, 2.8,
                                                         margin - coast));
            }

            if (best_edge <= 0)
            {
                height = target;
            }
            else if ((double)best_edge <= t.plateau_blend)
            {
                height = gt_math_lerp(target, height,
                                      gt_math_smoothstep(0.0, t.plateau_blend,
                                                         (double)best_edge));
            }

            height = gt_math_max(0.25, gt_math_quantize(height, t.step));
        }
        else
        {
            height = -0.35 - gt_math_min(t.depth,
                                         gt_math_max(0.0, coast - margin) *
                                         t.shelf);
            flags |= GT_CELL_WATER;
        }

        // the region a cell belongs to: the nearest place, warped
        int32_t region = best;

        if ( (best_edge > 0) &&
             (t.warp > 0.0) )
        {
            const double wx = x + gt_noise_fbm(&t.noise,
                                               x * t.warp_frequency,
                                               z * t.warp_frequency + 21.0,
                                               3, 2.03, 0.5) * t.warp;
            const double wz = z + gt_noise_fbm(&t.noise,
                                               x * t.warp_frequency + 43.0,
                                               z * t.warp_frequency,
                                               3, 2.03, 0.5) * t.warp;
            double       nearest = 1e300;

            for (uint32_t p = 0u; p < np; ++p)
            {
                const double dx = wx - t.px[p];
                const double dz = wz - t.pz[p];
                const double d  = gt_math_sqrt(dx * dx + dz * dz) /
                                  GT_MATH_SQRT3 -
                                  (double)places[p].radius * 0.8;

                if (d < nearest)
                {
                    nearest = d;
                    region  = (int32_t)p;
                }
            }
        }

        int32_t biome = t.biome[region];

        // a cell's own lift and biome
        if (cell_instance >= 0)
        {
            const double  lift = gt_djin_real(T, GT_TERRAIN_LIFT,
                                              &cell_instance, 1u);
            const int64_t own  = gt_djin_int(T, GT_TERRAIN_BIOME,
                                             &cell_instance, 1u);

            if (lift != 0.0)
            {
                height += lift;
                flags  |= GT_CELL_EDITED;
            }

            if (own >= 0)
            {
                biome  = (int32_t)own;
                flags |= GT_CELL_EDITED;
            }
        }

        struct gt_cell* c = (struct gt_cell*)gt_vec_push(&_world->cells);

        if ( (c == NULL) ||
             (gt_hex_map_put(&_world->index, h[0], h[1],
                             (int32_t)_world->cells.count - 1) != GT_OK) )
        {
            gt_vec_free(&candidates);
            gt_hex_map_free(&plan_index);
            free(plan_q);
            free(plan_h);
            gt_internal_terrain_free(&t);

            return gt_internal_world_fail(_world, GT_ERR_MEMORY,
                                          "out of memory shaping the terrain");
        }

        c->q          = h[0];
        c->r          = h[1];
        c->x          = (float)x;
        c->z          = (float)z;
        c->height     = (float)height;
        c->mastery    = (float)f.m;
        c->difficulty = (float)f.d;
        c->place      = -1;
        c->slot       = -1;
        c->area       = places[region].area;
        c->biome      = biome;
        c->instance   = cell_instance;
        c->flags      = flags;
        c->near       = best;
    }

    gt_vec_free(&candidates);

    struct gt_cell* cells = (struct gt_cell*)_world->cells.data;
    const uint32_t  nc    = _world->cells.count;

    // footprints: a place's cells, by slot, as the layout planned them
    for (uint32_t i = 0u; i < nslot; ++i)
    {
        const int32_t* h    = (const int32_t*)gt_vec_at(&_world->slot_hexes,
                                                        i);
        const int32_t  cell = gt_hex_map_get(&_world->index, h[0], h[1]);
        int32_t*       slot = (int32_t*)gt_vec_push(&_world->slots);

        if (slot == NULL)
        {
            gt_hex_map_free(&plan_index);
            free(plan_q);
            free(plan_h);
            gt_internal_terrain_free(&t);

            return gt_internal_world_fail(_world, GT_ERR_MEMORY,
                                          "out of memory placing "
                                          "footprints");
        }

        *slot = cell;
    }

    for (uint32_t p = 0u; p < np; ++p)
    {
        for (int32_t k = 0; k < places[p].slot_count; ++k)
        {
            const int32_t cell = ((const int32_t*)_world->slots.data)
                                     [places[p].first_slot + k];

            if (cell >= 0)
            {
                cells[cell].place  = (int32_t)p;
                cells[cell].slot   = k;
                cells[cell].flags |= GT_CELL_PLAZA |
                                     (places[p].gate ? GT_CELL_GATE : 0u);
            }
        }
    }

    // trails: their hexes
    for (uint32_t k = 0u; k < _world->trails.count; ++k)
    {
        const struct gt_trail* tr = (const struct gt_trail*)gt_vec_at(
                                        &_world->trails, k);

        for (int32_t i = 0; i < tr->hex_count; ++i)
        {
            const int32_t* h    = (const int32_t*)gt_vec_at(
                                      &_world->trail_hexes,
                                      (uint32_t)(tr->first_hex + i));
            const int32_t  cell = gt_hex_map_get(&_world->index, h[0], h[1]);

            if ( (cell < 0) ||
                 (cells[cell].flags & GT_CELL_PLAZA) )
            {
                continue;
            }

            cells[cell].flags |= GT_CELL_TRAIL;
        }
    }

    // a junction: a trail's hex with three ways or more out of it
    for (uint32_t i = 0u; i < nc; ++i)
    {
        int32_t ways = 0;

        if (!(cells[i].flags & GT_CELL_TRAIL))
        {
            continue;
        }

        for (int k = 0; k < 6; ++k)
        {
            const int32_t j = gt_hex_map_get(&_world->index,
                                             cells[i].q +
                                             GT_HEX_DIRECTIONS[k][0],
                                             cells[i].r +
                                             GT_HEX_DIRECTIONS[k][1]);

            ways += ( (j >= 0) &&
                      (cells[j].flags & GT_CELL_TRAIL) ) ? 1 : 0;
        }

        if (ways >= 3)
        {
            cells[i].flags |= GT_CELL_JUNCTION;
        }
    }

    gt_hex_map_free(&plan_index);
    free(plan_q);
    free(plan_h);

    // every cell's water level and feature, before the features
    for (uint32_t i = 0u; i < nc; ++i)
    {
        float*   level   = (float*)gt_vec_push(&_world->levels);
        int32_t* feature = (int32_t*)gt_vec_push(&_world->cell_features);

        if ( (level == NULL) ||
             (feature == NULL) )
        {
            gt_internal_terrain_free(&t);

            return gt_internal_world_fail(_world, GT_ERR_MEMORY,
                                          "out of memory shaping the terrain");
        }

        *level   = (cells[i].flags & GT_CELL_WATER) ? 0.0f : cells[i].height;
        *feature = -1;
    }

    // the wilds' landforms
    if (_stages & GT_STAGE_FEATURE_BIT)
    {
        const int32_t fs = gt_internal_features(_world, _seed, t.step);

        if (fs != GT_OK)
        {
            gt_internal_terrain_free(&t);

            return fs;
        }
    }

    float* levels = (float*)_world->levels.data;

    // lakes: low land, away from footprints and trails, holds water
    if (t.water_kind == 2)
    {
        for (uint32_t i = 0u; i < nc; ++i)
        {
            if ( (!(cells[i].flags & (GT_CELL_WATER | GT_CELL_PLAZA |
                                      GT_CELL_TRAIL | GT_CELL_LAVA))) &&
                 ((double)cells[i].height < t.lake) )
            {
                cells[i].flags |= GT_CELL_WATER | GT_CELL_LAKE;
                levels[i]       = (float)t.lake;
            }
        }
    }

    // steepness, sand, snow, cliff and color; water stands at its level
    for (uint32_t i = 0u; i < nc; ++i)
    {
        struct gt_cell* c          = &cells[i];
        double          steep      = 0.0;
        int             near_water = 0;
        const double    top        = (c->flags & GT_CELL_WATER)
                                         ? (double)levels[i]
                                         : (double)c->height;

        for (int k = 0; k < 6; ++k)
        {
            const int32_t j = gt_hex_map_get(&_world->index,
                                             c->q + GT_HEX_DIRECTIONS[k][0],
                                             c->r + GT_HEX_DIRECTIONS[k][1]);

            if (j < 0)
            {
                near_water = 1;
                steep      = gt_math_max(steep, top);
                continue;
            }

            if (cells[j].flags & GT_CELL_WATER)
            {
                near_water = 1;
                steep      = gt_math_max(steep, top - (double)levels[j]);
                continue;
            }

            steep = gt_math_max(steep, top - (double)cells[j].height);
        }

        c->steep = (float)steep;

        const int32_t b = c->biome;
        double        col[3];

        gt_internal_mix(col, ground[b], ground_alt[b],
                        gt_math_clamp01(gt_noise_perlin(&t.noise,
                                                        (double)c->x * 0.23 +
                                                        3.3,
                                                        (double)c->z * 0.23 -
                                                        1.1) * 0.8 + 0.5));
        gt_internal_mix(col, col, ground_light[b],
                        gt_hash01(c->q, c->r, t.seed32) * 0.5);

        if (c->flags & GT_CELL_WATER)
        {
            c->color = gt_internal_pack(col);
            continue;
        }

        if (c->flags & GT_CELL_LAVA)
        {
            const double lava[3] = { 1.0, 0.36, 0.1 };

            c->color = gt_internal_pack(lava);
            continue;
        }

        if (c->flags & GT_CELL_ICE)
        {
            const double ice[3] = { 0.86, 0.93, 0.97 };

            gt_internal_mix(col, col, ice, 0.88);
            c->color = gt_internal_pack(col);
            continue;
        }

        if (c->flags & GT_CELL_MARSH)
        {
            const double marsh[3] = { 0.36, 0.47, 0.30 };

            gt_internal_mix(col, col, marsh, 0.55);
        }

        if (!(c->flags & (GT_CELL_PLAZA | GT_CELL_MARSH)))
        {
            const double line = gt_djin_named_real(B, GT_BIOME_SNOW_LINE,
                                                   (uint32_t)b) + t.snow +
                                gt_noise_perlin(&t.noise,
                                                (double)c->x * 0.15,
                                                (double)c->z * 0.15) *
                                t.snow_jitter;

            if ((double)c->height > line)
            {
                c->flags |= GT_CELL_SNOW;
            }
            else if ( near_water &&
                      ((double)c->height <= t.beach) &&
                      !(c->flags & GT_CELL_TRAIL) )
            {
                c->flags |= GT_CELL_SAND;
            }

            if (steep >= t.cliff)
            {
                c->flags |= GT_CELL_CLIFF;
                gt_internal_mix(col, col, cliff_rgb[b], 0.82);
            }
        }

        const double white[3] = { 1.0, 1.0, 1.0 };

        gt_internal_mix(col, col, white,
                        gt_math_clamp01(((double)c->height - 4.0) / 30.0));
        c->color = gt_internal_pack(col);
    }

    // where an area's label stands
    for (uint32_t a = 0u; a < na; ++a)
    {
        double  sx    = 0.0;
        double  sz    = 0.0;
        double  top   = 0.0;
        int32_t count = 0;

        for (uint32_t p = 0u; p < np; ++p)
        {
            if (places[p].area == (int32_t)a)
            {
                sx  += t.px[p];
                sz  += t.pz[p];
                top  = gt_math_max(top, t.ph[p]);
                ++count;
            }
        }

        areas[a].place_count = count;

        if (count > 0)
        {
            areas[a].x = (float)(sx / (double)count);
            areas[a].z = (float)(sz / (double)count);
            areas[a].y = (float)(top + 3.2);
        }
    }

    gt_internal_terrain_free(&t);

    return GT_OK;
}
