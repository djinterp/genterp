/*******************************************************************************
* genterp [c/kit]                                                         json.h
*
*   JSON read strictly, as RFC 8259 has it, into flat nodes in an array the
* caller gives: nothing is allocated, and nothing is copied. A node is a
* value; its parent, its first child and its next sibling are places in the
* array, as a link is in a table (table.h). A string's text stays where it
* lies in the source and is decoded on demand. A number's text is read by
* djinterp's exact reader, or as an exact 64-bit integer where it is one,
* so a seed never passes through a double.
*   AN OBJECT'S MEMBERS are its children, each a STRING node, the key,
* whose one child is the member's value. An array's elements are its
* children. So a reader walks one shape for both.
*   WHAT IS REFUSED, with the byte where: text that is not UTF-8; anything
* the grammar has not (a trailing comma, a leading zero, a single quote, a
* comment, a byte order mark, `NaN`); a control character in a string; an
* escape that is none, or a surrogate that stands alone; nesting past the
* depth asked for; a value after the value; and, when asked, a key given
* twice in one object.
*   This file is a kit: written in djinterp's style and names, to move to
* djinterp, where genterp will forward to it (ruling 19).
*
*
* path:      /inc/genterp/c/kit/json.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.11.17
*******************************************************************************/

#ifndef GENTERP_C_KIT_JSON_H
#define GENTERP_C_KIT_JSON_H 1

/*
TABLE OF CONTENTS
=================
1.  NODES
    -----
    1.  D_JSON_FN, D_JSON_FN_NESTED
    2.  dj_json_kind
    3.  dj_json_node
    4.  dj_json_status, dj_json_flag
2.  READING
    -------
    1.  d_json_parse
3.  WHAT A NODE HOLDS
    -----------------
    1.  d_json_string, d_json_key_is
    2.  d_json_number, d_json_unsigned, d_json_signed
    3.  d_json_member, d_json_element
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
#include <djinterp/c/modules/math/decimal.h>  // d_math_decimal_to_d
// re_std
#include <re_std/c/cstdint/dstdint.h>  // int32_t, uint32_t, uint64_t
// genterp
#include "table.h"  // d_text_is_utf8


//==============================================================================
// 1.  NODES
//==============================================================================


// 1.1    D_JSON_FN, D_JSON_FN_NESTED
//------------------------------------------------------------------------------

// D_JSON_FN
//   qualifier: a kernel over text and an array of nodes; constexpr from
// C++14 when the header is compiled as C++, a header inline in C.
#ifdef __cplusplus
    #define D_JSON_FN               D_CONSTEXPR_CPP14 D_INLINE
#else
    #define D_JSON_FN               D_INLINE
#endif  // __cplusplus

// D_JSON_FN_NESTED
//   qualifier: the two functions that call each other to read nesting.
// djinterp's D_INLINE forces inlining, which a function that calls itself
// cannot have; this is a plain inline, as djinterp's math kernels are.
#ifdef __cplusplus
    #define D_JSON_FN_NESTED        D_CONSTEXPR_CPP14 inline
#else
    #define D_JSON_FN_NESTED        static D_ENV_COMPILER_INLINE
#endif  // __cplusplus

// 1.2    dj_json_kind
//------------------------------------------------------------------------------

// dj_json_kind
//   enum: what a node is.
enum dj_json_kind
{
    D_JSON_NULL   = 0,
    D_JSON_FALSE  = 1,
    D_JSON_TRUE   = 2,
    D_JSON_NUMBER = 3,
    D_JSON_STRING = 4,
    D_JSON_ARRAY  = 5,
    D_JSON_OBJECT = 6
};

// 1.3    dj_json_node
//------------------------------------------------------------------------------

// dj_json_node
//   struct: one value, as a place in the source and places in the array.
struct dj_json_node
{
    int32_t  kind;    // enum dj_json_kind
    int32_t  parent;  // the node it is in, or -1 for the top
    int32_t  first;   // its first child, or -1: an element, a member's key,
                      // or a key's value
    int32_t  next;    // its next sibling, or -1
    uint32_t count;   // its children: elements, members, or a key's 1
    uint32_t offset;  // its text's first byte: a string's after its quote
    uint32_t length;  // its text's bytes: a string's between its quotes, a
                      // container's from its bracket to its bracket
    uint32_t depth;   // 0 for the top
};

// 1.4    dj_json_status, dj_json_flag
//------------------------------------------------------------------------------

// dj_json_status
//   enum: what reading comes to.
enum dj_json_status
{
    D_JSON_OK       = 0,
    D_JSON_SYNTAX   = 1,   // what the grammar has not
    D_JSON_UTF8     = 2,   // text that is not UTF-8
    D_JSON_ROOM     = 3,   // more values than nodes given
    D_JSON_DEPTH    = 4,   // nesting past the depth asked for
    D_JSON_ESCAPE   = 5,   // an escape that is none, or a lone surrogate
    D_JSON_CONTROL  = 6,   // a control character in a string
    D_JSON_TRAILING = 7,   // something after the value
    D_JSON_EMPTY    = 8,   // no value at all
    D_JSON_TWICE    = 9    // a key given twice in one object, refused
};

// dj_json_flag
//   enum: how strictly to read, beyond the RFC.
enum dj_json_flag
{
    D_JSON_UNIQUE = 1  // refuse a key given twice in one object
};

// D_JSON_DEPTH_DEFAULT
//   constant: a depth deep enough for any document and shallow enough for
// any stack.
#define D_JSON_DEPTH_DEFAULT 256u


//==============================================================================
// 2.  READING
//==============================================================================

// the reader's place, and what it has made
struct dj_internal_json
{
    const char*          text;
    size_t               length;
    size_t               at;
    struct dj_json_node* nodes;
    uint32_t             capacity;
    uint32_t             used;
    uint32_t             depth;
    uint32_t             flags;
    int32_t              status;
};

// d_internal_json_space
//   skips what the grammar calls whitespace.
D_JSON_FN void
d_internal_json_space(
    struct dj_internal_json* _r
)
{
    while ( (_r->at < _r->length) &&
            ( (_r->text[_r->at] == ' ')  ||
              (_r->text[_r->at] == '\t') ||
              (_r->text[_r->at] == '\n') ||
              (_r->text[_r->at] == '\r') ) )
    {
        ++_r->at;
    }

    return;
}

// d_internal_json_fail
//   records the first fault; gives -1.
D_JSON_FN int32_t
d_internal_json_fail(
    struct dj_internal_json* _r,
    int32_t                  _status
)
{
    if (_r->status == (int32_t)D_JSON_OK)
    {
        _r->status = _status;
    }

    return -1;
}

// d_internal_json_node
//   a new node of _kind under _parent at _depth; -1 when there is no room.
D_JSON_FN int32_t
d_internal_json_node(
    struct dj_internal_json* _r,
    int32_t                  _kind,
    int32_t                  _parent,
    uint32_t                 _depth
)
{
    int32_t place = 0;

    if (_r->used >= _r->capacity)
    {
        return d_internal_json_fail(_r, (int32_t)D_JSON_ROOM);
    }

    place = (int32_t)_r->used++;
    _r->nodes[place].kind   = _kind;
    _r->nodes[place].parent = _parent;
    _r->nodes[place].first  = -1;
    _r->nodes[place].next   = -1;
    _r->nodes[place].count  = 0u;
    _r->nodes[place].offset = (uint32_t)_r->at;
    _r->nodes[place].length = 0u;
    _r->nodes[place].depth  = _depth;

    return place;
}

// d_internal_json_hex
//   a hexadecimal digit's value, or -1.
D_JSON_FN int32_t
d_internal_json_hex(
    char _c
)
{
    if ( (_c >= '0') && (_c <= '9') )
    {
        return (int32_t)(_c - '0');
    }

    if ( (_c >= 'a') && (_c <= 'f') )
    {
        return (int32_t)(_c - 'a') + 10;
    }

    if ( (_c >= 'A') && (_c <= 'F') )
    {
        return (int32_t)(_c - 'A') + 10;
    }

    return -1;
}

// d_internal_json_u4
//   the four hexadecimal digits at _text[_at], or -1.
D_JSON_FN int32_t
d_internal_json_u4(
    const char* _text,
    size_t      _length,
    size_t      _at
)
{
    int32_t value = 0;
    size_t  i     = 0u;

    if ((_at + 4u) > _length)
    {
        return -1;
    }

    for (i = 0u; i < 4u; ++i)
    {
        const int32_t digit = d_internal_json_hex(_text[_at + i]);

        if (digit < 0)
        {
            return -1;
        }

        value = (value * 16) + digit;
    }

    return value;
}

// d_internal_json_unescape
//   the character an escape at _text[*_at] (its backslash) stands for, its
// code point into *_code, with *_at past it; false for an escape that is
// none, or a surrogate not in a pair.
D_JSON_FN bool
d_internal_json_unescape(
    const char* _text,
    size_t      _length,
    size_t*     _at,
    uint32_t*   _code
)
{
    size_t  at   = *_at + 1u;
    int32_t high = 0;
    int32_t low  = 0;

    if (at >= _length)
    {
        return false;
    }

    switch (_text[at])
    {
        case '"':  *_code = 0x22u; break;
        case '\\': *_code = 0x5cu; break;
        case '/':  *_code = 0x2fu; break;
        case 'b':  *_code = 0x08u; break;
        case 'f':  *_code = 0x0cu; break;
        case 'n':  *_code = 0x0au; break;
        case 'r':  *_code = 0x0du; break;
        case 't':  *_code = 0x09u; break;

        case 'u':
            high = d_internal_json_u4(_text, _length, at + 1u);

            if (high < 0)
            {
                return false;
            }

            at += 4u;

            // a low surrogate alone; a high one not followed by a low
            if ( (high >= 0xdc00) && (high <= 0xdfff) )
            {
                return false;
            }

            if ( (high >= 0xd800) && (high <= 0xdbff) )
            {
                if ( ((at + 2u) >= _length)      ||
                     (_text[at + 1u] != '\\')    ||
                     (_text[at + 2u] != 'u') )
                {
                    return false;
                }

                low = d_internal_json_u4(_text, _length, at + 3u);

                if ( (low < 0xdc00) || (low > 0xdfff) )
                {
                    return false;
                }

                at   += 6u;
                *_code = 0x10000u + (((uint32_t)high - 0xd800u) << 10) +
                         ((uint32_t)low - 0xdc00u);
            }
            else
            {
                *_code = (uint32_t)high;
            }

            break;

        default:
            return false;
    }

    *_at = at + 1u;

    return true;
}

// d_internal_json_string
//   reads a string's text into the node at _place, its quote at the
// reader's place.
D_JSON_FN int32_t
d_internal_json_string(
    struct dj_internal_json* _r,
    int32_t                  _place
)
{
    uint32_t code = 0u;

    ++_r->at;
    _r->nodes[_place].offset = (uint32_t)_r->at;

    while (_r->at < _r->length)
    {
        const unsigned char c = (unsigned char)_r->text[_r->at];

        if (c == '"')
        {
            _r->nodes[_place].length =
                (uint32_t)(_r->at - _r->nodes[_place].offset);
            ++_r->at;

            return _place;
        }

        if (c < 0x20u)
        {
            return d_internal_json_fail(_r, (int32_t)D_JSON_CONTROL);
        }

        if (c == '\\')
        {
            if (!d_internal_json_unescape(_r->text, _r->length, &_r->at,
                                          &code))
            {
                return d_internal_json_fail(_r, (int32_t)D_JSON_ESCAPE);
            }
        }
        else
        {
            ++_r->at;
        }
    }

    return d_internal_json_fail(_r, (int32_t)D_JSON_SYNTAX);
}

// d_internal_json_digits
//   skips one digit or more; false when there is none.
D_JSON_FN bool
d_internal_json_digits(
    struct dj_internal_json* _r
)
{
    const size_t from = _r->at;

    while ( (_r->at < _r->length) &&
            (_r->text[_r->at] >= '0') &&
            (_r->text[_r->at] <= '9') )
    {
        ++_r->at;
    }

    return (_r->at > from);
}

// d_internal_json_number
//   reads a number's text into the node at _place, as the grammar has it:
// -? (0 | [1-9][0-9]*) (. [0-9]+)? ([eE] [+-]? [0-9]+)?
D_JSON_FN int32_t
d_internal_json_number(
    struct dj_internal_json* _r,
    int32_t                  _place
)
{
    if ( (_r->at < _r->length) &&
         (_r->text[_r->at] == '-') )
    {
        ++_r->at;
    }

    if ( (_r->at < _r->length) &&
         (_r->text[_r->at] == '0') )
    {
        ++_r->at;
    }
    else if (!d_internal_json_digits(_r))
    {
        return d_internal_json_fail(_r, (int32_t)D_JSON_SYNTAX);
    }

    if ( (_r->at < _r->length) &&
         (_r->text[_r->at] == '.') )
    {
        ++_r->at;

        if (!d_internal_json_digits(_r))
        {
            return d_internal_json_fail(_r, (int32_t)D_JSON_SYNTAX);
        }
    }

    if ( (_r->at < _r->length) &&
         ( (_r->text[_r->at] == 'e') || (_r->text[_r->at] == 'E') ) )
    {
        ++_r->at;

        if ( (_r->at < _r->length) &&
             ( (_r->text[_r->at] == '+') || (_r->text[_r->at] == '-') ) )
        {
            ++_r->at;
        }

        if (!d_internal_json_digits(_r))
        {
            return d_internal_json_fail(_r, (int32_t)D_JSON_SYNTAX);
        }
    }

    _r->nodes[_place].length =
        (uint32_t)(_r->at - _r->nodes[_place].offset);

    return _place;
}

// d_internal_json_word
//   reads `true`, `false` or `null` into the node at _place.
D_JSON_FN int32_t
d_internal_json_word(
    struct dj_internal_json* _r,
    int32_t                  _place,
    const char*              _word,
    uint32_t                 _size
)
{
    uint32_t i = 0u;

    for (i = 0u; i < _size; ++i)
    {
        if ( ((_r->at + i) >= _r->length) ||
             (_r->text[_r->at + i] != _word[i]) )
        {
            return d_internal_json_fail(_r, (int32_t)D_JSON_SYNTAX);
        }
    }

    _r->at                  += _size;
    _r->nodes[_place].length = _size;

    return _place;
}

// d_internal_json_same_key
//   whether two keys' texts decode to the same characters.
D_JSON_FN bool
d_internal_json_same_key(
    const char*                _text,
    size_t                     _length,
    const struct dj_json_node* _a,
    const struct dj_json_node* _b
)
{
    size_t   i     = _a->offset;
    size_t   j     = _b->offset;
    size_t   a_end = (size_t)_a->offset + _a->length;
    size_t   b_end = (size_t)_b->offset + _b->length;
    uint32_t ca    = 0u;
    uint32_t cb    = 0u;

    while ( (i < a_end) &&
            (j < b_end) )
    {
        if (_text[i] == '\\')
        {
            (void)d_internal_json_unescape(_text, _length, &i, &ca);
        }
        else
        {
            ca = (uint32_t)(unsigned char)_text[i++];
        }

        if (_text[j] == '\\')
        {
            (void)d_internal_json_unescape(_text, _length, &j, &cb);
        }
        else
        {
            cb = (uint32_t)(unsigned char)_text[j++];
        }

        if (ca != cb)
        {
            return false;
        }
    }

    return ( (i == a_end) &&
             (j == b_end) );
}

D_JSON_FN_NESTED int32_t
d_internal_json_value(struct dj_internal_json* _r,
                      int32_t                  _parent,
                      uint32_t                 _depth);

// d_internal_json_container
//   reads an array or an object's children into the node at _place, its
// bracket at the reader's place.
D_JSON_FN_NESTED int32_t
d_internal_json_container(
    struct dj_internal_json* _r,
    int32_t                  _place,
    bool                     _object
)
{
    const char close = _object ? '}' : ']';
    int32_t    last  = -1;
    uint32_t   depth = _r->nodes[_place].depth;

    if (depth >= _r->depth)
    {
        return d_internal_json_fail(_r, (int32_t)D_JSON_DEPTH);
    }

    ++_r->at;
    d_internal_json_space(_r);

    if ( (_r->at < _r->length) &&
         (_r->text[_r->at] == close) )
    {
        ++_r->at;
        _r->nodes[_place].length =
            (uint32_t)(_r->at - _r->nodes[_place].offset);

        return _place;
    }

    for (;;)
    {
        int32_t child = -1;

        if (_object)
        {
            int32_t value = -1;
            int32_t other = 0;

            d_internal_json_space(_r);

            if ( (_r->at >= _r->length) ||
                 (_r->text[_r->at] != '"') )
            {
                return d_internal_json_fail(_r, (int32_t)D_JSON_SYNTAX);
            }

            child = d_internal_json_node(_r, (int32_t)D_JSON_STRING, _place,
                                         depth + 1u);

            if ( (child < 0) ||
                 (d_internal_json_string(_r, child) < 0) )
            {
                return -1;
            }

            if ((_r->flags & (uint32_t)D_JSON_UNIQUE) != 0u)
            {
                for (other = _r->nodes[_place].first; other >= 0;
                     other = _r->nodes[other].next)
                {
                    if (d_internal_json_same_key(_r->text, _r->length,
                                                 &_r->nodes[other],
                                                 &_r->nodes[child]))
                    {
                        _r->at = _r->nodes[child].offset;

                        return d_internal_json_fail(_r,
                                                    (int32_t)D_JSON_TWICE);
                    }
                }
            }

            d_internal_json_space(_r);

            if ( (_r->at >= _r->length) ||
                 (_r->text[_r->at] != ':') )
            {
                return d_internal_json_fail(_r, (int32_t)D_JSON_SYNTAX);
            }

            ++_r->at;
            value = d_internal_json_value(_r, child, depth + 1u);

            if (value < 0)
            {
                return -1;
            }

            _r->nodes[child].first = value;
            _r->nodes[child].count = 1u;
        }
        else
        {
            child = d_internal_json_value(_r, _place, depth + 1u);

            if (child < 0)
            {
                return -1;
            }
        }

        if (last < 0)
        {
            _r->nodes[_place].first = child;
        }
        else
        {
            _r->nodes[last].next = child;
        }

        last = child;
        ++_r->nodes[_place].count;
        d_internal_json_space(_r);

        if (_r->at >= _r->length)
        {
            return d_internal_json_fail(_r, (int32_t)D_JSON_SYNTAX);
        }

        if (_r->text[_r->at] == close)
        {
            ++_r->at;
            _r->nodes[_place].length =
                (uint32_t)(_r->at - _r->nodes[_place].offset);

            return _place;
        }

        if (_r->text[_r->at] != ',')
        {
            return d_internal_json_fail(_r, (int32_t)D_JSON_SYNTAX);
        }

        ++_r->at;
    }
}

// d_internal_json_value
//   reads one value, whitespace before it skipped, as a child of _parent.
D_JSON_FN_NESTED int32_t
d_internal_json_value(
    struct dj_internal_json* _r,
    int32_t                  _parent,
    uint32_t                 _depth
)
{
    int32_t place = -1;
    char    c     = '\0';

    d_internal_json_space(_r);

    if (_r->at >= _r->length)
    {
        return d_internal_json_fail(_r, (int32_t)D_JSON_SYNTAX);
    }

    c = _r->text[_r->at];

    switch (c)
    {
        case '{':
        case '[':
            place = d_internal_json_node(
                        _r,
                        (c == '{') ? (int32_t)D_JSON_OBJECT
                                   : (int32_t)D_JSON_ARRAY,
                        _parent, _depth);

            return (place < 0)
                       ? -1
                       : d_internal_json_container(_r, place, (c == '{'));

        case '"':
            place = d_internal_json_node(_r, (int32_t)D_JSON_STRING, _parent,
                                         _depth);

            return (place < 0) ? -1 : d_internal_json_string(_r, place);

        case 't':
            place = d_internal_json_node(_r, (int32_t)D_JSON_TRUE, _parent,
                                         _depth);

            return (place < 0) ? -1
                               : d_internal_json_word(_r, place, "true", 4u);

        case 'f':
            place = d_internal_json_node(_r, (int32_t)D_JSON_FALSE, _parent,
                                         _depth);

            return (place < 0) ? -1
                               : d_internal_json_word(_r, place, "false",
                                                      5u);

        case 'n':
            place = d_internal_json_node(_r, (int32_t)D_JSON_NULL, _parent,
                                         _depth);

            return (place < 0) ? -1
                               : d_internal_json_word(_r, place, "null", 4u);

        default:
            if ( (c == '-') ||
                 ( (c >= '0') && (c <= '9') ) )
            {
                place = d_internal_json_node(_r, (int32_t)D_JSON_NUMBER,
                                             _parent, _depth);

                return (place < 0) ? -1 : d_internal_json_number(_r, place);
            }

            return d_internal_json_fail(_r, (int32_t)D_JSON_SYNTAX);
    }
}

// 2.1    d_json_parse
//------------------------------------------------------------------------------

// d_json_parse
//   reads _length bytes of _text as one JSON value into _nodes, the top
// first. *_used is the count of nodes made; *_at, the byte the reading
// stopped at: past the value when it is read, at the fault when it is not.
// _depth bounds nesting (D_JSON_DEPTH_DEFAULT is enough for a document);
// _flags are dj_json_flag bits.
D_JSON_FN enum dj_json_status
d_json_parse(
    const char*          _text,
    size_t               _length,
    struct dj_json_node* _nodes,
    uint32_t             _capacity,
    uint32_t             _depth,
    uint32_t             _flags,
    uint32_t*            _used,
    size_t*              _at
)
{
    struct dj_internal_json r = { _text, _length, 0u, _nodes, _capacity, 0u,
                                  _depth, _flags,
                                  (int32_t)D_JSON_OK };
    size_t                  bad = 0u;

    if (!d_text_is_utf8(_text, _length, &bad))
    {
        r.status = (int32_t)D_JSON_UTF8;
        r.at     = bad;
    }
    else
    {
        d_internal_json_space(&r);

        if (r.at >= _length)
        {
            r.status = (int32_t)D_JSON_EMPTY;
        }
        else if (d_internal_json_value(&r, -1, 0u) >= 0)
        {
            d_internal_json_space(&r);

            if (r.at < _length)
            {
                r.status = (int32_t)D_JSON_TRAILING;
            }
        }
    }

    if (_used != NULL)
    {
        *_used = r.used;
    }

    if (_at != NULL)
    {
        *_at = r.at;
    }

    return (enum dj_json_status)r.status;
}


//==============================================================================
// 3.  WHAT A NODE HOLDS
//==============================================================================


// 3.1    d_json_string, d_json_key_is
//------------------------------------------------------------------------------

// d_json_string
//   a STRING node's characters, its escapes decoded, as UTF-8 into _out:
// *_length bytes, then a terminator. False, with nothing promised of _out,
// when the node is no string or _capacity is too small. A decoded string is
// never longer than its text, so the node's length and one is room.
D_JSON_FN bool
d_json_string(
    const char*                _text,
    size_t                     _length,
    const struct dj_json_node* _node,
    char*                      _out,
    size_t                     _capacity,
    size_t*                    _written
)
{
    size_t   i    = 0u;
    size_t   end  = 0u;
    size_t   w    = 0u;
    uint32_t code = 0u;

    if ( (_node->kind != (int32_t)D_JSON_STRING) ||
         (_capacity < ((size_t)_node->length + 1u)) )
    {
        return false;
    }

    i   = _node->offset;
    end = (size_t)_node->offset + _node->length;

    while (i < end)
    {
        if (_text[i] != '\\')
        {
            _out[w++] = _text[i++];

            continue;
        }

        (void)d_internal_json_unescape(_text, _length, &i, &code);

        if (code < 0x80u)
        {
            _out[w++] = (char)code;
        }
        else if (code < 0x800u)
        {
            _out[w++] = (char)(0xc0u | (code >> 6));
            _out[w++] = (char)(0x80u | (code & 0x3fu));
        }
        else if (code < 0x10000u)
        {
            _out[w++] = (char)(0xe0u | (code >> 12));
            _out[w++] = (char)(0x80u | ((code >> 6) & 0x3fu));
            _out[w++] = (char)(0x80u | (code & 0x3fu));
        }
        else
        {
            _out[w++] = (char)(0xf0u | (code >> 18));
            _out[w++] = (char)(0x80u | ((code >> 12) & 0x3fu));
            _out[w++] = (char)(0x80u | ((code >> 6) & 0x3fu));
            _out[w++] = (char)(0x80u | (code & 0x3fu));
        }
    }

    _out[w] = '\0';

    if (_written != NULL)
    {
        *_written = w;
    }

    return true;
}

// d_json_key_is
//   whether a STRING node's characters are the _size bytes of _key.
D_JSON_FN bool
d_json_key_is(
    const char*                _text,
    size_t                     _length,
    const struct dj_json_node* _node,
    const char*                _key,
    size_t                     _size
)
{
    size_t   i    = 0u;
    size_t   end  = 0u;
    size_t   k    = 0u;
    uint32_t code = 0u;

    if (_node->kind != (int32_t)D_JSON_STRING)
    {
        return false;
    }

    i   = _node->offset;
    end = (size_t)_node->offset + _node->length;

    while (i < end)
    {
        unsigned char bytes[4] = { 0u, 0u, 0u, 0u };
        size_t        n        = 0u;
        size_t        b        = 0u;

        if (_text[i] != '\\')
        {
            bytes[0] = (unsigned char)_text[i++];
            n        = 1u;
        }
        else
        {
            (void)d_internal_json_unescape(_text, _length, &i, &code);

            if (code < 0x80u)
            {
                bytes[0] = (unsigned char)code;
                n        = 1u;
            }
            else if (code < 0x800u)
            {
                bytes[0] = (unsigned char)(0xc0u | (code >> 6));
                bytes[1] = (unsigned char)(0x80u | (code & 0x3fu));
                n        = 2u;
            }
            else if (code < 0x10000u)
            {
                bytes[0] = (unsigned char)(0xe0u | (code >> 12));
                bytes[1] = (unsigned char)(0x80u | ((code >> 6) & 0x3fu));
                bytes[2] = (unsigned char)(0x80u | (code & 0x3fu));
                n        = 3u;
            }
            else
            {
                bytes[0] = (unsigned char)(0xf0u | (code >> 18));
                bytes[1] = (unsigned char)(0x80u | ((code >> 12) & 0x3fu));
                bytes[2] = (unsigned char)(0x80u | ((code >> 6) & 0x3fu));
                bytes[3] = (unsigned char)(0x80u | (code & 0x3fu));
                n        = 4u;
            }
        }

        for (b = 0u; b < n; ++b)
        {
            if ( (k >= _size) ||
                 ((unsigned char)_key[k] != bytes[b]) )
            {
                return false;
            }

            ++k;
        }
    }

    return (k == _size);
}

// 3.2    d_json_number, d_json_unsigned, d_json_signed
//------------------------------------------------------------------------------

// d_json_number
//   a NUMBER node as the nearest double, ties to even, by djinterp's exact
// reader. False for a node that is no number. A number past the largest
// double is an infinity, with *_overflow (if given) set.
D_JSON_FN bool
d_json_number(
    const char*                _text,
    const struct dj_json_node* _node,
    double*                    _value,
    bool*                      _overflow
)
{
    enum dj_math_decimal_status status = D_MATH_DECIMAL_OK;

    if (_node->kind != (int32_t)D_JSON_NUMBER)
    {
        return false;
    }

    status = d_math_decimal_to_d(_value, _text + _node->offset,
                                 _node->length);

    if (_overflow != NULL)
    {
        *_overflow = (status == D_MATH_DECIMAL_OVERFLOW);
    }

    return true;
}

// d_json_unsigned
//   a NUMBER node that is a whole number from 0 to 2^64 - 1, written with
// no point and no exponent, exactly. False for any other.
D_JSON_FN bool
d_json_unsigned(
    const char*                _text,
    const struct dj_json_node* _node,
    uint64_t*                  _value
)
{
    uint64_t value = 0u;
    uint32_t i     = 0u;

    if ( (_node->kind != (int32_t)D_JSON_NUMBER) ||
         (_text[_node->offset] == '-') )
    {
        return false;
    }

    for (i = 0u; i < _node->length; ++i)
    {
        const char     c     = _text[_node->offset + i];
        const uint64_t digit = (uint64_t)(c - '0');

        if ( (c < '0') ||
             (c > '9') ||
             (value > ((UINT64_C(0xffffffffffffffff) - digit) / 10u)) )
        {
            return false;
        }

        value = (value * 10u) + digit;
    }

    *_value = value;

    return true;
}

// d_json_signed
//   a NUMBER node that is a whole number from -2^63 to 2^63 - 1, written
// with no point and no exponent, exactly. False for any other.
D_JSON_FN bool
d_json_signed(
    const char*                _text,
    const struct dj_json_node* _node,
    int64_t*                   _value
)
{
    struct dj_json_node magnitude = *_node;
    uint64_t            value     = 0u;
    const bool          negative  = ( (_node->kind == (int32_t)D_JSON_NUMBER) &&
                                      (_text[_node->offset] == '-') );

    if (negative)
    {
        ++magnitude.offset;
        --magnitude.length;
    }

    if (!d_json_unsigned(_text, &magnitude, &value))
    {
        return false;
    }

    if (negative)
    {
        if (value > UINT64_C(0x8000000000000000))
        {
            return false;
        }

        *_value = (value == UINT64_C(0x8000000000000000))
                      ? INT64_MIN
                      : -(int64_t)value;
    }
    else
    {
        if (value > (uint64_t)INT64_MAX)
        {
            return false;
        }

        *_value = (int64_t)value;
    }

    return true;
}

// 3.3    d_json_member, d_json_element
//------------------------------------------------------------------------------

// d_json_member
//   the value of the member of the OBJECT node at _object whose key is the
// _size bytes of _key, or -1. A key given more than once gives its first.
D_JSON_FN int32_t
d_json_member(
    const char*                _text,
    size_t                     _length,
    const struct dj_json_node* _nodes,
    int32_t                    _object,
    const char*                _key,
    size_t                     _size
)
{
    int32_t key = -1;

    if ( (_object < 0) ||
         (_nodes[_object].kind != (int32_t)D_JSON_OBJECT) )
    {
        return -1;
    }

    for (key = _nodes[_object].first; key >= 0; key = _nodes[key].next)
    {
        if (d_json_key_is(_text, _length, &_nodes[key], _key, _size))
        {
            return _nodes[key].first;
        }
    }

    return -1;
}

// d_json_element
//   the element at place _index of the ARRAY node at _array, or -1.
D_JSON_FN int32_t
d_json_element(
    const struct dj_json_node* _nodes,
    int32_t                    _array,
    uint32_t                   _index
)
{
    int32_t  at = -1;
    uint32_t i  = 0u;

    if ( (_array < 0) ||
         (_nodes[_array].kind != (int32_t)D_JSON_ARRAY) )
    {
        return -1;
    }

    for (at = _nodes[_array].first; (at >= 0) && (i < _index);
         at = _nodes[at].next)
    {
        ++i;
    }

    return at;
}


#endif  // GENTERP_C_KIT_JSON_H
