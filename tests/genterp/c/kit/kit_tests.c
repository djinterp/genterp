/*******************************************************************************
* genterp [tests]                                                    kit_tests.c
*
*   The kit's suite: the hash against every vector of its specification, and
* the streams against values taken from their reference implementations
* (randomgen's Xoshiro256 and NumPy's PCG64DXSM, each started from the state
* this kit's seeding gives, and equal draw for draw over a thousand draws on
* five seeds). It needs nothing of genterp but the kit, and is built as C
* and as C++. It prints `passed: N   failed: 0` last.
*
*     out/kit_tests
*
*
* path:      /tests/genterp/c/kit/kit_tests.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.11.16
*******************************************************************************/

// std
#include <math.h>    // nan
#include <stdio.h>   // printf
#include <string.h>  // strlen
// genterp
#include "../../../../inc/genterp/c/kit/hash.h"    // d_hash_*
#include "../../../../inc/genterp/c/kit/random.h"  // d_random_*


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


//==============================================================================
// 1.  THE HASH
//==============================================================================

// is
//   whether _state holds both values.
static bool
is(const struct dj_hash* _state,
   uint32_t              _h32,
   uint64_t              _h64)
{
    return ( (d_hash_value32(_state) == _h32) &&
             (d_hash_value64(_state) == _h64) );
}

// text_hash
//   _text, fed as text to a fresh state.
static struct dj_hash
text_hash(const char* _text)
{
    struct dj_hash state;

    d_hash_start(&state);
    d_hash_text(&state, _text, strlen(_text));

    return state;
}

// test_hash_vectors
//   every row of the specification's table, in its order.
static void
test_hash_vectors(void)
{
    struct dj_hash h;

    // nothing; the bytes `a`; the bytes `foobar`: FNV's published values
    d_hash_start(&h);
    CHECK(is(&h, 0x811c9dc5u, UINT64_C(0xcbf29ce484222325)));
    d_hash_bytes(&h, "a", 1u);
    CHECK(is(&h, 0xe40c292cu, UINT64_C(0xaf63dc4c8601ec8c)));
    d_hash_start(&h);
    d_hash_bytes(&h, "foobar", 6u);
    CHECK(is(&h, 0xbf9cf968u, UINT64_C(0x85944171f73967e8)));

    // integers, low byte first
    d_hash_start(&h);
    d_hash_u32(&h, 1u);
    CHECK(is(&h, 0xfb69b604u, UINT64_C(0xad2aca7747985764)));
    d_hash_start(&h);
    d_hash_u64(&h, 1u);
    CHECK(is(&h, 0x3e801244u, UINT64_C(0x89cd31291d2aefa4)));
    d_hash_start(&h);
    d_hash_u32(&h, 0x12345678u);
    CHECK(is(&h, 0xa3649785u, UINT64_C(0xcccfd053e47c3365)));

    // reals, as their bits
    d_hash_start(&h);
    d_hash_f64(&h, 1.0);
    CHECK(is(&h, 0x8c6a9878u, UINT64_C(0xaab1693229ba1db8)));
    d_hash_start(&h);
    d_hash_f64(&h, 0.0);
    CHECK(is(&h, 0x9be17165u, UINT64_C(0xa8c7f832281a39c5)));
    d_hash_start(&h);
    d_hash_f64(&h, -0.0);
    CHECK(is(&h, 0x1be23ae5u, UINT64_C(0xa8c7783228196045)));
    d_hash_start(&h);
    d_hash_f64(&h, 0.1);
    CHECK(is(&h, 0x03144ce4u, UINT64_C(0x4fa09cc0eec310c4)));

    // text: its length, then its bytes
    h = text_hash("maze");
    CHECK(is(&h, 0x1c2d972eu, UINT64_C(0x527e5fa906af7d0e)));

    // a record of three fields
    d_hash_start(&h);
    d_hash_u32(&h, 40u);
    d_hash_u32(&h, 25u);
    d_hash_f64(&h, 0.2);
    CHECK(is(&h, 0xc7057b89u, UINT64_C(0xa87dbb8ad4143169)));

    // chains
    {
        const struct dj_hash keep = text_hash("keep");
        const struct dj_hash maze = text_hash("maze");

        CHECK(d_hash_chain64(d_hash_value64(&keep), d_hash_value64(&maze)) ==
              UINT64_C(0xbec12aed8f55ee5f));
        CHECK(d_hash_chain32(0x3edd878bu, d_hash_value32(&maze)) ==
              0xb46f4006u);
    }

    return;
}

// test_hash_rules
//   what the specification says beside its table.
static void
test_hash_rules(void)
{
    struct dj_hash a;
    struct dj_hash b;

    // a signed integer is its two's-complement bits
    d_hash_start(&a);
    d_hash_start(&b);
    d_hash_i32(&a, -1);
    d_hash_u32(&b, 0xffffffffu);
    CHECK(d_hash_value64(&a) == d_hash_value64(&b));
    d_hash_i8(&a, -128);
    d_hash_u8(&b, 0x80u);
    d_hash_i16(&a, -2);
    d_hash_u16(&b, 0xfffeu);
    d_hash_i64(&a, -3);
    d_hash_u64(&b, UINT64_C(0xfffffffffffffffd));
    CHECK(is(&a, d_hash_value32(&b), d_hash_value64(&b)));

    // 16 bits are two bytes, low first; a truth value is one byte
    d_hash_start(&a);
    d_hash_start(&b);
    d_hash_u16(&a, 0x1234u);
    d_hash_u8(&b, 0x34u);
    d_hash_u8(&b, 0x12u);
    d_hash_bool(&a, true);
    d_hash_bool(&a, false);
    d_hash_u8(&b, 1u);
    d_hash_u8(&b, 0u);
    CHECK(is(&a, d_hash_value32(&b), d_hash_value64(&b)));

    // a float is its 32 bits: 1.0f is 0x3f800000
    d_hash_start(&a);
    d_hash_start(&b);
    d_hash_f32(&a, 1.0f);
    d_hash_u32(&b, 0x3f800000u);
    CHECK(is(&a, d_hash_value32(&b), d_hash_value64(&b)));

    // text carries its length: "ab" then "c" is not "a" then "bc"
    d_hash_start(&a);
    d_hash_start(&b);
    d_hash_text(&a, "ab", 2u);
    d_hash_text(&a, "c", 1u);
    d_hash_text(&b, "a", 1u);
    d_hash_text(&b, "bc", 2u);
    CHECK(d_hash_value64(&a) != d_hash_value64(&b));

    // text is its length as 64 bits and then its bytes
    d_hash_start(&a);
    d_hash_start(&b);
    d_hash_text(&a, "maze", 4u);
    d_hash_u64(&b, 4u);
    d_hash_bytes(&b, "maze", 4u);
    CHECK(is(&a, d_hash_value32(&b), d_hash_value64(&b)));

    // a NaN is refused, of either width, and nothing else is
    d_hash_start(&a);
    d_hash_f64(&a, 1.0);
    d_hash_f64(&a, -0.0);
    d_hash_f32(&a, 3.5f);
    CHECK(!d_hash_refused(&a));
    d_hash_f64(&a, nan(""));
    CHECK(d_hash_refused(&a));
    d_hash_f64(&a, 2.0);
    CHECK(d_hash_refused(&a));
    d_hash_start(&a);
    CHECK(!d_hash_refused(&a));
    d_hash_f32(&a, (float)nan(""));
    CHECK(d_hash_refused(&a));

    return;
}


//==============================================================================
// 2.  THE GENERATORS
//==============================================================================

// first four outputs of one seed
struct four
{
    uint64_t seed;
    uint64_t out[4];
};

// test_seeds
//   splitmix64 from 0 is its published stream, and a seed at an index is
// that stream's output there.
static void
test_seeds(void)
{
    uint64_t state = 0u;
    uint64_t root  = UINT64_C(0x5eed);
    uint64_t i     = 0u;

    CHECK(d_random_splitmix64(&state) == UINT64_C(0xe220a8397b1dcdaf));
    CHECK(d_random_splitmix64(&state) == UINT64_C(0x6e789e6aa1b965f4));
    CHECK(d_random_splitmix64(&state) == UINT64_C(0x06c45d188009454f));
    CHECK(d_random_splitmix64(&state) == UINT64_C(0xf88bb8a8724c81ec));

    CHECK(d_random_seed_at(UINT64_C(0x5eed), 0u) ==
          UINT64_C(0x09f1fd9d03f0a9b4));
    CHECK(d_random_seed_at(UINT64_C(0x5eed), 1u) ==
          UINT64_C(0x553274161bbf8475));
    CHECK(d_random_seed_at(UINT64_C(0x5eed), 2u) ==
          UINT64_C(0x5d5bca4696b343b3));
    CHECK(d_random_seed_at(UINT64_C(0x5eed), 3u) ==
          UINT64_C(0x70d29b6c7d22528d));

    // drawn one after another, or asked for by index: the same seeds
    for (i = 0u; i < 100u; ++i)
    {
        CHECK(d_random_splitmix64(&root) ==
              d_random_seed_at(UINT64_C(0x5eed), i));
    }

    return;
}

// test_generators
//   each generator's first four outputs on four seeds, as its reference
// implementation gives them.
static void
test_generators(void)
{
    static const struct four XOSHIRO[] =
    {
        { UINT64_C(0),
          { UINT64_C(0x99ec5f36cb75f2b4), UINT64_C(0xbf6e1f784956452a),
            UINT64_C(0x1a5f849d4933e6e0), UINT64_C(0x6aa594f1262d2d2c) } },
        { UINT64_C(1),
          { UINT64_C(0xb3f2af6d0fc710c5), UINT64_C(0x853b559647364cea),
            UINT64_C(0x92f89756082a4514), UINT64_C(0x642e1c7bc266a3a7) } },
        { UINT64_C(0x5eed),
          { UINT64_C(0xef33f17055244b74), UINT64_C(0xe1f591112fb5051b),
            UINT64_C(0xd8ab05640214863a), UINT64_C(0xf985e1f2fb897b03) } },
        { UINT64_C(0xffffffffffffffff),
          { UINT64_C(0x8f5520d52a7ead08), UINT64_C(0xc476a018caa1802d),
            UINT64_C(0x81de31c0d260469e), UINT64_C(0xbf658d7e065f3c2f) } }
    };
    static const struct four PCG[] =
    {
        { UINT64_C(0),
          { UINT64_C(0xa0b6259b0b187d87), UINT64_C(0xa63db0caf23586e4),
            UINT64_C(0x96152efdfd76696a), UINT64_C(0xa2dd7e4eebd8a22d) } },
        { UINT64_C(1),
          { UINT64_C(0x9c0cdf2cbee849ea), UINT64_C(0x89fdfcf8c26edbd0),
            UINT64_C(0x3fe5e6d3c39ae385), UINT64_C(0xbe2e07885ad7485f) } },
        { UINT64_C(0x5eed),
          { UINT64_C(0xc17dc0bdadf8ad34), UINT64_C(0x9dd8f4eda85bbfd4),
            UINT64_C(0x530db3b6000884e3), UINT64_C(0x5202a805babfd000) } },
        { UINT64_C(0xffffffffffffffff),
          { UINT64_C(0xe523367b88ad6ec4), UINT64_C(0x61c25b2ed3bd50c2),
            UINT64_C(0xcd36702ec4c5f6aa), UINT64_C(0x4c192167477fbb8b) } }
    };
    struct dj_random_xoshiro256 x;
    struct dj_random_pcg64      p;
    struct dj_random            stream;
    unsigned                    s = 0u;
    unsigned                    i = 0u;

    for (s = 0u; s < 4u; ++s)
    {
        d_random_xoshiro256_start(&x, XOSHIRO[s].seed);
        d_random_pcg64_start(&p, PCG[s].seed);

        for (i = 0u; i < 4u; ++i)
        {
            CHECK(d_random_xoshiro256_next(&x) == XOSHIRO[s].out[i]);
            CHECK(d_random_pcg64_next(&p) == PCG[s].out[i]);
        }

        // PCG64's increment is odd, whatever the seed
        CHECK((p.increment_lo & 1u) == 1u);

        // and the stream of each kind is its generator
        CHECK(d_random_start(&stream, D_RANDOM_XOSHIRO256, XOSHIRO[s].seed));
        CHECK(d_random_next(&stream) == XOSHIRO[s].out[0]);
        CHECK(d_random_next(&stream) == XOSHIRO[s].out[1]);
        CHECK(d_random_start(&stream, D_RANDOM_PCG64, PCG[s].seed));
        CHECK(d_random_next(&stream) == PCG[s].out[0]);
        CHECK(d_random_next(&stream) == PCG[s].out[1]);
    }

    // a kind that is none is refused, and the stream is still a stream
    CHECK(!d_random_start(&stream, 7, 0u));
    CHECK(stream.kind == (int32_t)D_RANDOM_XOSHIRO256);
    CHECK(d_random_next(&stream) == XOSHIRO[0].out[0]);

    // the high half of a 64 by 64 product, at its edges
    CHECK(d_internal_random_mul_high(UINT64_C(0xffffffffffffffff),
                                     UINT64_C(0xffffffffffffffff)) ==
          UINT64_C(0xfffffffffffffffe));
    CHECK(d_internal_random_mul_high(UINT64_C(0x100000000),
                                     UINT64_C(0x100000000)) == 1u);
    CHECK(d_internal_random_mul_high(UINT64_C(0xffffffff),
                                     UINT64_C(0xffffffff)) == 0u);
    CHECK(d_internal_random_mul_high(UINT64_C(0x8000000000000000), 2u) == 1u);

    return;
}


//==============================================================================
// 3.  THE DRAWS
//==============================================================================

// test_draws_of
//   one kind's draws from the seed 0x5eed, as an independent model of the
// kit gives them, and the bounds every draw keeps.
static void
test_draws_of(int32_t         _kind,
              const uint64_t* _below6,
              uint64_t        _wide,
              const double*   _real,
              const int64_t*  _between,
              const uint32_t* _shuffled,
              const size_t*   _weighted,
              const size_t*   _wide_weighted)
{
    static const uint32_t WEIGHTS[4] = { 1u, 0u, 3u, 6u };
    static const uint32_t WIDE[3]    = { 0xffffffffu, 0xffffffffu, 2u };
    static const uint32_t NONE[3]    = { 0u, 0u, 0u };
    struct dj_random stream;
    uint32_t         items[10];
    uint32_t         seen[10];
    uint64_t         counts[6];
    unsigned         i = 0u;

    // an integer below a bound
    CHECK(d_random_start(&stream, _kind, UINT64_C(0x5eed)));

    for (i = 0u; i < 12u; ++i)
    {
        CHECK(d_random_below(&stream, 6u) == _below6[i]);
    }

    CHECK(d_random_below(&stream, UINT64_C(0x8000000000000001)) == _wide);
    CHECK(d_random_below(&stream, 0u) == 0u);
    CHECK(d_random_below(&stream, 1u) == 0u);

    // a real in [0, 1)
    CHECK(d_random_start(&stream, _kind, UINT64_C(0x5eed)));

    for (i = 0u; i < 3u; ++i)
    {
        CHECK(d_random_real(&stream) == _real[i]);
    }

    // an integer between two ends
    CHECK(d_random_start(&stream, _kind, UINT64_C(0x5eed)));

    for (i = 0u; i < 10u; ++i)
    {
        CHECK(d_random_between(&stream, -3, 3) == _between[i]);
    }

    CHECK(d_random_between(&stream, 5, 5) == 5);
    CHECK(d_random_between(&stream, 5, 4) == 5);

    // a shuffle: the pinned order, and every item once
    CHECK(d_random_start(&stream, _kind, 7u));

    for (i = 0u; i < 10u; ++i)
    {
        items[i] = i;
        seen[i]  = 0u;
    }

    d_random_shuffle_u32(&stream, items, 10u);

    for (i = 0u; i < 10u; ++i)
    {
        CHECK(items[i] == _shuffled[i]);
        ++seen[items[i]];
    }

    for (i = 0u; i < 10u; ++i)
    {
        CHECK(seen[i] == 1u);
    }

    // nothing and one thing are left as they are
    d_random_shuffle_u32(&stream, items, 0u);
    d_random_shuffle_u32(&stream, items, 1u);
    CHECK(items[0] == _shuffled[0]);

    // a choice by weight: the pinned choices; a sum past 32 bits; and
    // nothing drawn where there is nothing to choose
    CHECK(d_random_start(&stream, _kind, UINT64_C(0x5eed)));

    for (i = 0u; i < 16u; ++i)
    {
        CHECK(d_random_weighted_u32(&stream, WEIGHTS, 4u) == _weighted[i]);
    }

    CHECK(d_random_start(&stream, _kind, UINT64_C(0x5eed)));

    for (i = 0u; i < 8u; ++i)
    {
        CHECK(d_random_weighted_u32(&stream, WIDE, 3u) == _wide_weighted[i]);
    }

    {
        struct dj_random before;

        CHECK(d_random_start(&stream, _kind, 3u));
        before = stream;
        CHECK(d_random_weighted_u32(&stream, NONE, 3u) == 3u);
        CHECK(d_random_weighted_u32(&stream, WEIGHTS, 0u) == 0u);
        CHECK(d_random_next(&stream) == d_random_next(&before));
    }

    // ten thousand choices: no place of weight 0, and each place near its
    // share of the weights' sum
    {
        uint64_t chosen[4] = { 0u, 0u, 0u, 0u };
        unsigned n         = 0u;

        CHECK(d_random_start(&stream, _kind, 2u));

        for (n = 0u; n < 10000u; ++n)
        {
            ++chosen[d_random_weighted_u32(&stream, WEIGHTS, 4u)];
        }

        CHECK(chosen[1] == 0u);
        CHECK( (chosen[0] > 850u)  && (chosen[0] < 1150u) );
        CHECK( (chosen[2] > 2800u) && (chosen[2] < 3200u) );
        CHECK( (chosen[3] > 5800u) && (chosen[3] < 6200u) );
    }

    // sixty thousand draws below 6: each face near ten thousand, every real
    // in [0, 1), every range and chance within its ends
    CHECK(d_random_start(&stream, _kind, 1u));

    for (i = 0u; i < 6u; ++i)
    {
        counts[i] = 0u;
    }

    {
        bool     in_bounds = true;
        unsigned n         = 0u;

        for (n = 0u; n < 60000u; ++n)
        {
            const uint64_t face  = d_random_below(&stream, 6u);
            const double   unit  = d_random_real(&stream);
            const double   range = d_random_range(&stream, -2.5, 4.0);
            const int64_t  among = d_random_between(&stream, -3, 3);

            if ( (face >= 6u)     ||
                 (unit < 0.0)     ||
                 (unit >= 1.0)    ||
                 (range < -2.5)   ||
                 (range >= 4.0)   ||
                 (among < -3)     ||
                 (among > 3) )
            {
                in_bounds = false;
            }
            else
            {
                ++counts[face];
            }
        }

        CHECK(in_bounds);

        for (i = 0u; i < 6u; ++i)
        {
            CHECK( (counts[i] > 9600u) &&
                   (counts[i] < 10400u) );
        }
    }

    CHECK(!d_random_chance(&stream, 0.0));
    CHECK(d_random_chance(&stream, 1.0));

    return;
}

// test_draws
//   both kinds.
static void
test_draws(void)
{
    static const uint64_t X_BELOW[12] = { 4u, 1u, 4u, 1u, 4u, 4u,
                                          2u, 2u, 0u, 4u, 2u, 0u };
    static const double   X_REAL[3]   = { 0.9343863391160464,
                                          0.8826532999953152,
                                          0.8463595742378676 };
    static const int64_t  X_AMONG[10] = { 1, 3, -1, 1, 3, -2, -3, -3, -1, 3 };
    static const uint32_t X_ORDER[10] = { 8u, 3u, 9u, 0u, 7u,
                                          2u, 1u, 6u, 5u, 4u };
    static const uint64_t P_BELOW[12] = { 4u, 4u, 5u, 2u, 4u, 3u,
                                          0u, 2u, 2u, 1u, 1u, 1u };
    static const double   P_REAL[3]   = { 0.755825086887827,
                                          0.6165917473048087,
                                          0.32442782586443464 };
    static const int64_t  P_AMONG[10] = { 3, -2, 1, -3, 1, 2, 1, -3, 3, 2 };
    static const uint32_t P_ORDER[10] = { 9u, 5u, 6u, 0u, 4u,
                                          2u, 8u, 7u, 1u, 3u };
    static const size_t   X_CHOSEN[16] = { 0u, 3u, 3u, 2u, 3u, 3u, 3u, 0u,
                                           3u, 0u, 2u, 0u, 3u, 2u, 3u, 3u };
    static const size_t   X_WIDE[8]    = { 0u, 1u, 0u, 0u, 1u, 0u, 1u, 1u };
    static const size_t   P_CHOSEN[16] = { 0u, 3u, 3u, 2u, 3u, 2u, 2u, 3u,
                                           0u, 3u, 2u, 3u, 2u, 2u, 3u, 2u };
    static const size_t   P_WIDE[8]    = { 1u, 1u, 0u, 1u, 0u, 0u, 1u, 0u };

    test_draws_of((int32_t)D_RANDOM_XOSHIRO256, X_BELOW,
                  UINT64_C(0x0a75ea2a2c001b0b), X_REAL, X_AMONG, X_ORDER,
                  X_CHOSEN, X_WIDE);
    test_draws_of((int32_t)D_RANDOM_PCG64, P_BELOW,
                  UINT64_C(0x199d3e4a34fca19b), P_REAL, P_AMONG, P_ORDER,
                  P_CHOSEN, P_WIDE);

    return;
}


int
main(void)
{
    test_hash_vectors();
    test_hash_rules();
    test_seeds();
    test_generators();
    test_draws();

    printf("passed: %d   failed: %d\n", g_passed, g_failed);

    return (g_failed == 0) ? 0 : 1;
}
