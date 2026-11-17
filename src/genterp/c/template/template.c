/*******************************************************************************
* genterp [c]                                                         template.c
*
*   A recursive-descent reader for uxoxo's template text. Nodes and their
* text live in the template's arena; a node's attributes are gathered in a
* scratch vector and copied there once its list is known.
*
*
* path:      /src/genterp/c/template/template.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.11.10
*                                                            revised: 2026.11.10
*******************************************************************************/

// corresponding header
#include "../../../../inc/genterp/c/template/template.h"

// std
#include <stdio.h>   // snprintf
#include <stdlib.h>  // strtoll
#include <string.h>  // memcpy, strcmp, strlen
// djinterp
#include <djinterp/c/modules/math/decimal.h>  // d_math_decimal_to_d


//==============================================================================
// 1.  THE READER
//==============================================================================

struct gt_internal_reader
{
    struct gt_template* tpl;
    const char*         text;
    size_t              size;
    size_t              at;
    uint32_t            line;
    uint32_t            column;
    struct gt_vec       attrs;  // scratch: struct gt_tattr
};

static int
gt_internal_reader_peek(const struct gt_internal_reader* _r)
{
    return (_r->at < _r->size) ? (unsigned char)_r->text[_r->at] : -1;
}

static void
gt_internal_reader_step(struct gt_internal_reader* _r)
{
    if (_r->text[_r->at] == '\n')
    {
        ++_r->line;
        _r->column = 1u;
    }
    else
    {
        ++_r->column;
    }

    ++_r->at;

    return;
}

static int32_t
gt_internal_reader_fail(struct gt_internal_reader* _r,
                        const char*                _message)
{
    struct gt_template* t = _r->tpl;

    if (t->status == GT_OK)
    {
        t->status       = GT_ERR_PARSE;
        t->error_line   = _r->line;
        t->error_column = _r->column;
        snprintf(t->error, sizeof(t->error), "line %u, column %u: %s",
                 (unsigned)_r->line, (unsigned)_r->column, _message);
    }

    return GT_ERR_PARSE;
}

static int
gt_internal_is_name_char(int _c)
{
    return ( (_c >= 'a') && (_c <= 'z') ) ||
           ( (_c >= 'A') && (_c <= 'Z') ) ||
           ( (_c >= '0') && (_c <= '9') ) ||
           (_c == '_')                    ||
           (_c == '.')                    ||
           (_c == '-');
}

static int
gt_internal_is_bare_char(int _c)
{
    return (_c > 0x20) && (_c != '"') && (_c != '{') && (_c != '}') &&
           (_c != 0x7f);
}

// skips space, line breaks and comments; a comment is only where an item or a
// key could begin, which is wherever this is called
static void
gt_internal_reader_skip(struct gt_internal_reader* _r)
{
    for (;;)
    {
        const int c = gt_internal_reader_peek(_r);

        if ( (c == ' ')  ||
             (c == '\t') ||
             (c == '\r') ||
             (c == '\n') )
        {
            gt_internal_reader_step(_r);
        }
        else if (c == '#')
        {
            while ( (gt_internal_reader_peek(_r) != -1) &&
                    (gt_internal_reader_peek(_r) != '\n') )
            {
                gt_internal_reader_step(_r);
            }
        }
        else
        {
            return;
        }
    }
}

static const char*
gt_internal_reader_name(struct gt_internal_reader* _r)
{
    const size_t start = _r->at;

    while (gt_internal_is_name_char(gt_internal_reader_peek(_r)))
    {
        gt_internal_reader_step(_r);
    }

    if (_r->at == start)
    {
        return NULL;
    }

    return gt_arena_strndup(&_r->tpl->arena, _r->text + start, _r->at - start);
}

/*
gt_internal_reader_string
  A quoted value: escapes are \" \\ \n \t. The unescaped text is never longer
than the quoted, so it is written over a copy in one pass.
*/
static const char*
gt_internal_reader_string(struct gt_internal_reader* _r)
{
    gt_internal_reader_step(_r);  // the opening quote

    const size_t start = _r->at;

    while ( (gt_internal_reader_peek(_r) != -1) &&
            (gt_internal_reader_peek(_r) != '"') )
    {
        if ( (gt_internal_reader_peek(_r) == '\\') &&
             (_r->at + 1u < _r->size) )
        {
            gt_internal_reader_step(_r);
        }

        gt_internal_reader_step(_r);
    }

    if (gt_internal_reader_peek(_r) != '"')
    {
        gt_internal_reader_fail(_r, "a quoted value has no closing quote");

        return NULL;
    }

    char* out = gt_arena_strndup(&_r->tpl->arena, _r->text + start,
                                 _r->at - start);

    gt_internal_reader_step(_r);  // the closing quote

    if (out == NULL)
    {
        return NULL;
    }

    size_t w = 0u;

    for (size_t i = 0u; out[i] != '\0'; ++i)
    {
        if ( (out[i] == '\\') &&
             (out[i + 1u] != '\0') )
        {
            ++i;
            out[w++] = (out[i] == 'n') ? '\n'
                     : (out[i] == 't') ? '\t'
                                       : out[i];
        }
        else
        {
            out[w++] = out[i];
        }
    }

    out[w] = '\0';

    return out;
}

static int32_t gt_internal_reader_items(struct gt_internal_reader* _r,
                                        struct gt_tnode*           _parent,
                                        int                        _braced);

static struct gt_tnode*
gt_internal_reader_new_node(struct gt_internal_reader* _r,
                            struct gt_tnode*           _parent,
                            const char*                _type)
{
    struct gt_tnode* n = (struct gt_tnode*)gt_arena_zalloc(&_r->tpl->arena,
                                                           sizeof(*n));

    if (n == NULL)
    {
        return NULL;
    }

    n->type   = _type;
    n->parent = _parent;
    n->index  = _r->tpl->node_count++;

    if (_parent != NULL)
    {
        if (_parent->last != NULL)
        {
            _parent->last->next = n;
        }
        else
        {
            _parent->first = n;
        }

        _parent->last = n;
        ++_parent->child_count;
    }

    return n;
}

/*
gt_internal_reader_node
  name, then attributes while the next word is followed by '=', then a braced
list of children. A word not followed by '=' is the next item, which belongs
to the parent: a node without braces ends where its attributes do.
*/
static int32_t
gt_internal_reader_node(struct gt_internal_reader* _r,
                        struct gt_tnode*           _parent)
{
    const uint32_t line   = _r->line;
    const uint32_t column = _r->column;
    const int      hole   = (gt_internal_reader_peek(_r) == '?');

    if (hole)
    {
        gt_internal_reader_step(_r);
    }

    const char* type = gt_internal_reader_name(_r);

    if (type == NULL)
    {
        return gt_internal_reader_fail(_r, "expected an element name");
    }

    struct gt_tnode* node = gt_internal_reader_new_node(_r, _parent, type);

    if (node == NULL)
    {
        return GT_ERR_MEMORY;
    }

    node->line   = line;
    node->column = column;
    node->hole   = hole ? 1u : 0u;

    if (hole)
    {
        return GT_OK;
    }

    const uint32_t first_attr = _r->attrs.count;

    for (;;)
    {
        gt_internal_reader_skip(_r);

        // look ahead: a name followed by '=' is an attribute
        size_t probe = _r->at;

        while ( (probe < _r->size) &&
                gt_internal_is_name_char((unsigned char)_r->text[probe]) )
        {
            ++probe;
        }

        if ( (probe == _r->at)      ||
             (probe >= _r->size)    ||
             (_r->text[probe] != '=') )
        {
            break;
        }

        const char* key = gt_internal_reader_name(_r);

        gt_internal_reader_step(_r);  // '='

        const int   c      = gt_internal_reader_peek(_r);
        const char* value  = NULL;
        uint32_t    quoted = 0u;

        if (c == '"')
        {
            value  = gt_internal_reader_string(_r);
            quoted = 1u;
        }
        else
        {
            const size_t start = _r->at;

            while (gt_internal_is_bare_char(gt_internal_reader_peek(_r)))
            {
                gt_internal_reader_step(_r);
            }

            if (_r->at == start)
            {
                return gt_internal_reader_fail(_r,
                                               "an attribute has no value");
            }

            value = gt_arena_strndup(&_r->tpl->arena, _r->text + start,
                                     _r->at - start);
        }

        if ( (key == NULL) ||
             (value == NULL) )
        {
            return (_r->tpl->status != GT_OK) ? _r->tpl->status
                                              : GT_ERR_MEMORY;
        }

        struct gt_tattr* a = (struct gt_tattr*)gt_vec_push(&_r->attrs);

        if (a == NULL)
        {
            return GT_ERR_MEMORY;
        }

        a->key    = key;
        a->value  = value;
        a->quoted = quoted;
    }

    // move this node's attributes from the scratch vector into the arena
    node->attr_count = _r->attrs.count - first_attr;

    if (node->attr_count > 0u)
    {
        node->attrs = (struct gt_tattr*)gt_arena_alloc(
                          &_r->tpl->arena,
                          sizeof(struct gt_tattr) * node->attr_count);

        if (node->attrs == NULL)
        {
            return GT_ERR_MEMORY;
        }

        memcpy(node->attrs, gt_vec_at(&_r->attrs, first_attr),
               sizeof(struct gt_tattr) * node->attr_count);
    }

    _r->attrs.count = first_attr;

    if (gt_internal_reader_peek(_r) == '{')
    {
        gt_internal_reader_step(_r);

        return gt_internal_reader_items(_r, node, 1);
    }

    return GT_OK;
}

static int32_t
gt_internal_reader_items(struct gt_internal_reader* _r,
                         struct gt_tnode*           _parent,
                         int                        _braced)
{
    for (;;)
    {
        gt_internal_reader_skip(_r);

        const int c = gt_internal_reader_peek(_r);

        if (c == -1)
        {
            return _braced ? gt_internal_reader_fail(_r, "a '{' is not closed")
                           : GT_OK;
        }

        if (c == '}')
        {
            if (!_braced)
            {
                return gt_internal_reader_fail(_r, "a '}' closes nothing");
            }

            gt_internal_reader_step(_r);

            return GT_OK;
        }

        if ( (c != '?') &&
             (!gt_internal_is_name_char(c)) )
        {
            return gt_internal_reader_fail(_r, "expected an element name");
        }

        const int32_t status = gt_internal_reader_node(_r, _parent);

        if (status != GT_OK)
        {
            return status;
        }
    }
}

int32_t
gt_template_read(struct gt_template* _template,
                 const char*         _text,
                 size_t              _size)
{
    if ( (_template == NULL) ||
         ( (_text == NULL) &&
           (_size != 0u) ) )
    {
        return GT_ERR_ARGUMENT;
    }

    memset(_template, 0, sizeof(*_template));
    gt_arena_init(&_template->arena, 64u * 1024u);

    struct gt_internal_reader r;

    r.tpl    = _template;
    r.text   = _text;
    r.size   = _size;
    r.at     = 0u;
    r.line   = 1u;
    r.column = 1u;
    gt_vec_init(&r.attrs, (uint32_t)sizeof(struct gt_tattr));

    _template->root = gt_internal_reader_new_node(&r, NULL, "");

    int32_t status = (_template->root == NULL)
                         ? GT_ERR_MEMORY
                         : gt_internal_reader_items(&r, _template->root, 0);

    gt_vec_free(&r.attrs);

    if ( (status == GT_ERR_MEMORY) &&
         (_template->status == GT_OK) )
    {
        _template->status = GT_ERR_MEMORY;
        snprintf(_template->error, sizeof(_template->error),
                 "out of memory reading the template");
    }

    return (status == GT_OK) ? GT_OK : _template->status;
}

void
gt_template_free(struct gt_template* _template)
{
    if (_template != NULL)
    {
        gt_arena_release(&_template->arena);
        _template->root = NULL;
    }

    return;
}


//==============================================================================
// 2.  ATTRIBUTES
//==============================================================================

const char*
gt_tnode_attr(const struct gt_tnode* _node,
              const char*            _key)
{
    if ( (_node == NULL) ||
         (_key == NULL) )
    {
        return NULL;
    }

    for (uint32_t i = 0u; i < _node->attr_count; ++i)
    {
        if (strcmp(_node->attrs[i].key, _key) == 0)
        {
            return _node->attrs[i].value;
        }
    }

    return NULL;
}

double
gt_tnode_real(const struct gt_tnode* _node,
              const char*            _key,
              double                 _fallback)
{
    const char* text = gt_tnode_attr(_node, _key);

    if ( (text == NULL) ||
         (*text == '\0') )
    {
        return _fallback;
    }

    // a decimal number, read exactly and alike on every platform by
    // djinterp's reader (ruling 20); spaces before it are skipped, as
    // strtod skipped them. An infinity or a hexadecimal real is no decimal
    // number, and gives the fallback.
    while ( (*text == ' ')  ||
            (*text == '\t') ||
            (*text == '\n') ||
            (*text == '\r') )
    {
        ++text;
    }

    double                            value  = 0.0;
    const enum dj_math_decimal_status status =
        d_math_decimal_to_d(&value, text, strlen(text));

    return (status == D_MATH_DECIMAL_SYNTAX) ? _fallback : value;
}

int64_t
gt_tnode_int(const struct gt_tnode* _node,
             const char*            _key,
             int64_t                _fallback)
{
    const char* text = gt_tnode_attr(_node, _key);

    if ( (text == NULL) ||
         (*text == '\0') )
    {
        return _fallback;
    }

    char*           end   = NULL;
    const long long value = strtoll(text, &end, 0);

    return ( (end == NULL) ||
             (*end != '\0') ) ? _fallback : (int64_t)value;
}

int32_t
gt_tnode_bool(const struct gt_tnode* _node,
              const char*            _key,
              int32_t                _fallback)
{
    const char* t = gt_tnode_attr(_node, _key);

    if (t == NULL)
    {
        return _fallback;
    }

    if ( (strcmp(t, "true") == 0) ||
         (strcmp(t, "1") == 0)    ||
         (strcmp(t, "yes") == 0)  ||
         (strcmp(t, "on") == 0) )
    {
        return 1;
    }

    if ( (strcmp(t, "false") == 0) ||
         (strcmp(t, "0") == 0)     ||
         (strcmp(t, "no") == 0)    ||
         (strcmp(t, "off") == 0) )
    {
        return 0;
    }

    return _fallback;
}
