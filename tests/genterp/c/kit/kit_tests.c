/*******************************************************************************
* genterp [tests]                                                    kit_tests.c
*
*   The kit's suite: the hash against every vector of its specification, and
* the streams against values taken from their reference implementations
* (randomgen's Xoshiro256 and NumPy's PCG64DXSM, each started from the state
* this kit's seeding gives, and equal draw for draw over a thousand draws on
* five seeds); then a record's field list and a table of rows, their hashes
* against a model written apart from the C; then reals written as text,
* against node's own String() and read back by djinterp's exact reader;
* then JSON read strictly, its nodes, and what they hold; then spreads,
* read, written and drawn. It
* needs nothing of genterp but the kit, and is built as C and as C++. It
* prints `passed: N   failed: 0` last.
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
#include "../../../../inc/genterp/c/kit/record.h"  // d_record_*, d_field_*
#include "../../../../inc/genterp/c/kit/row.h"     // d_row_*, d_rows_*
#include "../../../../inc/genterp/c/kit/table.h"   // d_tables_*, d_text_*
#include "../../../../inc/genterp/c/kit/real.h"    // d_real_*
#include "../../../../inc/genterp/c/kit/json.h"    // d_json_*
#include "../../../../inc/genterp/c/kit/spread.h"  // d_spread_*
// djinterp: the exact reader the writer is held to
#include <djinterp/c/modules/math/decimal.h>       // d_math_decimal_to_d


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


//==============================================================================
// 4.  RECORDS
//==============================================================================

// a record of every kind of field, with no padding
struct sample
{
    uint64_t id;
    double   weight;
    int32_t  rank;
    float    at[3];
    uint16_t tag;
    int8_t   tiny;
    bool     live;
    char     name[8];
    uint32_t scratch;  // no part of what the record says
};

D_RECORD_SIZE_IS(struct sample, 48u);

static const struct dj_field SAMPLE_FIELDS[] =
{
    D_FIELD(struct sample, id, D_FIELD_U64),
    D_FIELD(struct sample, weight, D_FIELD_F64),
    D_FIELD(struct sample, rank, D_FIELD_I32),
    D_FIELD_ARRAY(struct sample, at, D_FIELD_F32, 3),
    D_FIELD(struct sample, tag, D_FIELD_U16),
    D_FIELD(struct sample, tiny, D_FIELD_I8),
    D_FIELD(struct sample, live, D_FIELD_BOOL),
    D_FIELD_TEXT(struct sample, name),
    D_FIELD_UNHASHED_AT(struct sample, scratch, D_FIELD_U32)
};

static const struct dj_record SAMPLE = D_RECORD("sample", struct sample,
                                                SAMPLE_FIELDS);

// two structs a compiler pads: inside, and at the end
struct padded
{
    uint8_t  a;
    uint32_t b;
};

struct tailed
{
    uint64_t a;
    uint8_t  b;
};

// a row of three floats, which has no struct
static const struct dj_field POINT_FIELDS[] =
{
    D_FIELD_AT("xyz", D_FIELD_F32, 0u, 3u)
};

static const struct dj_record POINT = D_RECORD_OF("point",
                                                  3u * sizeof(float),
                                                  POINT_FIELDS);

// sample_make
//   the record the model hashed.
static struct sample
sample_make(void)
{
    struct sample s;

    memset(&s, 0, sizeof(s));
    s.id      = UINT64_C(0x0123456789abcdef);
    s.weight  = 0.1;
    s.rank    = -7;
    s.at[0]   = 1.0f;
    s.at[1]   = -0.0f;
    s.at[2]   = 2.5f;
    s.tag     = 0xbeefu;
    s.tiny    = -2;
    s.live    = true;
    s.scratch = 12345u;
    memcpy(s.name, "maze", 4u);

    return s;
}

// test_record_check
//   a list is held to its struct: a good one passes, and each fault is
// named, with the field at fault.
static void
test_record_check(void)
{
    static const struct dj_field PADDED[] =
    {
        D_FIELD(struct padded, a, D_FIELD_U8),
        D_FIELD(struct padded, b, D_FIELD_U32)
    };
    static const struct dj_field TAILED[] =
    {
        D_FIELD(struct tailed, a, D_FIELD_U64),
        D_FIELD(struct tailed, b, D_FIELD_U8)
    };
    static const struct dj_field OVERLAP[] =
    {
        D_FIELD_AT("a", D_FIELD_U32, 0u, 1u),
        D_FIELD_AT("b", D_FIELD_U32, 2u, 1u)
    };
    static const struct dj_field TWICE[] =
    {
        D_FIELD_AT("a", D_FIELD_U32, 0u, 1u),
        D_FIELD_AT("a", D_FIELD_U32, 4u, 1u)
    };
    static const struct dj_field NO_KIND[] =
    {
        D_FIELD_AT("a", 99u, 0u, 1u)
    };
    static const struct dj_field NO_COUNT[] =
    {
        D_FIELD_AT("a", D_FIELD_U32, 0u, 0u)
    };
    static const struct dj_field NO_NAME[] =
    {
        D_FIELD_AT("", D_FIELD_U32, 0u, 1u)
    };
    static const struct dj_record R_PADDED  = D_RECORD("padded",
                                                       struct padded, PADDED);
    static const struct dj_record R_TAILED  = D_RECORD("tailed",
                                                       struct tailed, TAILED);
    static const struct dj_record R_OVERLAP = D_RECORD_OF("overlap", 6u,
                                                          OVERLAP);
    static const struct dj_record R_TWICE   = D_RECORD_OF("twice", 8u, TWICE);
    static const struct dj_record R_NO_KIND = D_RECORD_OF("kind", 4u,
                                                          NO_KIND);
    static const struct dj_record R_NO_COUNT = D_RECORD_OF("count", 4u,
                                                           NO_COUNT);
    static const struct dj_record R_NO_NAME = D_RECORD_OF("name", 4u,
                                                          NO_NAME);
    static const struct dj_record R_SHORT   = D_RECORD_OF("short", 8u,
                                                          POINT_FIELDS);
    static const struct dj_record R_EMPTY   = { "empty", NULL, 0u, 4u };
    uint32_t                      field     = 77u;

    CHECK(d_record_check(&SAMPLE, &field) == D_RECORD_OK);
    CHECK(field == 77u);
    CHECK(d_record_check(&SAMPLE, NULL) == D_RECORD_OK);
    CHECK(d_record_check(&POINT, NULL) == D_RECORD_OK);
    CHECK(SAMPLE.field_count == 9u);
    CHECK(SAMPLE.size == 48u);

    // padding inside is a gap before the field after it; padding at the end
    // is a tail
    CHECK(d_record_check(&R_PADDED, &field) == D_RECORD_GAP);
    CHECK(field == 1u);
    CHECK(d_record_check(&R_TAILED, &field) == D_RECORD_TAIL);
    CHECK(field == 2u);
    CHECK(d_record_check(&R_SHORT, &field) == D_RECORD_TAIL);

    CHECK(d_record_check(&R_OVERLAP, &field) == D_RECORD_OVERLAP);
    CHECK(field == 1u);
    CHECK(d_record_check(&R_TWICE, &field) == D_RECORD_NAME);
    CHECK(field == 1u);
    CHECK(d_record_check(&R_NO_KIND, &field) == D_RECORD_KIND);
    CHECK(field == 0u);
    CHECK(d_record_check(&R_NO_COUNT, NULL) == D_RECORD_KIND);
    CHECK(d_record_check(&R_NO_NAME, NULL) == D_RECORD_NAME);
    CHECK(d_record_check(&R_EMPTY, NULL) == D_RECORD_EMPTY);

    // a field by its name
    CHECK(d_record_find(&SAMPLE, "id") == 0u);
    CHECK(d_record_find(&SAMPLE, "name") == 7u);
    CHECK(d_record_find(&SAMPLE, "nam") == 9u);
    CHECK(d_record_find(&SAMPLE, "names") == 9u);

    // a kind's size is the same everywhere
    CHECK(d_field_size(D_FIELD_BOOL) == 1u);
    CHECK(d_field_size(D_FIELD_I16) == 2u);
    CHECK(d_field_size(D_FIELD_F32) == 4u);
    CHECK(d_field_size(D_FIELD_F64) == 8u);
    CHECK(d_field_size(99u) == 0u);
    CHECK(d_field_bytes(&SAMPLE_FIELDS[3]) == 12u);
    CHECK(d_field_bytes(&SAMPLE_FIELDS[7]) == 8u);

    return;
}

// test_record_hash
//   the hash by the list is the model's, is what the fields give fed by
// hand, and is the bytes' own where the bytes lie low byte first.
static void
test_record_hash(void)
{
    struct sample  two[2];
    struct sample  s = sample_make();
    struct dj_hash h;
    struct dj_hash by_hand;

    d_hash_start(&h);
    d_record_hash(&h, &SAMPLE, &s);
    CHECK(is(&h, 0xf8e5a4bcu, UINT64_C(0x15b091544865025c)));
    CHECK(!d_hash_refused(&h));

    d_hash_start(&by_hand);
    d_hash_u64(&by_hand, s.id);
    d_hash_f64(&by_hand, s.weight);
    d_hash_i32(&by_hand, s.rank);
    d_hash_f32(&by_hand, s.at[0]);
    d_hash_f32(&by_hand, s.at[1]);
    d_hash_f32(&by_hand, s.at[2]);
    d_hash_u16(&by_hand, s.tag);
    d_hash_i8(&by_hand, s.tiny);
    d_hash_bool(&by_hand, s.live);
    d_hash_text(&by_hand, s.name, 4u);
    CHECK(is(&h, d_hash_value32(&by_hand), d_hash_value64(&by_hand)));

    // rows one after another; and a table, which says its count first
    two[0] = s;
    two[1] = s;
    d_hash_start(&h);
    d_record_hash_rows(&h, &SAMPLE, two, 2u);
    CHECK(is(&h, 0xabfe9fb1u, UINT64_C(0x53fbd73469ae58d1)));
    d_hash_start(&h);
    d_record_hash_table(&h, &SAMPLE, two, 2u);
    CHECK(is(&h, 0x637be8dbu, UINT64_C(0x97bd4c121d9fb47b)));

    // no rows feed nothing; an empty table feeds its count
    d_hash_start(&h);
    d_record_hash_rows(&h, &SAMPLE, two, 0u);
    CHECK(is(&h, 0x811c9dc5u, UINT64_C(0xcbf29ce484222325)));
    d_record_hash_table(&h, &SAMPLE, two, 0u);
    d_hash_start(&by_hand);
    d_hash_u64(&by_hand, 0u);
    CHECK(is(&h, d_hash_value32(&by_hand), d_hash_value64(&by_hand)));

    // an unhashed field is no part of the hash, or of equality
    two[1].scratch = 99999u;
    CHECK(d_record_equal(&SAMPLE, &two[0], &two[1]));
    d_hash_start(&h);
    d_record_hash(&h, &SAMPLE, &two[1]);
    CHECK(d_hash_value64(&h) == UINT64_C(0x15b091544865025c));

    // text ends at its first 0: what lies after it is not said
    two[1].name[6] = 'x';
    CHECK(d_record_equal(&SAMPLE, &two[0], &two[1]));
    d_hash_start(&h);
    d_record_hash(&h, &SAMPLE, &two[1]);
    CHECK(d_hash_value64(&h) == UINT64_C(0x15b091544865025c));

    // any nonzero byte is true
    memset(&two[1].live, 2, 1u);
    CHECK(d_record_equal(&SAMPLE, &two[0], &two[1]));
    d_hash_start(&h);
    d_record_hash(&h, &SAMPLE, &two[1]);
    CHECK(d_hash_value64(&h) == UINT64_C(0x15b091544865025c));

    // every hashed field is: -0.0 is not +0.0, and one changed letter is
    // another record
    two[1]       = s;
    two[1].at[1] = 0.0f;
    CHECK(!d_record_equal(&SAMPLE, &two[0], &two[1]));
    d_hash_start(&h);
    d_record_hash(&h, &SAMPLE, &two[1]);
    CHECK(d_hash_value64(&h) != UINT64_C(0x15b091544865025c));
    two[1]         = s;
    two[1].name[3] = 'y';
    CHECK(!d_record_equal(&SAMPLE, &two[0], &two[1]));
    two[1]         = s;
    two[1].name[4] = 's';
    CHECK(!d_record_equal(&SAMPLE, &two[0], &two[1]));
    two[1]      = s;
    two[1].rank = 7;
    CHECK(!d_record_equal(&SAMPLE, &two[0], &two[1]));

    // a record of 4-byte fields with no padding hashes as its bytes lie,
    // where they lie low byte first
    {
        const float    points[2][3] = { { 1.0f, -2.0f, 0.5f },
                                        { 3.25f, 0.0f, -0.0f } };
        const uint32_t probe        = 1u;
        unsigned char  low          = 0u;

        memcpy(&low, &probe, 1u);
        d_hash_start(&h);
        d_record_hash_rows(&h, &POINT, points, 2u);
        d_hash_start(&by_hand);

        if (low == 1u)
        {
            d_hash_bytes(&by_hand, points, sizeof(points));
        }
        else
        {
            d_record_hash_rows(&by_hand, &POINT, points, 2u);
        }

        CHECK(is(&h, d_hash_value32(&by_hand), d_hash_value64(&by_hand)));
    }

    return;
}

// test_record_refusal
//   a NaN is refused, and found: the record and the field.
static void
test_record_refusal(void)
{
    struct sample  rows[3];
    struct dj_hash h;
    size_t         row   = 99u;
    uint32_t       field = 99u;

    rows[0] = sample_make();
    rows[1] = sample_make();
    rows[2] = sample_make();

    CHECK(!d_record_refusal(&SAMPLE, rows, 3u, &row, &field));
    CHECK(row == 99u);

    rows[2].at[1] = (float)nan("");
    d_hash_start(&h);
    d_record_hash_rows(&h, &SAMPLE, rows, 3u);
    CHECK(d_hash_refused(&h));
    CHECK(d_record_refusal(&SAMPLE, rows, 3u, &row, &field));
    CHECK(row == 2u);
    CHECK(field == 3u);

    rows[1].weight = nan("");
    CHECK(d_record_refusal(&SAMPLE, rows, 3u, &row, &field));
    CHECK(row == 1u);
    CHECK(field == 1u);
    CHECK(d_record_refusal(&SAMPLE, rows, 3u, NULL, NULL));
    CHECK(!d_record_refusal(&SAMPLE, rows, 1u, NULL, NULL));

    return;
}

// test_record_access
//   a host reads and writes a record by its list alone.
static void
test_record_access(void)
{
    struct sample s      = sample_make();
    int64_t       whole  = 0;
    uint64_t      bits   = 0u;
    double        real   = 0.0;
    size_t        length = 0u;
    const char*   text   = NULL;

    // reading
    CHECK(d_field_read_uint(&SAMPLE_FIELDS[0], &s, 0u, &bits));
    CHECK(bits == UINT64_C(0x0123456789abcdef));
    CHECK(d_field_read_int(&SAMPLE_FIELDS[2], &s, 0u, &whole));
    CHECK(whole == -7);
    CHECK(d_field_read_int(&SAMPLE_FIELDS[4], &s, 0u, &whole));
    CHECK(whole == 0xbeef);
    CHECK(d_field_read_int(&SAMPLE_FIELDS[5], &s, 0u, &whole));
    CHECK(whole == -2);
    CHECK(d_field_read_int(&SAMPLE_FIELDS[6], &s, 0u, &whole));
    CHECK(whole == 1);
    CHECK(d_field_read_real(&SAMPLE_FIELDS[1], &s, 0u, &real));
    CHECK(real == 0.1);
    CHECK(d_field_read_real(&SAMPLE_FIELDS[3], &s, 2u, &real));
    CHECK(real == 2.5);
    text = d_field_text(&SAMPLE_FIELDS[7], &s, &length);
    CHECK( (text != NULL) &&
           (length == 4u) &&
           (memcmp(text, "maze", 4u) == 0) );

    // the wrong kind, or an element past the count, is refused
    CHECK(!d_field_read_real(&SAMPLE_FIELDS[2], &s, 0u, &real));
    CHECK(!d_field_read_int(&SAMPLE_FIELDS[1], &s, 0u, &whole));
    CHECK(!d_field_read_uint(&SAMPLE_FIELDS[2], &s, 0u, &bits));
    CHECK(!d_field_read_real(&SAMPLE_FIELDS[3], &s, 3u, &real));
    CHECK(d_field_text(&SAMPLE_FIELDS[0], &s, &length) == NULL);

    // an unsigned 64 past what 64 bits signed can say is not read as one
    s.id = UINT64_C(0xffffffffffffffff);
    CHECK(!d_field_read_int(&SAMPLE_FIELDS[0], &s, 0u, &whole));
    CHECK(d_field_read_uint(&SAMPLE_FIELDS[0], &s, 0u, &bits));
    CHECK(bits == UINT64_C(0xffffffffffffffff));

    // writing: what fits is written, and what does not is refused and
    // changes nothing
    CHECK(d_field_write_int(&SAMPLE_FIELDS[2], &s, 0u, 2147483647));
    CHECK(s.rank == 2147483647);
    CHECK(!d_field_write_int(&SAMPLE_FIELDS[2], &s, 0u,
                             INT64_C(2147483648)));
    CHECK(s.rank == 2147483647);
    CHECK(d_field_write_int(&SAMPLE_FIELDS[5], &s, 0u, -128));
    CHECK(s.tiny == -128);
    CHECK(!d_field_write_int(&SAMPLE_FIELDS[5], &s, 0u, 128));
    CHECK(d_field_write_int(&SAMPLE_FIELDS[4], &s, 0u, 65535));
    CHECK(s.tag == 65535u);
    CHECK(!d_field_write_int(&SAMPLE_FIELDS[4], &s, 0u, 65536));
    CHECK(!d_field_write_int(&SAMPLE_FIELDS[4], &s, 0u, -1));
    CHECK(d_field_write_uint(&SAMPLE_FIELDS[6], &s, 0u, 0u));
    CHECK(!s.live);
    CHECK(!d_field_write_uint(&SAMPLE_FIELDS[6], &s, 0u, 2u));
    CHECK(d_field_write_real(&SAMPLE_FIELDS[1], &s, 0u, -0.25));
    CHECK(s.weight == -0.25);
    CHECK(d_field_write_real(&SAMPLE_FIELDS[3], &s, 1u, 0.1));
    CHECK(s.at[1] == 0.1f);
    CHECK(!d_field_write_real(&SAMPLE_FIELDS[3], &s, 1u, 1.0e39));
    CHECK(!d_field_write_real(&SAMPLE_FIELDS[1], &s, 0u, nan("")));
    CHECK(!d_field_write_real(&SAMPLE_FIELDS[2], &s, 0u, 1.0));
    CHECK(s.at[1] == 0.1f);

    // text: what is written zeroes the rest; what leaves no room for a
    // terminator, or holds a 0, is refused
    CHECK(d_field_write_text(&SAMPLE_FIELDS[7], &s, "castles", 7u));
    CHECK(memcmp(s.name, "castles", 8u) == 0);
    CHECK(d_field_write_text(&SAMPLE_FIELDS[7], &s, "ab", 2u));
    CHECK(memcmp(s.name, "ab\0\0\0\0\0\0", 8u) == 0);
    CHECK(!d_field_write_text(&SAMPLE_FIELDS[7], &s, "castles!", 8u));
    CHECK(!d_field_write_text(&SAMPLE_FIELDS[7], &s, "a\0b", 3u));
    CHECK(memcmp(s.name, "ab\0\0\0\0\0\0", 8u) == 0);
    CHECK(d_field_write_text(&SAMPLE_FIELDS[7], &s, "", 0u));
    CHECK(s.name[0] == '\0');
    CHECK(!d_field_write_text(&SAMPLE_FIELDS[0], &s, "a", 1u));

    return;
}


//==============================================================================
// 5.  ROWS
//==============================================================================

// the parameters of something, in a plain struct
struct knobs
{
    double   sigma;
    float    lift;
    int32_t  size;
    int32_t  kind;
    uint32_t stages;
    uint8_t  wrap;
    bool     braid;
    char     ladder[14];
    uint64_t seed;
};

D_RECORD_SIZE_IS(struct knobs, 48u);

static const char* const KIND_NAMES[]  = { "grid", "radial", "spiral" };
static const char* const STAGE_NAMES[] = { "layout", "terrain", "water",
                                           "decor" };

static const struct dj_row KNOBS[] =
{
    D_ROW_REAL(struct knobs, sigma, D_FIELD_F64, 6.0, 0.5, 64.0, 0.1, NULL,
               "Fields", "how far a place's weights reach"),
    D_ROW_REAL(struct knobs, lift, D_FIELD_F32, 0.25, -5.0, 20.0, 0.05, "m",
               "Height", "how far a place stands above its ground"),
    D_ROW_INT(struct knobs, size, D_FIELD_I32, 40, 1, 512, NULL, "Shape",
              "cells across"),
    D_ROW_CHOICE(struct knobs, kind, D_FIELD_I32, KIND_NAMES, 1, "Shape",
                 "how places are laid out"),
    D_ROW_FLAGS(struct knobs, stages, D_FIELD_U32, STAGE_NAMES, 0xb, "Shape",
                "the stages that run"),
    D_ROW_BOOL(struct knobs, wrap, D_FIELD_U8, 1, "Shape",
               "whether the edges meet"),
    D_ROW_BOOL(struct knobs, braid, D_FIELD_BOOL, 0, "Shape",
               "whether dead ends are joined"),
    D_ROW_TEXT(struct knobs, ladder, "tundra swamp", "Biome",
               "the biomes, lowest first"),
    D_ROW_INT(struct knobs, seed, D_FIELD_U64, 99, 0, INT64_C(4294967295),
              NULL, "Shape", "what every draw comes from")
};

#define KNOB_COUNT ((uint32_t)(sizeof(KNOBS) / sizeof(KNOBS[0])))

// knob
//   the row named _name.
static const struct dj_row*
knob(const char* _name)
{
    return &KNOBS[d_rows_find(KNOBS, KNOB_COUNT, _name)];
}

// test_rows_table
//   a table is held to its struct, and each fault is named.
static void
test_rows_table(void)
{
    struct dj_row bad[2];
    uint32_t      row = 77u;

    CHECK(d_rows_check_table(KNOBS, KNOB_COUNT, sizeof(struct knobs), &row)
          == D_ROW_OK);
    CHECK(row == 77u);
    CHECK(d_rows_find(KNOBS, KNOB_COUNT, "sigma") == 0u);
    CHECK(d_rows_find(KNOBS, KNOB_COUNT, "seed") == 8u);
    CHECK(d_rows_find(KNOBS, KNOB_COUNT, "see") == KNOB_COUNT);

    // a struct too small for its rows
    CHECK(d_rows_check_table(KNOBS, KNOB_COUNT, 40u, &row)
          == D_ROW_TABLE_FIELD);
    CHECK(row == 8u);

    // a name twice; two rows on one byte
    bad[0] = KNOBS[2];
    bad[1] = KNOBS[2];
    CHECK(d_rows_check_table(bad, 2u, sizeof(struct knobs), &row)
          == D_ROW_TABLE_NAME);
    CHECK(row == 1u);
    bad[1].field.name = "other";
    CHECK(d_rows_check_table(bad, 2u, sizeof(struct knobs), &row)
          == D_ROW_TABLE_FIELD);

    // a kind its field cannot hold
    bad[0]            = KNOBS[0];
    bad[0].field.kind = (uint32_t)D_FIELD_I32;
    CHECK(d_rows_check_table(bad, 1u, sizeof(struct knobs), NULL)
          == D_ROW_TABLE_KIND);
    bad[0]            = KNOBS[2];
    bad[0].field.kind = (uint32_t)D_FIELD_F32;
    CHECK(d_rows_check_table(bad, 1u, sizeof(struct knobs), NULL)
          == D_ROW_TABLE_KIND);
    bad[0]            = KNOBS[4];
    bad[0].field.kind = (uint32_t)D_FIELD_I32;
    CHECK(d_rows_check_table(bad, 1u, sizeof(struct knobs), NULL)
          == D_ROW_TABLE_KIND);
    bad[0]      = KNOBS[7];
    bad[0].kind = (int32_t)D_ROW_KIND_INT;
    CHECK(d_rows_check_table(bad, 1u, sizeof(struct knobs), NULL)
          == D_ROW_TABLE_KIND);
    bad[0]      = KNOBS[0];
    bad[0].kind = 42;
    CHECK(d_rows_check_table(bad, 1u, sizeof(struct knobs), NULL)
          == D_ROW_TABLE_KIND);

    // a range that is empty, or that its field cannot hold; a NaN in one
    bad[0]             = KNOBS[2];
    bad[0].int_minimum = 600;
    CHECK(d_rows_check_table(bad, 1u, sizeof(struct knobs), NULL)
          == D_ROW_TABLE_RANGE);
    bad[0]             = KNOBS[2];
    bad[0].int_maximum = INT64_C(4294967296);
    CHECK(d_rows_check_table(bad, 1u, sizeof(struct knobs), NULL)
          == D_ROW_TABLE_RANGE);
    bad[0]              = KNOBS[0];
    bad[0].real_minimum = nan("");
    CHECK(d_rows_check_table(bad, 1u, sizeof(struct knobs), NULL)
          == D_ROW_TABLE_RANGE);

    // a default outside its own range
    bad[0]             = KNOBS[2];
    bad[0].int_default = 0;
    CHECK(d_rows_check_table(bad, 1u, sizeof(struct knobs), NULL)
          == D_ROW_TABLE_DEFAULT);
    bad[0]              = KNOBS[0];
    bad[0].real_default = 64.5;
    CHECK(d_rows_check_table(bad, 1u, sizeof(struct knobs), NULL)
          == D_ROW_TABLE_DEFAULT);
    bad[0]             = KNOBS[3];
    bad[0].int_default = 3;
    CHECK(d_rows_check_table(bad, 1u, sizeof(struct knobs), NULL)
          == D_ROW_TABLE_DEFAULT);
    bad[0]             = KNOBS[4];
    bad[0].int_default = 0x10;
    CHECK(d_rows_check_table(bad, 1u, sizeof(struct knobs), NULL)
          == D_ROW_TABLE_DEFAULT);
    bad[0]              = KNOBS[7];
    bad[0].text_default = "tundra swamp mesa";
    CHECK(d_rows_check_table(bad, 1u, sizeof(struct knobs), NULL)
          == D_ROW_TABLE_DEFAULT);
    bad[0]             = KNOBS[5];
    bad[0].int_default = 2;
    CHECK(d_rows_check_table(bad, 1u, sizeof(struct knobs), NULL)
          == D_ROW_TABLE_DEFAULT);

    // choices that are none
    bad[0]              = KNOBS[3];
    bad[0].choice_count = 0u;
    CHECK(d_rows_check_table(bad, 1u, sizeof(struct knobs), NULL)
          == D_ROW_TABLE_CHOICES);
    bad[0]              = KNOBS[4];
    bad[0].choice_count = 33u;
    bad[0].choices      = NULL;
    CHECK(d_rows_check_table(bad, 1u, sizeof(struct knobs), NULL)
          == D_ROW_TABLE_CHOICES);

    // no name
    bad[0]            = KNOBS[0];
    bad[0].field.name = "";
    CHECK(d_rows_check_table(bad, 1u, sizeof(struct knobs), NULL)
          == D_ROW_TABLE_NAME);

    return;
}

// test_rows_values
//   defaults, setting, refusing, reading.
static void
test_rows_values(void)
{
    struct knobs k;
    struct knobs before;
    size_t       length = 0u;
    uint32_t     row    = 77u;

    memset(&k, 0xa5, sizeof(k));
    CHECK(d_rows_defaults(KNOBS, KNOB_COUNT, &k) == D_ROW_OK);
    CHECK(k.sigma == 6.0);
    CHECK(k.lift == 0.25f);
    CHECK(k.size == 40);
    CHECK(k.kind == 1);
    CHECK(k.stages == 0xbu);
    CHECK(k.wrap == 1u);
    CHECK(!k.braid);
    CHECK(memcmp(k.ladder, "tundra swamp\0", 14u) == 0);
    CHECK(k.seed == 99u);
    CHECK(d_rows_check(KNOBS, KNOB_COUNT, &k, &row) == D_ROW_OK);
    CHECK(row == 77u);

    for (row = 0u; row < KNOB_COUNT; ++row)
    {
        CHECK(d_row_is_default(&KNOBS[row], &k));
    }

    // setting within the range
    CHECK(d_row_set_real(knob("sigma"), &k, 4.0) == D_ROW_OK);
    CHECK(d_row_real(knob("sigma"), &k) == 4.0);
    CHECK(!d_row_is_default(knob("sigma"), &k));
    CHECK(d_row_set_real(knob("sigma"), &k, 0.5) == D_ROW_OK);
    CHECK(d_row_set_real(knob("sigma"), &k, 64.0) == D_ROW_OK);
    CHECK(d_row_set_real(knob("lift"), &k, 0.1) == D_ROW_OK);
    CHECK(d_row_real(knob("lift"), &k) == (double)0.1f);
    CHECK(d_row_set_int(knob("size"), &k, 512) == D_ROW_OK);
    CHECK(d_row_int(knob("size"), &k) == 512);
    CHECK(d_row_set_int(knob("seed"), &k, INT64_C(4294967295)) == D_ROW_OK);
    CHECK(k.seed == UINT64_C(4294967295));
    CHECK(d_row_set_choice(knob("kind"), &k, 2u) == D_ROW_OK);
    CHECK(d_row_int(knob("kind"), &k) == 2);
    CHECK(d_row_set_choice_named(knob("kind"), &k, "grid") == D_ROW_OK);
    CHECK(k.kind == 0);
    CHECK(d_row_set_flags(knob("stages"), &k, 0xfu) == D_ROW_OK);
    CHECK(d_row_bits(knob("stages"), &k) == 0xfu);
    CHECK(d_row_set_bool(knob("braid"), &k, true) == D_ROW_OK);
    CHECK(k.braid);
    CHECK(d_row_int(knob("braid"), &k) == 1);
    CHECK(d_row_set_bool(knob("wrap"), &k, false) == D_ROW_OK);
    CHECK(k.wrap == 0u);
    CHECK(d_row_set_text(knob("ladder"), &k, "mesa", 4u) == D_ROW_OK);
    CHECK(memcmp(d_row_text(knob("ladder"), &k, &length), "mesa", 5u) == 0);
    CHECK(length == 4u);
    CHECK(!d_row_is_default(knob("ladder"), &k));

    // refusing, and changing nothing
    before = k;
    CHECK(d_row_set_real(knob("sigma"), &k, 0.25) == D_ROW_RANGE);
    CHECK(d_row_set_real(knob("sigma"), &k, 64.5) == D_ROW_RANGE);
    CHECK(d_row_set_real(knob("sigma"), &k, nan("")) == D_ROW_NAN);
    CHECK(d_row_set_int(knob("size"), &k, 0) == D_ROW_RANGE);
    CHECK(d_row_set_int(knob("size"), &k, 513) == D_ROW_RANGE);
    CHECK(d_row_set_int(knob("seed"), &k, -1) == D_ROW_RANGE);
    CHECK(d_row_set_choice(knob("kind"), &k, 3u) == D_ROW_CHOICE);
    CHECK(d_row_set_choice_named(knob("kind"), &k, "maze") == D_ROW_CHOICE);
    CHECK(d_row_set_flags(knob("stages"), &k, 0x10u) == D_ROW_CHOICE);
    CHECK(d_row_set_text(knob("ladder"), &k, "tundra swamp x", 14u)
          == D_ROW_LONG);
    CHECK(d_row_set_int(knob("sigma"), &k, 4) == D_ROW_KIND);
    CHECK(d_row_set_real(knob("size"), &k, 4.0) == D_ROW_KIND);
    CHECK(d_row_set_bool(knob("size"), &k, true) == D_ROW_KIND);
    CHECK(d_row_set_choice(knob("size"), &k, 1u) == D_ROW_KIND);
    CHECK(d_row_set_flags(knob("kind"), &k, 1u) == D_ROW_KIND);
    CHECK(d_row_set_text(knob("kind"), &k, "grid", 4u) == D_ROW_KIND);
    CHECK(memcmp(&before, &k, sizeof(k)) == 0);

    // a row of another kind reads as nothing
    CHECK(d_row_int(knob("sigma"), &k) == 0);
    CHECK(d_row_real(knob("size"), &k) == 0.0);
    CHECK(d_row_bits(knob("size"), &k) == 0u);
    CHECK(d_row_text(knob("size"), &k, NULL) == NULL);

    // a struct filled by other hands is held to the table
    CHECK(d_rows_check(KNOBS, KNOB_COUNT, &k, NULL) == D_ROW_OK);
    k.size = 9999;
    CHECK(d_rows_check(KNOBS, KNOB_COUNT, &k, &row) == D_ROW_RANGE);
    CHECK(row == 2u);
    k.size  = 40;
    k.sigma = nan("");
    CHECK(d_rows_check(KNOBS, KNOB_COUNT, &k, &row) == D_ROW_NAN);
    CHECK(row == 0u);
    k.sigma = 100.0;
    CHECK(d_rows_check(KNOBS, KNOB_COUNT, &k, &row) == D_ROW_RANGE);
    k.sigma = 6.0;
    k.kind  = -1;
    CHECK(d_rows_check(KNOBS, KNOB_COUNT, &k, &row) == D_ROW_CHOICE);
    CHECK(row == 3u);
    k.kind   = 0;
    k.stages = 0x80u;
    CHECK(d_rows_check(KNOBS, KNOB_COUNT, &k, &row) == D_ROW_CHOICE);
    CHECK(row == 4u);
    k.stages = 0u;
    memset(k.ladder, 'a', sizeof(k.ladder));
    CHECK(d_rows_check(KNOBS, KNOB_COUNT, &k, &row) == D_ROW_LONG);
    CHECK(row == 7u);
    k.ladder[13] = '\0';
    k.seed       = UINT64_C(4294967296);
    CHECK(d_rows_check(KNOBS, KNOB_COUNT, &k, &row) == D_ROW_RANGE);
    CHECK(row == 8u);

    return;
}

// test_rows_hash
//   the parameters' hash is the model's, and the order a table is written
// in is no part of it.
static void
test_rows_hash(void)
{
    struct dj_row  turned[9];
    struct knobs   k;
    struct dj_hash h;
    uint32_t       i = 0u;

    memset(&k, 0, sizeof(k));
    CHECK(d_rows_defaults(KNOBS, KNOB_COUNT, &k) == D_ROW_OK);
    d_hash_start(&h);
    d_rows_hash(&h, KNOBS, KNOB_COUNT, &k);
    CHECK(is(&h, 0x64fe4a19u, UINT64_C(0x3f4ffcdc65e7f299)));

    // the same rows, last first
    for (i = 0u; i < KNOB_COUNT; ++i)
    {
        turned[i] = KNOBS[KNOB_COUNT - 1u - i];
    }

    d_hash_start(&h);
    d_rows_hash(&h, turned, KNOB_COUNT, &k);
    CHECK(is(&h, 0x64fe4a19u, UINT64_C(0x3f4ffcdc65e7f299)));

    // two rows changed
    CHECK(d_row_set_real(knob("sigma"), &k, 4.0) == D_ROW_OK);
    CHECK(d_row_set_choice_named(knob("kind"), &k, "spiral") == D_ROW_OK);
    d_hash_start(&h);
    d_rows_hash(&h, KNOBS, KNOB_COUNT, &k);
    CHECK(is(&h, 0xe55fe88eu, UINT64_C(0xd3c91ec067fb330e)));

    // a row taken away, or renamed, is another hash
    d_hash_start(&h);
    d_rows_hash(&h, KNOBS, KNOB_COUNT - 1u, &k);
    CHECK(d_hash_value64(&h) != UINT64_C(0xd3c91ec067fb330e));
    turned[0].field.name = "seeds";
    d_hash_start(&h);
    d_rows_hash(&h, turned, KNOB_COUNT, &k);
    CHECK(d_hash_value64(&h) != UINT64_C(0xd3c91ec067fb330e));

    // a NaN among the parameters is refused
    k.sigma = nan("");
    d_hash_start(&h);
    d_rows_hash(&h, KNOBS, KNOB_COUNT, &k);
    CHECK(d_hash_refused(&h));

    // no rows hash as their count alone
    d_hash_start(&h);
    d_rows_hash(&h, KNOBS, 0u, &k);
    CHECK(is(&h, 0x9be17165u, UINT64_C(0xa8c7f832281a39c5)));

    return;
}


//==============================================================================
// 6.  TABLES AND TEXT
//==============================================================================

// utf8
//   whether _length bytes of _text are UTF-8, and, when they are not,
// whether the first byte at fault is _at.
static bool
utf8(const char* _text,
     size_t      _length,
     size_t      _at)
{
    size_t     at    = 99u;
    const bool sound = d_text_is_utf8(_text, _length, &at);

    return sound ? (_at == 99u) : (at == _at);
}

// test_text
//   what is UTF-8 and what is not, with the byte at fault.
static void
test_text(void)
{
    // every length of encoding, and the ends of each range
    CHECK(d_text_is_utf8("", 0u, NULL));
    CHECK(d_text_is_utf8(NULL, 0u, NULL));
    CHECK(utf8("plain", 5u, 99u));
    CHECK(utf8("\x7f", 1u, 99u));
    CHECK(utf8("\xc2\x80", 2u, 99u));
    CHECK(utf8("\xdf\xbf", 2u, 99u));
    CHECK(utf8("\xe0\xa0\x80", 3u, 99u));
    CHECK(utf8("\xed\x9f\xbf", 3u, 99u));
    CHECK(utf8("\xee\x80\x80", 3u, 99u));
    CHECK(utf8("\xef\xbf\xbf", 3u, 99u));
    CHECK(utf8("\xf0\x90\x80\x80", 4u, 99u));
    CHECK(utf8("\xf4\x8f\xbf\xbf", 4u, 99u));
    CHECK(utf8("a\xc3\xa9z", 4u, 99u));

    // a 0 is a character like another: text carries its length
    CHECK(utf8("a\0b", 3u, 99u));

    // a stray continuation; a lead with nothing after it; a lead cut short
    CHECK(!d_text_is_utf8("\x80", 1u, NULL));
    CHECK(utf8("ab\x80", 3u, 2u));
    CHECK(utf8("a\xc3", 2u, 1u));
    CHECK(utf8("\xe2\x82", 2u, 0u));
    CHECK(utf8("\xf0\x9f\x98", 3u, 0u));
    CHECK(utf8("\xc3\x28", 2u, 0u));

    // longer than it need be; a surrogate; past the last character; bytes
    // that begin nothing
    CHECK(utf8("\xc0\x80", 2u, 0u));
    CHECK(utf8("\xc1\xbf", 2u, 0u));
    CHECK(utf8("\xe0\x9f\xbf", 3u, 0u));
    CHECK(utf8("\xf0\x8f\xbf\xbf", 4u, 0u));
    CHECK(utf8("\xed\xa0\x80", 3u, 0u));
    CHECK(utf8("\xed\xbf\xbf", 3u, 0u));
    CHECK(utf8("\xf4\x90\x80\x80", 4u, 0u));
    CHECK(utf8("\xf8\x88\x80\x80\x80", 5u, 0u));
    CHECK(utf8("ok\xff", 3u, 2u));

    return;
}

// a tree's node: its parent, the next of its kind, and its name in a text
struct twig
{
    int32_t        parent;
    int32_t        peers[2];
    struct dj_span name;
};

D_RECORD_SIZE_IS(struct twig, 20u);

static const struct dj_field TWIG_FIELDS[] =
{
    D_FIELD_PARENT_IN(struct twig, parent, D_FIELD_I32, "twigs"),
    { "peers", (uint32_t)D_FIELD_I32, (uint32_t)offsetof(struct twig, peers),
      2u, (uint32_t)D_FIELD_LINK, "twigs" },
    D_FIELD_SPAN_IN(struct twig, name, "names")
};

static const struct dj_record TWIG = D_RECORD("twig", struct twig,
                                              TWIG_FIELDS);

// test_tables
//   a set is held to its schema, and its rows to the set.
static void
test_tables(void)
{
    static const struct dj_field NOWHERE[] =
    {
        { "to", (uint32_t)D_FIELD_I32, 0u, 1u, (uint32_t)D_FIELD_LINK,
          "leaves" }
    };
    static const struct dj_field REAL_LINK[] =
    {
        { "to", (uint32_t)D_FIELD_F32, 0u, 1u, (uint32_t)D_FIELD_LINK,
          "twigs" }
    };
    static const struct dj_field OUT_PARENT[] =
    {
        { "up", (uint32_t)D_FIELD_I32, 0u, 1u,
          (uint32_t)D_FIELD_LINK | (uint32_t)D_FIELD_ACYCLIC, "twigs" }
    };
    static const struct dj_field LOST_SPAN[] =
    {
        { "name", (uint32_t)D_FIELD_SPAN, 0u, 1u, 0u, "twigs" }
    };
    static const struct dj_record R_NOWHERE = D_RECORD_OF("a", 4u, NOWHERE);
    static const struct dj_record R_REAL    = D_RECORD_OF("b", 4u, REAL_LINK);
    static const struct dj_record R_OUT     = D_RECORD_OF("c", 4u,
                                                          OUT_PARENT);
    static const struct dj_record R_SPAN    = D_RECORD_OF("d", 8u, LOST_SPAN);
    struct twig            twigs[4];
    struct dj_table        tables[2];
    struct dj_text         texts[1];
    struct dj_tables       set;
    struct dj_tables_fault fault;
    struct dj_hash         h;
    struct dj_hash         by_hand;
    unsigned char          scratch[4];
    uint32_t               i = 0u;

    memset(twigs, 0, sizeof(twigs));
    memset(&fault, 0, sizeof(fault));

    // 0 is the root; 1 and 2 stand on it, 3 on 2; names "a", "é", "", "zz"
    twigs[0].parent = -1;
    twigs[3].parent = 2;

    for (i = 0u; i < 4u; ++i)
    {
        twigs[i].peers[0] = (int32_t)((i + 1u) % 4u);
        twigs[i].peers[1] = -1;
    }

    twigs[0].name.length = 1u;
    twigs[1].name.offset = 1u;
    twigs[1].name.length = 2u;
    twigs[2].name.offset = 3u;
    twigs[3].name.offset = 3u;
    twigs[3].name.length = 2u;

    tables[0].name   = "twigs";
    tables[0].record = &TWIG;
    tables[0].rows   = twigs;
    tables[0].count  = 4u;
    texts[0].name    = "names";
    texts[0].bytes   = "a\xc3\xa9zz";
    texts[0].length  = 5u;
    set.tables       = tables;
    set.table_count  = 1u;
    set.texts        = texts;
    set.text_count   = 1u;

    CHECK(d_record_check(&TWIG, NULL) == D_RECORD_OK);
    CHECK(d_tables_check_schema(&set, &fault) == D_TABLES_OK);
    CHECK(d_tables_scratch(&set) == 4u);
    CHECK(d_tables_check_rows(&set, scratch, &fault) == D_TABLES_OK);
    CHECK(d_tables_find_table(&set, "twigs") == 0u);
    CHECK(d_tables_find_table(&set, "names") == 1u);
    CHECK(d_tables_find_text(&set, "names") == 0u);
    CHECK(d_tables_find_text(&set, "twigs") == 1u);

    // a link past the table, and below -1; in an array of links
    twigs[1].peers[1] = 4;
    CHECK(d_tables_check_rows(&set, scratch, &fault) == D_TABLES_LINK);
    CHECK( (fault.table == 0u) &&
           (fault.row == 1u)   &&
           (fault.field == 1u) );
    twigs[1].peers[1] = -2;
    CHECK(d_tables_check_rows(&set, scratch, &fault) == D_TABLES_LINK);
    twigs[1].peers[1] = 3;
    CHECK(d_tables_check_rows(&set, scratch, &fault) == D_TABLES_OK);

    // a parent that comes back: to itself, and round a ring of three
    twigs[2].parent = 2;
    CHECK(d_tables_check_rows(&set, scratch, &fault) == D_TABLES_RING);
    CHECK( (fault.row == 2u) &&
           (fault.field == 0u) );
    twigs[2].parent = 0;
    twigs[0].parent = 3;
    CHECK(d_tables_check_rows(&set, scratch, &fault) == D_TABLES_RING);
    twigs[0].parent = -1;
    CHECK(d_tables_check_rows(&set, scratch, &fault) == D_TABLES_OK);

    // links that are not acyclic may go round: peers does
    CHECK(twigs[3].peers[0] == 0);

    // a span past its text; one that cuts a character at either end
    twigs[3].name.length = 3u;
    CHECK(d_tables_check_rows(&set, scratch, &fault) == D_TABLES_SPAN);
    CHECK( (fault.row == 3u) &&
           (fault.field == 2u) );
    twigs[3].name.length = 2u;
    twigs[1].name.length = 1u;
    CHECK(d_tables_check_rows(&set, scratch, &fault) == D_TABLES_SPAN);
    twigs[1].name.length = 2u;
    twigs[2].name.offset = 2u;
    CHECK(d_tables_check_rows(&set, scratch, &fault) == D_TABLES_SPAN);
    twigs[2].name.offset = 5u;
    CHECK(d_tables_check_rows(&set, scratch, &fault) == D_TABLES_OK);
    twigs[2].name.offset = UINT32_C(0xffffffff);
    twigs[2].name.length = 2u;
    CHECK(d_tables_check_rows(&set, scratch, &fault) == D_TABLES_SPAN);
    twigs[2].name.offset = 3u;
    twigs[2].name.length = 0u;

    // a text that is not UTF-8
    texts[0].bytes = "a\xc3zzz";
    CHECK(d_tables_check_rows(&set, scratch, &fault) == D_TABLES_UTF8);
    CHECK( (fault.text == 0u) &&
           (fault.row == 1u) );
    texts[0].bytes = "a\xc3\xa9zz";

    // the hash: the count of things, then each by name: its name, a byte
    // for its shape, and itself
    d_hash_start(&h);
    d_tables_hash(&h, &set);
    d_hash_start(&by_hand);
    d_hash_u64(&by_hand, 2u);
    d_hash_text(&by_hand, "names", 5u);
    d_hash_u8(&by_hand, 1u);
    d_hash_text(&by_hand, "a\xc3\xa9zz", 5u);
    d_hash_text(&by_hand, "twigs", 5u);
    d_hash_u8(&by_hand, 0u);
    d_hash_u64(&by_hand, 4u);

    for (i = 0u; i < 4u; ++i)
    {
        d_hash_i32(&by_hand, twigs[i].parent);
        d_hash_i32(&by_hand, twigs[i].peers[0]);
        d_hash_i32(&by_hand, twigs[i].peers[1]);
        d_hash_u32(&by_hand, twigs[i].name.offset);
        d_hash_u32(&by_hand, twigs[i].name.length);
    }

    CHECK(is(&h, d_hash_value32(&by_hand), d_hash_value64(&by_hand)));

    // a schema at fault: a name twice, across tables and texts; a link to
    // no table, or held in a real; a parent out of its own table; a span
    // of no text
    tables[1]       = tables[0];
    set.table_count = 2u;
    CHECK(d_tables_check_schema(&set, &fault) == D_TABLES_NAME);
    CHECK(fault.table == 1u);
    tables[1].name   = "names";
    tables[1].record = &POINT;
    CHECK(d_tables_check_schema(&set, &fault) == D_TABLES_NAME);
    CHECK(fault.text == 0u);
    tables[1].name   = "more";
    CHECK(d_tables_check_schema(&set, &fault) == D_TABLES_OK);
    tables[1].record = &R_NOWHERE;
    CHECK(d_tables_check_schema(&set, &fault) == D_TABLES_TARGET);
    CHECK( (fault.table == 1u) &&
           (fault.field == 0u) );
    tables[1].record = &R_REAL;
    CHECK(d_tables_check_schema(&set, &fault) == D_TABLES_TARGET);
    tables[1].record = &R_OUT;
    CHECK(d_tables_check_schema(&set, &fault) == D_TABLES_TARGET);
    tables[1].record = &R_SPAN;
    CHECK(d_tables_check_schema(&set, &fault) == D_TABLES_TARGET);
    tables[1].record = NULL;
    CHECK(d_tables_check_schema(&set, &fault) == D_TABLES_NAME);

    return;
}


//==============================================================================
// 7.  REALS AS TEXT
//==============================================================================

// real_of
//   the double of _bits.
static double
real_of(uint64_t _bits)
{
    double value = 0.0;

    memcpy(&value, &_bits, sizeof(value));

    return value;
}

// round_trips
//   whether _value written (with _flags) reads back, by djinterp's reader,
// to the same bits.
static bool
round_trips(double   _value,
            uint32_t _flags)
{
    char     text[D_REAL_TEXT];
    double   back   = 0.0;
    uint64_t before = 0u;
    uint64_t after  = 0u;
    size_t   length = d_real_write(_value, _flags, text, sizeof(text));

    if (length == 0u)
    {
        return false;
    }

    (void)d_math_decimal_to_d(&back, text, length);
    memcpy(&before, &_value, sizeof(before));
    memcpy(&after, &back, sizeof(after));

    return (before == after);
}

// test_reals
//   the writer against node's String() on the edges of the double, both
// signs; the form's two differences; C's form (D_REAL_G); and a round trip
// through djinterp's reader for a hundred thousand doubles of every
// exponent, in every form.
static void
test_reals(void)
{
    static const struct
    {
        uint64_t    bits;
        const char* text;
    } NODE[] =
    {
        { UINT64_C(0x0000000000000000), "0" },
        { UINT64_C(0x8000000000000000), "-0" },
        { UINT64_C(0x0000000000000001), "5e-324" },
        { UINT64_C(0x8000000000000001), "-5e-324" },
        { UINT64_C(0x0000000000000002), "1e-323" },
        { UINT64_C(0x8000000000000002), "-1e-323" },
        { UINT64_C(0x000fffffffffffff), "2.225073858507201e-308" },
        { UINT64_C(0x800fffffffffffff), "-2.225073858507201e-308" },
        { UINT64_C(0x0010000000000000), "2.2250738585072014e-308" },
        { UINT64_C(0x8010000000000000), "-2.2250738585072014e-308" },
        { UINT64_C(0x7fefffffffffffff), "1.7976931348623157e+308" },
        { UINT64_C(0xffefffffffffffff), "-1.7976931348623157e+308" },
        { UINT64_C(0x3fb999999999999a), "0.1" },
        { UINT64_C(0xbfb999999999999a), "-0.1" },
        { UINT64_C(0x3fc999999999999a), "0.2" },
        { UINT64_C(0xbfc999999999999a), "-0.2" },
        { UINT64_C(0x3fd3333333333333), "0.3" },
        { UINT64_C(0xbfd3333333333333), "-0.3" },
        { UINT64_C(0x3fd5555555555555), "0.3333333333333333" },
        { UINT64_C(0xbfd5555555555555), "-0.3333333333333333" },
        { UINT64_C(0x3fe5555555555555), "0.6666666666666666" },
        { UINT64_C(0xbfe5555555555555), "-0.6666666666666666" },
        { UINT64_C(0x3ff0000000000000), "1" },
        { UINT64_C(0xbff0000000000000), "-1" },
        { UINT64_C(0x4024000000000000), "10" },
        { UINT64_C(0xc024000000000000), "-10" },
        { UINT64_C(0x4059000000000000), "100" },
        { UINT64_C(0xc059000000000000), "-100" },
        { UINT64_C(0x444b1ae4d6e2ef50), "1e+21" },
        { UINT64_C(0xc44b1ae4d6e2ef50), "-1e+21" },
        { UINT64_C(0x4415af1d78b58c40), "100000000000000000000" },
        { UINT64_C(0xc415af1d78b58c40), "-100000000000000000000" },
        { UINT64_C(0x444b1ae4d6e2ef4f), "999999999999999900000" },
        { UINT64_C(0xc44b1ae4d6e2ef4f), "-999999999999999900000" },
        { UINT64_C(0x4480f0cf064dd592), "1e+22" },
        { UINT64_C(0xc480f0cf064dd592), "-1e+22" },
        { UINT64_C(0x3eb0c6f7a0b5ed8d), "0.000001" },
        { UINT64_C(0xbeb0c6f7a0b5ed8d), "-0.000001" },
        { UINT64_C(0x3e7ad7f29abcaf48), "1e-7" },
        { UINT64_C(0xbe7ad7f29abcaf48), "-1e-7" },
        { UINT64_C(0x3e8421f5f40d8376), "1.5e-7" },
        { UINT64_C(0xbe8421f5f40d8376), "-1.5e-7" },
        { UINT64_C(0x3eb4b6231abfd271), "0.0000012345" },
        { UINT64_C(0xbeb4b6231abfd271), "-0.0000012345" },
        { UINT64_C(0x441ac53a7e04bcda), "123456789012345680000" },
        { UINT64_C(0xc41ac53a7e04bcda), "-123456789012345680000" },
        { UINT64_C(0x4340000000000000), "9007199254740992" },
        { UINT64_C(0xc340000000000000), "-9007199254740992" },
        { UINT64_C(0x4011666666666666), "4.35" },
        { UINT64_C(0xc011666666666666), "-4.35" },
        { UINT64_C(0x3fb1eb851eb851ec), "0.07" },
        { UINT64_C(0xbfb1eb851eb851ec), "-0.07" },
        { UINT64_C(0x00005c0ab9347ed7), "5e-310" },
        { UINT64_C(0x80005c0ab9347ed7), "-5e-310" },
        { UINT64_C(0x4005bf0a8b145769), "2.718281828459045" },
        { UINT64_C(0xc005bf0a8b145769), "-2.718281828459045" },
        { UINT64_C(0x44b52d02c7e14af6), "1e+23" },
        { UINT64_C(0xc4b52d02c7e14af6), "-1e+23" },
        { UINT64_C(0x405edd2f1a9fbe77), "123.456" },
        { UINT64_C(0xc05edd2f1a9fbe77), "-123.456" },
        { UINT64_C(0x3ea0c6f7a0b5ed8d), "5e-7" },
        { UINT64_C(0xbea0c6f7a0b5ed8d), "-5e-7" },
        { UINT64_C(0x3ea0c6f7a0b5ed8c), "4.999999999999999e-7" },
        { UINT64_C(0xbea0c6f7a0b5ed8c), "-4.999999999999999e-7" },
    };
    char              text[D_REAL_TEXT];
    char              digits[D_REAL_DIGITS];
    int32_t           point = 0;
    size_t            i     = 0u;
    struct dj_random  stream;
    uint32_t          wrong = 0u;

    // what node's String() gives, save -0
    for (i = 0u; i < sizeof(NODE) / sizeof(NODE[0]); ++i)
    {
        const size_t length = d_real_write(real_of(NODE[i].bits), 0u, text,
                                           sizeof(text));

        CHECK( (length == strlen(NODE[i].text)) &&
               (strcmp(text, NODE[i].text) == 0) );

        if (strcmp(text, NODE[i].text) != 0)
        {
            printf("  %016llx: %s, not %s\n",
                   (unsigned long long)NODE[i].bits, text, NODE[i].text);
        }
    }

    // the digits and the point of a few, as they are found
    CHECK(d_real_shortest(0.1, digits, &point) == 1u);
    CHECK( (digits[0] == '1') && (point == 0) );
    CHECK(d_real_shortest(1.0 / 3.0, digits, &point) == 16u);
    CHECK( (memcmp(digits, "3333333333333333", 16u) == 0) && (point == 0) );
    CHECK(d_real_shortest(1.7976931348623157e308, digits, &point) == 17u);
    CHECK( (memcmp(digits, "17976931348623157", 17u) == 0) &&
           (point == 309) );
    CHECK(d_real_shortest(real_of(1u), digits, &point) == 1u);
    CHECK( (digits[0] == '5') && (point == -323) );
    CHECK(d_real_shortest(1200.0, digits, &point) == 2u);
    CHECK( (memcmp(digits, "12", 2u) == 0) && (point == 4) );

    // D_REAL_POINT: a whole number written plainly gains `.0`; nothing else
    // changes
    CHECK( (d_real_write(420.0, D_REAL_POINT, text, sizeof(text)) == 5u) &&
           (strcmp(text, "420.0") == 0) );
    CHECK( (d_real_write(-0.0, D_REAL_POINT, text, sizeof(text)) == 4u) &&
           (strcmp(text, "-0.0") == 0) );
    CHECK( (d_real_write(0.0, D_REAL_POINT, text, sizeof(text)) == 3u) &&
           (strcmp(text, "0.0") == 0) );
    CHECK( (d_real_write(1e21, D_REAL_POINT, text, sizeof(text)) == 5u) &&
           (strcmp(text, "1e+21") == 0) );
    CHECK( (d_real_write(1e20, D_REAL_POINT, text, sizeof(text)) == 23u) &&
           (strcmp(text, "100000000000000000000.0") == 0) );
    CHECK( (d_real_write(0.5, D_REAL_POINT, text, sizeof(text)) == 3u) &&
           (strcmp(text, "0.5") == 0) );

    // D_REAL_G with D_REAL_POINT: the form of djinterp's option_env and
    // uxoxo (their D32), every row of the reals table that came with it
    {
        static const struct
        {
            double      value;
            const char* text;
        } TABLE[] =
        {
            { 0.1,                     "0.1"                     },
            { 1.0 / 3.0,               "0.3333333333333333"      },
            { 420.0,                   "420.0"                   },
            { -0.0,                    "-0.0"                    },
            { 0.5,                     "0.5"                     },
            { 1e15,                    "1e+15"                   },
            { 1e16,                    "1e+16"                   },
            { 1e21,                    "1e+21"                   },
            { 1.5e-7,                  "1.5e-07"                 },
            { 123456789.125,           "123456789.125"           },
            { 2.5e-5,                  "2.5e-05"                 },
            { 5e-324,                  "5e-324"                  },
            { 1.7976931348623157e308,  "1.7976931348623157e+308" },
            { -2.75,                   "-2.75"                   }
        };

        size_t row;

        for (row = 0u; row < sizeof(TABLE) / sizeof(TABLE[0]); ++row)
        {
            CHECK( (d_real_write(TABLE[row].value,
                                 (uint32_t)(D_REAL_G | D_REAL_POINT),
                                 text,
                                 sizeof(text)) ==
                    strlen(TABLE[row].text)) &&
                   (strcmp(text, TABLE[row].text) == 0) );
        }
    }

    // the edges of %g's layout: the point lies among four leading zeros at
    // most; a whole number of 16 digits stays plain; 2^-25, an exact tie at
    // its seventeenth digit, goes to the even digit. Without D_REAL_POINT a
    // whole number is %g's at its own digits' precision
    CHECK( (d_real_write(0.0001, D_REAL_G, text, sizeof(text)) == 6u) &&
           (strcmp(text, "0.0001") == 0) );
    CHECK( (d_real_write(0.00001, D_REAL_G, text, sizeof(text)) == 5u) &&
           (strcmp(text, "1e-05") == 0) );
    CHECK( (d_real_write(1234567890123456.0,
                         (uint32_t)(D_REAL_G | D_REAL_POINT),
                         text,
                         sizeof(text)) == 18u) &&
           (strcmp(text, "1234567890123456.0") == 0) );
    CHECK( (d_real_write(420.0, D_REAL_G, text, sizeof(text)) == 7u) &&
           (strcmp(text, "4.2e+02") == 0) );    // as %.2g writes it
    CHECK( (d_real_write(1e14, D_REAL_G, text, sizeof(text)) == 5u) &&
           (strcmp(text, "1e+14") == 0) );
    CHECK( (d_real_write(1e14,
                         (uint32_t)(D_REAL_G | D_REAL_POINT),
                         text,
                         sizeof(text)) == 17u) &&
           (strcmp(text, "100000000000000.0") == 0) );
    CHECK( (d_real_write(2.98023223876953125e-08, D_REAL_G, text,
                         sizeof(text)) == 22u) &&
           (strcmp(text, "2.9802322387695312e-08") == 0) );

    // not written: a NaN, an infinity, or too little room
    CHECK(d_real_write(nan(""), 0u, text, sizeof(text)) == 0u);
    CHECK(d_real_write(real_of(UINT64_C(0x7ff0000000000000)), 0u, text,
                       sizeof(text)) == 0u);
    CHECK(d_real_write(real_of(UINT64_C(0xfff0000000000000)), 0u, text,
                       sizeof(text)) == 0u);
    CHECK(d_real_write(1.0, 0u, text, (size_t)D_REAL_TEXT - 1u) == 0u);
    CHECK(d_real_write(1.0, 0u, NULL, (size_t)D_REAL_TEXT) == 0u);
    CHECK(d_real_shortest(nan(""), digits, &point) == 0u);

    // every power of two read back, and a hundred thousand doubles of
    // random bits, both forms
    for (i = 0u; i < 2046u; ++i)
    {
        const double two = real_of((uint64_t)(i + 1u) << 52);

        if ( !round_trips(two, 0u) ||
             !round_trips(-two, D_REAL_POINT) ||
             !round_trips(two, (uint32_t)(D_REAL_G | D_REAL_POINT)) )
        {
            ++wrong;
        }
    }

    CHECK(d_random_start(&stream, D_RANDOM_XOSHIRO256, UINT64_C(0x5eed)));

    for (i = 0u; i < 100000u; ++i)
    {
        uint64_t bits = d_random_next(&stream);

        // no NaN or infinity: an exponent of all ones is made one less
        if (((bits >> 52) & 0x7ffu) == 0x7ffu)
        {
            bits -= (UINT64_C(1) << 52);
        }

        if (!round_trips(real_of(bits), (uint32_t)(i & 3u)))
        {
            ++wrong;
        }
    }

    CHECK(wrong == 0u);

    return;
}


//==============================================================================
// 8.  JSON
//==============================================================================

// json_reads
//   what reading _text comes to, with its nodes in _nodes.
static enum dj_json_status
json_reads(const char*          _text,
           struct dj_json_node* _nodes,
           uint32_t             _capacity,
           uint32_t             _flags,
           uint32_t*            _used,
           size_t*              _at)
{
    return d_json_parse(_text, strlen(_text), _nodes, _capacity,
                        D_JSON_DEPTH_DEFAULT, _flags, _used, _at);
}

// test_json
//   a document read into its nodes; what each holds; and each refusal,
// with the byte where.
static void
test_json(void)
{
    static const char DOC[] =
        " { \"seed\": 18446744073709551615, \"scale\": 2.5e-1,\n"
        "   \"name\": \"caf\\u00e9 \\ud834\\udd1e\", \"rows\": [1, -2, true,"
        " null, {}],\n   \"t\\u0061g\": false } ";
    struct dj_json_node nodes[32];
    char                text[64];
    uint32_t            used   = 0u;
    size_t              at     = 0u;
    size_t              length = 0u;
    uint64_t            seed   = 0u;
    int64_t             whole  = 0;
    double              real   = 0.0;
    bool                over   = true;
    int32_t             rows   = -1;
    int32_t             place  = -1;
    const size_t        size   = sizeof(DOC) - 1u;

    CHECK(d_json_parse(DOC, size, nodes, 32u, D_JSON_DEPTH_DEFAULT, 0u,
                       &used, &at) == D_JSON_OK);
    CHECK(at == size);
    CHECK(used == 16u);
    CHECK( (nodes[0].kind == D_JSON_OBJECT) &&
           (nodes[0].count == 5u)           &&
           (nodes[0].parent == -1)          &&
           (nodes[0].depth == 0u) );

    // a seed of 64 bits, exactly; a real, by djinterp's reader
    place = d_json_member(DOC, size, nodes, 0, "seed", 4u);
    CHECK( (place >= 0) &&
           d_json_unsigned(DOC, &nodes[place], &seed) &&
           (seed == UINT64_C(0xffffffffffffffff)) );
    CHECK(!d_json_signed(DOC, &nodes[place], &whole));
    place = d_json_member(DOC, size, nodes, 0, "scale", 5u);
    CHECK( (place >= 0) &&
           d_json_number(DOC, &nodes[place], &real, &over) &&
           (real == 0.25) &&
           !over );
    CHECK(!d_json_unsigned(DOC, &nodes[place], &seed));

    // a string, its escapes decoded to UTF-8, a pair to four bytes
    place = d_json_member(DOC, size, nodes, 0, "name", 4u);
    CHECK( (place >= 0) &&
           d_json_string(DOC, size, &nodes[place], text, sizeof(text),
                         &length) );
    CHECK( (length == 10u) &&
           (memcmp(text, "caf\xc3\xa9 \xf0\x9d\x84\x9e", 10u) == 0) );
    CHECK(!d_json_string(DOC, size, &nodes[place], text, 4u, &length));

    // a key found by its characters, escaped or not
    CHECK(d_json_member(DOC, size, nodes, 0, "tag", 3u) >= 0);
    CHECK(d_json_member(DOC, size, nodes, 0, "ta", 2u) == -1);
    CHECK(d_json_member(DOC, size, nodes, 0, "tags", 4u) == -1);
    CHECK(d_json_member(DOC, size, nodes, 1, "seed", 4u) == -1);

    // an array's elements, in order; one past them is none
    rows = d_json_member(DOC, size, nodes, 0, "rows", 4u);
    CHECK( (rows >= 0) &&
           (nodes[rows].kind == D_JSON_ARRAY) &&
           (nodes[rows].count == 5u) );
    place = d_json_element(nodes, rows, 1u);
    CHECK( (place >= 0) &&
           d_json_signed(DOC, &nodes[place], &whole) &&
           (whole == -2) );
    CHECK(!d_json_unsigned(DOC, &nodes[place], &seed));
    place = d_json_element(nodes, rows, 2u);
    CHECK( (place >= 0) &&
           (nodes[place].kind == D_JSON_TRUE) );
    place = d_json_element(nodes, rows, 3u);
    CHECK( (place >= 0) &&
           (nodes[place].kind == D_JSON_NULL) );
    place = d_json_element(nodes, rows, 4u);
    CHECK( (place >= 0) &&
           (nodes[place].kind == D_JSON_OBJECT) &&
           (nodes[place].count == 0u) &&
           (nodes[place].depth == 2u) &&
           (nodes[place].parent == rows) );
    CHECK(d_json_element(nodes, rows, 5u) == -1);
    CHECK(d_json_element(nodes, 0, 0u) == -1);

    // a key's one child is its value, at the key's depth
    CHECK( (nodes[1].kind == D_JSON_STRING) &&
           (nodes[1].count == 1u) &&
           (nodes[nodes[1].first].parent == 1) &&
           (nodes[nodes[1].first].depth == 1u) );

    // whole numbers at the edges of 64 bits
    CHECK( (json_reads("-9223372036854775808", nodes, 4u, 0u, NULL, NULL)
            == D_JSON_OK) &&
           d_json_signed("-9223372036854775808", &nodes[0], &whole) &&
           (whole == INT64_MIN) );
    CHECK( (json_reads("9223372036854775808", nodes, 4u, 0u, NULL, NULL)
            == D_JSON_OK) &&
           !d_json_signed("9223372036854775808", &nodes[0], &whole) );
    CHECK( (json_reads("18446744073709551616", nodes, 4u, 0u, NULL, NULL)
            == D_JSON_OK) &&
           !d_json_unsigned("18446744073709551616", &nodes[0], &seed) );
    CHECK( (json_reads("1e400", nodes, 4u, 0u, NULL, NULL) == D_JSON_OK) &&
           d_json_number("1e400", &nodes[0], &real, &over) &&
           over );

    // each refusal, and the byte where
    CHECK(json_reads("[1, 2,]", nodes, 8u, 0u, NULL, &at) == D_JSON_SYNTAX);
    CHECK(at == 6u);
    CHECK(json_reads("[01]", nodes, 8u, 0u, NULL, &at) == D_JSON_SYNTAX);
    CHECK(json_reads("{'a': 1}", nodes, 8u, 0u, NULL, NULL)
          == D_JSON_SYNTAX);
    CHECK(json_reads("[1] // no", nodes, 8u, 0u, NULL, &at)
          == D_JSON_TRAILING);
    CHECK(at == 4u);
    CHECK(json_reads("[NaN]", nodes, 8u, 0u, NULL, NULL) == D_JSON_SYNTAX);
    CHECK(json_reads("[1.]", nodes, 8u, 0u, NULL, NULL) == D_JSON_SYNTAX);
    CHECK(json_reads("[-]", nodes, 8u, 0u, NULL, NULL) == D_JSON_SYNTAX);
    CHECK(json_reads("[1e]", nodes, 8u, 0u, NULL, NULL) == D_JSON_SYNTAX);
    CHECK(json_reads("[tru]", nodes, 8u, 0u, NULL, NULL) == D_JSON_SYNTAX);
    CHECK(json_reads("\"a\tb\"", nodes, 8u, 0u, NULL, &at)
          == D_JSON_CONTROL);
    CHECK(at == 2u);
    CHECK(json_reads("\"\\x\"", nodes, 8u, 0u, NULL, NULL)
          == D_JSON_ESCAPE);
    CHECK(json_reads("\"\\ud800\"", nodes, 8u, 0u, NULL, NULL)
          == D_JSON_ESCAPE);
    CHECK(json_reads("\"\\udc00\"", nodes, 8u, 0u, NULL, NULL)
          == D_JSON_ESCAPE);
    CHECK(json_reads("\"\\ud800\\u0041\"", nodes, 8u, 0u, NULL, NULL)
          == D_JSON_ESCAPE);
    CHECK(json_reads("\"\xc3\"", nodes, 8u, 0u, NULL, &at) == D_JSON_UTF8);
    CHECK(at == 1u);
    CHECK(json_reads("\xef\xbb\xbf{}", nodes, 8u, 0u, NULL, NULL)
          == D_JSON_SYNTAX);
    CHECK(json_reads("   ", nodes, 8u, 0u, NULL, NULL) == D_JSON_EMPTY);
    CHECK(json_reads("[1, 2, 3]", nodes, 3u, 0u, &used, NULL)
          == D_JSON_ROOM);
    CHECK(used == 3u);
    CHECK(d_json_parse("[[[]]]", 6u, nodes, 8u, 2u, 0u, NULL, NULL)
          == D_JSON_DEPTH);
    CHECK(d_json_parse("[[[]]]", 6u, nodes, 8u, 3u, 0u, NULL, NULL)
          == D_JSON_OK);

    // a key twice: read, and refused when asked; an escape is no new key
    CHECK(json_reads("{\"a\": 1, \"a\": 2}", nodes, 8u, 0u, NULL, NULL)
          == D_JSON_OK);
    CHECK(json_reads("{\"a\": 1, \"\\u0061\": 2}", nodes, 8u, D_JSON_UNIQUE,
                     NULL, &at) == D_JSON_TWICE);
    CHECK(at == 10u);
    CHECK(json_reads("{\"a\": 1, \"ab\": 2}", nodes, 8u, D_JSON_UNIQUE,
                     NULL, NULL) == D_JSON_OK);

    return;
}

//==============================================================================
// 9.  SPREADS
//==============================================================================

// span_of
//   _text read as a spread of _kind; its status.
static int32_t
spread_of(const char*     _text,
        int32_t         _kind,
        struct dj_spread* _span)
{
    return d_spread_read(_text, strlen(_text), _kind, _span);
}

// span_text
//   _text read and written again.
static bool
spread_text(const char* _text,
          int32_t     _kind,
          const char* _want)
{
    struct dj_spread spread;
    char           out[128];

    if (spread_of(_text, _kind, &spread) != (int32_t)D_SPREAD_OK)
    {
        return false;
    }

    (void)d_spread_write(&spread, _text, out, sizeof(out));

    if (strcmp(out, _want) != 0)
    {
        printf("  spread: %s wrote %s, not %s\n", _text, out, _want);

        return false;
    }

    return true;
}

// span_stream
//   a stream under root _root for a row and an element.
static void
spread_stream(struct dj_random* _stream,
            uint64_t          _root,
            const char*       _row,
            const char*       _element)
{
    const char* names[2] = { _row, _element };
    size_t      sizes[2] = { strlen(_row), strlen(_element) };

    d_spread_stream(_stream, _root, names, sizes, 2u);

    return;
}

// test_spread_read
//   each form read, its ends and items; each refusal.
static void
test_spread_read(void)
{
    struct dj_spread spread;

    // one value is no spread: the caller reads it
    CHECK(spread_of("7.5", D_SPREAD_REAL, &spread) == D_SPREAD_OK);
    CHECK(spread.form == D_SPREAD_ONE);
    CHECK(spread_of("1.5", D_SPREAD_REAL, &spread) == D_SPREAD_OK);
    CHECK(spread.form == D_SPREAD_ONE);
    CHECK(spread_of("forest", D_SPREAD_WORD, &spread) == D_SPREAD_OK);
    CHECK(spread.form == D_SPREAD_ONE);

    // ranges
    CHECK(spread_of("6..9", D_SPREAD_REAL, &spread) == D_SPREAD_OK);
    CHECK( (spread.form == D_SPREAD_RANGE) && (spread.low == 6.0) &&
           (spread.high == 9.0) && (spread.shaped == 0) );
    CHECK(spread_of(" 0.25 .. 1e1 ", D_SPREAD_REAL, &spread) == D_SPREAD_OK);
    CHECK( (spread.low == 0.25) && (spread.high == 10.0) );
    CHECK(spread_of("-3..-1", D_SPREAD_INT, &spread) == D_SPREAD_OK);
    CHECK( (spread.low_int == -3) && (spread.high_int == -1) );
    CHECK(spread_of("6..9@7", D_SPREAD_REAL, &spread) == D_SPREAD_OK);
    CHECK( (spread.shaped == 1) && (spread.mode == 7.0) );
    CHECK(spread_of("#000..#fFf", D_SPREAD_COLOR, &spread) == D_SPREAD_OK);
    CHECK( (spread.low_int == 0) && (spread.high_int == 0xffffff) );
    CHECK(spread_of("#8fa070..#7F9062", D_SPREAD_COLOR, &spread) ==
          D_SPREAD_OK);
    CHECK( (spread.low_int == 0x8fa070) && (spread.high_int == 0x7f9062) );

    // refusals
    CHECK(spread_of("9..6", D_SPREAD_REAL, &spread) == D_SPREAD_ORDER);
    CHECK(spread_of("5..2", D_SPREAD_INT, &spread) == D_SPREAD_ORDER);
    CHECK(spread_of("6..9@10", D_SPREAD_REAL, &spread) == D_SPREAD_MODE);
    CHECK(spread_of("1..5@2", D_SPREAD_INT, &spread) == D_SPREAD_MODE);
    CHECK(spread_of("6..", D_SPREAD_REAL, &spread) == D_SPREAD_SYNTAX);
    CHECK(spread_of("..6", D_SPREAD_REAL, &spread) == D_SPREAD_SYNTAX);
    CHECK(spread_of("a..b", D_SPREAD_REAL, &spread) == D_SPREAD_SYNTAX);
    CHECK(spread_of("1.5..2.5.5", D_SPREAD_REAL, &spread) == D_SPREAD_SYNTAX);
    CHECK(spread_of("1..2", D_SPREAD_INT, &spread) == D_SPREAD_OK);
    CHECK(spread_of("1.0..2", D_SPREAD_INT, &spread) == D_SPREAD_SYNTAX);
    CHECK(spread_of("#12345..#000000", D_SPREAD_COLOR, &spread) ==
          D_SPREAD_SYNTAX);
    CHECK(spread_of("red..blue", D_SPREAD_WORD, &spread) == D_SPREAD_UNORDERED);
    CHECK(spread_of("1e400..2", D_SPREAD_REAL, &spread) == D_SPREAD_SYNTAX);

    // lists
    CHECK(spread_of("a|b:3| c ", D_SPREAD_WORD, &spread) == D_SPREAD_OK);
    CHECK( (spread.form == D_SPREAD_LIST) && (spread.count == 3u) );
    CHECK( (spread.items[0].weight == 1u) && (spread.items[1].weight == 3u) &&
           (spread.items[2].weight == 1u) );
    CHECK( (spread.items[2].at == 7u) && (spread.items[2].size == 1u) );
    CHECK(spread_of("auto|3|5:2", D_SPREAD_INT, &spread) == D_SPREAD_OK);
    CHECK(spread.count == 3u);
    CHECK(spread_of("a|b:0", D_SPREAD_WORD, &spread) == D_SPREAD_OK);
    CHECK(spread_of("a:0|b:0", D_SPREAD_WORD, &spread) == D_SPREAD_NOTHING);
    CHECK(spread_of("a||b", D_SPREAD_WORD, &spread) == D_SPREAD_SYNTAX);
    CHECK(spread_of("a|b:x", D_SPREAD_WORD, &spread) == D_SPREAD_SYNTAX);
    CHECK(spread_of("a|b:", D_SPREAD_WORD, &spread) == D_SPREAD_SYNTAX);
    CHECK(spread_of("|", D_SPREAD_WORD, &spread) == D_SPREAD_SYNTAX);
    CHECK(spread_of("a|b:1234567890", D_SPREAD_WORD, &spread) ==
          D_SPREAD_SYNTAX);

    {
        char text[2 * D_SPREAD_ITEMS + 8];
        size_t n = 0u;

        for (uint32_t i = 0u; i <= D_SPREAD_ITEMS; ++i)
        {
            text[n++] = 'x';
            text[n++] = '|';
        }

        text[n - 1u] = '\0';
        CHECK(spread_of(text, D_SPREAD_WORD, &spread) == D_SPREAD_MANY);
        text[n - 3u] = '\0';
        CHECK(spread_of(text, D_SPREAD_WORD, &spread) == D_SPREAD_OK);
        CHECK(spread.count == D_SPREAD_ITEMS);
    }

    // what draws nothing
    CHECK( (spread_of("5..5", D_SPREAD_REAL, &spread) == D_SPREAD_OK) &&
           d_spread_is_point(&spread) );
    CHECK( (spread_of("a|b:0", D_SPREAD_WORD, &spread) == D_SPREAD_OK) &&
           d_spread_is_point(&spread) );
    CHECK( (spread_of("a|b", D_SPREAD_WORD, &spread) == D_SPREAD_OK) &&
           !d_spread_is_point(&spread) );
    CHECK( (spread_of("#abc..#AABBCC", D_SPREAD_COLOR, &spread) ==
            D_SPREAD_OK) &&
           d_spread_is_point(&spread) );

    return;
}

// test_spread_write
//   each form in its one written form, and that form read back the same.
static void
test_spread_write(void)
{
    CHECK(spread_text("6..9", D_SPREAD_REAL, "6.0..9.0"));
    // descending: refused, so nothing is written
    CHECK(!spread_text(" 0.1 ..2.5e-5 ", D_SPREAD_REAL, "0.1..2.5e-05"));
    CHECK(spread_text("2.5e-5..0.1", D_SPREAD_REAL, "2.5e-05..0.1"));
    CHECK(spread_text("6..9@7", D_SPREAD_REAL, "6.0..9.0@7.0"));
    CHECK(spread_text("-3..-1", D_SPREAD_INT, "-3..-1"));
    CHECK(spread_text("+0..17", D_SPREAD_INT, "0..17"));
    CHECK(spread_text("#ABC..#000", D_SPREAD_COLOR, "#aabbcc..#000000"));
    CHECK(spread_text(" a | b:3 |c:1", D_SPREAD_WORD, "a|b:3|c"));
    CHECK(spread_text("auto|3:0|5:12", D_SPREAD_INT, "auto|3:0|5:12"));

    // written, then read: the same spread
    {
        static const char* const forms[] =
        {
            "0.1..0.30000000000000004", "1e-300..1e300@1.0", "-5..5"
        };

        for (int i = 0; i < 3; ++i)
        {
            struct dj_spread a;
            struct dj_spread b;
            char           out[160];
            const int32_t  kind = (i == 2) ? D_SPREAD_INT : D_SPREAD_REAL;

            CHECK(spread_of(forms[i], kind, &a) == D_SPREAD_OK);
            (void)d_spread_write(&a, forms[i], out, sizeof(out));
            CHECK(spread_of(out, kind, &b) == D_SPREAD_OK);
            CHECK( (a.low == b.low) && (a.high == b.high) &&
                   (a.mode == b.mode) && (a.low_int == b.low_int) &&
                   (a.high_int == b.high_int) );
        }
    }

    // the length a whole form needs, whatever room is given
    {
        struct dj_spread spread;
        char           small[4];

        CHECK(spread_of("6..9", D_SPREAD_REAL, &spread) == D_SPREAD_OK);
        CHECK(d_spread_write(&spread, "6..9", small, sizeof(small)) == 8u);
        CHECK(strcmp(small, "6.0") == 0);
    }

    return;
}

// test_spread_draw
//   the same names draw the same; other names draw apart; every draw in
// its spread; a triangle's mean, a list's shares and both ends of an
// integer range, over many draws.
static void
test_spread_draw(void)
{
    struct dj_spread   real;
    struct dj_spread   tri;
    struct dj_spread   whole;
    struct dj_spread   color;
    struct dj_spread   list;
    struct dj_random a;
    struct dj_random b;

    CHECK(spread_of("6..9", D_SPREAD_REAL, &real) == D_SPREAD_OK);
    CHECK(spread_of("0..12@3", D_SPREAD_REAL, &tri) == D_SPREAD_OK);
    CHECK(spread_of("2..5", D_SPREAD_INT, &whole) == D_SPREAD_OK);
    CHECK(spread_of("#204060..#60a020", D_SPREAD_COLOR, &color) == D_SPREAD_OK);
    CHECK(spread_of("a|b:3|c:0", D_SPREAD_WORD, &list) == D_SPREAD_OK);

    // the stream is the hash of its root and names, fed as text
    {
        struct dj_hash   hash;
        struct dj_random model;

        d_hash_start(&hash);
        d_hash_u64(&hash, UINT64_C(0x5eed));
        d_hash_text(&hash, "height", 6u);
        d_hash_text(&hash, "volcano_algebra_2", 17u);
        (void)d_random_start(&model, D_RANDOM_XOSHIRO256,
                             d_hash_value64(&hash));
        spread_stream(&a, UINT64_C(0x5eed), "height", "volcano_algebra_2");
        CHECK(d_random_next(&a) == d_random_next(&model));
    }

    // the same names, the same draw; a name apart, apart
    spread_stream(&a, 7u, "height", "volcano_algebra_2");
    spread_stream(&b, 7u, "height", "volcano_algebra_2");
    CHECK(d_spread_draw_real(&real, &a) == d_spread_draw_real(&real, &b));
    spread_stream(&a, 7u, "height", "volcano_algebra_2");
    spread_stream(&b, 7u, "height", "volcano_algebra_3");
    CHECK(d_spread_draw_real(&real, &a) != d_spread_draw_real(&real, &b));
    spread_stream(&a, 7u, "heigh", "tvolcano_algebra_2");
    spread_stream(&b, 7u, "height", "volcano_algebra_2");
    CHECK(d_random_next(&a) != d_random_next(&b));

    // a point draws nothing
    {
        struct dj_spread point;

        CHECK(spread_of("4..4", D_SPREAD_REAL, &point) == D_SPREAD_OK);
        spread_stream(&a, 7u, "x", "y");
        spread_stream(&b, 7u, "x", "y");
        CHECK(d_spread_draw_real(&point, &a) == 4.0);
        CHECK(d_random_next(&a) == d_random_next(&b));
    }

    {
        double   sum_tri  = 0.0;
        double   least    = 1e9;
        double   most     = -1e9;
        int      inside   = 1;
        int      ends[2]  = { 0, 0 };
        int      picks[3] = { 0, 0, 0 };
        int      mixed    = 1;
        const int draws   = 30000;

        for (int i = 0; i < draws; ++i)
        {
            char element[24];

            snprintf(element, sizeof(element), "e%d", i);
            spread_stream(&a, 99u, "row", element);

            const double  r = d_spread_draw_real(&real, &a);
            const double  t = d_spread_draw_real(&tri, &a);
            const int64_t w = d_spread_draw_int(&whole, &a);
            const uint32_t c = d_spread_draw_color(&color, &a);
            const uint32_t k = d_spread_draw_item(&list, &a);

            inside = inside && (r >= 6.0) && (r < 9.0) && (t >= 0.0) &&
                     (t <= 12.0) && (w >= 2) && (w <= 5) && (k < 2u);
            least  = (r < least) ? r : least;
            most   = (r > most) ? r : most;
            sum_tri += t;
            ends[0] += (w == 2);
            ends[1] += (w == 5);
            picks[k] += 1;

            // each channel between its two ends
            mixed = mixed && (((c >> 16) & 255u) >= 0x20u) &&
                    (((c >> 16) & 255u) <= 0x60u) &&
                    (((c >> 8) & 255u) >= 0x40u) &&
                    (((c >> 8) & 255u) <= 0xa0u) &&
                    ((c & 255u) >= 0x20u) && ((c & 255u) <= 0x60u);
        }

        CHECK(inside);
        CHECK(mixed);
        CHECK( (least < 6.01) && (most > 8.99) );
        // a triangle's mean is the mean of its three corners: 5
        CHECK(fabs(sum_tri / draws - 5.0) < 0.06);
        CHECK( (ends[0] > draws / 5) && (ends[1] > draws / 5) );
        // b is three times as likely as a; c never
        CHECK( (picks[2] == 0) && (picks[1] > 2 * picks[0]) &&
               (picks[1] < 4 * picks[0]) );
    }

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
    test_record_check();
    test_record_hash();
    test_record_refusal();
    test_record_access();
    test_rows_table();
    test_rows_values();
    test_rows_hash();
    test_text();
    test_tables();
    test_reals();
    test_json();
    test_spread_read();
    test_spread_write();
    test_spread_draw();

    printf("passed: %d   failed: %d\n", g_passed, g_failed);

    return (g_failed == 0) ? 0 : 1;
}
