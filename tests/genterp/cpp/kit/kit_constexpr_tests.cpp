/*******************************************************************************
* genterp [tests]                                        kit_constexpr_tests.cpp
*
*   The kit at compile time: the same kernels the C suite runs, evaluated in
* constant expressions and held to the same values by static assertions. If
* this file compiles, the hash, the seeds, both generators and the draws
* give at compile time what they give when run, and a record's field list
* and a table of rows are held to their structs before anything runs; main
* then says so again at run time, so the two are seen to agree. It prints
* `passed: N   failed: 0` last.
*
*     out/kit_constexpr_tests
*
*
* path:      /tests/genterp/cpp/kit/kit_constexpr_tests.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.11.16
*******************************************************************************/

// std
#include <cstddef>  // std::size_t
#include <cstdint>  // std::uint32_t, std::uint64_t
#include <cstdio>   // std::printf
// genterp
#include "../../../../inc/genterp/c/kit/hash.h"    // d_hash_*
#include "../../../../inc/genterp/c/kit/random.h"  // d_random_*
#include "../../../../inc/genterp/c/kit/record.h"  // d_record_*
#include "../../../../inc/genterp/c/kit/row.h"     // d_rows_*
#include "../../../../inc/genterp/c/kit/table.h"   // d_tables_*, d_text_*
#include "../../../../inc/genterp/c/kit/json.h"    // d_json_*


namespace
{

//==============================================================================
// 1.  WHAT IS EVALUATED
//==============================================================================

// text_hash
//   the 64-bit hash of _text fed as text.
constexpr std::uint64_t
text_hash(const char* _text,
          std::size_t _length)
{
    dj_hash state = { 0u, 0u, 0u };

    d_hash_start(&state);
    d_hash_text(&state, _text, _length);

    return d_hash_value64(&state);
}

// record_hash
//   the 32-bit hash of three integer fields, low byte first.
constexpr std::uint32_t
record_hash(std::uint32_t _a,
            std::int32_t  _b,
            std::uint64_t _c)
{
    dj_hash state = { 0u, 0u, 0u };

    d_hash_start(&state);
    d_hash_u32(&state, _a);
    d_hash_i32(&state, _b);
    d_hash_u64(&state, _c);
    d_hash_bool(&state, true);

    return d_hash_value32(&state);
}

// output_at
//   output number _index, from 0, of a stream of _kind started at _seed.
constexpr std::uint64_t
output_at(std::int32_t  _kind,
          std::uint64_t _seed,
          unsigned      _index)
{
    dj_random stream = { 0, { { 0u, 0u, 0u, 0u } }, { 0u, 0u, 0u, 0u } };

    d_random_start(&stream, _kind, _seed);

    for (unsigned i = 0u; i < _index; ++i)
    {
        d_random_next(&stream);
    }

    return d_random_next(&stream);
}

// below_at
//   draw number _index, from 0, below _bound.
constexpr std::uint64_t
below_at(std::int32_t  _kind,
         std::uint64_t _seed,
         std::uint64_t _bound,
         unsigned      _index)
{
    dj_random stream = { 0, { { 0u, 0u, 0u, 0u } }, { 0u, 0u, 0u, 0u } };

    d_random_start(&stream, _kind, _seed);

    for (unsigned i = 0u; i < _index; ++i)
    {
        d_random_below(&stream, _bound);
    }

    return d_random_below(&stream, _bound);
}

// first_real
//   the first real in [0, 1) of a stream.
constexpr double
first_real(std::int32_t  _kind,
           std::uint64_t _seed)
{
    dj_random stream = { 0, { { 0u, 0u, 0u, 0u } }, { 0u, 0u, 0u, 0u } };

    d_random_start(&stream, _kind, _seed);

    return d_random_real(&stream);
}

// shuffled_at
//   the item at _place after ten items, 0 to 9, are shuffled.
constexpr std::uint32_t
shuffled_at(std::int32_t  _kind,
            std::uint64_t _seed,
            unsigned      _place)
{
    dj_random     stream    = { 0, { { 0u, 0u, 0u, 0u } },
                                { 0u, 0u, 0u, 0u } };
    std::uint32_t items[10] = { 0u, 1u, 2u, 3u, 4u, 5u, 6u, 7u, 8u, 9u };

    d_random_start(&stream, _kind, _seed);
    d_random_shuffle_u32(&stream, items, 10u);

    return items[_place];
}

// weighted_at
//   choice number _index, from 0, among the weights 1, 0, 3 and 6.
constexpr std::size_t
weighted_at(std::int32_t  _kind,
            std::uint64_t _seed,
            unsigned      _index)
{
    dj_random           stream     = { 0, { { 0u, 0u, 0u, 0u } },
                                       { 0u, 0u, 0u, 0u } };
    const std::uint32_t weights[4] = { 1u, 0u, 3u, 6u };

    d_random_start(&stream, _kind, _seed);

    for (unsigned i = 0u; i < _index; ++i)
    {
        d_random_weighted_u32(&stream, weights, 4u);
    }

    return d_random_weighted_u32(&stream, weights, 4u);
}


//==============================================================================
// 2.  HELD AT COMPILE TIME
//==============================================================================

// the hash: the specification's values
static_assert(text_hash("maze", 4u) == 0x527e5fa906af7d0eULL,
              "the hash of text is the specification's at compile time");
static_assert(d_hash_chain64(text_hash("keep", 4u), text_hash("maze", 4u)) ==
              0xbec12aed8f55ee5fULL,
              "a chain is the specification's at compile time");
static_assert(d_hash_chain32(0x3edd878bu, 0x1c2d972eu) == 0xb46f4006u,
              "a 32-bit chain is the specification's at compile time");

// seeds
static_assert(d_random_mix64(0x9e3779b97f4a7c15ULL) == 0xe220a8397b1dcdafULL,
              "splitmix64's first output from 0");
static_assert(d_random_seed_at(0x5eedULL, 3u) == 0x70d29b6c7d22528dULL,
              "a seed at an index");

// the generators: the reference implementations' values
static_assert(output_at(D_RANDOM_XOSHIRO256, 0x5eedULL, 0u) ==
              0xef33f17055244b74ULL, "xoshiro256**, first output");
static_assert(output_at(D_RANDOM_XOSHIRO256, 0x5eedULL, 3u) ==
              0xf985e1f2fb897b03ULL, "xoshiro256**, fourth output");
static_assert(output_at(D_RANDOM_PCG64, 0x5eedULL, 0u) ==
              0xc17dc0bdadf8ad34ULL, "PCG64 DXSM, first output");
static_assert(output_at(D_RANDOM_PCG64, 0x5eedULL, 3u) ==
              0x5202a805babfd000ULL, "PCG64 DXSM, fourth output");

// the draws
static_assert(below_at(D_RANDOM_XOSHIRO256, 0x5eedULL, 6u, 0u) == 4u,
              "a draw below 6");
static_assert(below_at(D_RANDOM_XOSHIRO256, 0x5eedULL, 6u, 8u) == 0u,
              "the ninth draw below 6");
static_assert(below_at(D_RANDOM_PCG64, 0x5eedULL, 6u, 2u) == 5u,
              "PCG64's third draw below 6");
static_assert(first_real(D_RANDOM_XOSHIRO256, 0x5eedULL) ==
              0.9343863391160464, "a real in [0, 1)");
static_assert(first_real(D_RANDOM_PCG64, 0x5eedULL) == 0.755825086887827,
              "PCG64's real in [0, 1)");
static_assert(shuffled_at(D_RANDOM_XOSHIRO256, 7u, 0u) == 8u,
              "a shuffle's first place");
static_assert(shuffled_at(D_RANDOM_PCG64, 7u, 9u) == 3u,
              "PCG64's shuffle's last place");
static_assert(weighted_at(D_RANDOM_XOSHIRO256, 0x5eedULL, 3u) == 2u,
              "a choice by weight");
static_assert(weighted_at(D_RANDOM_PCG64, 0x5eedULL, 8u) == 0u,
              "PCG64's ninth choice by weight");

// a record and its list, and one a compiler pads
struct cell
{
    std::int32_t  q;
    std::int32_t  r;
    float         height;
    std::uint32_t flags;
    char          name[8];
};

struct padded
{
    std::uint8_t  a;
    std::uint32_t b;
};

constexpr dj_field CELL_FIELDS[] =
{
    D_FIELD(cell, q, D_FIELD_I32),
    D_FIELD(cell, r, D_FIELD_I32),
    D_FIELD(cell, height, D_FIELD_F32),
    D_FIELD(cell, flags, D_FIELD_U32),
    D_FIELD_TEXT(cell, name)
};

constexpr dj_field PADDED_FIELDS[] =
{
    D_FIELD(padded, a, D_FIELD_U8),
    D_FIELD(padded, b, D_FIELD_U32)
};

constexpr dj_record CELL   = D_RECORD("cell", cell, CELL_FIELDS);
constexpr dj_record PADDED = D_RECORD("padded", padded, PADDED_FIELDS);

D_RECORD_SIZE_IS(cell, 24u);
static_assert(d_record_check(&CELL, nullptr) == D_RECORD_OK,
              "a list that covers its struct passes, at compile time");
static_assert(d_record_check(&PADDED, nullptr) == D_RECORD_GAP,
              "padding is found at compile time");
static_assert(d_record_find(&CELL, "height") == 2u, "a field by its name");
static_assert(d_record_find(&CELL, "depth") == 5u, "no field of that name");
static_assert(d_field_bytes(&CELL_FIELDS[4]) == 8u, "text's capacity");

// parameters and their table, and a table whose default is out of range
struct knobs
{
    double        sigma;
    std::int32_t  size;
    std::int32_t  kind;
    std::uint32_t stages;
    char          ladder[12];
};

constexpr const char* KIND_NAMES[]  = { "grid", "radial", "spiral" };
constexpr const char* STAGE_NAMES[] = { "layout", "terrain", "water" };

constexpr dj_row KNOBS[] =
{
    D_ROW_REAL(knobs, sigma, D_FIELD_F64, 6.0, 0.5, 64.0, 0.1, nullptr,
               "Fields", "how far a place's weights reach"),
    D_ROW_INT(knobs, size, D_FIELD_I32, 40, 1, 512, nullptr, "Shape",
              "cells across"),
    D_ROW_CHOICE(knobs, kind, D_FIELD_I32, KIND_NAMES, 1, "Shape",
                 "how places are laid out"),
    D_ROW_FLAGS(knobs, stages, D_FIELD_U32, STAGE_NAMES, 0x7, "Shape",
                "the stages that run"),
    D_ROW_TEXT(knobs, ladder, "tundra", "Biome", "the biomes")
};

constexpr dj_row BAD_KNOBS[] =
{
    D_ROW_INT(knobs, size, D_FIELD_I32, 600, 1, 512, nullptr, "Shape",
              "cells across")
};

static_assert(d_rows_check_table(KNOBS, 5u, sizeof(knobs), nullptr) ==
              D_ROW_OK, "a table that fits its struct passes");
static_assert(d_rows_check_table(BAD_KNOBS, 1u, sizeof(knobs), nullptr) ==
              D_ROW_TABLE_DEFAULT, "a default out of range is found");
static_assert(d_rows_check_table(KNOBS, 5u, 24u, nullptr) ==
              D_ROW_TABLE_FIELD, "a struct too small is found");
static_assert(d_rows_find(KNOBS, 5u, "stages") == 3u, "a row by its name");

// a tree and its names, as a set; and a set whose link names no table
struct node
{
    std::int32_t parent;
    dj_span      name;
};

constexpr dj_field NODE_FIELDS[] =
{
    D_FIELD_PARENT_IN(node, parent, D_FIELD_I32, "nodes"),
    D_FIELD_SPAN_IN(node, name, "names")
};

constexpr dj_field LOST_FIELDS[] =
{
    D_FIELD_LINK_TO(node, parent, D_FIELD_I32, "leaves"),
    D_FIELD_SPAN_IN(node, name, "names")
};

constexpr dj_record NODE        = D_RECORD("node", node, NODE_FIELDS);
constexpr dj_record LOST        = D_RECORD("node", node, LOST_FIELDS);
constexpr dj_table  TREE_TABLES[] = { { "nodes", &NODE, nullptr, 0u } };
constexpr dj_table  LOST_TABLES[] = { { "nodes", &LOST, nullptr, 0u } };
constexpr dj_text   TREE_TEXTS[]  = { { "names", nullptr, 0u } };
constexpr dj_tables TREE        = { TREE_TABLES, 1u, TREE_TEXTS, 1u };
constexpr dj_tables LOST_TREE   = { LOST_TABLES, 1u, TREE_TEXTS, 1u };

static_assert(d_tables_check_schema(&TREE, nullptr) == D_TABLES_OK,
              "a set whose links and spans name its own things passes");
static_assert(d_tables_check_schema(&LOST_TREE, nullptr) == D_TABLES_TARGET,
              "a link to no table is found at compile time");
static_assert(d_tables_scratch(&TREE) == 0u, "no rows, no scratch");
static_assert(d_text_is_utf8("h\xc3\xa9", 3u, nullptr), "UTF-8");
static_assert(!d_text_is_utf8("\xc0\x80", 2u, nullptr),
              "an encoding longer than it need be is not");
static_assert(!d_text_is_utf8("\xed\xa0\x80", 3u, nullptr),
              "a surrogate is not");

// JSON read at compile time: a member's value, and a refusal
constexpr std::uint64_t
json_seed(const char* _text,
          std::size_t _length)
{
    dj_json_node  nodes[8] = {};
    std::uint32_t used     = 0u;
    std::size_t   at       = 0u;
    std::uint64_t seed     = 0u;

    if (d_json_parse(_text, _length, nodes, 8u, D_JSON_DEPTH_DEFAULT, 0u,
                     &used, &at) != D_JSON_OK)
    {
        return 0u;
    }

    const std::int32_t place = d_json_member(_text, _length, nodes, 0,
                                             "seed", 4u);

    return ( (place >= 0) &&
             d_json_unsigned(_text, &nodes[place], &seed) ) ? seed : 1u;
}

constexpr int
json_status(const char* _text,
            std::size_t _length)
{
    dj_json_node nodes[8] = {};

    return (int)d_json_parse(_text, _length, nodes, 8u,
                             D_JSON_DEPTH_DEFAULT, 0u, nullptr, nullptr);
}

static_assert(json_seed("{\"a\": [1], \"seed\": 18446744073709551615}",
                        40u) == 0xffffffffffffffffULL,
              "a seed read exactly, at compile time");
static_assert(json_status("[1, 2,]", 7u) == D_JSON_SYNTAX,
              "a trailing comma refused at compile time");
static_assert(json_status("\"\\ud800\"", 8u) == D_JSON_ESCAPE,
              "a lone surrogate refused at compile time");


//==============================================================================
// 3.  AND AGAIN WHEN RUN
//==============================================================================

int g_passed = 0;
int g_failed = 0;

// check
//   counts one comparison of a value made at compile time with the same
// call made when run.
template<typename Value>
void
check(Value       _compiled,
      Value       _run,
      const char* _what)
{
    if (_compiled == _run)
    {
        ++g_passed;
    }
    else
    {
        ++g_failed;
        std::printf("FAIL: %s differs between compile time and run time\n",
                    _what);
    }

    return;
}

}  // namespace


int
main()
{
    // volatile, so that the second call of each pair is made when run
    volatile std::uint64_t seed  = 0x5eedULL;
    volatile std::uint64_t seven = 7u;
    volatile std::size_t   four  = 4u;

    constexpr std::uint64_t maze    = text_hash("maze", 4u);
    constexpr std::uint32_t record  = record_hash(40u, -25, 0x5eedULL);
    constexpr std::uint64_t xoshiro = output_at(D_RANDOM_XOSHIRO256,
                                                0x5eedULL, 100u);
    constexpr std::uint64_t pcg     = output_at(D_RANDOM_PCG64,
                                                0x5eedULL, 100u);
    constexpr std::uint64_t below   = below_at(D_RANDOM_PCG64, 0x5eedULL,
                                               1000003u, 50u);
    constexpr double        real    = first_real(D_RANDOM_PCG64, 0x5eedULL);
    constexpr std::uint32_t place   = shuffled_at(D_RANDOM_XOSHIRO256, 7u,
                                                  5u);
    constexpr std::size_t   choice  = weighted_at(D_RANDOM_PCG64, 0x5eedULL,
                                                  40u);

    check(maze, text_hash("maze", four), "the hash of text");
    check(record, record_hash(40u, -25, seed), "the hash of a record");
    check(xoshiro, output_at(D_RANDOM_XOSHIRO256, seed, 100u),
          "xoshiro256**'s 101st output");
    check(pcg, output_at(D_RANDOM_PCG64, seed, 100u),
          "PCG64's 101st output");
    check(below, below_at(D_RANDOM_PCG64, seed, 1000003u, 50u),
          "a draw below a bound");
    check(real, first_real(D_RANDOM_PCG64, seed), "a real in [0, 1)");
    check(place, shuffled_at(D_RANDOM_XOSHIRO256, seven, 5u),
          "a shuffle's sixth place");
    check(choice, weighted_at(D_RANDOM_PCG64, seed, 40u),
          "a choice by weight");

    std::printf("passed: %d   failed: %d\n", g_passed, g_failed);

    return (g_failed == 0) ? 0 : 1;
}
