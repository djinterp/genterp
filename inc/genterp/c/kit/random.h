/*******************************************************************************
* genterp [c/kit]                                                       random.h
*
*   Seeded streams, the same on every platform: two generators behind one
* stream, the seeds a stream starts from, and the draws made from it.
*   THE GENERATORS are xoshiro256** (Blackman and Vigna) and PCG64 in its DXSM
* form (O'Neill; the form NumPy calls PCG64DXSM). Each gives 64 bits a step.
* The stream's kind says which; a document carries the kind beside the seed,
* so a stream is rebuilt exactly. Both are checked, draw for draw, against
* their reference implementations.
*   SEEDING is this kit's own, and the same for both: a 64-bit seed is spread
* by splitmix64, whose first four outputs fill xoshiro256**'s state, and give
* PCG64 its starting state and its sequence. So no seed is a bad seed: 0 is
* as good as any other, and xoshiro256**'s forbidden state of all zeros
* cannot be reached.
*   A SEED AMONG MANY is d_random_seed_at: the seed at an index under a root
* seed, a function of the two. It is splitmix64's output at that index, so
* the seeds drawn one after another from a root are also the seeds at 0, 1,
* 2 and on.
*   THE DRAWS are this kit's, not a library's: an integer below a bound with
* no bias, by rejection; a real in [0, 1) from the top 53 bits; and what is
* built of those. The real ones hold on every platform where a double is
* IEEE 754's and a product is not fused with a sum (-ffp-contract=off).
*   THE KERNELS are pure arithmetic, defined here: the same text is a C
* function and, from C++14, a C++ constant expression. PCG64's 128 bits are
* kept as two words, so nothing needs a 128-bit type.
*   This file is a kit: written in djinterp's style and names, to move to
* djinterp, where genterp will forward to it.
*
*
* path:      /inc/genterp/c/kit/random.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.11.16
*******************************************************************************/

#ifndef GENTERP_C_KIT_RANDOM_H
#define GENTERP_C_KIT_RANDOM_H 1

/*
TABLE OF CONTENTS
=================
1.  QUALIFIERS
    ----------
    1.  D_RANDOM_FN
2.  SEEDS
    -----
    1.  d_random_mix64
    2.  d_random_splitmix64
    3.  d_random_seed_at
3.  XOSHIRO256**
    ------------
    1.  dj_random_xoshiro256
    2.  d_random_xoshiro256_start
    3.  d_random_xoshiro256_next
4.  PCG64 DXSM
    ----------
    1.  dj_random_pcg64
    2.  Two words as 128 bits
    3.  d_random_pcg64_start
    4.  d_random_pcg64_next
5.  THE STREAM
    ----------
    1.  dj_random_kind
    2.  dj_random
    3.  d_random_start
    4.  d_random_next
6.  DRAWS
    -----
    1.  d_random_below
    2.  d_random_between
    3.  d_random_real
    4.  d_random_range
    5.  d_random_chance
    6.  d_random_shuffle_u32
    7.  d_random_weighted_u32
*/

// std
#include <stdbool.h>  // bool
#include <stddef.h>   // size_t
// djinterp
#ifdef __cplusplus
    #include <djinterp/cpp/djinterp.hpp>  // framework root
#else
    #include <djinterp/c/djinterp.h>      // framework root
#endif  // __cplusplus
// re_std
#include <re_std/c/cstdint/dstdint.h>  // uint32_t, uint64_t, int64_t, UINT64_C


//==============================================================================
// 1.  QUALIFIERS
//==============================================================================


// 1.1    D_RANDOM_FN
//------------------------------------------------------------------------------
// 1.1.1
// D_RANDOM_FN
//   qualifier: a kernel of pure arithmetic. constexpr from C++14 when the
// header is compiled as C++; a header inline in C.
#ifdef __cplusplus
    #define D_RANDOM_FN             D_CONSTEXPR_CPP14 D_INLINE
#else
    #define D_RANDOM_FN             D_INLINE
#endif  // __cplusplus


//==============================================================================
// 2.  SEEDS
//==============================================================================


// 2.1    d_random_mix64
//------------------------------------------------------------------------------

// d_random_mix64
//   splitmix64's finalizer: 64 bits mixed so that every bit of _value moves
// every bit of the result. A bijection.
D_RANDOM_FN uint64_t
d_random_mix64(
    uint64_t _value
)
{
    uint64_t z = _value;

    z = (z ^ (z >> 30)) * UINT64_C(0xbf58476d1ce4e5b9);
    z = (z ^ (z >> 27)) * UINT64_C(0x94d049bb133111eb);

    return z ^ (z >> 31);
}

// 2.2    d_random_splitmix64
//------------------------------------------------------------------------------

// d_random_splitmix64
//   splitmix64's next output: *_state moves on by the golden gamma, and the
// new state is mixed. A stream of its own, and what seeds the others.
D_RANDOM_FN uint64_t
d_random_splitmix64(
    uint64_t* _state
)
{
    *_state += UINT64_C(0x9e3779b97f4a7c15);

    return d_random_mix64(*_state);
}

// 2.3    d_random_seed_at
//------------------------------------------------------------------------------

// d_random_seed_at
//   the seed at _index under _root: splitmix64's output number _index,
// counted from 0, of a stream started at _root. A function of the two, so
// a seed drawn once can be drawn again, and seeds are had in any order.
D_RANDOM_FN uint64_t
d_random_seed_at(
    uint64_t _root,
    uint64_t _index
)
{
    return d_random_mix64(_root +
                          ((_index + 1u) * UINT64_C(0x9e3779b97f4a7c15)));
}


//==============================================================================
// 3.  XOSHIRO256**
//==============================================================================


// 3.1    dj_random_xoshiro256
//------------------------------------------------------------------------------
// 3.1.1
// dj_random_xoshiro256
//   struct: xoshiro256**'s state, 256 bits, never all zero.
struct dj_random_xoshiro256
{
    uint64_t s[4];
};

// 3.2    d_random_xoshiro256_start
//------------------------------------------------------------------------------

// d_random_xoshiro256_start
//   starts _generator from _seed: its four words are splitmix64's first
// four outputs from that seed, as the generator's authors advise. Four
// outputs of a bijection of four different counters are never all zero.
D_RANDOM_FN void
d_random_xoshiro256_start(
    struct dj_random_xoshiro256* _generator,
    uint64_t                     _seed
)
{
    uint64_t state = _seed;
    unsigned i     = 0u;

    for (i = 0u; i < 4u; ++i)
    {
        _generator->s[i] = d_random_splitmix64(&state);
    }

    return;
}

// 3.3    d_random_xoshiro256_next
//------------------------------------------------------------------------------

// d_random_xoshiro256_next
//   the next 64 bits.
D_RANDOM_FN uint64_t
d_random_xoshiro256_next(
    struct dj_random_xoshiro256* _generator
)
{
    const uint64_t scrambled = _generator->s[1] * 5u;
    const uint64_t result    = ((scrambled << 7) | (scrambled >> 57)) * 9u;
    const uint64_t shifted   = _generator->s[1] << 17;

    _generator->s[2] ^= _generator->s[0];
    _generator->s[3] ^= _generator->s[1];
    _generator->s[1] ^= _generator->s[2];
    _generator->s[0] ^= _generator->s[3];
    _generator->s[2] ^= shifted;
    _generator->s[3]  = (_generator->s[3] << 45) | (_generator->s[3] >> 19);

    return result;
}


//==============================================================================
// 4.  PCG64 DXSM
//==============================================================================


// 4.1    dj_random_pcg64
//------------------------------------------------------------------------------
// 4.1.1
// dj_random_pcg64
//   struct: PCG64's state and its increment, 128 bits each, as two words.
// The increment is odd, and picks the sequence.
struct dj_random_pcg64
{
    uint64_t state_hi;
    uint64_t state_lo;
    uint64_t increment_hi;
    uint64_t increment_lo;
};

// 4.2    Two words as 128 bits
//------------------------------------------------------------------------------

// D_INTERNAL_RANDOM_PCG64_MULTIPLIER
//   constant: DXSM's multiplier, 64 bits: of the state's step, and of the
// output's mixing.
#define D_INTERNAL_RANDOM_PCG64_MULTIPLIER UINT64_C(0xda942042e4dd58b5)

// d_internal_random_mul_high
//   the high 64 bits of _a * _b, by 32-bit halves: no partial sum passes
// 64 bits.
D_RANDOM_FN uint64_t
d_internal_random_mul_high(
    uint64_t _a,
    uint64_t _b
)
{
    const uint64_t mask = UINT64_C(0xffffffff);
    const uint64_t a_lo = _a & mask;
    const uint64_t a_hi = _a >> 32;
    const uint64_t b_lo = _b & mask;
    const uint64_t b_hi = _b >> 32;
    const uint64_t p0   = a_lo * b_lo;
    const uint64_t p1   = a_lo * b_hi;
    const uint64_t p2   = a_hi * b_lo;
    const uint64_t p3   = a_hi * b_hi;
    const uint64_t mid  = (p0 >> 32) + (p1 & mask) + (p2 & mask);

    return p3 + (p1 >> 32) + (p2 >> 32) + (mid >> 32);
}

// d_internal_random_pcg64_step
//   the state's step: state * multiplier + increment, modulo 2^128.
D_RANDOM_FN void
d_internal_random_pcg64_step(
    struct dj_random_pcg64* _generator
)
{
    const uint64_t m       = D_INTERNAL_RANDOM_PCG64_MULTIPLIER;
    const uint64_t prod_lo = _generator->state_lo * m;
    const uint64_t prod_hi = d_internal_random_mul_high(_generator->state_lo,
                                                        m) +
                             (_generator->state_hi * m);
    const uint64_t sum_lo  = prod_lo + _generator->increment_lo;
    const uint64_t carry   = (sum_lo < prod_lo) ? 1u : 0u;

    _generator->state_lo = sum_lo;
    _generator->state_hi = prod_hi + _generator->increment_hi + carry;

    return;
}

// 4.3    d_random_pcg64_start
//------------------------------------------------------------------------------

// d_random_pcg64_start
//   starts _generator from _seed. splitmix64's first four outputs from that
// seed are a starting state (high word, then low) and a sequence (high,
// then low); then PCG's own procedure: the increment is the sequence
// doubled, plus one; the state is 0, stepped, raised by the starting state,
// and stepped again.
D_RANDOM_FN void
d_random_pcg64_start(
    struct dj_random_pcg64* _generator,
    uint64_t                _seed
)
{
    uint64_t state    = _seed;
    uint64_t start_hi = 0u;
    uint64_t start_lo = 0u;
    uint64_t seq_hi   = 0u;
    uint64_t seq_lo   = 0u;
    uint64_t sum_lo   = 0u;

    start_hi = d_random_splitmix64(&state);
    start_lo = d_random_splitmix64(&state);
    seq_hi   = d_random_splitmix64(&state);
    seq_lo   = d_random_splitmix64(&state);

    _generator->increment_hi = (seq_hi << 1) | (seq_lo >> 63);
    _generator->increment_lo = (seq_lo << 1) | 1u;
    _generator->state_hi     = 0u;
    _generator->state_lo     = 0u;

    d_internal_random_pcg64_step(_generator);

    sum_lo                = _generator->state_lo + start_lo;
    _generator->state_hi += start_hi + ((sum_lo < start_lo) ? 1u : 0u);
    _generator->state_lo  = sum_lo;

    d_internal_random_pcg64_step(_generator);

    return;
}

// 4.4    d_random_pcg64_next
//------------------------------------------------------------------------------

// d_random_pcg64_next
//   the next 64 bits: DXSM's mixing of the state as it stands, and then the
// state's step.
D_RANDOM_FN uint64_t
d_random_pcg64_next(
    struct dj_random_pcg64* _generator
)
{
    const uint64_t lo = _generator->state_lo | 1u;

    uint64_t hi = _generator->state_hi;

    hi ^= hi >> 32;
    hi *= D_INTERNAL_RANDOM_PCG64_MULTIPLIER;
    hi ^= hi >> 48;
    hi *= lo;

    d_internal_random_pcg64_step(_generator);

    return hi;
}


//==============================================================================
// 5.  THE STREAM
//==============================================================================


// 5.1    dj_random_kind
//------------------------------------------------------------------------------
// 5.1.1
// dj_random_kind
//   enum: which generator a stream draws from. The values are written to
// documents, and never change.
enum dj_random_kind
{
    D_RANDOM_XOSHIRO256 = 0,  // xoshiro256**
    D_RANDOM_PCG64      = 1   // PCG64 DXSM
};

// 5.2    dj_random
//------------------------------------------------------------------------------
// 5.2.1
// dj_random
//   struct: one stream, in caller storage: its kind and both generators'
// states, of which the kind's is the one in use. Both are kept, not a
// union of them, so that a stream is an ordinary value in a constant
// expression.
struct dj_random
{
    int32_t                     kind;     // a dj_random_kind
    struct dj_random_xoshiro256 xoshiro;  // in use when kind is XOSHIRO256
    struct dj_random_pcg64      pcg;      // in use when kind is PCG64
};

// 5.3    d_random_start
//------------------------------------------------------------------------------

// d_random_start
//   starts _stream as a generator of _kind from _seed. The generator not in
// use is zeroed. False, and a stream of xoshiro256**, where _kind is not a
// dj_random_kind.
D_RANDOM_FN bool
d_random_start(
    struct dj_random* _stream,
    int32_t           _kind,
    uint64_t          _seed
)
{
    unsigned i = 0u;

    for (i = 0u; i < 4u; ++i)
    {
        _stream->xoshiro.s[i] = 0u;
    }

    _stream->pcg.state_hi     = 0u;
    _stream->pcg.state_lo     = 0u;
    _stream->pcg.increment_hi = 0u;
    _stream->pcg.increment_lo = 0u;

    if (_kind == (int32_t)D_RANDOM_PCG64)
    {
        _stream->kind = (int32_t)D_RANDOM_PCG64;
        d_random_pcg64_start(&_stream->pcg, _seed);

        return true;
    }

    _stream->kind = (int32_t)D_RANDOM_XOSHIRO256;
    d_random_xoshiro256_start(&_stream->xoshiro, _seed);

    return (_kind == (int32_t)D_RANDOM_XOSHIRO256);
}

// 5.4    d_random_next
//------------------------------------------------------------------------------

// d_random_next
//   the next 64 bits of _stream.
D_RANDOM_FN uint64_t
d_random_next(
    struct dj_random* _stream
)
{
    if (_stream->kind == (int32_t)D_RANDOM_PCG64)
    {
        return d_random_pcg64_next(&_stream->pcg);
    }

    return d_random_xoshiro256_next(&_stream->xoshiro);
}


//==============================================================================
// 6.  DRAWS
//==============================================================================


// 6.1    d_random_below
//------------------------------------------------------------------------------

// d_random_below
//   an integer in [0, _bound), each as likely as any other; 0 where _bound
// is 0. By rejection: the 2^64 mod _bound lowest outputs are drawn again,
// which leaves a whole number of each remainder. The count of draws it
// takes depends on the stream alone, so it is the same everywhere.
D_RANDOM_FN uint64_t
d_random_below(
    struct dj_random* _stream,
    uint64_t          _bound
)
{
    uint64_t threshold = 0u;
    uint64_t drawn     = 0u;

    if (_bound == 0u)
    {
        return 0u;
    }

    // 2^64 mod _bound, without 2^64: (2^64 - _bound) mod _bound
    threshold = (UINT64_C(0) - _bound) % _bound;

    for (;;)
    {
        drawn = d_random_next(_stream);

        if (drawn >= threshold)
        {
            break;
        }
    }

    return drawn % _bound;
}

// 6.2    d_random_between
//------------------------------------------------------------------------------

// d_random_between
//   an integer in [_low, _high], both ends included, each as likely as any
// other; _low where _high is below it.
D_RANDOM_FN int64_t
d_random_between(
    struct dj_random* _stream,
    int64_t           _low,
    int64_t           _high
)
{
    uint64_t span = 0u;

    if (_high < _low)
    {
        return _low;
    }

    // how many values, modulo 2^64: 0 is all of them
    span = ((uint64_t)_high - (uint64_t)_low) + 1u;

    if (span == 0u)
    {
        return (int64_t)d_random_next(_stream);
    }

    return (int64_t)((uint64_t)_low + d_random_below(_stream, span));
}

// 6.3    d_random_real
//------------------------------------------------------------------------------

// d_random_real
//   a real in [0, 1): the top 53 bits of the next output, times 2^-53.
// Both steps are exact, so every value is k / 2^53 and each as likely.
D_RANDOM_FN double
d_random_real(
    struct dj_random* _stream
)
{
    return (double)(d_random_next(_stream) >> 11) *
           (1.0 / 9007199254740992.0);
}

// 6.4    d_random_range
//------------------------------------------------------------------------------

// d_random_range
//   a real in [_low, _high): _low + (_high - _low) * a real in [0, 1).
D_RANDOM_FN double
d_random_range(
    struct dj_random* _stream,
    double            _low,
    double            _high
)
{
    const double unit = d_random_real(_stream);

    return _low + ((_high - _low) * unit);
}

// 6.5    d_random_chance
//------------------------------------------------------------------------------

// d_random_chance
//   true with probability _chance: never at 0 or below, always at 1 or
// above. One output is drawn whatever _chance is.
D_RANDOM_FN bool
d_random_chance(
    struct dj_random* _stream,
    double            _chance
)
{
    return (d_random_real(_stream) < _chance);
}

// 6.6    d_random_shuffle_u32
//------------------------------------------------------------------------------

// d_random_shuffle_u32
//   puts _items, _count of them, in an order each as likely as any other:
// Fisher and Yates's shuffle, from the last place down, each place taking
// one of the items not yet placed.
D_RANDOM_FN void
d_random_shuffle_u32(
    struct dj_random* _stream,
    uint32_t*         _items,
    size_t            _count
)
{
    size_t   place = 0u;
    size_t   from  = 0u;
    uint32_t held  = 0u;

    for (place = _count; place > 1u; --place)
    {
        from = (size_t)d_random_below(_stream, (uint64_t)place);
        held = _items[place - 1u];

        _items[place - 1u] = _items[from];
        _items[from]       = held;
    }

    return;
}


//------------------------------------------------------------------------------
// 6.7    d_random_weighted_u32
//------------------------------------------------------------------------------

// d_random_weighted_u32
//   one of _count places, each as likely as its weight is of the weights'
// sum: a place of weight 0 is never chosen. The weights are whole numbers
// and their sum is kept in 64 bits, so the choice is exact and is the same
// on every platform. It gives _count, and draws nothing, when there is
// nothing to choose: no place, or no weight.
D_RANDOM_FN size_t
d_random_weighted_u32(
    struct dj_random* _stream,
    const uint32_t*   _weights,
    size_t            _count
)
{
    uint64_t total = 0u;
    uint64_t drawn = 0u;
    size_t   place = 0u;

    for (place = 0u; place < _count; ++place)
    {
        total += (uint64_t)_weights[place];
    }

    if (total == 0u)
    {
        return _count;
    }

    drawn = d_random_below(_stream, total);

    for (place = 0u; place < _count; ++place)
    {
        if (drawn < (uint64_t)_weights[place])
        {
            break;
        }

        drawn -= (uint64_t)_weights[place];
    }

    return place;
}


#endif  // GENTERP_C_KIT_RANDOM_H
