/*******************************************************************************
* genterp [c/kit]                                                          row.h
*
*   A table of rows: the parameters of one thing, said once. Whatever takes
* parameters keeps them in a plain struct, and describes that struct by one
* constant table. A row is a field of the struct (record.h) and what is
* known of it beside: its kind, its default, its range and step, its choices,
* its unit, its group, a hint for a form and a line of help.
*   Everything else is derived from the table. The defaults are written from
* it; a value is set by a row and refused by it when it is out of range, not
* a choice, too long, or a NaN; a struct filled by other hands is checked
* against it; and the parameters' hash is taken through it, in the order of
* the rows' names, so the order a table is written in is no part of a hash.
*   A table is plain data and needs nothing but this kit. Where an option
* machine is present, a table is what a djin's rows are made from; where
* none is, the table and its struct are the whole of the parameters.
*   THE TABLE IS CHECKED, NOT TRUSTED. d_rows_check_table holds that every
* row's kind fits its field, that its range fits its field's kind and holds
* its default, and that no two rows share a name or a byte. It is a
* constant expression from C++14.
*   This file is a kit: written in djinterp's style and names, to move to
* djinterp, where genterp will forward to it.
*
*
* path:      /inc/genterp/c/kit/row.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.11.16
*******************************************************************************/

#ifndef GENTERP_C_KIT_ROW_H
#define GENTERP_C_KIT_ROW_H 1

/*
TABLE OF CONTENTS
=================
1.  ROWS
    ----
    1.  dj_row_kind
    2.  dj_row
    3.  D_ROW_UNBOUNDED
    4.  D_ROW_BOOL, D_ROW_INT, D_ROW_REAL, D_ROW_CHOICE, D_ROW_FLAGS,
        D_ROW_TEXT
2.  THE TABLE
    ---------
    1.  dj_row_status
    2.  d_rows_check_table
    3.  d_rows_find
3.  SETTING
    -------
    1.  d_row_set_bool, d_row_set_int, d_row_set_real
    2.  d_row_set_choice, d_row_set_choice_named
    3.  d_row_set_flags
    4.  d_row_set_text
    5.  d_rows_defaults
4.  READING
    -------
    1.  d_row_int, d_row_bits, d_row_real, d_row_text
    2.  d_row_is_default
5.  WHAT IS DERIVED
    ---------------
    1.  d_rows_check
    2.  d_rows_hash
*/

// std
#include <stdbool.h>  // bool
#include <stddef.h>   // size_t
#include <string.h>   // memcmp
// djinterp
#ifdef __cplusplus
    #include <djinterp/cpp/djinterp.hpp>  // framework root
#else
    #include <djinterp/c/djinterp.h>      // framework root
#endif  // __cplusplus
// re_std
#include <re_std/c/cstdint/dstdint.h>  // int64_t, INT64_MIN, INT64_MAX
// genterp
#include "hash.h"    // dj_hash, d_hash_*
#include "record.h"  // dj_field, d_field_*


//==============================================================================
// 1.  ROWS
//==============================================================================


// 1.1    dj_row_kind
//------------------------------------------------------------------------------

// dj_row_kind
//   enum: what a row's value is, and the kinds of field that can hold it.
enum dj_row_kind
{
    D_ROW_KIND_BOOL   = 0,  // a truth value: a BOOL or any integer field
    D_ROW_KIND_INT    = 1,  // a whole number in a range: any integer field
    D_ROW_KIND_REAL   = 2,  // a real in a range: F32 or F64
    D_ROW_KIND_CHOICE = 3,  // one of its choices, by place: an integer field
    D_ROW_KIND_FLAGS  = 4,  // any of its choices, a bit each: an unsigned
                            // field
    D_ROW_KIND_TEXT   = 5   // text in place: a CHARS field
};

// 1.2    dj_row
//------------------------------------------------------------------------------

// dj_row
//   struct: one parameter: where its value lies, and what is known of it.
// A member that a row's kind does not use is left 0 or null.
struct dj_row
{
    struct dj_field    field;         // its name, and its place in the struct
    int32_t            kind;          // enum dj_row_kind
    int32_t            hint;          // a form's hint; the table's owner's
    int64_t            int_default;   // BOOL: 0 or 1; INT; CHOICE: a place;
                                      // FLAGS: bits
    int64_t            int_minimum;   // INT
    int64_t            int_maximum;   // INT
    double             real_default;  // REAL
    double             real_minimum;  // REAL, or -D_ROW_UNBOUNDED
    double             real_maximum;  // REAL, or D_ROW_UNBOUNDED
    double             step;          // a form's step; 0 for none
    const char*        text_default;  // TEXT
    const char* const* choices;       // CHOICE, FLAGS: their names
    uint32_t           choice_count;
    const char*        unit;          // "m", "rad"; or null
    const char*        group;         // a heading in a form; or null
    const char*        help;          // one line
};

// 1.3    D_ROW_UNBOUNDED
//------------------------------------------------------------------------------

// D_ROW_UNBOUNDED
//   constant: a real range's open end.
#define D_ROW_UNBOUNDED 1.0e308

// 1.4    D_ROW_BOOL, D_ROW_INT, D_ROW_REAL, D_ROW_CHOICE, D_ROW_FLAGS,
//        D_ROW_TEXT
//------------------------------------------------------------------------------
// Each makes the row of one member of the struct `type`. `fkind` is the
// member's field kind (D_FIELD_*).

// D_ROW_BOOL
//   macro: a truth value, `initial` being 0 or 1.
#define D_ROW_BOOL(type, member, fkind, initial, group, help)                  \
    { D_FIELD(type, member, fkind), (int32_t)D_ROW_KIND_BOOL, 0,               \
      (initial), 0, 1, 0.0, 0.0, 0.0, 0.0, NULL, NULL, 0u, NULL, (group),      \
      (help) }

// D_ROW_INT
//   macro: a whole number from `least` to `most`.
#define D_ROW_INT(type, member, fkind, initial, least, most, unit, group,      \
                  help)                                                        \
    { D_FIELD(type, member, fkind), (int32_t)D_ROW_KIND_INT, 0,                \
      (initial), (least), (most), 0.0, 0.0, 0.0, 0.0, NULL, NULL, 0u, (unit),  \
      (group), (help) }

// D_ROW_REAL
//   macro: a real from `least` to `most`, a form stepping it by `step`.
#define D_ROW_REAL(type, member, fkind, initial, least, most, step, unit,      \
                   group, help)                                                \
    { D_FIELD(type, member, fkind), (int32_t)D_ROW_KIND_REAL, 0,               \
      0, 0, 0, (initial), (least), (most), (step), NULL, NULL, 0u, (unit),     \
      (group), (help) }

// D_ROW_CHOICE
//   macro: one of the names in the array `names`, `initial` being a place
// in it.
#define D_ROW_CHOICE(type, member, fkind, names, initial, group, help)         \
    { D_FIELD(type, member, fkind), (int32_t)D_ROW_KIND_CHOICE, 0,             \
      (initial), 0, 0, 0.0, 0.0, 0.0, 0.0, NULL, (names),                      \
      (uint32_t)(sizeof(names) / sizeof((names)[0])), NULL, (group), (help) }

// D_ROW_FLAGS
//   macro: any of the names in the array `names`, a bit each from the
// lowest, `initial` being the bits set.
#define D_ROW_FLAGS(type, member, fkind, names, initial, group, help)          \
    { D_FIELD(type, member, fkind), (int32_t)D_ROW_KIND_FLAGS, 0,              \
      (initial), 0, 0, 0.0, 0.0, 0.0, 0.0, NULL, (names),                      \
      (uint32_t)(sizeof(names) / sizeof((names)[0])), NULL, (group), (help) }

// D_ROW_TEXT
//   macro: text in place, in a member that is an array of char.
#define D_ROW_TEXT(type, member, initial, group, help)                         \
    { D_FIELD_TEXT(type, member), (int32_t)D_ROW_KIND_TEXT, 0,                 \
      0, 0, 0, 0.0, 0.0, 0.0, 0.0, (initial), NULL, 0u, NULL, (group),         \
      (help) }

// D_ROW_INT_NAMED, D_ROW_REAL_NAMED, D_ROW_CHOICE_NAMED
//   macro: as D_ROW_INT, D_ROW_REAL and D_ROW_CHOICE, under a name that is
// not the member's.
#define D_ROW_INT_NAMED(name, type, member, fkind, initial, least, most,       \
                        unit, group, help)                                     \
    { D_FIELD_NAMED(name, type, member, fkind), (int32_t)D_ROW_KIND_INT, 0,    \
      (initial), (least), (most), 0.0, 0.0, 0.0, 0.0, NULL, NULL, 0u, (unit),  \
      (group), (help) }

#define D_ROW_REAL_NAMED(name, type, member, fkind, initial, least, most,      \
                         step, unit, group, help)                              \
    { D_FIELD_NAMED(name, type, member, fkind), (int32_t)D_ROW_KIND_REAL, 0,   \
      0, 0, 0, (initial), (least), (most), (step), NULL, NULL, 0u, (unit),     \
      (group), (help) }

#define D_ROW_CHOICE_NAMED(name, type, member, fkind, names, initial, group,   \
                           help)                                               \
    { D_FIELD_NAMED(name, type, member, fkind), (int32_t)D_ROW_KIND_CHOICE, 0, \
      (initial), 0, 0, 0.0, 0.0, 0.0, 0.0, NULL, (names),                      \
      (uint32_t)(sizeof(names) / sizeof((names)[0])), NULL, (group), (help) }


//==============================================================================
// 2.  THE TABLE
//==============================================================================


// 2.1    dj_row_status
//------------------------------------------------------------------------------

// dj_row_status
//   enum: what setting a row, or checking a table, comes to. Those from
// D_ROW_TABLE_NAME on are faults of a table, found by d_rows_check_table.
enum dj_row_status
{
    D_ROW_OK            = 0,
    D_ROW_KIND          = 1,   // the row is not of the kind the call sets
    D_ROW_RANGE         = 2,   // outside the row's range
    D_ROW_NAN           = 3,   // a real that is no number
    D_ROW_CHOICE        = 4,   // not one of the row's choices
    D_ROW_LONG          = 5,   // text the row's field cannot hold
    D_ROW_TABLE_NAME    = 6,   // a row with no name, or a name used twice
    D_ROW_TABLE_FIELD   = 7,   // a field outside the struct, of no size, or
                               // sharing a byte with another row's
    D_ROW_TABLE_KIND    = 8,   // a kind its field cannot hold
    D_ROW_TABLE_RANGE   = 9,   // a range that is empty, or that its field's
                               // kind cannot hold
    D_ROW_TABLE_DEFAULT = 10,  // a default outside the row's own range
    D_ROW_TABLE_CHOICES = 11   // a choice or flags row with no choices, a
                               // choice with no name, or more flags than
                               // its field has bits
};

// 2.2    d_rows_check_table
//------------------------------------------------------------------------------

// d_internal_row_is_integer
//   whether _kind is a field kind that holds a whole number.
D_RECORD_FN bool
d_internal_row_is_integer(
    uint32_t _kind
)
{
    return ( (_kind <= (uint32_t)D_FIELD_I64) ||
             (_kind == (uint32_t)D_FIELD_BOOL) );
}

// d_internal_row_least
//   the least whole number a field of _kind holds.
D_RECORD_FN int64_t
d_internal_row_least(
    uint32_t _kind
)
{
    int64_t least = 0;

    switch (_kind)
    {
        case D_FIELD_I8:   least = -128;                    break;
        case D_FIELD_I16:  least = -32768;                  break;
        case D_FIELD_I32:  least = INT64_C(-2147483648);    break;
        case D_FIELD_I64:  least = INT64_MIN;               break;
        default:           least = 0;                       break;
    }

    return least;
}

// d_internal_row_most
//   the most a field of _kind holds, of what 64 bits signed can say.
D_RECORD_FN int64_t
d_internal_row_most(
    uint32_t _kind
)
{
    int64_t most = 0;

    switch (_kind)
    {
        case D_FIELD_BOOL: most = 1;                        break;
        case D_FIELD_U8:   most = 255;                      break;
        case D_FIELD_I8:   most = 127;                      break;
        case D_FIELD_U16:  most = 65535;                    break;
        case D_FIELD_I16:  most = 32767;                    break;
        case D_FIELD_U32:  most = INT64_C(4294967295);      break;
        case D_FIELD_I32:  most = INT64_C(2147483647);      break;
        default:           most = INT64_MAX;                break;
    }

    return most;
}

// d_internal_row_length
//   the length of _text.
D_RECORD_FN size_t
d_internal_row_length(
    const char* _text
)
{
    size_t length = 0u;

    while (_text[length] != '\0')
    {
        ++length;
    }

    return length;
}

// d_internal_row_check
//   one row's faults, apart from what it shares with other rows.
D_RECORD_FN enum dj_row_status
d_internal_row_check(
    const struct dj_row* _row,
    size_t               _size
)
{
    const uint32_t fkind = _row->field.kind;
    const uint32_t bytes = d_field_bytes(&_row->field);
    uint32_t       c     = 0u;

    if ( (_row->field.name == NULL) ||
         (_row->field.name[0] == '\0') )
    {
        return D_ROW_TABLE_NAME;
    }

    if ( (bytes == 0u) ||
         (((size_t)_row->field.offset + bytes) > _size) )
    {
        return D_ROW_TABLE_FIELD;
    }

    switch (_row->kind)
    {
        case D_ROW_KIND_BOOL:
            if ( (!d_internal_row_is_integer(fkind)) ||
                 (_row->field.count != 1u) )
            {
                return D_ROW_TABLE_KIND;
            }

            if ( (_row->int_default != 0) &&
                 (_row->int_default != 1) )
            {
                return D_ROW_TABLE_DEFAULT;
            }

            break;

        case D_ROW_KIND_INT:
            if ( (!d_internal_row_is_integer(fkind)) ||
                 (fkind == (uint32_t)D_FIELD_BOOL)   ||
                 (_row->field.count != 1u) )
            {
                return D_ROW_TABLE_KIND;
            }

            if ( (_row->int_minimum > _row->int_maximum)               ||
                 (_row->int_minimum < d_internal_row_least(fkind))     ||
                 (_row->int_maximum > d_internal_row_most(fkind)) )
            {
                return D_ROW_TABLE_RANGE;
            }

            if ( (_row->int_default < _row->int_minimum) ||
                 (_row->int_default > _row->int_maximum) )
            {
                return D_ROW_TABLE_DEFAULT;
            }

            break;

        case D_ROW_KIND_REAL:
            if ( ( (fkind != (uint32_t)D_FIELD_F32) &&
                   (fkind != (uint32_t)D_FIELD_F64) ) ||
                 (_row->field.count != 1u) )
            {
                return D_ROW_TABLE_KIND;
            }

            // a comparison with a NaN is false, so each is written to fail
            if (!(_row->real_minimum <= _row->real_maximum))
            {
                return D_ROW_TABLE_RANGE;
            }

            if ( (!(_row->real_default >= _row->real_minimum)) ||
                 (!(_row->real_default <= _row->real_maximum)) )
            {
                return D_ROW_TABLE_DEFAULT;
            }

            break;

        case D_ROW_KIND_CHOICE:
        case D_ROW_KIND_FLAGS:
            if ( (!d_internal_row_is_integer(fkind)) ||
                 (fkind == (uint32_t)D_FIELD_BOOL)   ||
                 (_row->field.count != 1u) )
            {
                return D_ROW_TABLE_KIND;
            }

            if ( (_row->choices == NULL) ||
                 (_row->choice_count == 0u) )
            {
                return D_ROW_TABLE_CHOICES;
            }

            for (c = 0u; c < _row->choice_count; ++c)
            {
                if ( (_row->choices[c] == NULL) ||
                     (_row->choices[c][0] == '\0') )
                {
                    return D_ROW_TABLE_CHOICES;
                }
            }

            if (_row->kind == D_ROW_KIND_CHOICE)
            {
                if ( ((int64_t)_row->choice_count - 1) >
                     d_internal_row_most(fkind) )
                {
                    return D_ROW_TABLE_CHOICES;
                }

                if ( (_row->int_default < 0) ||
                     (_row->int_default >= (int64_t)_row->choice_count) )
                {
                    return D_ROW_TABLE_DEFAULT;
                }
            }
            else
            {
                // flags are bits, so their field is unsigned
                if ( (fkind != (uint32_t)D_FIELD_U8)  &&
                     (fkind != (uint32_t)D_FIELD_U16) &&
                     (fkind != (uint32_t)D_FIELD_U32) &&
                     (fkind != (uint32_t)D_FIELD_U64) )
                {
                    return D_ROW_TABLE_KIND;
                }

                if (_row->choice_count > (8u * bytes))
                {
                    return D_ROW_TABLE_CHOICES;
                }

                if ( (_row->choice_count < 64u) &&
                     ( ((uint64_t)_row->int_default >> _row->choice_count)
                       != 0u ) )
                {
                    return D_ROW_TABLE_DEFAULT;
                }
            }

            break;

        case D_ROW_KIND_TEXT:
            if (fkind != (uint32_t)D_FIELD_CHARS)
            {
                return D_ROW_TABLE_KIND;
            }

            if ( (_row->text_default == NULL) ||
                 (d_internal_row_length(_row->text_default) >=
                  (size_t)_row->field.count) )
            {
                return D_ROW_TABLE_DEFAULT;
            }

            break;

        default:
            return D_ROW_TABLE_KIND;
    }

    return D_ROW_OK;
}

// d_rows_check_table
//   whether a table of _count rows describes parameters held in a struct of
// _size bytes: D_ROW_OK, or the first fault, with *_row (if given) the row
// at fault. Rows need not cover the struct, and need not lie in its order.
D_RECORD_FN enum dj_row_status
d_rows_check_table(
    const struct dj_row* _rows,
    uint32_t             _count,
    size_t               _size,
    uint32_t*            _row
)
{
    enum dj_row_status status = D_ROW_OK;
    uint32_t           at     = 0u;
    uint32_t           other  = 0u;

    for (at = 0u; at < _count; ++at)
    {
        status = d_internal_row_check(&_rows[at], _size);

        for (other = 0u; (status == D_ROW_OK) && (other < at); ++other)
        {
            const struct dj_field* a = &_rows[at].field;
            const struct dj_field* b = &_rows[other].field;

            if (d_internal_record_same(a->name, b->name))
            {
                status = D_ROW_TABLE_NAME;
            }
            else if ( (a->offset < (b->offset + d_field_bytes(b))) &&
                      (b->offset < (a->offset + d_field_bytes(a))) )
            {
                status = D_ROW_TABLE_FIELD;
            }
        }

        if (status != D_ROW_OK)
        {
            break;
        }
    }

    if ( (status != D_ROW_OK) &&
         (_row != NULL) )
    {
        *_row = at;
    }

    return status;
}

// 2.3    d_rows_find
//------------------------------------------------------------------------------

// d_rows_find
//   the place of the row named _name among _count rows, or _count when
// none has that name.
D_RECORD_FN uint32_t
d_rows_find(
    const struct dj_row* _rows,
    uint32_t             _count,
    const char*          _name
)
{
    uint32_t at = 0u;

    for (at = 0u; at < _count; ++at)
    {
        if (d_internal_record_same(_rows[at].field.name, _name))
        {
            break;
        }
    }

    return at;
}


//==============================================================================
// 3.  SETTING
//==============================================================================
// Each of these sets one row's value in the struct at _into, and gives
// D_ROW_OK; or refuses it, says why, and leaves the struct as it was.


// 3.1    d_row_set_bool, d_row_set_int, d_row_set_real
//------------------------------------------------------------------------------

// d_row_set_bool
//   sets a BOOL row.
D_RECORD_FN_RT enum dj_row_status
d_row_set_bool(
    const struct dj_row* _row,
    void*                _into,
    bool                 _value
)
{
    if (_row->kind != D_ROW_KIND_BOOL)
    {
        return D_ROW_KIND;
    }

    return d_field_write_int(&_row->field, _into, 0u, _value ? 1 : 0)
               ? D_ROW_OK
               : D_ROW_KIND;
}

// d_row_set_int
//   sets an INT row; a value outside its range is refused.
D_RECORD_FN_RT enum dj_row_status
d_row_set_int(
    const struct dj_row* _row,
    void*                _into,
    int64_t              _value
)
{
    if (_row->kind != D_ROW_KIND_INT)
    {
        return D_ROW_KIND;
    }

    if ( (_value < _row->int_minimum) ||
         (_value > _row->int_maximum) )
    {
        return D_ROW_RANGE;
    }

    return d_field_write_int(&_row->field, _into, 0u, _value)
               ? D_ROW_OK
               : D_ROW_RANGE;
}

// d_row_set_real
//   sets a REAL row; a NaN, or a value outside its range, is refused.
D_RECORD_FN_RT enum dj_row_status
d_row_set_real(
    const struct dj_row* _row,
    void*                _into,
    double               _value
)
{
    if (_row->kind != D_ROW_KIND_REAL)
    {
        return D_ROW_KIND;
    }

    if (_value != _value)
    {
        return D_ROW_NAN;
    }

    if ( (_value < _row->real_minimum) ||
         (_value > _row->real_maximum) )
    {
        return D_ROW_RANGE;
    }

    return d_field_write_real(&_row->field, _into, 0u, _value)
               ? D_ROW_OK
               : D_ROW_RANGE;
}

// 3.2    d_row_set_choice, d_row_set_choice_named
//------------------------------------------------------------------------------

// d_row_set_choice
//   sets a CHOICE row to the choice at _place.
D_RECORD_FN_RT enum dj_row_status
d_row_set_choice(
    const struct dj_row* _row,
    void*                _into,
    uint32_t             _place
)
{
    if (_row->kind != D_ROW_KIND_CHOICE)
    {
        return D_ROW_KIND;
    }

    if (_place >= _row->choice_count)
    {
        return D_ROW_CHOICE;
    }

    return d_field_write_int(&_row->field, _into, 0u, (int64_t)_place)
               ? D_ROW_OK
               : D_ROW_CHOICE;
}

// d_row_set_choice_named
//   sets a CHOICE row to the choice named _name.
D_RECORD_FN_RT enum dj_row_status
d_row_set_choice_named(
    const struct dj_row* _row,
    void*                _into,
    const char*          _name
)
{
    uint32_t place = 0u;

    if (_row->kind != D_ROW_KIND_CHOICE)
    {
        return D_ROW_KIND;
    }

    for (place = 0u; place < _row->choice_count; ++place)
    {
        if (d_internal_record_same(_row->choices[place], _name))
        {
            break;
        }
    }

    return d_row_set_choice(_row, _into, place);
}

// 3.3    d_row_set_flags
//------------------------------------------------------------------------------

// d_row_set_flags
//   sets a FLAGS row to _bits: bit n is the choice at place n. A bit past
// its choices is refused.
D_RECORD_FN_RT enum dj_row_status
d_row_set_flags(
    const struct dj_row* _row,
    void*                _into,
    uint64_t             _bits
)
{
    if (_row->kind != D_ROW_KIND_FLAGS)
    {
        return D_ROW_KIND;
    }

    if ( (_row->choice_count < 64u) &&
         ((_bits >> _row->choice_count) != 0u) )
    {
        return D_ROW_CHOICE;
    }

    return d_field_write_uint(&_row->field, _into, 0u, _bits)
               ? D_ROW_OK
               : D_ROW_CHOICE;
}

// 3.4    d_row_set_text
//------------------------------------------------------------------------------

// d_row_set_text
//   sets a TEXT row to _length bytes of _text; text its field cannot hold
// with a terminator, or that holds a 0, is refused.
D_RECORD_FN_RT enum dj_row_status
d_row_set_text(
    const struct dj_row* _row,
    void*                _into,
    const char*          _text,
    size_t               _length
)
{
    if (_row->kind != D_ROW_KIND_TEXT)
    {
        return D_ROW_KIND;
    }

    return d_field_write_text(&_row->field, _into, _text, _length)
               ? D_ROW_OK
               : D_ROW_LONG;
}

// 3.5    d_rows_defaults
//------------------------------------------------------------------------------

// d_rows_defaults
//   writes every row's default into the struct at _into. A byte of the
// struct that no row names is left as it was. It gives D_ROW_OK, or the
// first refusal, which a table that passes d_rows_check_table never gives.
D_RECORD_FN_RT enum dj_row_status
d_rows_defaults(
    const struct dj_row* _rows,
    uint32_t             _count,
    void*                _into
)
{
    enum dj_row_status status = D_ROW_OK;
    uint32_t           at     = 0u;

    for (at = 0u; (status == D_ROW_OK) && (at < _count); ++at)
    {
        const struct dj_row* row = &_rows[at];

        switch (row->kind)
        {
            case D_ROW_KIND_BOOL:
                status = d_row_set_bool(row, _into, (row->int_default != 0));
                break;

            case D_ROW_KIND_INT:
                status = d_row_set_int(row, _into, row->int_default);
                break;

            case D_ROW_KIND_REAL:
                status = d_row_set_real(row, _into, row->real_default);
                break;

            case D_ROW_KIND_CHOICE:
                status = d_row_set_choice(row, _into,
                                          (uint32_t)row->int_default);
                break;

            case D_ROW_KIND_FLAGS:
                status = d_row_set_flags(row, _into,
                                         (uint64_t)row->int_default);
                break;

            case D_ROW_KIND_TEXT:
                status = d_row_set_text(
                             row, _into, row->text_default,
                             d_internal_row_length(row->text_default));
                break;

            default:
                status = D_ROW_KIND;
                break;
        }
    }

    return status;
}


//==============================================================================
// 4.  READING
//==============================================================================


// 4.1    d_row_int, d_row_bits, d_row_real, d_row_text
//------------------------------------------------------------------------------

// d_row_int
//   a BOOL row's 0 or 1, an INT row's number, or a CHOICE row's place; 0
// for a row of another kind.
D_RECORD_FN_RT int64_t
d_row_int(
    const struct dj_row* _row,
    const void*          _from
)
{
    int64_t value = 0;

    if ( (_row->kind != D_ROW_KIND_BOOL) &&
         (_row->kind != D_ROW_KIND_INT)  &&
         (_row->kind != D_ROW_KIND_CHOICE) )
    {
        return 0;
    }

    (void)d_field_read_int(&_row->field, _from, 0u, &value);

    return value;
}

// d_row_bits
//   a FLAGS row's bits; 0 for a row of another kind.
D_RECORD_FN_RT uint64_t
d_row_bits(
    const struct dj_row* _row,
    const void*          _from
)
{
    uint64_t bits = 0u;

    if (_row->kind != D_ROW_KIND_FLAGS)
    {
        return 0u;
    }

    (void)d_field_read_uint(&_row->field, _from, 0u, &bits);

    return bits;
}

// d_row_real
//   a REAL row's value; 0 for a row of another kind.
D_RECORD_FN_RT double
d_row_real(
    const struct dj_row* _row,
    const void*          _from
)
{
    double value = 0.0;

    if (_row->kind != D_ROW_KIND_REAL)
    {
        return 0.0;
    }

    (void)d_field_read_real(&_row->field, _from, 0u, &value);

    return value;
}

// d_row_text
//   a TEXT row's text and (if asked) its length; null for a row of another
// kind. A set row's text is terminated.
D_RECORD_FN_RT const char*
d_row_text(
    const struct dj_row* _row,
    const void*          _from,
    size_t*              _length
)
{
    if (_row->kind != D_ROW_KIND_TEXT)
    {
        return NULL;
    }

    return d_field_text(&_row->field, _from, _length);
}

// 4.2    d_row_is_default
//------------------------------------------------------------------------------

// d_row_is_default
//   whether the row's value in the struct at _from is its default. A REAL
// row held in a float is at its default when it holds the default's
// nearest float.
D_RECORD_FN_RT bool
d_row_is_default(
    const struct dj_row* _row,
    const void*          _from
)
{
    bool same = false;

    switch (_row->kind)
    {
        case D_ROW_KIND_BOOL:
        case D_ROW_KIND_INT:
        case D_ROW_KIND_CHOICE:
            same = (d_row_int(_row, _from) == _row->int_default);
            break;

        case D_ROW_KIND_FLAGS:
            same = (d_row_bits(_row, _from) == (uint64_t)_row->int_default);
            break;

        case D_ROW_KIND_REAL:
            if (_row->field.kind == (uint32_t)D_FIELD_F32)
            {
                same = (d_row_real(_row, _from) ==
                        (double)(float)_row->real_default);
            }
            else
            {
                same = (d_row_real(_row, _from) == _row->real_default);
            }

            break;

        case D_ROW_KIND_TEXT:
        {
            size_t      length = 0u;
            const char* text   = d_row_text(_row, _from, &length);

            same = ( (length == d_internal_row_length(_row->text_default)) &&
                     (memcmp(text, _row->text_default, length) == 0) );
            break;
        }

        default:
            same = false;
            break;
    }

    return same;
}


//==============================================================================
// 5.  WHAT IS DERIVED
//==============================================================================


// 5.1    d_rows_check
//------------------------------------------------------------------------------

// d_rows_check
//   whether the struct at _from, however it was filled, holds a value each
// row allows: D_ROW_OK, or the first refusal in the table's order, with
// *_row (if given) the row refused. It is what a document read from
// outside is held to.
D_RECORD_FN_RT enum dj_row_status
d_rows_check(
    const struct dj_row* _rows,
    uint32_t             _count,
    const void*          _from,
    uint32_t*            _row
)
{
    enum dj_row_status status = D_ROW_OK;
    uint32_t           at     = 0u;

    for (at = 0u; at < _count; ++at)
    {
        const struct dj_row* row   = &_rows[at];
        int64_t              whole = 0;
        uint64_t             bits  = 0u;
        double               real  = 0.0;
        size_t               length = 0u;

        switch (row->kind)
        {
            case D_ROW_KIND_BOOL:
                // any byte is a truth value
                break;

            case D_ROW_KIND_INT:
                if ( (!d_field_read_int(&row->field, _from, 0u, &whole)) ||
                     (whole < row->int_minimum)                           ||
                     (whole > row->int_maximum) )
                {
                    status = D_ROW_RANGE;
                }

                break;

            case D_ROW_KIND_REAL:
                (void)d_field_read_real(&row->field, _from, 0u, &real);

                if (real != real)
                {
                    status = D_ROW_NAN;
                }
                else if ( (real < row->real_minimum) ||
                          (real > row->real_maximum) )
                {
                    status = D_ROW_RANGE;
                }

                break;

            case D_ROW_KIND_CHOICE:
                if ( (!d_field_read_int(&row->field, _from, 0u, &whole)) ||
                     (whole < 0)                                          ||
                     (whole >= (int64_t)row->choice_count) )
                {
                    status = D_ROW_CHOICE;
                }

                break;

            case D_ROW_KIND_FLAGS:
                (void)d_field_read_uint(&row->field, _from, 0u, &bits);

                if ( (row->choice_count < 64u) &&
                     ((bits >> row->choice_count) != 0u) )
                {
                    status = D_ROW_CHOICE;
                }

                break;

            case D_ROW_KIND_TEXT:
                (void)d_field_text(&row->field, _from, &length);

                // text that fills its field has no terminator
                if (length >= (size_t)row->field.count)
                {
                    status = D_ROW_LONG;
                }

                break;

            default:
                status = D_ROW_KIND;
                break;
        }

        if (status != D_ROW_OK)
        {
            break;
        }
    }

    if ( (status != D_ROW_OK) &&
         (_row != NULL) )
    {
        *_row = at;
    }

    return status;
}

// 5.2    d_rows_hash
//------------------------------------------------------------------------------

// d_internal_row_before
//   whether the name _a sorts before the name _b, byte by byte.
D_RECORD_FN bool
d_internal_row_before(
    const char* _a,
    const char* _b
)
{
    size_t i = 0u;

    while ( (_a[i] != '\0') &&
            (_a[i] == _b[i]) )
    {
        ++i;
    }

    return ((unsigned char)_a[i] < (unsigned char)_b[i]);
}

// d_rows_hash
//   feeds the parameters in the struct at _from: the count of rows, then
// each row as its name and its value, in the order of the rows' names. So
// two tables that say the same rows in another order hash the same, and a
// row added, taken away or renamed changes the hash. A REAL that is a NaN
// marks _state refused, as the hash does. Nothing is allocated; the rows
// are walked in name order by search, which a table's size allows.
D_RECORD_FN_RT void
d_rows_hash(
    struct dj_hash*      _state,
    const struct dj_row* _rows,
    uint32_t             _count,
    const void*          _from
)
{
    const char* last = NULL;
    uint32_t    done = 0u;
    uint32_t    at   = 0u;

    d_hash_u64(_state, (uint64_t)_count);

    for (done = 0u; done < _count; ++done)
    {
        const struct dj_row* next = NULL;

        // the least name after the last one fed
        for (at = 0u; at < _count; ++at)
        {
            const char* name = _rows[at].field.name;

            if ( ( (last == NULL) ||
                   d_internal_row_before(last, name) ) &&
                 ( (next == NULL) ||
                   d_internal_row_before(name, next->field.name) ) )
            {
                next = &_rows[at];
            }
        }

        // names are unique in a checked table; a table with a name twice
        // feeds it once
        if (next == NULL)
        {
            break;
        }

        last = next->field.name;
        d_hash_text(_state, last, d_internal_row_length(last));
        d_field_hash(_state, &next->field, _from);
    }

    return;
}


#endif  // GENTERP_C_KIT_ROW_H
