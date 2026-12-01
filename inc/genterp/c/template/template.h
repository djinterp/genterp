/*******************************************************************************
* genterp [c]                                                         template.h
*
*   Templates as text, in uxoxo's form (uxoxo's res/uxo.abnf): a node is a
* name, then `key=value` attributes, then optionally its children in braces;
* `?name` is a hole; `#` starts a comment where an item or a key could begin,
* so `color=#ff8800` is a value. Values are kept as text, and read as a truth
* value, an integer or a real where one is asked for.
*
*     course name=math title="Mathematics" {
*         unit name=counting difficulty=0.05 {
*             lesson name=count title="Counting to 100"
*         }
*         edge from=counting to=operations
*     }
*
*   Which element types exist and what they mean is not this reader's: it is
* the graph mapping's (graph/graph.h), which a djin configures.
*
*
* path:      /inc/genterp/c/template/template.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.11.10
*                                                            revised: 2026.11.10
*******************************************************************************/

#ifndef GENTERP_C_TEMPLATE_H
#define GENTERP_C_TEMPLATE_H 1

/*
TABLE OF CONTENTS
=================
1.  THE TREE
    --------
    1.  gt_tattr
    2.  gt_tnode
    3.  gt_template
2.  READING
    -------
    1.  Reading a document
    2.  Reading attributes
*/

// std
#include <stddef.h>  // size_t
// genterp
#include "../genterp.h"       // framework root
#include "../core/arena.h"    // gt_arena
// re_std
#include <re_std/c/cstdint/dstdint.h>  // int32_t, int64_t, uint32_t


D_EXTERN_C_BEGIN


//==============================================================================
// 1.  THE TREE
//==============================================================================


// 1.1    gt_tattr
//------------------------------------------------------------------------------
// 1.1.1
// gt_tattr
//   struct: one attribute, its value as written (quotes and escapes undone).
struct gt_tattr
{
    const char* key;
    const char* value;
    uint32_t    quoted;  // 1 when the value was a quoted string
    uint32_t    reserved;
};

// 1.2    gt_tnode
//------------------------------------------------------------------------------
// 1.2.1
// gt_tnode
//   struct: one node. Siblings are linked in document order.
struct gt_tnode
{
    const char*      type;        // its name: "unit"; a hole's name
    struct gt_tattr* attrs;
    struct gt_tnode* parent;      // null for the document's own root
    struct gt_tnode* first;       // first child
    struct gt_tnode* last;        // last child
    struct gt_tnode* next;        // next sibling
    uint32_t         attr_count;
    uint32_t         child_count;
    uint32_t         line;        // where it starts, from 1
    uint32_t         column;
    uint32_t         index;       // document order, from 0
    uint32_t         hole;        // 1 for `?name`
};

// 1.3    gt_template
//------------------------------------------------------------------------------
// 1.3.1
// gt_template
//   struct: a read document: a synthetic root (type "") whose children are
// the document's items, and the error that stopped a read.
struct gt_template
{
    struct gt_arena  arena;
    struct gt_tnode* root;
    uint32_t         node_count;
    int32_t          status;        // GT_OK or GT_ERR_PARSE / _MEMORY
    uint32_t         error_line;
    uint32_t         error_column;
    char             error[160];
};


//==============================================================================
// 2.  READING
//==============================================================================


// 2.1    Reading a document
//------------------------------------------------------------------------------

/**
 * @brief Reads a document.
 *
 * @param[out] _template  the tree; free it with gt_template_free, read or
 *                        not.
 * @param[in]  _text      the text; need not end in a NUL.
 * @param[in]  _size      its length.
 * @return GT_OK; GT_ERR_PARSE with error, error_line and error_column set;
 *         GT_ERR_MEMORY.
 */
int32_t gt_template_read(struct gt_template* _template,
                         const char*         _text,
                         size_t              _size);

// gives a template's memory back
void    gt_template_free(struct gt_template* _template);

// 2.2    Reading attributes
//------------------------------------------------------------------------------

// an attribute's text, or null
const char* gt_tnode_attr(const struct gt_tnode* _node,
                          const char*            _key);
// an attribute read as a real; _fallback when absent or not one
double      gt_tnode_real(const struct gt_tnode* _node,
                          const char*            _key,
                          double                 _fallback);
// an attribute read as an integer; _fallback when absent or not one
int64_t     gt_tnode_int(const struct gt_tnode* _node,
                         const char*            _key,
                         int64_t                _fallback);
// an attribute read as a truth value ("true", "false", "1", "0", "yes",
// "no", "on", "off"); _fallback when absent or not one
int32_t     gt_tnode_bool(const struct gt_tnode* _node,
                          const char*            _key,
                          int32_t                _fallback);


D_EXTERN_C_END


#endif  // GENTERP_C_TEMPLATE_H
