/*******************************************************************************
* genterp [c]                                                           random.h
*
*   Seeded randomness and noise: a 64-bit generator (splitmix64), stateless
* hashes of a cell's coordinates, seeds derived for each stage from the
* world's, and gradient noise (Perlin's improved noise) with its fractal
* sums. Every function is a function of its arguments: the same seed gives
* the same stream on every platform, since only integer arithmetic and
* IEEE 754's exact operations are used.
*
*
* path:      /inc/genterp/c/core/random.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.11.10
*                                                            revised: 2026.11.10
*******************************************************************************/

#ifndef GENTERP_C_CORE_RANDOM_H
#define GENTERP_C_CORE_RANDOM_H 1

/*
TABLE OF CONTENTS
=================
1.  RANDOM STREAMS
    --------------
    1.  gt_rng
    2.  Drawing
    3.  Hashing and seeds
2.  NOISE
    -----
    1.  gt_noise
    2.  Sampling
*/

// genterp
#include "../genterp.h"  // framework root
// re_std
#include <re_std/c/cstdint/dstdint.h>  // uint8_t, uint32_t, uint64_t, int32_t


D_EXTERN_C_BEGIN


//==============================================================================
// 1.  RANDOM STREAMS
//==============================================================================


// 1.1    gt_rng
//------------------------------------------------------------------------------
// 1.1.1
// gt_rng
//   struct: one stream: splitmix64, whose state is a counter, so a stream is
// cheap to make and any two seeds give unrelated streams.
struct gt_rng
{
    uint64_t state;
};

// 1.2    Drawing
//------------------------------------------------------------------------------

// starts a stream from a seed
void     gt_rng_seed(struct gt_rng* _rng,
                     uint64_t       _seed);
// the next 64 bits
uint64_t gt_rng_next(struct gt_rng* _rng);
// a real in [0, 1), from the next 53 bits
double   gt_rng_real(struct gt_rng* _rng);
// a real in [_lo, _hi)
double   gt_rng_range(struct gt_rng* _rng,
                      double         _lo,
                      double         _hi);
// an integer in [0, _n), or 0 when _n is 0
uint32_t gt_rng_below(struct gt_rng* _rng,
                      uint32_t       _n);

// 1.3    Hashing and seeds
//------------------------------------------------------------------------------

// a well-mixed 32 bits from two coordinates and a seed
uint32_t gt_hash3(int32_t  _a,
                  int32_t  _b,
                  uint32_t _seed);
// the same, as a real in [0, 1)
double   gt_hash01(int32_t  _a,
                   int32_t  _b,
                   uint32_t _seed);
// a stage's seed from the world's and the stage's name: each stage draws
// from its own stream, so a stage that draws more leaves the others alone
uint64_t gt_seed_derive(uint64_t    _seed,
                        const char* _salt);


//==============================================================================
// 2.  NOISE
//==============================================================================


// 2.1    gt_noise
//------------------------------------------------------------------------------
// 2.1.1
// gt_noise
//   struct: Perlin's improved gradient noise over a permutation drawn from a
// seed.
struct gt_noise
{
    uint8_t perm[512];
};

// 2.2    Sampling
//------------------------------------------------------------------------------

// draws the permutation
void   gt_noise_init(struct gt_noise* _noise,
                     uint64_t         _seed);
// one octave, in about [-1, 1]
// improved Perlin noise in three dimensions, in [-1, 1]; and its octaves
double gt_noise_perlin3(const struct gt_noise* _noise,
                        double                 _x,
                        double                 _y,
                        double                 _z);
double gt_noise_fbm3(const struct gt_noise* _noise,
                     double                 _x,
                     double                 _y,
                     double                 _z,
                     int32_t                _octaves,
                     double                 _lacunarity,
                     double                 _gain);
double gt_noise_perlin(const struct gt_noise* _noise,
                       double                 _x,
                       double                 _y);
// fractal sum of _octaves octaves, each _lacunarity times the frequency and
// _gain times the amplitude of the last, normalized to about [-1, 1]
double gt_noise_fbm(const struct gt_noise* _noise,
                    double                 _x,
                    double                 _y,
                    int32_t                _octaves,
                    double                 _lacunarity,
                    double                 _gain);
// ridged sum: 1 - |noise|, squared, in [0, 1]; sharp crests
double gt_noise_ridged(const struct gt_noise* _noise,
                       double                 _x,
                       double                 _y,
                       int32_t                _octaves,
                       double                 _lacunarity,
                       double                 _gain);


D_EXTERN_C_END


#endif  // GENTERP_C_CORE_RANDOM_H
