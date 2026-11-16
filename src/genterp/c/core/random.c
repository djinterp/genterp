/*******************************************************************************
* genterp [c]                                                           random.c
*
*   splitmix64, a coordinate hash, and Perlin's improved noise.
*
*
* path:      /src/genterp/c/core/random.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.11.10
*                                                            revised: 2026.11.10
*******************************************************************************/

#include "../../../../inc/genterp/c/core/random.h"  // corresponding header

// genterp
#include "../../../../inc/genterp/c/core/gt_math.h"  // gt_math_floor, lerp
// re_std
#include <re_std/c/cstdint/dstdint.h>  // uint32_t, uint64_t, int32_t


//==============================================================================
// 1.  RANDOM STREAMS
//==============================================================================

void
gt_rng_seed(struct gt_rng* _rng,
            uint64_t       _seed)
{
    _rng->state = _seed ^ 0x9e3779b97f4a7c15ull;

    return;
}

/*
gt_rng_next
  Vigna's splitmix64: add the golden-ratio increment, then two
xor-shift-multiply rounds. Every 64-bit state is visited once.
*/
uint64_t
gt_rng_next(struct gt_rng* _rng)
{
    uint64_t z = (_rng->state += 0x9e3779b97f4a7c15ull);

    z = (z ^ (z >> 30)) * 0xbf58476d1ce4e5b9ull;
    z = (z ^ (z >> 27)) * 0x94d049bb133111ebull;

    return z ^ (z >> 31);
}

double
gt_rng_real(struct gt_rng* _rng)
{
    return (double)(gt_rng_next(_rng) >> 11) * (1.0 / 9007199254740992.0);
}

double
gt_rng_range(struct gt_rng* _rng,
             double         _lo,
             double         _hi)
{
    return _lo + (_hi - _lo) * gt_rng_real(_rng);
}

uint32_t
gt_rng_below(struct gt_rng* _rng,
             uint32_t       _n)
{
    return (_n == 0u) ? 0u
                      : (uint32_t)((gt_rng_next(_rng) >> 32) % (uint64_t)_n);
}

uint32_t
gt_hash3(int32_t  _a,
         int32_t  _b,
         uint32_t _seed)
{
    uint32_t h = (uint32_t)_a * 374761393u +
                 (uint32_t)_b * 668265263u +
                 _seed * 1274126177u;

    h = (h ^ (h >> 13)) * 1103515245u;
    h = (h ^ (h >> 16)) * 2246822519u;

    return h ^ (h >> 15);
}

double
gt_hash01(int32_t  _a,
          int32_t  _b,
          uint32_t _seed)
{
    return (double)gt_hash3(_a, _b, _seed) * (1.0 / 4294967296.0);
}

/*
gt_seed_derive
  FNV-1a over the salt, folded into the seed and stirred by one splitmix64
step, so "terrain" and "decor" draw from unrelated streams of one world seed.
*/
uint64_t
gt_seed_derive(uint64_t    _seed,
               const char* _salt)
{
    uint64_t h = 0xcbf29ce484222325ull;

    for (const char* p = _salt; (p != NULL) && (*p != '\0'); ++p)
    {
        h = (h ^ (uint64_t)(unsigned char)*p) * 0x100000001b3ull;
    }

    struct gt_rng rng;

    gt_rng_seed(&rng, _seed ^ h);

    return gt_rng_next(&rng);
}


//==============================================================================
// 2.  NOISE
//==============================================================================

void
gt_noise_init(struct gt_noise* _noise,
              uint64_t         _seed)
{
    struct gt_rng rng;
    uint8_t       base[256];

    gt_rng_seed(&rng, _seed);

    for (int32_t i = 0; i < 256; ++i)
    {
        base[i] = (uint8_t)i;
    }

    // Fisher-Yates, from the top
    for (int32_t i = 255; i > 0; --i)
    {
        const uint32_t j = gt_rng_below(&rng, (uint32_t)i + 1u);
        const uint8_t  t = base[i];

        base[i] = base[j];
        base[j] = t;
    }

    for (int32_t i = 0; i < 512; ++i)
    {
        _noise->perm[i] = base[i & 255];
    }

    return;
}

static double
gt_internal_noise_fade(double _t)
{
    return _t * _t * _t * (_t * (_t * 6.0 - 15.0) + 10.0);
}

static double
gt_internal_noise_grad(uint32_t _hash,
                       double   _x,
                       double   _y)
{
    switch (_hash & 7u)
    {
        case 0:  return  _x + _y;
        case 1:  return -_x + _y;
        case 2:  return  _x - _y;
        case 3:  return -_x - _y;
        case 4:  return  _x;
        case 5:  return -_x;
        case 6:  return  _y;
        default: return -_y;
    }
}

double
gt_noise_perlin(const struct gt_noise* _noise,
                double                 _x,
                double                 _y)
{
    const double   xf0 = gt_math_floor(_x);
    const double   yf0 = gt_math_floor(_y);
    const uint32_t xi  = (uint32_t)(int64_t)xf0 & 255u;
    const uint32_t yi  = (uint32_t)(int64_t)yf0 & 255u;
    const double   xf  = _x - xf0;
    const double   yf  = _y - yf0;
    const double   u   = gt_internal_noise_fade(xf);
    const double   v   = gt_internal_noise_fade(yf);
    const uint8_t* p   = _noise->perm;
    const uint32_t aa  = p[p[xi] + yi];
    const uint32_t ab  = p[p[xi] + yi + 1u];
    const uint32_t ba  = p[p[xi + 1u] + yi];
    const uint32_t bb  = p[p[xi + 1u] + yi + 1u];
    const double   x1  = gt_math_lerp(gt_internal_noise_grad(aa, xf, yf),
                                      gt_internal_noise_grad(ba, xf - 1.0, yf),
                                      u);
    const double   x2  = gt_math_lerp(gt_internal_noise_grad(ab, xf, yf - 1.0),
                                      gt_internal_noise_grad(bb, xf - 1.0,
                                                             yf - 1.0),
                                      u);

    return gt_math_lerp(x1, x2, v);
}

/*
gt_noise_fbm
  Each octave is offset by a fixed step so the octaves' lattices do not line
up at the origin, where they would all cross zero together.
*/
double
gt_noise_fbm(const struct gt_noise* _noise,
             double                 _x,
             double                 _y,
             int32_t                _octaves,
             double                 _lacunarity,
             double                 _gain)
{
    double amplitude = 1.0;
    double frequency = 1.0;
    double sum       = 0.0;
    double norm      = 0.0;

    for (int32_t i = 0; i < _octaves; ++i)
    {
        sum += amplitude * gt_noise_perlin(_noise,
                                           _x * frequency + (double)i * 17.3,
                                           _y * frequency - (double)i * 9.1);
        norm      += amplitude;
        amplitude *= _gain;
        frequency *= _lacunarity;
    }

    return (norm > 0.0) ? sum / norm : 0.0;
}

double
gt_noise_ridged(const struct gt_noise* _noise,
                double                 _x,
                double                 _y,
                int32_t                _octaves,
                double                 _lacunarity,
                double                 _gain)
{
    double amplitude = 1.0;
    double frequency = 1.0;
    double sum       = 0.0;
    double norm      = 0.0;

    for (int32_t i = 0; i < _octaves; ++i)
    {
        const double x = _x * frequency + (double)i * 31.7;
        const double y = _y * frequency + (double)i * 12.9;
        double       v = 1.0 - gt_math_abs(gt_noise_perlin(_noise, x, y));

        v         *= v;
        sum       += amplitude * v;
        norm      += amplitude;
        amplitude *= _gain;
        frequency *= _lacunarity;
    }

    return (norm > 0.0) ? sum / norm : 0.0;
}

// a gradient of improved Perlin noise: one of twelve edges of a cube
static double
gt_internal_noise_grad3(uint32_t _hash,
                        double   _x,
                        double   _y,
                        double   _z)
{
    const uint32_t h = _hash & 15u;
    const double   u = (h < 8u) ? _x : _y;
    const double   v = (h < 4u) ? _y : ((h == 12u) || (h == 14u)) ? _x : _z;

    return (((h & 1u) == 0u) ? u : -u) + (((h & 2u) == 0u) ? v : -v);
}

double
gt_noise_perlin3(const struct gt_noise* _noise,
                 double                 _x,
                 double                 _y,
                 double                 _z)
{
    const double   x0 = gt_math_floor(_x);
    const double   y0 = gt_math_floor(_y);
    const double   z0 = gt_math_floor(_z);
    const uint32_t X  = (uint32_t)(int64_t)x0 & 255u;
    const uint32_t Y  = (uint32_t)(int64_t)y0 & 255u;
    const uint32_t Z  = (uint32_t)(int64_t)z0 & 255u;
    const double   x  = _x - x0;
    const double   y  = _y - y0;
    const double   z  = _z - z0;
    const double   u  = gt_internal_noise_fade(x);
    const double   v  = gt_internal_noise_fade(y);
    const double   w  = gt_internal_noise_fade(z);
    const uint8_t* p  = _noise->perm;
    const uint32_t A  = p[X] + Y;
    const uint32_t AA = p[A & 511u] + Z;
    const uint32_t AB = p[(A + 1u) & 511u] + Z;
    const uint32_t B  = p[(X + 1u) & 511u] + Y;
    const uint32_t BA = p[B & 511u] + Z;
    const uint32_t BB = p[(B + 1u) & 511u] + Z;

    return gt_math_lerp(
        gt_math_lerp(
            gt_math_lerp(gt_internal_noise_grad3(p[AA & 511u], x, y, z),
                         gt_internal_noise_grad3(p[BA & 511u], x - 1.0, y, z),
                         u),
            gt_math_lerp(gt_internal_noise_grad3(p[AB & 511u], x, y - 1.0,
                                                 z),
                         gt_internal_noise_grad3(p[BB & 511u], x - 1.0,
                                                 y - 1.0, z),
                         u),
            v),
        gt_math_lerp(
            gt_math_lerp(gt_internal_noise_grad3(p[(AA + 1u) & 511u], x, y,
                                                 z - 1.0),
                         gt_internal_noise_grad3(p[(BA + 1u) & 511u], x - 1.0,
                                                 y, z - 1.0),
                         u),
            gt_math_lerp(gt_internal_noise_grad3(p[(AB + 1u) & 511u], x,
                                                 y - 1.0, z - 1.0),
                         gt_internal_noise_grad3(p[(BB + 1u) & 511u], x - 1.0,
                                                 y - 1.0, z - 1.0),
                         u),
            v),
        w);
}

double
gt_noise_fbm3(const struct gt_noise* _noise,
              double                 _x,
              double                 _y,
              double                 _z,
              int32_t                _octaves,
              double                 _lacunarity,
              double                 _gain)
{
    double sum       = 0.0;
    double norm      = 0.0;
    double amplitude = 1.0;
    double frequency = 1.0;

    for (int32_t i = 0; i < _octaves; ++i)
    {
        sum += amplitude * gt_noise_perlin3(_noise,
                                            _x * frequency + (double)i * 17.3,
                                            _y * frequency - (double)i * 9.1,
                                            _z * frequency + (double)i * 5.7);
        norm      += amplitude;
        amplitude *= _gain;
        frequency *= _lacunarity;
    }

    return (norm > 0.0) ? sum / norm : 0.0;
}
