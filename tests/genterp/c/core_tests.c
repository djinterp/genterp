/*******************************************************************************
* genterp [tests]                                                   core_tests.c
*
*   The core's suite: sessions, the stem registry, contexts, instances,
* growing, budgets and refusals, proven by stems that exist only here. One
* grows a tree, which takes all three shapes: a table, a text, and links
* (a node's parent, and a node's label as a span of the text). One sums a
* tree it needs; one echoes text; one makes what it should not, to show
* each refusal.
*   The tree's hashes are a Python model's, written apart from the C: the
* same draws from the same generators, and the bytes the core should feed.
* It needs the core and the kit, and nothing of the old generator. It is
* built as C and as C++. It prints `passed: N   failed: 0` last.
*
*     out/core_tests
*
*
* path:      /tests/genterp/c/core_tests.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.11.16
*******************************************************************************/

// std
#include <math.h>    // nan
#include <stdio.h>   // printf
#include <string.h>  // strlen, strcmp, memcmp
// genterp
#include "../../../inc/genterp/c/session.h"  // the core
#include "../../../inc/genterp/config/c/cfg_budget.h"  // GT_CFG_BUDGET_*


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
// 1.  THE STEMS
//==============================================================================

// 1.1    test.tree: a table, a text, and links
//------------------------------------------------------------------------------

struct tree_rows
{
    double  spread;
    int32_t count;
    int32_t shape;
    bool    labels;
    char    unused[7];
};

struct tree_node
{
    int32_t        parent;  // a node, or -1 for the root
    int32_t        depth;
    float          weight;
    struct dj_span label;   // in the text `labels`
};

D_RECORD_SIZE_IS(struct tree_node, 20u);

static const char* const TREE_SHAPES[] = { "bushy", "lanky" };

static const struct dj_row TREE_ROWS[] =
{
    D_ROW_INT(struct tree_rows, count, D_FIELD_I32, 12, 1, 100000, "nodes",
              "Shape", "how many nodes"),
    D_ROW_REAL(struct tree_rows, spread, D_FIELD_F64, 0.5, 0.0, 1.0, 0.05,
               NULL, "Shape", "how often a lanky tree takes the last node"),
    D_ROW_CHOICE(struct tree_rows, shape, D_FIELD_I32, TREE_SHAPES, 0,
                 "Shape", "how a node finds its parent"),
    D_ROW_BOOL(struct tree_rows, labels, D_FIELD_BOOL, 1, "Text",
               "whether nodes are named")
};

static const struct dj_field TREE_NODE_FIELDS[] =
{
    D_FIELD_PARENT_IN(struct tree_node, parent, D_FIELD_I32, "nodes"),
    D_FIELD(struct tree_node, depth, D_FIELD_I32),
    D_FIELD(struct tree_node, weight, D_FIELD_F32),
    D_FIELD_SPAN_IN(struct tree_node, label, "labels")
};

static const struct dj_record TREE_NODE = D_RECORD("node", struct tree_node,
                                                   TREE_NODE_FIELDS);

static const struct gt_gift TREE_GIVES[] =
{
    { "nodes",  GT_SHAPE_TABLE, &TREE_NODE },
    { "labels", GT_SHAPE_TEXT,  NULL }
};

// tree_grow_as
//   a tree of `count` nodes. A node after the first takes for its parent,
// when the tree is lanky and a chance of `spread` falls, the node before
// it, and otherwise any earlier node; then every node draws its weight.
static int32_t
tree_grow_as(struct gt_grow* _grow,
             const void*     _rows,
             double          _gain)
{
    const struct tree_rows* rows   = (const struct tree_rows*)_rows;
    struct dj_random*       random = gt_grow_random(_grow);
    int32_t                 i      = 0;

    for (i = 0; i < rows->count; ++i)
    {
        struct tree_node* node   = NULL;
        struct tree_node* nodes  = NULL;
        int32_t           parent = -1;
        int32_t           depth  = 0;
        int32_t           status = gt_grow_spend(_grow, 1u);
        char              label[16];

        // a node is a step and a cell
        if (status == GT_OK)
        {
            status = gt_grow_cells(_grow, 1u);
        }

        if (status != GT_OK)
        {
            return status;
        }

        node = (struct tree_node*)gt_grow_rows(_grow, "nodes", 1u, NULL);

        if (node == NULL)
        {
            return GT_ERR_BUDGET;
        }

        nodes = (struct tree_node*)gt_grow_table(_grow, "nodes", NULL);

        if (i > 0)
        {
            if ( (rows->shape == 1) &&
                 d_random_chance(random, rows->spread) )
            {
                parent = i - 1;
            }
            else
            {
                parent = (int32_t)d_random_below(random, (uint64_t)i);
            }

            depth = nodes[parent].depth + 1;
        }

        node->parent = parent;
        node->depth  = depth;
        node->weight = (float)(d_random_real(random) * _gain);

        if (rows->labels)
        {
            const int length = snprintf(label, sizeof(label), "n%d", (int)i);

            status = gt_grow_text(_grow, "labels", label, (size_t)length,
                                  &node->label);

            if (status != GT_OK)
            {
                return status;
            }
        }
    }

    return GT_OK;
}

static int32_t
tree_grow(struct gt_grow* _grow,
          const void*     _rows)
{
    return tree_grow_as(_grow, _rows, 1.0);
}

// version 2 weighs every node twice as much: another result, so another
// version
static int32_t
tree_grow_2(struct gt_grow* _grow,
            const void*     _rows)
{
    return tree_grow_as(_grow, _rows, 2.0);
}

// what only a tree knows of itself: a node is one deeper than its parent
static int32_t
tree_check(struct gt_grow*         _grow,
           const void*             _rows,
           const struct dj_tables* _made)
{
    const struct tree_node* nodes =
        (const struct tree_node*)_made->tables[0].rows;
    size_t                  i     = 0u;

    (void)_rows;

    for (i = 0u; i < _made->tables[0].count; ++i)
    {
        const int32_t above = (nodes[i].parent < 0)
                                  ? -1
                                  : nodes[nodes[i].parent].depth;

        if (nodes[i].depth != (above + 1))
        {
            return gt_grow_refuse(_grow, 1, "depth", (int64_t)i);
        }
    }

    return GT_OK;
}

static const struct gt_stem TREE =
{
    "test.tree", 1u, TREE_ROWS, 4u, (uint32_t)sizeof(struct tree_rows),
    NULL, 0u, TREE_GIVES, 2u, tree_grow, tree_check, NULL
};

static const struct gt_stem TREE_2 =
{
    "test.tree", 2u, TREE_ROWS, 4u, (uint32_t)sizeof(struct tree_rows),
    NULL, 0u, TREE_GIVES, 2u, tree_grow_2, tree_check, NULL
};

// 1.2    test.sum: needs a tree
//------------------------------------------------------------------------------

struct sum_total
{
    double  weight;
    int32_t count;
    int32_t deepest;
};

static const struct dj_field SUM_FIELDS[] =
{
    D_FIELD(struct sum_total, weight, D_FIELD_F64),
    D_FIELD(struct sum_total, count, D_FIELD_I32),
    D_FIELD(struct sum_total, deepest, D_FIELD_I32)
};

static const struct dj_record SUM_TOTAL = D_RECORD("total", struct sum_total,
                                                   SUM_FIELDS);

static const struct gt_need SUM_NEEDS[] =
{
    { "nodes", GT_SHAPE_TABLE, &TREE_NODE, 1 }
};

static const struct gt_gift SUM_GIVES[] =
{
    { "totals", GT_SHAPE_TABLE, &SUM_TOTAL }
};

static int32_t
sum_grow(struct gt_grow* _grow,
         const void*     _rows)
{
    size_t                  count = 0u;
    const struct tree_node* nodes =
        (const struct tree_node*)gt_grow_need_rows(_grow, "nodes", &count);
    struct sum_total*       total =
        (struct sum_total*)gt_grow_rows(_grow, "totals", 1u, NULL);
    size_t                  i     = 0u;

    (void)_rows;

    if (total == NULL)
    {
        return GT_ERR_BUDGET;
    }

    total->count = (int32_t)count;

    for (i = 0u; i < count; ++i)
    {
        total->weight += (double)nodes[i].weight;

        if (nodes[i].depth > total->deepest)
        {
            total->deepest = nodes[i].depth;
        }
    }

    return gt_grow_spend(_grow, (uint64_t)count);
}

static const struct gt_stem SUM =
{
    "test.sum", 1u, NULL, 0u, 0u, SUM_NEEDS, 1u, SUM_GIVES, 1u, sum_grow,
    NULL, NULL
};

// 1.3    test.echo: text in, text out; and a length, if asked
//------------------------------------------------------------------------------

struct echo_rows
{
    int32_t metres;  // whether it asks the scale
    int32_t times;
};

static const struct dj_row ECHO_ROWS[] =
{
    D_ROW_BOOL(struct echo_rows, metres, D_FIELD_I32, 0, "Lengths",
               "whether it asks for the scale"),
    D_ROW_INT(struct echo_rows, times, D_FIELD_I32, 1, 0, 1000, NULL, "Text",
              "how many times it says what it was given")
};

static const struct gt_need ECHO_NEEDS[] =
{
    { "in", GT_SHAPE_TEXT, NULL, 0 }
};

static const struct gt_gift ECHO_GIVES[] =
{
    { "out", GT_SHAPE_TEXT, NULL }
};

static int32_t
echo_grow(struct gt_grow* _grow,
          const void*     _rows)
{
    const struct echo_rows* rows   = (const struct echo_rows*)_rows;
    size_t                  length = 0u;
    const char*             text   = gt_grow_need_text(_grow, "in", &length);
    double                  metres = 0.0;
    int32_t                 status = GT_OK;
    int32_t                 i      = 0;

    if (rows->metres != 0)
    {
        status = gt_grow_scale(_grow, &metres);

        if (status != GT_OK)
        {
            return status;
        }
    }

    if (text == NULL)
    {
        return gt_grow_text(_grow, "out", "nothing", 7u, NULL);
    }

    for (i = 0; (status == GT_OK) && (i < rows->times); ++i)
    {
        status = gt_grow_text(_grow, "out", text, length, NULL);
    }

    return status;
}

static const struct gt_stem ECHO =
{
    "test.echo", 1u, ECHO_ROWS, 2u, (uint32_t)sizeof(struct echo_rows),
    ECHO_NEEDS, 1u, ECHO_GIVES, 1u, echo_grow, NULL, NULL
};

// 1.4    test.bad: makes what it should not
//------------------------------------------------------------------------------

struct bad_rows
{
    int32_t fault;
    int32_t unused;
};

struct bad_row
{
    int32_t        next;   // acyclic, in `rows`
    int32_t        other;  // a link into `rows`
    float          value;
    struct dj_span span;   // in `text`
};

static const char* const BAD_FAULTS[] =
{
    "none", "link", "ring", "span", "split", "utf8", "nan", "refuse",
    "quiet", "unknown"
};

static const struct dj_row BAD_ROWS[] =
{
    D_ROW_CHOICE(struct bad_rows, fault, D_FIELD_I32, BAD_FAULTS, 0, "Fault",
                 "what it makes wrongly")
};

static const struct dj_field BAD_FIELDS[] =
{
    D_FIELD_PARENT_IN(struct bad_row, next, D_FIELD_I32, "rows"),
    D_FIELD_LINK_TO(struct bad_row, other, D_FIELD_I32, "rows"),
    D_FIELD(struct bad_row, value, D_FIELD_F32),
    D_FIELD_SPAN_IN(struct bad_row, span, "text")
};

static const struct dj_record BAD_ROW = D_RECORD("row", struct bad_row,
                                                 BAD_FIELDS);

static const struct gt_gift BAD_GIVES[] =
{
    { "rows", GT_SHAPE_TABLE, &BAD_ROW },
    { "text", GT_SHAPE_TEXT,  NULL }
};

static int32_t
bad_grow(struct gt_grow* _grow,
         const void*     _rows)
{
    const struct bad_rows* rows = (const struct bad_rows*)_rows;
    struct bad_row*        made =
        (struct bad_row*)gt_grow_rows(_grow, "rows", 3u, NULL);

    if (made == NULL)
    {
        return GT_ERR_BUDGET;
    }

    // sound: 0 <- 1 <- 2, each linking to the last, over the text "aé"
    (void)gt_grow_text(_grow, "text", "a\xc3\xa9", 3u, NULL);
    made[0].next  = -1;
    made[1].next  = 0;
    made[2].next  = 1;
    made[0].other = 2;
    made[1].other = 2;
    made[2].other = -1;
    made[0].span.length = 1u;
    made[1].span.offset = 1u;
    made[1].span.length = 2u;
    made[2].span.offset = 3u;

    switch (rows->fault)
    {
        case 1:  made[1].other = 3;                              break;
        case 2:  made[0].next = 2;                               break;
        case 3:  made[2].span.length = 1u;                       break;
        case 4:  made[1].span.length = 1u;                       break;
        case 5:  (void)gt_grow_text(_grow, "text", "\xff", 1u, NULL); break;
        case 6:  made[2].value = (float)nan("");                 break;
        case 7:  return gt_grow_refuse(_grow, 42, "mood", 7);
        case 8:  return GT_ERR_EMPTY;
        case 9:  return (gt_grow_rows(_grow, "nowhere", 1u, NULL) == NULL)
                            ? (int32_t)GT_ERR_UNKNOWN
                            : (int32_t)GT_OK;
        default:                                                 break;
    }

    return GT_OK;
}

static const struct gt_stem BAD =
{
    "test.bad", 1u, BAD_ROWS, 1u, (uint32_t)sizeof(struct bad_rows), NULL,
    0u, BAD_GIVES, 2u, bad_grow, NULL, NULL
};

// 1.5    old: a stem with a hash of its own, as an old world has
//------------------------------------------------------------------------------

static const struct dj_field OLD_FIELDS[] =
{
    D_FIELD_AT("value", D_FIELD_U32, 0u, 1u)
};

static const struct dj_record OLD_CELL = D_RECORD_OF("cell", 4u, OLD_FIELDS);

static const struct gt_gift OLD_GIVES[] =
{
    { "cells", GT_SHAPE_TABLE, &OLD_CELL }
};

static int32_t
old_grow(struct gt_grow* _grow,
         const void*     _rows)
{
    uint32_t* cells = (uint32_t*)gt_grow_rows(_grow, "cells", 2u, NULL);

    (void)_rows;

    if (cells == NULL)
    {
        return GT_ERR_BUDGET;
    }

    cells[0] = 1u;
    cells[1] = 0x12345678u;

    return GT_OK;
}

// its rows and nothing else: no name, no version, no count
static void
old_hash(const struct dj_tables* _made,
         struct dj_hash*         _state)
{
    d_record_hash_rows(_state, _made->tables[0].record, _made->tables[0].rows,
                       _made->tables[0].count);

    return;
}

static const struct gt_stem OLD =
{
    "old", 1u, NULL, 0u, 0u, NULL, 0u, OLD_GIVES, 1u, old_grow, NULL, old_hash
};


//==============================================================================
// 2.  THE REGISTRY
//==============================================================================

// report
//   the session's last refusal.
static const struct gt_report*
report(const struct gt_session* _session)
{
    return gt_session_report(_session);
}

// is_text
//   whether a report's text is _text; a null is "".
static bool
is_text(const char* _got,
        const char* _text)
{
    return (strcmp((_got != NULL) ? _got : "", _text) == 0);
}

static void
test_registry(void)
{
    static const struct dj_field PADDED_FIELDS[] =
    {
        D_FIELD_AT("a", D_FIELD_U8, 0u, 1u),
        D_FIELD_AT("b", D_FIELD_U32, 4u, 1u)
    };
    static const struct dj_field LOST_FIELDS[] =
    {
        { "to", (uint32_t)D_FIELD_I32, 0u, 1u, (uint32_t)D_FIELD_LINK,
          "nowhere" }
    };
    static const struct dj_record PADDED = D_RECORD_OF("padded", 8u,
                                                       PADDED_FIELDS);
    static const struct dj_record LOST   = D_RECORD_OF("lost", 4u,
                                                       LOST_FIELDS);
    static const struct gt_gift   PADDED_GIVES[] =
    {
        { "rows", GT_SHAPE_TABLE, &PADDED }
    };
    static const struct gt_gift   LOST_GIVES[] =
    {
        { "rows", GT_SHAPE_TABLE, &LOST }
    };
    static const struct gt_gift   TWICE_GIVES[] =
    {
        { "rows", GT_SHAPE_TABLE, &OLD_CELL },
        { "rows", GT_SHAPE_TEXT,  NULL }
    };
    static const struct dj_row    WRONG_ROWS[] =
    {
        D_ROW_INT(struct echo_rows, times, D_FIELD_I32, 2000, 0, 1000, NULL,
                  "Text", "a default past its range")
    };
    static const struct gt_need   WRONG_NEEDS[] =
    {
        { "in", GT_SHAPE_TABLE, NULL, 0 }
    };
    struct gt_stem      stem;
    struct gt_session*  session = gt_session_new();
    uint32_t            count   = 0u;

    CHECK(session != NULL);
    CHECK(report(session)->status == GT_OK);
    CHECK(gt_session_stem_count(session) == 0u);
    CHECK(gt_session_stem(session, "test.tree", 0u) == NULL);

    CHECK(gt_session_register(session, &TREE) == GT_OK);
    CHECK(gt_session_register(session, &TREE_2) == GT_OK);
    CHECK(gt_session_register(session, &SUM) == GT_OK);
    CHECK(gt_session_register(session, &ECHO) == GT_OK);
    CHECK(gt_session_register(session, &BAD) == GT_OK);
    CHECK(gt_session_register(session, &OLD) == GT_OK);
    CHECK(gt_session_stem_count(session) == 6u);
    CHECK(gt_session_stem_at(session, 2u) == &SUM);
    CHECK(gt_session_stem_at(session, 6u) == NULL);

    // by name and version; 0 is the greatest
    CHECK(gt_session_stem(session, "test.tree", 1u) == &TREE);
    CHECK(gt_session_stem(session, "test.tree", 2u) == &TREE_2);
    CHECK(gt_session_stem(session, "test.tree", 0u) == &TREE_2);
    CHECK(gt_session_stem(session, "test.tree", 3u) == NULL);
    CHECK(gt_session_stem(session, "test.trees", 0u) == NULL);
    CHECK(gt_session_stem(session, "old", 0u) == &OLD);

    // a name and version once
    CHECK(gt_session_register(session, &TREE) == GT_ERR_NAME);
    CHECK(is_text(report(session)->stem, "test.tree"));
    CHECK(report(session)->amount == 1);
    CHECK(gt_session_register(session, NULL) == GT_ERR_ARGUMENT);

    // a name's form, and a version from 1
    stem      = ECHO;
    stem.name = "Test.echo";
    CHECK(gt_session_register(session, &stem) == GT_ERR_NAME);
    stem.name = "test..echo";
    CHECK(gt_session_register(session, &stem) == GT_ERR_NAME);
    stem.name = "a.b.c";
    CHECK(gt_session_register(session, &stem) == GT_ERR_NAME);
    stem.name = "test.echo ";
    CHECK(gt_session_register(session, &stem) == GT_ERR_NAME);
    stem.name = "";
    CHECK(gt_session_register(session, &stem) == GT_ERR_NAME);
    stem         = ECHO;
    stem.version = 0u;
    CHECK(gt_session_register(session, &stem) == GT_ERR_NAME);

    // nothing to grow by, or nothing given
    stem      = ECHO;
    stem.name = "test.other";
    stem.grow = NULL;
    CHECK(gt_session_register(session, &stem) == GT_ERR_ARGUMENT);
    stem            = ECHO;
    stem.name       = "test.other";
    stem.gift_count = 0u;
    CHECK(gt_session_register(session, &stem) == GT_ERR_ARGUMENT);

    // a table of rows that does not check: the row and its status
    stem      = ECHO;
    stem.name = "test.other";
    stem.rows = WRONG_ROWS;
    stem.row_count = 1u;
    CHECK(gt_session_register(session, &stem) == GT_ERR_SCHEMA);
    CHECK(report(session)->detail == (int32_t)D_ROW_TABLE_DEFAULT);
    CHECK(is_text(report(session)->what, "times"));
    stem           = ECHO;
    stem.name      = "test.other";
    stem.rows_size = 4u;
    CHECK(gt_session_register(session, &stem) == GT_ERR_SCHEMA);
    CHECK(report(session)->detail == (int32_t)D_ROW_TABLE_FIELD);

    // a gift whose record is padded; a link to no gift; a name twice
    stem            = OLD;
    stem.name       = "test.other";
    stem.gives      = PADDED_GIVES;
    CHECK(gt_session_register(session, &stem) == GT_ERR_SCHEMA);
    CHECK(report(session)->detail == 100 + (int32_t)D_TABLES_RECORD);
    CHECK(report(session)->amount == (int64_t)D_RECORD_GAP);
    CHECK(is_text(report(session)->what, "rows"));
    stem.gives = LOST_GIVES;
    CHECK(gt_session_register(session, &stem) == GT_ERR_SCHEMA);
    CHECK(report(session)->detail == 100 + (int32_t)D_TABLES_TARGET);
    stem.gives      = TWICE_GIVES;
    stem.gift_count = 2u;
    CHECK(gt_session_register(session, &stem) == GT_ERR_SCHEMA);
    CHECK(report(session)->detail == 100 + (int32_t)D_TABLES_NAME);

    // a need for a table with no record
    stem       = ECHO;
    stem.name  = "test.other";
    stem.needs = WRONG_NEEDS;
    CHECK(gt_session_register(session, &stem) == GT_ERR_SCHEMA);
    CHECK(report(session)->detail == 200);
    CHECK(is_text(report(session)->what, "in"));

    // none of the refused is registered
    CHECK(gt_session_stem_count(session) == 6u);
    CHECK(gt_session_stem(session, "test.other", 0u) == NULL);

    // the session's own rows are a table like any other
    CHECK(d_rows_check_table(gt_session_rows(&count), 4u,
                             sizeof(struct gt_session_values), NULL)
          == D_ROW_OK);
    CHECK(count == 4u);

    // each begins at its knob (config/c/cfg_budget.h)
    CHECK(gt_session_get(session)->budget_bytes ==
          (uint64_t)GT_CFG_BUDGET_BYTES);
    CHECK(gt_session_get(session)->budget_output ==
          (uint64_t)GT_CFG_BUDGET_OUTPUT);
    CHECK(gt_session_get(session)->budget_cells ==
          (uint64_t)GT_CFG_BUDGET_CELLS);
    CHECK(d_rows_check_table(gt_context_rows(&count), 2u,
                             sizeof(struct gt_context_values), NULL)
          == D_ROW_OK);
    CHECK(count == 2u);
    CHECK(gt_session_get(session)->budget_steps == 0u);
    CHECK(gt_session_set_int(session, "budget.steps", 500) == GT_OK);
    CHECK(gt_session_get(session)->budget_steps == 500u);
    CHECK(gt_session_set_int(session, "budget.steps", -1) == GT_ERR_ROW);
    CHECK(report(session)->detail == (int32_t)D_ROW_RANGE);
    CHECK(gt_session_set_int(session, "budget.time", 1) == GT_ERR_UNKNOWN);
    CHECK(is_text(report(session)->what, "budget.time"));

    gt_session_free(session);
    gt_session_free(NULL);

    return;
}


//==============================================================================
// 3.  INSTANCES AND GROWING
//==============================================================================

// session_with_stems
//   a session with every stem of this suite.
static struct gt_session*
session_with_stems(void)
{
    struct gt_session* session = gt_session_new();

    (void)gt_session_register(session, &TREE);
    (void)gt_session_register(session, &TREE_2);
    (void)gt_session_register(session, &SUM);
    (void)gt_session_register(session, &ECHO);
    (void)gt_session_register(session, &BAD);
    (void)gt_session_register(session, &OLD);

    return session;
}

// hashes
//   whether an instance has both hashes.
static bool
hashes(const struct gt_instance* _instance,
       uint32_t                  _hash32,
       uint64_t                  _hash64)
{
    uint32_t hash32 = 0u;
    uint64_t hash64 = 0u;

    return ( (gt_instance_hash(_instance, &hash32, &hash64) == GT_OK) &&
             (hash32 == _hash32)                                       &&
             (hash64 == _hash64) );
}

static void
test_instances(void)
{
    static const int32_t PARENTS[12] = { -1, 0, 0, 0, 2, 2, 4, 5, 1, 6, 3, 1 };
    struct gt_session*      session = session_with_stems();
    struct gt_context*      context = gt_context_new(session,
                                                     UINT64_C(0x5eed));
    struct gt_instance*     oak     = NULL;
    struct gt_instance*     ash     = NULL;
    struct gt_instance*     elm     = NULL;
    const struct tree_node* nodes   = NULL;
    const struct dj_record* record  = NULL;
    const char*             text    = NULL;
    size_t                  count   = 0u;
    size_t                  length  = 0u;
    uint32_t                hash32  = 0u;
    uint64_t                hash64  = 0u;

    CHECK(context != NULL);
    CHECK(gt_context_root_seed(context) == UINT64_C(0x5eed));
    CHECK(gt_context_count(context) == 0u);

    // a context of nothing has the hash of nothing
    CHECK(gt_context_hash(context, &hash32, &hash64) == GT_OK);
    CHECK(hash32 == 0x811c9dc5u);
    CHECK(hash64 == UINT64_C(0xcbf29ce484222325));

    // an instance: its seed is the root's at the count of draws
    oak = gt_context_add(context, "oak", "test.tree", 1u, NULL);
    CHECK(oak != NULL);
    CHECK(gt_instance_seed(oak) == UINT64_C(0x09f1fd9d03f0a9b4));
    CHECK(gt_context_draws(context) == 1u);
    CHECK(gt_instance_stem(oak) == &TREE);
    CHECK(gt_instance_parent(oak) == NULL);
    CHECK(strcmp(gt_instance_name(oak), "oak") == 0);
    CHECK(((const struct tree_rows*)gt_instance_values(oak))->count == 12);
    CHECK(!gt_instance_grown(oak));
    CHECK(gt_instance_made(oak) == NULL);
    CHECK(gt_instance_rows(oak, "nodes", &count, NULL) == NULL);
    CHECK(gt_instance_hash(oak, NULL, NULL) == GT_ERR_STATE);
    CHECK(gt_context_hash(context, NULL, NULL) == GT_ERR_STATE);
    CHECK(is_text(report(session)->instance, "oak"));

    // a name's form, and a name once; a stem that is registered
    CHECK(gt_context_add(context, "Oak", "test.tree", 1u, NULL) == NULL);
    CHECK(report(session)->status == GT_ERR_NAME);
    CHECK(gt_context_add(context, "o.k", "test.tree", 1u, NULL) == NULL);
    CHECK(gt_context_add(context, "", "test.tree", 1u, NULL) == NULL);
    CHECK(gt_context_add(context, "oak", "test.tree", 1u, NULL) == NULL);
    CHECK(report(session)->status == GT_ERR_NAME);
    CHECK(gt_context_add(context, "yew", "test.shrub", 0u, NULL) == NULL);
    CHECK(report(session)->status == GT_ERR_UNKNOWN);
    CHECK(is_text(report(session)->what, "test.shrub"));
    CHECK(gt_context_add(context, "yew", "test.tree", 9u, NULL) == NULL);

    // a refused instance draws no seed
    CHECK(gt_context_draws(context) == 1u);

    // grown: the model's tree, by both hashes
    CHECK(gt_context_grow(context) == GT_OK);
    CHECK(gt_instance_grown(oak));
    CHECK(hashes(oak, 0x5e33011cu, UINT64_C(0xda6495d1f3ae361c)));
    nodes = (const struct tree_node*)gt_instance_rows(oak, "nodes", &count,
                                                      &record);
    CHECK(count == 12u);
    CHECK(record == &TREE_NODE);

    for (count = 0u; (nodes != NULL) && (count < 12u); ++count)
    {
        CHECK(nodes[count].parent == PARENTS[count]);
    }

    text = gt_instance_text(oak, "labels", &length);
    CHECK(length == 26u);
    CHECK( (text != NULL) &&
           (memcmp(text, "n0n1n2n3n4n5n6n7n8n9n10n11", 26u) == 0) );
    CHECK( (nodes != NULL) &&
           (nodes[11].label.offset == 23u) &&
           (nodes[11].label.length == 3u) );
    CHECK(gt_instance_rows(oak, "labels", &count, NULL) == NULL);
    CHECK(gt_instance_text(oak, "nodes", &length) == NULL);
    CHECK(gt_instance_made(oak)->table_count == 1u);
    CHECK(gt_instance_made(oak)->text_count == 1u);

    // a context of one instance has that instance's hash
    CHECK(gt_context_hash(context, &hash32, &hash64) == GT_OK);
    CHECK(hash32 == 0x5e33011cu);
    CHECK(hash64 == UINT64_C(0xda6495d1f3ae361c));

    // a second, added after and named before: the second seed, and first
    // in the order of the names
    ash = gt_context_add(context, "ash", "test.tree", 1u, NULL);
    CHECK(gt_instance_seed(ash) == UINT64_C(0x553274161bbf8475));
    CHECK(gt_context_at(context, 0u) == ash);
    CHECK(gt_context_at(context, 1u) == oak);
    CHECK(gt_context_at(context, 2u) == NULL);
    CHECK(gt_context_find(context, "ash") == ash);
    CHECK(gt_context_find(context, "as") == NULL);
    CHECK(gt_instance_grown(oak));

    // rows: set as the row allows, refused as it refuses
    CHECK(gt_instance_set_int(ash, "count", 40) == GT_OK);
    CHECK(gt_instance_set_real(ash, "spread", 0.75) == GT_OK);
    CHECK(gt_instance_set_bool(ash, "labels", false) == GT_OK);
    CHECK(gt_instance_set_choice(ash, "shape", "lanky") == GT_OK);
    CHECK(gt_instance_set_int(ash, "count", 0) == GT_ERR_ROW);
    CHECK(report(session)->detail == (int32_t)D_ROW_RANGE);
    CHECK(is_text(report(session)->what, "count"));
    CHECK(is_text(report(session)->instance, "ash"));
    CHECK(is_text(report(session)->stem, "test.tree"));
    CHECK(gt_instance_set_real(ash, "spread", nan("")) == GT_ERR_ROW);
    CHECK(report(session)->detail == (int32_t)D_ROW_NAN);
    CHECK(gt_instance_set_choice(ash, "shape", "round") == GT_ERR_ROW);
    CHECK(report(session)->detail == (int32_t)D_ROW_CHOICE);
    CHECK(gt_instance_set_choice(ash, "shape", NULL) == GT_ERR_ROW);
    CHECK(gt_instance_set_real(ash, "count", 1.0) == GT_ERR_ROW);
    CHECK(report(session)->detail == (int32_t)D_ROW_KIND);
    CHECK(gt_instance_set_flags(ash, "count", 1u) == GT_ERR_ROW);
    CHECK(gt_instance_set_text(ash, "count", "x", 1u) == GT_ERR_ROW);
    CHECK(gt_instance_set_int(ash, "height", 3) == GT_ERR_UNKNOWN);
    CHECK(gt_instance_set_int(ash, NULL, 3) == GT_ERR_UNKNOWN);
    CHECK(((const struct tree_rows*)gt_instance_values(ash))->count == 40);

    CHECK(gt_context_grow(context) == GT_OK);
    CHECK(hashes(ash, 0x529b6b09u, UINT64_C(0x651f9369f442a609)));
    CHECK(hashes(oak, 0x5e33011cu, UINT64_C(0xda6495d1f3ae361c)));
    CHECK(gt_instance_text(ash, "labels", &length) != NULL);
    CHECK(length == 0u);

    // the context's hash: its instances' chained in the order of the names
    CHECK(gt_context_hash(context, &hash32, &hash64) == GT_OK);
    CHECK(hash32 == d_hash_chain32(0x529b6b09u, 0x5e33011cu));
    CHECK(hash64 == d_hash_chain64(UINT64_C(0x651f9369f442a609),
                                   UINT64_C(0xda6495d1f3ae361c)));

    // version 2 is another stem at the same seed: another result
    elm = gt_context_add(context, "elm", "test.tree", 0u, NULL);
    CHECK(gt_instance_stem(elm) == &TREE_2);
    gt_instance_set_seed(elm, gt_instance_seed(oak));
    CHECK(gt_context_grow(context) == GT_OK);
    CHECK(hashes(elm, 0x3b0c8ab6u, UINT64_C(0x30e142f07a5638f6)));
    CHECK(hashes(oak, 0x5e33011cu, UINT64_C(0xda6495d1f3ae361c)));

    // the other generator, for the whole context: every instance is to
    // grow again, and is the model's again
    CHECK(gt_context_set_choice(context, "random.generator", "pcg64")
          == GT_OK);
    CHECK(gt_context_get(context)->random_generator
          == (int32_t)D_RANDOM_PCG64);
    CHECK(!gt_instance_grown(oak));
    CHECK(gt_context_grow(context) == GT_OK);
    CHECK(hashes(oak, 0xebde20e2u, UINT64_C(0x5e00e90481d2e6e2)));
    CHECK(hashes(ash, 0xd3826b8bu, UINT64_C(0xfc4ca87bd1aa6d0b)));
    CHECK(hashes(elm, 0x72d54ad5u, UINT64_C(0xe5cde5041d35a935)));

    // one instance's own generator, read before the context's
    CHECK(gt_instance_set_generator(oak, "xoshiro256") == GT_OK);
    CHECK(gt_instance_generator(oak) == (int32_t)D_RANDOM_XOSHIRO256);
    CHECK(gt_instance_generator(ash) == (int32_t)D_RANDOM_PCG64);
    CHECK(!gt_instance_grown(oak));
    CHECK(gt_instance_grown(ash));
    CHECK(gt_context_grow(context) == GT_OK);
    CHECK(hashes(oak, 0x5e33011cu, UINT64_C(0xda6495d1f3ae361c)));
    CHECK(gt_instance_set_generator(oak, "dice") == GT_ERR_ROW);
    CHECK(gt_instance_set_generator(oak, NULL) == GT_OK);
    CHECK(gt_instance_generator(oak) == (int32_t)D_RANDOM_PCG64);
    CHECK(gt_context_set_choice(context, "random.generator", "dice")
          == GT_ERR_ROW);
    CHECK(gt_context_set_choice(context, "random.dice", "pcg64")
          == GT_ERR_UNKNOWN);

    // the count of draws is put back as a document would
    gt_context_set_draws(context, 0u);
    CHECK(gt_instance_seed(gt_context_add(context, "fir", "test.tree", 1u,
                                          NULL))
          == UINT64_C(0x09f1fd9d03f0a9b4));

    gt_session_free(session);

    return;
}


//==============================================================================
// 4.  NEEDS, ORDER AND WHAT GOES STALE
//==============================================================================

static void
test_needs(void)
{
    struct gt_session*      session = session_with_stems();
    struct gt_context*      context = gt_context_new(session, 7u);
    struct gt_instance*     sum     = NULL;
    struct gt_instance*     oak     = NULL;
    struct gt_instance*     one     = NULL;
    struct gt_instance*     two     = NULL;
    const struct sum_total* total   = NULL;
    const char*             text    = NULL;
    struct tree_node        given[2];
    size_t                  count   = 0u;
    size_t                  length  = 0u;
    uint32_t                before  = 0u;
    uint32_t                after   = 0u;

    // a need that must be met, unmet
    sum = gt_context_add(context, "a_sum", "test.sum", 0u, NULL);
    CHECK(gt_context_grow(context) == GT_ERR_NEED);
    CHECK(is_text(report(session)->what, "nodes"));
    CHECK(is_text(report(session)->instance, "a_sum"));

    // bound to a tree named after it: the tree is grown first all the same
    oak = gt_context_add(context, "oak", "test.tree", 1u, NULL);
    CHECK(gt_instance_bind(sum, "nodes", oak, "nodes") == GT_OK);
    CHECK(gt_context_grow(context) == GT_OK);
    total = (const struct sum_total*)gt_instance_rows(sum, "totals", &count,
                                                      NULL);
    CHECK(count == 1u);
    CHECK( (total != NULL) &&
           (total->count == 12) &&
           (total->deepest > 0) );
    CHECK(gt_instance_hash(sum, &before, NULL) == GT_OK);

    // the tree changes: what is bound to it is no longer grown
    CHECK(gt_instance_set_int(oak, "count", 30) == GT_OK);
    CHECK(!gt_instance_grown(oak));
    CHECK(!gt_instance_grown(sum));
    CHECK(gt_context_grow(context) == GT_OK);
    total = (const struct sum_total*)gt_instance_rows(sum, "totals", NULL,
                                                      NULL);
    CHECK( (total != NULL) &&
           (total->count == 30) );
    CHECK(gt_instance_hash(sum, &after, NULL) == GT_OK);
    CHECK(before != after);

    // what is bound to cannot be removed; what binds can
    CHECK(gt_context_remove(context, oak) == GT_ERR_NEED);
    CHECK(is_text(report(session)->instance, "a_sum"));
    CHECK(is_text(report(session)->what, "oak"));

    // a binding of another shape, or another record, or to nothing there
    CHECK(gt_instance_bind(sum, "nodes", oak, "labels") == GT_ERR_NEED);
    CHECK(gt_instance_bind(sum, "nodes", sum, "totals") == GT_ERR_NEED);
    CHECK(gt_instance_bind(sum, "nodes", oak, "leaves") == GT_ERR_UNKNOWN);
    CHECK(gt_instance_bind(sum, "leaves", oak, "nodes") == GT_ERR_UNKNOWN);
    CHECK(gt_instance_grown(sum));

    // given from outside in place of the binding
    memset(given, 0, sizeof(given));
    given[0].parent = -1;
    given[1].depth  = 5;
    given[1].weight = 0.5f;
    CHECK(gt_instance_give_rows(sum, "nodes", given, 2u) == GT_OK);
    CHECK(!gt_instance_grown(sum));
    CHECK(gt_context_remove(context, oak) == GT_OK);
    CHECK(gt_context_count(context) == 1u);
    CHECK(gt_context_grow(context) == GT_OK);
    total = (const struct sum_total*)gt_instance_rows(sum, "totals", NULL,
                                                      NULL);
    CHECK( (total != NULL)          &&
           (total->count == 2)      &&
           (total->deepest == 5)    &&
           (total->weight == 0.5) );

    // what is given is held to the hash's rule, and to the need's shape
    given[1].weight = (float)nan("");
    CHECK(gt_instance_give_rows(sum, "nodes", given, 2u) == GT_ERR_ARTIFACT);
    CHECK(report(session)->detail == (int32_t)D_TABLES_NAN);
    CHECK(report(session)->row == 1u);
    CHECK(report(session)->field == 2u);
    CHECK(gt_instance_give_text(sum, "nodes", "x", 1u) == GT_ERR_NEED);
    CHECK(gt_instance_grown(sum));

    // unbound again, it is unmet again
    CHECK(gt_instance_bind(sum, "nodes", NULL, NULL) == GT_OK);
    CHECK(gt_context_grow(context) == GT_ERR_NEED);
    CHECK(gt_context_remove(context, sum) == GT_OK);

    // text: a need that may go unmet, given, and bound
    one = gt_context_add(context, "one", "test.echo", 0u, NULL);
    two = gt_context_add(context, "two", "test.echo", 0u, one);
    CHECK(gt_instance_parent(two) == one);
    CHECK(gt_context_grow(context) == GT_OK);
    text = gt_instance_text(one, "out", &length);
    CHECK( (length == 7u) &&
           (memcmp(text, "nothing", 7u) == 0) );

    CHECK(gt_instance_give_text(one, "in", "h\xc3\xa9!", 4u) == GT_OK);
    CHECK(gt_instance_give_rows(one, "in", given, 1u) == GT_ERR_NEED);
    CHECK(gt_instance_give_text(one, "in", "\xc3", 1u) == GT_ERR_ARTIFACT);
    CHECK(report(session)->detail == (int32_t)D_TABLES_UTF8);
    CHECK(gt_instance_set_int(two, "times", 3) == GT_OK);
    CHECK(gt_instance_bind(two, "in", one, "out") == GT_OK);
    CHECK(gt_context_grow(context) == GT_OK);
    text = gt_instance_text(two, "out", &length);
    CHECK( (length == 12u) &&
           (memcmp(text, "h\xc3\xa9!h\xc3\xa9!h\xc3\xa9!", 12u) == 0) );

    // a child goes stale with its parent, bound or not
    CHECK(gt_instance_bind(two, "in", NULL, NULL) == GT_OK);
    CHECK(gt_context_grow(context) == GT_OK);
    CHECK(gt_instance_set_int(one, "times", 2) == GT_OK);
    CHECK(!gt_instance_grown(two));
    CHECK(gt_context_remove(context, one) == GT_ERR_NEED);

    // text of no bytes is given, and is not "unmet"
    CHECK(gt_instance_give_text(two, "in", "", 0u) == GT_OK);
    CHECK(gt_context_grow(context) == GT_OK);
    text = gt_instance_text(two, "out", &length);
    CHECK( (text != NULL) &&
           (length == 0u) );

    // a ring of needs is refused, and named
    CHECK(gt_instance_bind(one, "in", two, "out") == GT_OK);
    CHECK(gt_context_grow(context) == GT_ERR_CYCLE);
    CHECK(is_text(report(session)->instance, "one"));
    CHECK(gt_instance_bind(one, "in", one, "out") == GT_ERR_NEED);
    CHECK(gt_instance_bind(one, "in", NULL, NULL) == GT_OK);
    CHECK(gt_context_grow(context) == GT_OK);

    // the scale: unset, a length is refused; set on the context, or nearer
    CHECK(gt_instance_set_bool(two, "metres", true) == GT_OK);
    CHECK(gt_context_grow(context) == GT_ERR_STATE);
    CHECK(is_text(report(session)->what, "scale"));
    CHECK(is_text(report(session)->instance, "two"));
    CHECK(gt_context_set_real(context, "scale", 2.5) == GT_OK);
    CHECK(gt_context_grow(context) == GT_OK);
    {
        double metres = 0.0;

        CHECK(gt_instance_scale(two, &metres) == GT_OK);
        CHECK(metres == 2.5);
        CHECK(gt_instance_set_scale(one, 10.0) == GT_OK);
        CHECK(gt_instance_scale(two, &metres) == GT_OK);
        CHECK(metres == 10.0);
        CHECK(!gt_instance_grown(two));
        CHECK(gt_instance_set_scale(one, -1.0) == GT_ERR_ROW);
        CHECK(gt_instance_set_scale(one, nan("")) == GT_ERR_ROW);
        CHECK(gt_instance_set_scale(one, 0.0) == GT_OK);
        CHECK(gt_instance_scale(two, &metres) == GT_OK);
        CHECK(metres == 2.5);
        CHECK(gt_context_set_real(context, "scale", -2.0) == GT_ERR_ROW);
        CHECK(gt_context_set_real(context, "size", 2.0) == GT_ERR_UNKNOWN);
    }

    gt_session_free(session);

    return;
}


//==============================================================================
// 5.  WHAT IS MADE IS CHECKED
//==============================================================================

static void
test_artifacts(void)
{
    struct gt_session*  session = session_with_stems();
    struct gt_context*  context = gt_context_new(session, 1u);
    struct gt_instance* bad     = gt_context_add(context, "bad", "test.bad",
                                                 0u, NULL);
    struct gt_instance* old     = NULL;
    struct dj_hash      bytes;
    uint32_t            hash32  = 0u;
    uint64_t            hash64  = 0u;
    static const struct
    {
        const char* fault;
        int32_t     status;
        int32_t     detail;
        const char* what;
        uint64_t    row;
        uint32_t    field;
    } FAULTS[] =
    {
        { "link",    GT_ERR_ARTIFACT, (int32_t)D_TABLES_LINK, "rows", 1u, 1u },
        { "ring",    GT_ERR_ARTIFACT, (int32_t)D_TABLES_RING, "rows", 0u, 0u },
        { "span",    GT_ERR_ARTIFACT, (int32_t)D_TABLES_SPAN, "rows", 2u, 3u },
        { "split",   GT_ERR_ARTIFACT, (int32_t)D_TABLES_SPAN, "rows", 1u, 3u },
        { "utf8",    GT_ERR_ARTIFACT, (int32_t)D_TABLES_UTF8, "text", 3u, 0u },
        { "nan",     GT_ERR_ARTIFACT, (int32_t)D_TABLES_NAN,  "rows", 2u, 2u },
        { "refuse",  GT_ERR_STEM,     42,                     "mood", 0u, 0u },
        { "quiet",   GT_ERR_EMPTY,    0,                      "",     0u, 0u },
        { "unknown", GT_ERR_UNKNOWN,  0,                      "nowhere", 0u,
          0u }
    };
    uint32_t f = 0u;

    // sound as it stands
    CHECK(gt_context_grow(context) == GT_OK);
    CHECK(gt_instance_grown(bad));

    // each fault: refused by its key, with where; nothing is kept of it
    for (f = 0u; f < (uint32_t)(sizeof(FAULTS) / sizeof(FAULTS[0])); ++f)
    {
        CHECK(gt_instance_set_choice(bad, "fault", FAULTS[f].fault) == GT_OK);
        CHECK(gt_context_grow(context) == FAULTS[f].status);
        CHECK(report(session)->status == FAULTS[f].status);
        CHECK(report(session)->detail == FAULTS[f].detail);
        CHECK(is_text(report(session)->what, FAULTS[f].what));
        CHECK(is_text(report(session)->instance, "bad"));
        CHECK(is_text(report(session)->stem, "test.bad"));

        if (FAULTS[f].status == GT_ERR_ARTIFACT)
        {
            CHECK(report(session)->row == FAULTS[f].row);
            CHECK(report(session)->field == FAULTS[f].field);
        }

        CHECK(!gt_instance_grown(bad));
        CHECK(gt_instance_made(bad) == NULL);
        CHECK(gt_session_spent(session, GT_BUDGET_OUTPUT) == 0u);
    }

    CHECK(report(session)->amount == 0);
    CHECK(gt_instance_set_choice(bad, "fault", "refuse") == GT_OK);
    CHECK(gt_context_grow(context) == GT_ERR_STEM);
    CHECK(report(session)->amount == 7);

    // sound again, and grown again
    CHECK(gt_instance_set_choice(bad, "fault", "none") == GT_OK);
    CHECK(gt_context_grow(context) == GT_OK);
    CHECK(gt_session_spent(session, GT_BUDGET_OUTPUT) == (3u * 20u) + 3u);
    CHECK(gt_context_remove(context, bad) == GT_OK);
    CHECK(gt_session_spent(session, GT_BUDGET_OUTPUT) == 0u);

    // a stem with a hash of its own keeps it: its rows' bytes and no more,
    // and a context of it alone has that hash
    old = gt_context_add(context, "old", "old", 0u, NULL);
    CHECK(gt_context_grow(context) == GT_OK);
    d_hash_start(&bytes);
    d_hash_u32(&bytes, 1u);
    d_hash_u32(&bytes, 0x12345678u);
    CHECK(hashes(old, d_hash_value32(&bytes), d_hash_value64(&bytes)));
    CHECK(gt_context_hash(context, &hash32, &hash64) == GT_OK);
    CHECK(hash32 == d_hash_value32(&bytes));
    CHECK(hash64 == d_hash_value64(&bytes));

    gt_session_free(session);

    return;
}


//==============================================================================
// 6.  BUDGETS, AND WHAT A SESSION HOLDS
//==============================================================================

static void
test_budgets(void)
{
    struct gt_session*  session = session_with_stems();
    struct gt_session*  other   = session_with_stems();
    struct gt_context*  context = NULL;
    struct gt_context*  theirs  = NULL;
    struct gt_instance* a       = NULL;
    struct gt_instance* b       = NULL;
    uint64_t            empty   = 0u;
    uint64_t            held    = 0u;
    uint32_t            first   = 0u;
    uint32_t            second  = 0u;

    // what a session holds with no context left: its list of them stays
    gt_context_free(gt_context_new(session, 0u));
    empty = gt_session_spent(session, GT_BUDGET_BYTES);

    // steps: one growing's work. Two trees of twelve cost 24; with 20 the
    // first by name is grown and the second is refused, whichever was added
    // first
    context = gt_context_new(session, 3u);
    b       = gt_context_add(context, "b", "test.tree", 1u, NULL);
    a       = gt_context_add(context, "a", "test.tree", 1u, NULL);
    CHECK(gt_session_set_int(session, "budget.steps", 20) == GT_OK);
    CHECK(gt_context_grow(context) == GT_ERR_BUDGET);
    CHECK(is_text(report(session)->what, "budget.steps"));
    CHECK(is_text(report(session)->instance, "b"));
    CHECK(is_text(report(session)->stem, "test.tree"));
    CHECK(gt_instance_grown(a));
    CHECK(!gt_instance_grown(b));
    CHECK(gt_session_spent(session, GT_BUDGET_STEPS) == 21u);

    // the count begins again with each growing: b alone fits
    CHECK(gt_context_grow(context) == GT_OK);
    CHECK(gt_instance_grown(b));
    CHECK(gt_session_spent(session, GT_BUDGET_STEPS) == 12u);
    CHECK(gt_session_set_int(session, "budget.steps", 0) == GT_OK);

    // output: what instances have made. A tree of twelve is 240 bytes of
    // nodes and 26 of labels; one of twenty would pass 600 at the label of
    // its fifteenth node, three bytes
    CHECK(gt_session_spent(session, GT_BUDGET_OUTPUT) == 2u * 266u);
    CHECK(gt_session_set_int(session, "budget.output", 600) == GT_OK);
    CHECK(gt_instance_set_int(a, "count", 20) == GT_OK);
    CHECK(gt_session_spent(session, GT_BUDGET_OUTPUT) == 266u);
    CHECK(gt_context_grow(context) == GT_ERR_BUDGET);
    CHECK(is_text(report(session)->what, "budget.output"));
    CHECK(is_text(report(session)->instance, "a"));
    CHECK(report(session)->amount == 3);
    CHECK(!gt_instance_grown(a));
    CHECK(gt_instance_grown(b));
    CHECK(gt_session_spent(session, GT_BUDGET_OUTPUT) == 266u);
    CHECK(gt_session_set_int(session, "budget.output", 0) == GT_OK);
    CHECK(gt_context_grow(context) == GT_OK);

    // bytes: what the session holds. A bound under what a large tree needs
    // refuses its growing, and names the instance
    held = gt_session_spent(session, GT_BUDGET_BYTES);
    CHECK(held > empty);
    CHECK(gt_session_set_int(session, "budget.bytes", (int64_t)held + 4096)
          == GT_OK);
    CHECK(gt_instance_set_int(a, "count", 5000) == GT_OK);
    CHECK(gt_context_grow(context) == GT_ERR_BUDGET);
    CHECK(is_text(report(session)->what, "budget.bytes"));
    CHECK(is_text(report(session)->instance, "a"));
    CHECK(!gt_instance_grown(a));
    CHECK(gt_context_add(context, "c", "test.tree", 1u, NULL) != NULL);
    CHECK(gt_session_set_int(session, "budget.bytes", 1) == GT_OK);
    CHECK(gt_context_add(context, "d", "test.tree", 1u, NULL) == NULL);
    CHECK(report(session)->status == GT_ERR_BUDGET);
    CHECK(gt_context_new(session, 1u) == NULL);
    CHECK(gt_session_set_int(session, "budget.bytes", 0) == GT_OK);
    CHECK(gt_context_grow(context) == GT_OK);
    CHECK(gt_session_spent(session, 9) == 0u);

    // cells: what one growing makes, counted before each is made. Trees of
    // 4,999 and 8 nodes to grow: with 5,000 the first by name is grown and
    // the second refused at its second cell, which is not counted
    CHECK(gt_instance_set_int(a, "count", 4999) == GT_OK);
    CHECK(gt_instance_set_int(b, "count", 8) == GT_OK);
    CHECK(gt_session_set_int(session, "budget.cells", 5000) == GT_OK);
    CHECK(gt_context_grow(context) == GT_ERR_BUDGET);
    CHECK(is_text(report(session)->what, "budget.cells"));
    CHECK(is_text(report(session)->instance, "b"));
    CHECK(report(session)->amount == 1);
    CHECK(gt_instance_grown(a));
    CHECK(!gt_instance_grown(b));
    CHECK(gt_session_spent(session, GT_BUDGET_CELLS) == 5000u);

    // and the count begins again with each growing
    CHECK(gt_context_grow(context) == GT_OK);
    CHECK(gt_session_spent(session, GT_BUDGET_CELLS) == 8u);
    CHECK(gt_session_set_int(session, "budget.cells", 0) == GT_OK);

    // a context given back gives back all it held
    gt_context_free(context);
    gt_context_free(NULL);
    CHECK(gt_session_spent(session, GT_BUDGET_BYTES) == empty);
    CHECK(gt_session_spent(session, GT_BUDGET_OUTPUT) == 0u);

    // two sessions never meet: a budget of one is no budget of the other,
    // and the same asked of each gives the same
    CHECK(gt_session_set_int(session, "budget.steps", 5) == GT_OK);
    context = gt_context_new(session, 99u);
    theirs  = gt_context_new(other, 99u);
    a       = gt_context_add(context, "a", "test.tree", 1u, NULL);
    b       = gt_context_add(theirs, "a", "test.tree", 1u, NULL);
    CHECK(gt_context_grow(context) == GT_ERR_BUDGET);
    CHECK(report(other)->status == GT_OK);
    CHECK(gt_context_grow(theirs) == GT_OK);
    CHECK(gt_instance_hash(b, &second, NULL) == GT_OK);
    CHECK(gt_session_set_int(session, "budget.steps", 0) == GT_OK);
    CHECK(gt_context_grow(context) == GT_OK);
    CHECK(gt_instance_hash(a, &first, NULL) == GT_OK);
    CHECK(first == second);
    CHECK(gt_instance_seed(b) == d_random_seed_at(99u, 0u));

    // and one is whole after the other is gone
    gt_session_free(session);
    CHECK(gt_session_stem_count(other) == 6u);
    CHECK(gt_instance_grown(b));
    CHECK(gt_instance_hash(b, &second, NULL) == GT_OK);
    CHECK(first == second);

    gt_session_free(other);

    return;
}


int
main(void)
{
    test_registry();
    test_instances();
    test_needs();
    test_artifacts();
    test_budgets();

    printf("passed: %d   failed: %d\n", g_passed, g_failed);

    return (g_failed == 0) ? 0 : 1;
}
