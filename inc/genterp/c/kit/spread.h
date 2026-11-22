/*******************************************************************************
* genterp [c/kit]                                                       spread.h
*
*   A spread: the values a draw may give, written as text. Three forms:
*       7.5            ONE value. Nothing is drawn: what a plain binding is.
*       6..9           A RANGE of an ordered kind: integers, reals, colors.
*       6..9@7         A range of reals with a mode: drawn from a triangle
*                      that peaks there.
*       a|b:3|c        A LIST of alternatives, each with a whole-number
*                      weight, 1 where none is written; 0 is never drawn.
*   The kit reads the form and a range's ends. A list's items are the
* caller's to read (a choice's name, a word, a number, a color), and are
* given back as places in the text it was read from, with their weights.
*   A DRAW comes from a stream the caller hands over. d_spread_stream starts
* one from a root seed and the names of what draws -- a row, an element --
* so what one element draws moves nothing another draws, and the same names
* draw the same value under the same root, on every platform. A range whose
* ends are equal, and a list of one item, draw nothing.
*   THE DRAWS are random.h's: an integer by rejection, with no bias; a real
* from 53 bits; a list item by whole-number weights; a triangle through one
* square root, which IEEE 754 rounds correctly everywhere. A color is the
* two ends mixed by one real, channel by channel, each rounded half up, so
* a color drawn between two of one hue keeps it.
*   This file is a kit: written in djinterp's style and names, to move to
* djinterp, where genterp will forward to it (ruling 4c).
*
*
* path:      /inc/genterp/c/kit/spread.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.11.22
*******************************************************************************/

#ifndef GENTERP_C_KIT_SPREAD_H
#define GENTERP_C_KIT_SPREAD_H 1

/*
TABLE OF CONTENTS
=================
1.  SPANS
    -----
    1.  D_SPREAD_FN, D_SPREAD_ITEMS
    2.  dj_spread_form, dj_spread_kind, dj_spread_status
    3.  dj_spread_item, dj_spread
2.  READING
    -------
    1.  d_spread_read
    2.  d_spread_is_point
3.  WRITING
    -------
    1.  d_spread_write
4.  DRAWING
    -------
    1.  d_spread_stream
    2.  d_spread_draw_real, d_spread_draw_int, d_spread_draw_color
    3.  d_spread_draw_item
*/

// std
#include <math.h>     // sqrt: rounded correctly by IEEE 754, everywhere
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
#include <re_std/c/cstdint/dstdint.h>  // int32_t, uint32_t, int64_t
// genterp
#include "hash.h"    // d_hash_*
#include "random.h"  // dj_random, d_random_*
#include "real.h"    // d_real_write


//==============================================================================
// 1.  SPANS
//==============================================================================


// 1.1    D_SPREAD_FN, D_SPREAD_ITEMS
//------------------------------------------------------------------------------

// D_SPREAD_FN
//   qualifier: a kernel of the kit; a header inline in C, inline in C++.
#ifdef __cplusplus
    #define D_SPREAD_FN               inline
#else
    #define D_SPREAD_FN               D_INLINE
#endif  // __cplusplus

// D_SPREAD_ITEMS
//   constant: the most items a list holds. A program may define it first.
#ifndef D_SPREAD_ITEMS
    #define D_SPREAD_ITEMS            32u
#endif  // D_SPREAD_ITEMS

// 1.2    dj_spread_form, dj_spread_kind, dj_spread_status
//------------------------------------------------------------------------------

// dj_spread_form
//   enum: what a spread's text is.
enum dj_spread_form
{
    D_SPREAD_ONE   = 0,  // one value: neither ".." nor '|' in it
    D_SPREAD_RANGE = 1,  // LOW..HIGH, or LOW..HIGH@MODE
    D_SPREAD_LIST  = 2   // ITEM|ITEM:WEIGHT|...
};

// dj_spread_kind
//   enum: what a range's ends are. A WORD has no order, so it takes a list
// and never a range.
enum dj_spread_kind
{
    D_SPREAD_INT   = 1,  // decimal, with a sign or none
    D_SPREAD_REAL  = 2,  // decimal, read exactly by djinterp's reader
    D_SPREAD_COLOR = 3,  // #rgb or #rrggbb
    D_SPREAD_WORD  = 4   // anything a caller reads
};

// dj_spread_status
//   enum: what d_spread_read found.
enum dj_spread_status
{
    D_SPREAD_OK        = 0,
    D_SPREAD_SYNTAX    = 1,  // an end, an item or a weight is not one
    D_SPREAD_ORDER     = 2,  // a range's high end is below its low end
    D_SPREAD_MODE      = 3,  // a mode outside its range, or on no real
    D_SPREAD_MANY      = 4,  // more items than D_SPREAD_ITEMS
    D_SPREAD_UNORDERED = 5,  // a range of a kind with no order
    D_SPREAD_NOTHING   = 6   // a list whose weights are all 0
};

// 1.3    dj_spread_item, dj_spread
//------------------------------------------------------------------------------

// dj_spread_item
//   struct: one item of a list: where its text lies, and its weight.
struct dj_spread_item
{
    uint32_t at;      // its first byte, in the text read
    uint32_t size;    // its bytes, the weight not among them
    uint32_t weight;  // 1 where none is written
};

// dj_spread
//   struct: a spread read. A range's ends are in `low` and `high` for a REAL,
// and in `low_int` and `high_int` for an INT and a COLOR (0xrrggbb).
struct dj_spread
{
    int32_t             form;      // enum dj_spread_form
    int32_t             kind;      // enum dj_spread_kind
    int32_t             shaped;    // 1 when a mode is given
    uint32_t            count;     // a list's items
    int64_t             low_int;
    int64_t             high_int;
    double              low;
    double              high;
    double              mode;
    struct dj_spread_item items[D_SPREAD_ITEMS];
};


//==============================================================================
// 2.  READING
//==============================================================================


// 2.1    d_spread_read
//------------------------------------------------------------------------------

// d_internal_spread_space
//   whether _c is a space or a tab.
D_SPREAD_FN bool
d_internal_spread_space(
    char _c
)
{
    return (_c == ' ') || (_c == '\t');
}

// d_internal_spread_trim
//   *_at and *_size narrowed past spaces at either end.
D_SPREAD_FN void
d_internal_spread_trim(
    const char* _text,
    size_t*     _at,
    size_t*     _size
)
{
    while ( (*_size > 0u) &&
            d_internal_spread_space(_text[*_at]) )
    {
        ++*_at;
        --*_size;
    }

    while ( (*_size > 0u) &&
            d_internal_spread_space(_text[*_at + *_size - 1u]) )
    {
        --*_size;
    }

    return;
}

// d_internal_spread_hex
//   a hexadecimal digit's value, or -1.
D_SPREAD_FN int32_t
d_internal_spread_hex(
    char _c
)
{
    return ( (_c >= '0') && (_c <= '9') ) ? (int32_t)(_c - '0')
         : ( (_c >= 'a') && (_c <= 'f') ) ? (int32_t)(_c - 'a' + 10)
         : ( (_c >= 'A') && (_c <= 'F') ) ? (int32_t)(_c - 'A' + 10)
         : -1;
}

// d_internal_spread_end
//   one end of a range, of _kind, into *_int or *_real; false when it is
// not one. An INT is decimal digits with one sign or none, at most 18 of
// them; a COLOR is #rgb or #rrggbb; a REAL is what djinterp's exact reader
// takes, and finite.
D_SPREAD_FN bool
d_internal_spread_end(
    const char* _text,
    size_t      _size,
    int32_t     _kind,
    int64_t*    _int,
    double*     _real
)
{
    size_t  i     = 0u;
    int64_t value = 0;

    if (_size == 0u)
    {
        return false;
    }

    if (_kind == (int32_t)D_SPREAD_INT)
    {
        const bool negative = (_text[0] == '-');

        i = ( (_text[0] == '-') || (_text[0] == '+') ) ? 1u : 0u;

        if ( (i == _size) ||
             (_size - i > 18u) )
        {
            return false;
        }

        for (; i < _size; ++i)
        {
            if ( (_text[i] < '0') ||
                 (_text[i] > '9') )
            {
                return false;
            }

            value = (value * 10) + (int64_t)(_text[i] - '0');
        }

        *_int = negative ? -value : value;

        return true;
    }

    if (_kind == (int32_t)D_SPREAD_COLOR)
    {
        if ( (_text[0] != '#') ||
             ( (_size != 4u) && (_size != 7u) ) )
        {
            return false;
        }

        for (i = 1u; i < _size; ++i)
        {
            const int32_t digit = d_internal_spread_hex(_text[i]);

            if (digit < 0)
            {
                return false;
            }

            // #rgb is #rrggbb with each digit said twice
            value = (_size == 4u) ? (value << 8) | (int64_t)(digit * 17)
                                  : (value << 4) | (int64_t)digit;
        }

        *_int = value;

        return true;
    }

    if (_kind == (int32_t)D_SPREAD_REAL)
    {
        double read = 0.0;

        if ( (d_math_decimal_to_d(&read, _text, _size) ==
              D_MATH_DECIMAL_SYNTAX) ||
             (read != read) ||
             (read - read != 0.0) )
        {
            return false;
        }

        *_real = read;

        return true;
    }

    return false;
}

// d_internal_spread_weight
//   a weight's digits, at most nine, into *_weight; false when not one.
D_SPREAD_FN bool
d_internal_spread_weight(
    const char* _text,
    size_t      _size,
    uint32_t*   _weight
)
{
    uint32_t value = 0u;
    size_t   i     = 0u;

    if ( (_size == 0u) ||
         (_size > 9u) )
    {
        return false;
    }

    for (i = 0u; i < _size; ++i)
    {
        if ( (_text[i] < '0') ||
             (_text[i] > '9') )
        {
            return false;
        }

        value = (value * 10u) + (uint32_t)(_text[i] - '0');
    }

    *_weight = value;

    return true;
}

// d_internal_spread_list
//   _text as a list: its items and their weights.
D_SPREAD_FN int32_t
d_internal_spread_list(
    const char*     _text,
    size_t          _size,
    struct dj_spread* _spread
)
{
    size_t   start = 0u;
    size_t   i     = 0u;
    uint64_t total = 0u;

    _spread->form = (int32_t)D_SPREAD_LIST;

    for (i = 0u; i <= _size; ++i)
    {
        if ( (i < _size) &&
             (_text[i] != '|') )
        {
            continue;
        }

        size_t   at     = start;
        size_t   size   = i - start;
        uint32_t weight = 1u;
        size_t   colon  = size;
        size_t   k      = 0u;

        // the weight, after the item's last colon
        for (k = size; k > 0u; --k)
        {
            if (_text[at + k - 1u] == ':')
            {
                colon = k - 1u;
                break;
            }
        }

        if (colon < size)
        {
            size_t w_at   = at + colon + 1u;
            size_t w_size = size - colon - 1u;

            d_internal_spread_trim(_text, &w_at, &w_size);

            if (!d_internal_spread_weight(_text + w_at, w_size, &weight))
            {
                return (int32_t)D_SPREAD_SYNTAX;
            }

            size = colon;
        }

        d_internal_spread_trim(_text, &at, &size);

        if (size == 0u)
        {
            return (int32_t)D_SPREAD_SYNTAX;
        }

        if (_spread->count >= D_SPREAD_ITEMS)
        {
            return (int32_t)D_SPREAD_MANY;
        }

        _spread->items[_spread->count].at     = (uint32_t)at;
        _spread->items[_spread->count].size   = (uint32_t)size;
        _spread->items[_spread->count].weight = weight;
        ++_spread->count;
        total += weight;
        start  = i + 1u;
    }

    return (total == 0u) ? (int32_t)D_SPREAD_NOTHING : (int32_t)D_SPREAD_OK;
}

// d_internal_spread_range
//   _text, which holds ".." at _dots, as a range of _kind.
D_SPREAD_FN int32_t
d_internal_spread_range(
    const char*     _text,
    size_t          _size,
    size_t          _dots,
    int32_t         _kind,
    struct dj_spread* _spread
)
{
    size_t low_at    = 0u;
    size_t low_size  = _dots;
    size_t high_at   = _dots + 2u;
    size_t high_size = _size - _dots - 2u;
    size_t i         = 0u;

    _spread->form = (int32_t)D_SPREAD_RANGE;

    if (_kind == (int32_t)D_SPREAD_WORD)
    {
        return (int32_t)D_SPREAD_UNORDERED;
    }

    // a mode, after '@'
    for (i = high_at; i < _size; ++i)
    {
        if (_text[i] == '@')
        {
            size_t mode_at   = i + 1u;
            size_t mode_size = _size - i - 1u;
            int64_t unused   = 0;

            if (_kind != (int32_t)D_SPREAD_REAL)
            {
                return (int32_t)D_SPREAD_MODE;
            }

            d_internal_spread_trim(_text, &mode_at, &mode_size);

            if (!d_internal_spread_end(_text + mode_at, mode_size, _kind,
                                     &unused, &_spread->mode))
            {
                return (int32_t)D_SPREAD_SYNTAX;
            }

            _spread->shaped = 1;
            high_size     = i - high_at;
            break;
        }
    }

    d_internal_spread_trim(_text, &low_at, &low_size);
    d_internal_spread_trim(_text, &high_at, &high_size);

    if ( (!d_internal_spread_end(_text + low_at, low_size, _kind,
                               &_spread->low_int, &_spread->low)) ||
         (!d_internal_spread_end(_text + high_at, high_size, _kind,
                               &_spread->high_int, &_spread->high)) )
    {
        return (int32_t)D_SPREAD_SYNTAX;
    }

    // two colors have no order: either may be the first
    if ( ( (_kind == (int32_t)D_SPREAD_INT) &&
           (_spread->high_int < _spread->low_int) ) ||
         ( (_kind == (int32_t)D_SPREAD_REAL) &&
           (_spread->high < _spread->low) ) )
    {
        return (int32_t)D_SPREAD_ORDER;
    }

    if ( (_spread->shaped) &&
         ( (_spread->mode < _spread->low) ||
           (_spread->mode > _spread->high) ) )
    {
        return (int32_t)D_SPREAD_MODE;
    }

    // the ends of a list item's text, where a caller wants them: the two
    // ends as the first two items
    _spread->items[0].at     = (uint32_t)low_at;
    _spread->items[0].size   = (uint32_t)low_size;
    _spread->items[0].weight = 1u;
    _spread->items[1].at     = (uint32_t)high_at;
    _spread->items[1].size   = (uint32_t)high_size;
    _spread->items[1].weight = 1u;

    return (int32_t)D_SPREAD_OK;
}

// d_spread_read
//   _text, _size bytes of it, as a span whose range ends are of _kind. A
// '|' anywhere makes a list; else a ".." makes a range; else it is ONE
// value, which the caller reads as it reads any value. A real's own point
// does not make a range: "1..5" is 1 to 5, and "1.5" is one value.
D_SPREAD_FN int32_t
d_spread_read(
    const char*     _text,
    size_t          _size,
    int32_t         _kind,
    struct dj_spread* _spread
)
{
    size_t i = 0u;

    _spread->form     = (int32_t)D_SPREAD_ONE;
    _spread->kind     = _kind;
    _spread->shaped   = 0;
    _spread->count    = 0u;
    _spread->low_int  = 0;
    _spread->high_int = 0;
    _spread->low      = 0.0;
    _spread->high     = 0.0;
    _spread->mode     = 0.0;

    if (_text == NULL)
    {
        return (int32_t)D_SPREAD_SYNTAX;
    }

    for (i = 0u; i < _size; ++i)
    {
        if (_text[i] == '|')
        {
            return d_internal_spread_list(_text, _size, _spread);
        }
    }

    for (i = 0u; i + 1u < _size; ++i)
    {
        if ( (_text[i] == '.') &&
             (_text[i + 1u] == '.') )
        {
            return d_internal_spread_range(_text, _size, i, _kind, _spread);
        }
    }

    return (int32_t)D_SPREAD_OK;
}

// 2.2    d_spread_is_point
//------------------------------------------------------------------------------

// d_spread_is_point
//   whether _spread can give one value only, and so draws nothing: one value;
// a range whose ends are equal; a list with one item of weight.
D_SPREAD_FN bool
d_spread_is_point(
    const struct dj_spread* _spread
)
{
    uint32_t weighed = 0u;
    uint32_t i       = 0u;

    if (_spread->form == (int32_t)D_SPREAD_RANGE)
    {
        return (_spread->kind == (int32_t)D_SPREAD_REAL)
                   ? (_spread->low == _spread->high)
                   : (_spread->low_int == _spread->high_int);
    }

    if (_spread->form == (int32_t)D_SPREAD_LIST)
    {
        for (i = 0u; i < _spread->count; ++i)
        {
            weighed += (_spread->items[i].weight > 0u) ? 1u : 0u;
        }

        return (weighed <= 1u);
    }

    return true;
}


//==============================================================================
// 3.  WRITING
//==============================================================================


// 3.1    d_spread_write
//------------------------------------------------------------------------------

// d_internal_spread_put
//   _size bytes of _text at *_at of _out, as far as it holds; *_at moves
// past them whatever is kept, so the length needed is known.
D_SPREAD_FN void
d_internal_spread_put(
    char*       _out,
    size_t      _capacity,
    size_t*     _at,
    const char* _text,
    size_t      _size
)
{
    size_t i = 0u;

    for (i = 0u; i < _size; ++i)
    {
        if (*_at + 1u < _capacity)
        {
            _out[*_at] = _text[i];
        }

        ++*_at;
    }

    return;
}

// d_internal_spread_put_end
//   a range's end: an integer in decimal, a color as #rrggbb in lower case,
// a real in the form genterp and djinterp write (C's %g layout, the fewest
// digits that read back, a whole number with ".0").
D_SPREAD_FN void
d_internal_spread_put_end(
    char*   _out,
    size_t  _capacity,
    size_t* _at,
    int32_t _kind,
    int64_t _int,
    double  _real
)
{
    char   text[40];
    size_t n = 0u;

    if (_kind == (int32_t)D_SPREAD_REAL)
    {
        n = d_real_write(_real, (uint32_t)(D_REAL_G | D_REAL_POINT), text,
                         sizeof(text));
    }
    else if (_kind == (int32_t)D_SPREAD_COLOR)
    {
        int32_t shift = 20;

        text[n++] = '#';

        for (shift = 20; shift >= 0; shift -= 4)
        {
            text[n++] = "0123456789abcdef"[(_int >> shift) & 15];
        }
    }
    else
    {
        // the digits backwards, then turned round
        uint64_t magnitude = (_int < 0) ? (uint64_t)0u - (uint64_t)_int
                                        : (uint64_t)_int;
        size_t   first     = 0u;

        if (_int < 0)
        {
            text[n++] = '-';
        }

        first = n;

        do
        {
            text[n++]  = (char)('0' + (int)(magnitude % 10u));
            magnitude /= 10u;
        } while (magnitude > 0u);

        for (size_t a = first, b = n - 1u; a < b; ++a, --b)
        {
            const char held = text[a];

            text[a] = text[b];
            text[b] = held;
        }
    }

    d_internal_spread_put(_out, _capacity, _at, text, n);

    return;
}

// d_spread_write
//   _spread in its one written form, into _out, ended by NUL: a range's ends
// written as above, joined by "..", its mode after '@'; a list's items as
// they lie in _text, the text _spread was read from, each with ":WEIGHT"
// where its weight is not 1, joined by '|'. Nothing for ONE value, which
// is written as a value is. It gives the length the whole form needs; the
// form is whole where that is below _capacity.
D_SPREAD_FN size_t
d_spread_write(
    const struct dj_spread* _spread,
    const char*           _text,
    char*                 _out,
    size_t                _capacity
)
{
    size_t   at = 0u;
    uint32_t i  = 0u;

    if (_spread->form == (int32_t)D_SPREAD_RANGE)
    {
        d_internal_spread_put_end(_out, _capacity, &at, _spread->kind,
                                _spread->low_int, _spread->low);
        d_internal_spread_put(_out, _capacity, &at, "..", 2u);
        d_internal_spread_put_end(_out, _capacity, &at, _spread->kind,
                                _spread->high_int, _spread->high);

        if (_spread->shaped)
        {
            d_internal_spread_put(_out, _capacity, &at, "@", 1u);
            d_internal_spread_put_end(_out, _capacity, &at, _spread->kind, 0,
                                    _spread->mode);
        }
    }
    else if (_spread->form == (int32_t)D_SPREAD_LIST)
    {
        for (i = 0u; i < _spread->count; ++i)
        {
            if (i > 0u)
            {
                d_internal_spread_put(_out, _capacity, &at, "|", 1u);
            }

            d_internal_spread_put(_out, _capacity, &at,
                                _text + _spread->items[i].at,
                                _spread->items[i].size);

            if (_spread->items[i].weight != 1u)
            {
                d_internal_spread_put(_out, _capacity, &at, ":", 1u);
                d_internal_spread_put_end(_out, _capacity, &at,
                                        (int32_t)D_SPREAD_INT,
                                        (int64_t)_spread->items[i].weight,
                                        0.0);
            }
        }
    }

    if (_capacity > 0u)
    {
        _out[(at < _capacity) ? at : _capacity - 1u] = '\0';
    }

    return at;
}


//==============================================================================
// 4.  DRAWING
//==============================================================================


// 4.1    d_spread_stream
//------------------------------------------------------------------------------

// d_spread_stream
//   starts _stream, xoshiro256**, from a seed that is the 64-bit hash of
// _root and of each of _count names in turn, each fed as text with its
// length (hash.h): so two lists of names that differ give two streams,
// however their bytes run together.
D_SPREAD_FN void
d_spread_stream(
    struct dj_random*  _stream,
    uint64_t           _root,
    const char* const* _names,
    const size_t*      _sizes,
    size_t             _count
)
{
    struct dj_hash hash;
    size_t         i = 0u;

    d_hash_start(&hash);
    d_hash_u64(&hash, _root);

    for (i = 0u; i < _count; ++i)
    {
        d_hash_text(&hash, (_names[i] != NULL) ? _names[i] : "",
                    (_names[i] != NULL) ? _sizes[i] : 0u);
    }

    (void)d_random_start(_stream, (int32_t)D_RANDOM_XOSHIRO256,
                         d_hash_value64(&hash));

    return;
}

// 4.2    d_spread_draw_real, d_spread_draw_int, d_spread_draw_color
//------------------------------------------------------------------------------

// d_spread_draw_real
//   a real of a REAL range: uniform in [low, high), or from the triangle
// whose peak is at the mode. A range whose ends are equal gives its low
// end, and draws nothing.
D_SPREAD_FN double
d_spread_draw_real(
    const struct dj_spread* _spread,
    struct dj_random*     _stream
)
{
    const double low   = _spread->low;
    const double high  = _spread->high;
    const double width = high - low;
    double       unit  = 0.0;

    if (width <= 0.0)
    {
        return low;
    }

    unit = d_random_real(_stream);

    if (!_spread->shaped)
    {
        return low + (width * unit);
    }

    // the triangle's inverse: below the mode's share, the rising side
    {
        const double rise  = _spread->mode - low;
        const double fall  = high - _spread->mode;
        const double share = rise / width;

        if (unit < share)
        {
            return low + sqrt(unit * width * rise);
        }

        return high - sqrt((1.0 - unit) * width * fall);
    }
}

// d_spread_draw_int
//   an integer of an INT range, both ends included, each as likely; its
// low end, drawing nothing, where the ends are equal.
D_SPREAD_FN int64_t
d_spread_draw_int(
    const struct dj_spread* _spread,
    struct dj_random*     _stream
)
{
    if (_spread->high_int <= _spread->low_int)
    {
        return _spread->low_int;
    }

    return d_random_between(_stream, _spread->low_int, _spread->high_int);
}

// d_spread_draw_color
//   a color of a COLOR range, 0xrrggbb: the two ends mixed by one real in
// [0, 1], each channel rounded half up. The low end, drawing nothing,
// where the ends are the same color.
D_SPREAD_FN uint32_t
d_spread_draw_color(
    const struct dj_spread* _spread,
    struct dj_random*     _stream
)
{
    const uint32_t a     = (uint32_t)_spread->low_int;
    const uint32_t b     = (uint32_t)_spread->high_int;
    uint32_t       mixed = 0u;
    int32_t        shift = 0;
    double         unit  = 0.0;

    if (a == b)
    {
        return a;
    }

    // [0, 1]: k / (2^53 - 1), so both ends can be drawn
    unit = (double)(d_random_next(_stream) >> 11) *
           (1.0 / 9007199254740991.0);

    for (shift = 16; shift >= 0; shift -= 8)
    {
        const double from = (double)((a >> shift) & 255u);
        const double to   = (double)((b >> shift) & 255u);
        const double v    = from + ((to - from) * unit);
        uint32_t     c    = (uint32_t)(v + 0.5);

        c      = (c > 255u) ? 255u : c;
        mixed |= c << shift;
    }

    return mixed;
}

// 4.3    d_spread_draw_item
//------------------------------------------------------------------------------

// d_spread_draw_item
//   the place of a list's item, each as likely as its weight is of the sum;
// the one item of weight, drawing nothing, where there is one.
D_SPREAD_FN uint32_t
d_spread_draw_item(
    const struct dj_spread* _spread,
    struct dj_random*     _stream
)
{
    uint32_t weights[D_SPREAD_ITEMS];
    uint32_t only = 0u;
    uint32_t many = 0u;
    uint32_t i    = 0u;

    for (i = 0u; i < _spread->count; ++i)
    {
        weights[i] = _spread->items[i].weight;

        if (weights[i] > 0u)
        {
            only = i;
            ++many;
        }
    }

    if (many <= 1u)
    {
        return only;
    }

    return (uint32_t)d_random_weighted_u32(_stream, weights,
                                           (size_t)_spread->count);
}


#endif  // GENTERP_C_KIT_SPREAD_H
