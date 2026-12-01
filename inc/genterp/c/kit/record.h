/*******************************************************************************
* genterp [c/kit]                                                       record.h
*
*   A record's fields, said once. A record is a plain struct of fixed size:
* integers, reals, truth values and text held in place, with no pointer and
* no padding. Its type is described by one constant list of fields, and
* everything else that must know the type is derived from that list: the
* check that the list covers the struct, the hash, equality, the place of a
* NaN, and typed reading and writing of any field by a host that was never
* compiled against the struct.
*   A FIELD MAY POINT. A link is an integer that is a row's place in a
* named table; a span is a stretch of a named text. Neither is a pointer:
* both are numbers a host reads as it reads any other, and both are held
* to what they name by table.h. So a tree, a graph and a paragraph with
* its marks are all flat tables and text.
*   THE LIST IS CHECKED, NOT TRUSTED. d_record_check holds that the fields
* stand in order, that none overlaps another, and that no byte of the struct
* lies outside them: a byte that no field names is padding, and padding is
* never the same everywhere. The check is a constant expression from C++14,
* so a C++ build can hold a list by a static assertion; a C build holds the
* struct's size by D_RECORD_SIZE_IS and runs the check in its suite.
*   THE HASH is the kit's (hash.h): each field low byte first, whatever the
* platform's order, a fixed array as its elements, text in place as its
* length and then its bytes. A record of 4-byte fields with no padding
* hashes as its bytes lie on a little-endian platform, and gives that value
* on every other.
*   This file is a kit: written in djinterp's style and names, to move to
* djinterp, where genterp will forward to it.
*
*
* path:      /inc/genterp/c/kit/record.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.11.16
*******************************************************************************/

#ifndef GENTERP_C_KIT_RECORD_H
#define GENTERP_C_KIT_RECORD_H 1

/*
TABLE OF CONTENTS
=================
1.  QUALIFIERS
    ----------
    1.  D_RECORD_FN
    2.  D_RECORD_FN_RT
2.  FIELDS
    ------
    1.  dj_field_kind
    2.  dj_field_flag
    3.  dj_field
    4.  D_FIELD, D_FIELD_ARRAY, D_FIELD_TEXT, D_FIELD_UNHASHED_AT, D_FIELD_AT,
        D_FIELD_LINK_TO, D_FIELD_PARENT_IN, D_FIELD_SPAN_IN
    5.  d_field_size, d_field_bytes
3.  RECORDS
    -------
    1.  dj_record
    2.  D_RECORD, D_RECORD_OF, D_RECORD_SIZE_IS
    3.  dj_record_status
    4.  d_record_check
    5.  d_record_find
4.  READING AND WRITING A FIELD
    ---------------------------
    1.  d_field_read_int, d_field_read_uint, d_field_read_real
    2.  d_field_write_int, d_field_write_uint, d_field_write_real
    3.  d_field_text, d_field_write_text
    4.  d_field_span
5.  WHAT IS DERIVED
    ---------------
    1.  d_field_hash
    2.  d_record_hash, d_record_hash_rows, d_record_hash_table
    3.  d_record_refusal
    4.  d_record_equal
*/

// std
#include <stdbool.h>  // bool
#include <stddef.h>   // size_t, offsetof
#include <string.h>   // memcpy, memset
// djinterp
#ifdef __cplusplus
    #include <djinterp/cpp/djinterp.hpp>  // framework root
#else
    #include <djinterp/c/djinterp.h>      // framework root
#endif  // __cplusplus
// re_std
#include <re_std/c/cstdint/dstdint.h>  // uint8_t ... uint64_t, INT64_C
// genterp
#include "hash.h"  // dj_hash, d_hash_*


//==============================================================================
// 1.  QUALIFIERS
//==============================================================================


// 1.1    D_RECORD_FN
//------------------------------------------------------------------------------

// D_RECORD_FN
//   qualifier: a kernel that reads a field list and nothing else. constexpr
// from C++14 when the header is compiled as C++; a header inline in C.
#ifdef __cplusplus
    #define D_RECORD_FN             D_CONSTEXPR_CPP14 D_INLINE
#else
    #define D_RECORD_FN             D_INLINE
#endif  // __cplusplus

// 1.2    D_RECORD_FN_RT
//------------------------------------------------------------------------------

// D_RECORD_FN_RT
//   qualifier: a kernel that reads or writes a record's bytes, and so is
// never constexpr; a header inline in both languages.
#define D_RECORD_FN_RT              D_INLINE


//==============================================================================
// 2.  FIELDS
//==============================================================================


// 2.1    dj_field_kind
//------------------------------------------------------------------------------

// dj_field_kind
//   enum: what one element of a field is. Every kind has one size on every
// platform.
enum dj_field_kind
{
    D_FIELD_U8    = 0,
    D_FIELD_U16   = 1,
    D_FIELD_U32   = 2,
    D_FIELD_U64   = 3,
    D_FIELD_I8    = 4,
    D_FIELD_I16   = 5,
    D_FIELD_I32   = 6,
    D_FIELD_I64   = 7,
    D_FIELD_BOOL  = 8,   // one byte: 0, or anything else for true
    D_FIELD_F32   = 9,
    D_FIELD_F64   = 10,
    D_FIELD_CHARS = 11,  // text in place: its count is its capacity in
                         // bytes, and it ends at its first 0 or its capacity
    D_FIELD_SPAN  = 12   // a dj_span: a stretch of the text its target names
};

// dj_span
//   struct: a stretch of text held elsewhere: where it begins, in bytes
// from that text's start, and how many bytes it is. It is what a
// D_FIELD_SPAN field holds: eight bytes, two 32-bit numbers.
struct dj_span
{
    uint32_t offset;
    uint32_t length;
};

// 2.2    dj_field_flag
//------------------------------------------------------------------------------

// dj_field_flag
//   enum: bits of a field's flags.
enum dj_field_flag
{
    D_FIELD_UNHASHED = 1,  // part of the struct, and no part of what it
                           // says: left out of the hash and of equality
    D_FIELD_LINK     = 2,  // an integer that is a row's place in the table
                           // its target names, or -1 for none
    D_FIELD_ACYCLIC  = 4   // a link into its own table that, followed, never
                           // comes back: a tree's parent
};

// 2.3    dj_field
//------------------------------------------------------------------------------

// dj_field
//   struct: one field of a record: its name, what it holds and where.
struct dj_field
{
    const char* name;
    uint32_t    kind;    // enum dj_field_kind
    uint32_t    offset;  // bytes from the record's start
    uint32_t    count;   // elements: 1, a fixed array's length, or a
                         // CHARS field's capacity
    uint32_t    flags;   // D_FIELD_* bits
    const char* target;  // a link's table, or a span's text, by name; else
                         // null
};

// 2.4    D_FIELD, D_FIELD_ARRAY, D_FIELD_TEXT, D_FIELD_UNHASHED_AT, D_FIELD_AT,
//        D_FIELD_LINK_TO, D_FIELD_PARENT_IN, D_FIELD_SPAN_IN
//------------------------------------------------------------------------------

// D_FIELD
//   macro: one member of `type`, holding one element of `kind`.
#define D_FIELD(type, member, kind)                                            \
    { #member, (uint32_t)(kind), (uint32_t)offsetof(type, member), 1u, 0u,     \
      NULL }

// D_FIELD_NAMED
//   macro: one member of `type`, under a name that is not the member's:
// `budget.steps` for a member `budget_steps`.
#define D_FIELD_NAMED(name, type, member, kind)                                \
    { (name), (uint32_t)(kind), (uint32_t)offsetof(type, member), 1u, 0u,      \
      NULL }

// D_FIELD_ARRAY
//   macro: a member that is a fixed array of `count` elements of `kind`.
#define D_FIELD_ARRAY(type, member, kind, count)                               \
    { #member, (uint32_t)(kind), (uint32_t)offsetof(type, member),             \
      (uint32_t)(count), 0u, NULL }

// D_FIELD_TEXT
//   macro: a member that is an array of char holding text in place. Its
// capacity is the member's size.
#define D_FIELD_TEXT(type, member)                                             \
    { #member, (uint32_t)D_FIELD_CHARS, (uint32_t)offsetof(type, member),      \
      (uint32_t)sizeof(((type*)0)->member), 0u, NULL }

// D_FIELD_UNHASHED_AT
//   macro: one member of `type` that is no part of what the record says.
#define D_FIELD_UNHASHED_AT(type, member, kind)                                \
    { #member, (uint32_t)(kind), (uint32_t)offsetof(type, member), 1u,         \
      (uint32_t)D_FIELD_UNHASHED, NULL }

// D_FIELD_AT
//   macro: a field by its offset, for a record that has no struct: a row of
// three floats, say.
#define D_FIELD_AT(name, kind, offset, count)                                  \
    { (name), (uint32_t)(kind), (uint32_t)(offset), (uint32_t)(count), 0u,     \
      NULL }

// D_FIELD_LINK_TO
//   macro: one integer member of `type` that is a row's place in the table
// named `table`, or -1 for none.
#define D_FIELD_LINK_TO(type, member, kind, table)                             \
    { #member, (uint32_t)(kind), (uint32_t)offsetof(type, member), 1u,         \
      (uint32_t)D_FIELD_LINK, (table) }

// D_FIELD_PARENT_IN
//   macro: a link into the record's own table, named `table`, that never
// comes back to where it began: a tree's parent.
#define D_FIELD_PARENT_IN(type, member, kind, table)                           \
    { #member, (uint32_t)(kind), (uint32_t)offsetof(type, member), 1u,         \
      (uint32_t)D_FIELD_LINK | (uint32_t)D_FIELD_ACYCLIC, (table) }

// D_FIELD_SPAN_IN
//   macro: one member of `type` that is a dj_span of the text named `text`.
#define D_FIELD_SPAN_IN(type, member, text)                                    \
    { #member, (uint32_t)D_FIELD_SPAN, (uint32_t)offsetof(type, member), 1u,   \
      0u, (text) }

// 2.5    d_field_size, d_field_bytes
//------------------------------------------------------------------------------

// d_field_size
//   the bytes of one element of _kind, or 0 when _kind is no kind.
D_RECORD_FN uint32_t
d_field_size(
    uint32_t _kind
)
{
    uint32_t size = 0u;

    switch (_kind)
    {
        case D_FIELD_U8:
        case D_FIELD_I8:
        case D_FIELD_BOOL:
        case D_FIELD_CHARS:
            size = 1u;
            break;

        case D_FIELD_U16:
        case D_FIELD_I16:
            size = 2u;
            break;

        case D_FIELD_U32:
        case D_FIELD_I32:
        case D_FIELD_F32:
            size = 4u;
            break;

        case D_FIELD_U64:
        case D_FIELD_I64:
        case D_FIELD_F64:
        case D_FIELD_SPAN:
            size = 8u;
            break;

        default:
            size = 0u;
            break;
    }

    return size;
}

// d_field_bytes
//   the bytes _field takes in its record: its element's size, _count times.
D_RECORD_FN uint32_t
d_field_bytes(
    const struct dj_field* _field
)
{
    return d_field_size(_field->kind) * _field->count;
}


//==============================================================================
// 3.  RECORDS
//==============================================================================


// 3.1    dj_record
//------------------------------------------------------------------------------

// dj_record
//   struct: a record type: its name, its fields in the order they lie, and
// its size.
struct dj_record
{
    const char*            name;
    const struct dj_field* fields;
    uint32_t               field_count;
    uint32_t               size;  // bytes: the struct's sizeof
};

// 3.2    D_RECORD, D_RECORD_OF, D_RECORD_SIZE_IS
//------------------------------------------------------------------------------

// D_RECORD
//   macro: the record type of the struct `type`, over the array `fields`.
#define D_RECORD(name, type, fields)                                           \
    { (name), (fields),                                                        \
      (uint32_t)(sizeof(fields) / sizeof((fields)[0])),                        \
      (uint32_t)sizeof(type) }

// D_RECORD_OF
//   macro: a record type of `size` bytes that has no struct, over the array
// `fields`.
#define D_RECORD_OF(name, size, fields)                                        \
    { (name), (fields),                                                        \
      (uint32_t)(sizeof(fields) / sizeof((fields)[0])),                        \
      (uint32_t)(size) }

// D_RECORD_SIZE_IS
//   macro: a static assertion that `type` is `bytes` bytes: the sum of its
// fields as its list gives them. With d_record_check, which holds that the
// list covers that size with no gap, it says the struct has no padding.
#define D_RECORD_SIZE_IS(type, bytes)                                          \
    D_STATIC_ASSERT(sizeof(type) == (bytes),                                   \
                    "a record's size is the sum of its fields")

// 3.3    dj_record_status
//------------------------------------------------------------------------------

// dj_record_status
//   enum: what d_record_check finds.
enum dj_record_status
{
    D_RECORD_OK      = 0,
    D_RECORD_EMPTY   = 1,  // no field, or no size
    D_RECORD_NAME    = 2,  // a field with no name, or a name used twice
    D_RECORD_KIND    = 3,  // a field of no kind, or of no element
    D_RECORD_OVERLAP = 4,  // a field that begins before the last one ends
    D_RECORD_GAP     = 5,  // bytes before a field that no field names
    D_RECORD_TAIL    = 6   // the fields end before or after the record does
};

// 3.4    d_record_check
//------------------------------------------------------------------------------

// d_internal_record_same
//   whether two names are the same text.
D_RECORD_FN bool
d_internal_record_same(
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

    return (_a[i] == _b[i]);
}

// d_record_check
//   whether _record's list describes a record a host can read: every field
// named once, of a kind, in the order it lies, with no byte of the record
// outside a field. When it does not, *_field (if given) is the first field
// at fault, or the count of fields when the fault is the record's end.
D_RECORD_FN enum dj_record_status
d_record_check(
    const struct dj_record* _record,
    uint32_t*               _field
)
{
    enum dj_record_status status = D_RECORD_OK;
    uint32_t              end    = 0u;
    uint32_t              at     = 0u;
    uint32_t              other  = 0u;

    if ( (_record->fields == NULL)  ||
         (_record->field_count == 0u) ||
         (_record->size == 0u) )
    {
        status = D_RECORD_EMPTY;
    }

    for (at = 0u;
         (status == D_RECORD_OK) && (at < _record->field_count);
         ++at)
    {
        const struct dj_field* field = &_record->fields[at];

        if ( (field->name == NULL) ||
             (field->name[0] == '\0') )
        {
            status = D_RECORD_NAME;
        }
        else if (d_field_bytes(field) == 0u)
        {
            status = D_RECORD_KIND;
        }
        else if (field->offset < end)
        {
            status = D_RECORD_OVERLAP;
        }
        else if (field->offset > end)
        {
            status = D_RECORD_GAP;
        }
        else
        {
            end = field->offset + d_field_bytes(field);

            for (other = 0u; other < at; ++other)
            {
                if (d_internal_record_same(_record->fields[other].name,
                                           field->name))
                {
                    status = D_RECORD_NAME;
                }
            }
        }

        if (status != D_RECORD_OK)
        {
            break;
        }
    }

    if ( (status == D_RECORD_OK) &&
         (end != _record->size) )
    {
        status = D_RECORD_TAIL;
    }

    if ( (status != D_RECORD_OK) &&
         (_field != NULL) )
    {
        *_field = at;
    }

    return status;
}

// 3.5    d_record_find
//------------------------------------------------------------------------------

// d_record_find
//   the place of the field named _name in _record's list, or the count of
// its fields when it has none of that name.
D_RECORD_FN uint32_t
d_record_find(
    const struct dj_record* _record,
    const char*             _name
)
{
    uint32_t at = 0u;

    for (at = 0u; at < _record->field_count; ++at)
    {
        if (d_internal_record_same(_record->fields[at].name, _name))
        {
            break;
        }
    }

    return at;
}


//==============================================================================
// 4.  READING AND WRITING A FIELD
//==============================================================================
// A host that was never compiled against a struct reads it by its list.
// Each of these takes the record's first byte, a field of its list and the
// element wanted; each gives false, and touches nothing, when the field is
// not of a kind it serves, the element is past the field's count, or the
// value does not fit.


// d_internal_field_at
//   the first byte of element _index of _field in the record at _row.
D_RECORD_FN_RT const unsigned char*
d_internal_field_at(
    const struct dj_field* _field,
    const void*            _row,
    uint32_t               _index
)
{
    return ((const unsigned char*)_row) + _field->offset +
           ((size_t)_index * d_field_size(_field->kind));
}

// 4.1    d_field_read_int, d_field_read_uint, d_field_read_real
//------------------------------------------------------------------------------

// d_field_read_uint
//   an unsigned or truth-valued element, as 64 bits.
D_RECORD_FN_RT bool
d_field_read_uint(
    const struct dj_field* _field,
    const void*            _row,
    uint32_t               _index,
    uint64_t*              _value
)
{
    const unsigned char* at = NULL;
    uint8_t              u8 = 0u;
    uint16_t             u16 = 0u;
    uint32_t             u32 = 0u;
    uint64_t             u64 = 0u;
    bool                 ok  = (_index < _field->count);

    if (!ok)
    {
        return false;
    }

    at = d_internal_field_at(_field, _row, _index);

    switch (_field->kind)
    {
        case D_FIELD_U8:
            memcpy(&u8, at, sizeof(u8));
            *_value = u8;
            break;

        case D_FIELD_BOOL:
            memcpy(&u8, at, sizeof(u8));
            *_value = (u8 != 0u) ? 1u : 0u;
            break;

        case D_FIELD_U16:
            memcpy(&u16, at, sizeof(u16));
            *_value = u16;
            break;

        case D_FIELD_U32:
            memcpy(&u32, at, sizeof(u32));
            *_value = u32;
            break;

        case D_FIELD_U64:
            memcpy(&u64, at, sizeof(u64));
            *_value = u64;
            break;

        default:
            ok = false;
            break;
    }

    return ok;
}

// d_field_read_int
//   an integer element of any kind but U64 past INT64_MAX, as 64 bits
// signed: a truth value as 0 or 1.
D_RECORD_FN_RT bool
d_field_read_int(
    const struct dj_field* _field,
    const void*            _row,
    uint32_t               _index,
    int64_t*               _value
)
{
    const unsigned char* at  = NULL;
    int8_t               i8  = 0;
    int16_t              i16 = 0;
    int32_t              i32 = 0;
    int64_t              i64 = 0;
    uint64_t             u64 = 0u;
    bool                 ok  = (_index < _field->count);

    if (!ok)
    {
        return false;
    }

    at = d_internal_field_at(_field, _row, _index);

    switch (_field->kind)
    {
        case D_FIELD_I8:
            memcpy(&i8, at, sizeof(i8));
            *_value = i8;
            break;

        case D_FIELD_I16:
            memcpy(&i16, at, sizeof(i16));
            *_value = i16;
            break;

        case D_FIELD_I32:
            memcpy(&i32, at, sizeof(i32));
            *_value = i32;
            break;

        case D_FIELD_I64:
            memcpy(&i64, at, sizeof(i64));
            *_value = i64;
            break;

        default:
            ok = d_field_read_uint(_field, _row, _index, &u64) &&
                 (u64 <= (uint64_t)INT64_MAX);

            if (ok)
            {
                *_value = (int64_t)u64;
            }

            break;
    }

    return ok;
}

// d_field_read_real
//   a real element, as a double: a float is widened, which is exact.
D_RECORD_FN_RT bool
d_field_read_real(
    const struct dj_field* _field,
    const void*            _row,
    uint32_t               _index,
    double*                _value
)
{
    const unsigned char* at  = NULL;
    float                f32 = 0.0f;
    double               f64 = 0.0;
    bool                 ok  = (_index < _field->count);

    if (!ok)
    {
        return false;
    }

    at = d_internal_field_at(_field, _row, _index);

    switch (_field->kind)
    {
        case D_FIELD_F32:
            memcpy(&f32, at, sizeof(f32));
            *_value = (double)f32;
            break;

        case D_FIELD_F64:
            memcpy(&f64, at, sizeof(f64));
            *_value = f64;
            break;

        default:
            ok = false;
            break;
    }

    return ok;
}

// 4.2    d_field_write_int, d_field_write_uint, d_field_write_real
//------------------------------------------------------------------------------

// d_field_write_uint
//   writes an unsigned or truth-valued element. A value past the kind's
// most is refused; a truth value takes 0 or 1.
D_RECORD_FN_RT bool
d_field_write_uint(
    const struct dj_field* _field,
    void*                  _row,
    uint32_t               _index,
    uint64_t               _value
)
{
    unsigned char* at  = NULL;
    uint8_t        u8  = (uint8_t)_value;
    uint16_t       u16 = (uint16_t)_value;
    uint32_t       u32 = (uint32_t)_value;
    bool           ok  = (_index < _field->count);

    if (!ok)
    {
        return false;
    }

    at = ((unsigned char*)_row) + _field->offset +
         ((size_t)_index * d_field_size(_field->kind));

    switch (_field->kind)
    {
        case D_FIELD_BOOL:
            ok = (_value <= 1u);

            if (ok)
            {
                memcpy(at, &u8, sizeof(u8));
            }

            break;

        case D_FIELD_U8:
            ok = (_value <= 0xffu);

            if (ok)
            {
                memcpy(at, &u8, sizeof(u8));
            }

            break;

        case D_FIELD_U16:
            ok = (_value <= 0xffffu);

            if (ok)
            {
                memcpy(at, &u16, sizeof(u16));
            }

            break;

        case D_FIELD_U32:
            ok = (_value <= 0xffffffffu);

            if (ok)
            {
                memcpy(at, &u32, sizeof(u32));
            }

            break;

        case D_FIELD_U64:
            memcpy(at, &_value, sizeof(_value));
            break;

        default:
            ok = false;
            break;
    }

    return ok;
}

// d_field_write_int
//   writes an integer element of any kind. A value outside the kind's
// range is refused.
D_RECORD_FN_RT bool
d_field_write_int(
    const struct dj_field* _field,
    void*                  _row,
    uint32_t               _index,
    int64_t                _value
)
{
    unsigned char* at  = NULL;
    int8_t         i8  = (int8_t)_value;
    int16_t        i16 = (int16_t)_value;
    int32_t        i32 = (int32_t)_value;
    bool           ok  = (_index < _field->count);

    if (!ok)
    {
        return false;
    }

    at = ((unsigned char*)_row) + _field->offset +
         ((size_t)_index * d_field_size(_field->kind));

    switch (_field->kind)
    {
        case D_FIELD_I8:
            ok = ( (_value >= -128) &&
                   (_value <= 127) );

            if (ok)
            {
                memcpy(at, &i8, sizeof(i8));
            }

            break;

        case D_FIELD_I16:
            ok = ( (_value >= -32768) &&
                   (_value <= 32767) );

            if (ok)
            {
                memcpy(at, &i16, sizeof(i16));
            }

            break;

        case D_FIELD_I32:
            ok = ( (_value >= INT64_C(-2147483648)) &&
                   (_value <= INT64_C(2147483647)) );

            if (ok)
            {
                memcpy(at, &i32, sizeof(i32));
            }

            break;

        case D_FIELD_I64:
            memcpy(at, &_value, sizeof(_value));
            break;

        default:
            ok = (_value >= 0) &&
                 d_field_write_uint(_field, _row, _index, (uint64_t)_value);
            break;
    }

    return ok;
}

// d_field_write_real
//   writes a real element. A NaN is refused. A float takes the nearest
// float, and a value past a float's range is refused.
D_RECORD_FN_RT bool
d_field_write_real(
    const struct dj_field* _field,
    void*                  _row,
    uint32_t               _index,
    double                 _value
)
{
    unsigned char* at  = NULL;
    float          f32 = 0.0f;
    bool           ok  = ( (_index < _field->count) &&
                           (_value == _value) );

    if (!ok)
    {
        return false;
    }

    at = ((unsigned char*)_row) + _field->offset +
         ((size_t)_index * d_field_size(_field->kind));

    switch (_field->kind)
    {
        case D_FIELD_F32:
            // the largest float is 2^128 - 2^104
            ok = ( (_value >= -3.4028234663852886e38) &&
                   (_value <= 3.4028234663852886e38) );

            if (ok)
            {
                f32 = (float)_value;
                memcpy(at, &f32, sizeof(f32));
            }

            break;

        case D_FIELD_F64:
            memcpy(at, &_value, sizeof(_value));
            break;

        default:
            ok = false;
            break;
    }

    return ok;
}

// 4.3    d_field_text, d_field_write_text
//------------------------------------------------------------------------------

// d_field_text
//   a CHARS field's text, and (if asked) its length: it ends at its first
// 0 or at its capacity, so it is not always terminated. Null for a field
// of another kind.
D_RECORD_FN_RT const char*
d_field_text(
    const struct dj_field* _field,
    const void*            _row,
    size_t*                _length
)
{
    const char* text   = NULL;
    size_t      length = 0u;

    if (_field->kind != D_FIELD_CHARS)
    {
        return NULL;
    }

    text = ((const char*)_row) + _field->offset;

    while ( (length < _field->count) &&
            (text[length] != '\0') )
    {
        ++length;
    }

    if (_length != NULL)
    {
        *_length = length;
    }

    return text;
}

// d_field_write_text
//   writes _length bytes of _text to a CHARS field, and zeroes the rest of
// it, so its bytes are the same however it was written before. Text that
// leaves no room for a terminator, or holds a 0, is refused.
D_RECORD_FN_RT bool
d_field_write_text(
    const struct dj_field* _field,
    void*                  _row,
    const char*            _text,
    size_t                 _length
)
{
    char*  at = NULL;
    size_t i  = 0u;

    if ( (_field->kind != D_FIELD_CHARS) ||
         (_length >= _field->count) )
    {
        return false;
    }

    for (i = 0u; i < _length; ++i)
    {
        if (_text[i] == '\0')
        {
            return false;
        }
    }

    at = ((char*)_row) + _field->offset;
    memset(at, 0, _field->count);

    if (_length > 0u)
    {
        memcpy(at, _text, _length);
    }

    return true;
}

// 4.4    d_field_span
//------------------------------------------------------------------------------

// d_field_span
//   a SPAN element: where a stretch of its target text begins, and how
// long it is.
D_RECORD_FN_RT bool
d_field_span(
    const struct dj_field* _field,
    const void*            _row,
    uint32_t               _index,
    struct dj_span*        _span
)
{
    const unsigned char* at = NULL;

    if ( (_field->kind != D_FIELD_SPAN) ||
         (_index >= _field->count) )
    {
        return false;
    }

    at = d_internal_field_at(_field, _row, _index);
    memcpy(&_span->offset, at, sizeof(_span->offset));
    memcpy(&_span->length, at + sizeof(_span->offset), sizeof(_span->length));

    return true;
}


//==============================================================================
// 5.  WHAT IS DERIVED
//==============================================================================


// 5.1    d_field_hash
//------------------------------------------------------------------------------

// d_field_hash
//   feeds one field of the record at _row: each element low byte first; a
// CHARS field as text, its length and then its bytes. An unhashed field
// feeds nothing.
D_RECORD_FN_RT void
d_field_hash(
    struct dj_hash*        _state,
    const struct dj_field* _field,
    const void*            _row
)
{
    uint32_t index = 0u;
    uint64_t u64   = 0u;
    int64_t  i64   = 0;
    float    f32   = 0.0f;
    double   f64   = 0.0;
    size_t   length = 0u;

    if ((_field->flags & (uint32_t)D_FIELD_UNHASHED) != 0u)
    {
        return;
    }

    if (_field->kind == D_FIELD_CHARS)
    {
        const char* text = d_field_text(_field, _row, &length);

        d_hash_text(_state, text, length);

        return;
    }

    for (index = 0u; index < _field->count; ++index)
    {
        switch (_field->kind)
        {
            case D_FIELD_U8:
                (void)d_field_read_uint(_field, _row, index, &u64);
                d_hash_u8(_state, (uint8_t)u64);
                break;

            case D_FIELD_BOOL:
                (void)d_field_read_uint(_field, _row, index, &u64);
                d_hash_bool(_state, (u64 != 0u));
                break;

            case D_FIELD_U16:
                (void)d_field_read_uint(_field, _row, index, &u64);
                d_hash_u16(_state, (uint16_t)u64);
                break;

            case D_FIELD_U32:
                (void)d_field_read_uint(_field, _row, index, &u64);
                d_hash_u32(_state, (uint32_t)u64);
                break;

            case D_FIELD_U64:
                (void)d_field_read_uint(_field, _row, index, &u64);
                d_hash_u64(_state, u64);
                break;

            case D_FIELD_I8:
                (void)d_field_read_int(_field, _row, index, &i64);
                d_hash_i8(_state, (int8_t)i64);
                break;

            case D_FIELD_I16:
                (void)d_field_read_int(_field, _row, index, &i64);
                d_hash_i16(_state, (int16_t)i64);
                break;

            case D_FIELD_I32:
                (void)d_field_read_int(_field, _row, index, &i64);
                d_hash_i32(_state, (int32_t)i64);
                break;

            case D_FIELD_I64:
                (void)d_field_read_int(_field, _row, index, &i64);
                d_hash_i64(_state, i64);
                break;

            case D_FIELD_F32:
                memcpy(&f32, d_internal_field_at(_field, _row, index),
                       sizeof(f32));
                d_hash_f32(_state, f32);
                break;

            case D_FIELD_F64:
                memcpy(&f64, d_internal_field_at(_field, _row, index),
                       sizeof(f64));
                d_hash_f64(_state, f64);
                break;

            case D_FIELD_SPAN:
            {
                struct dj_span span = { 0u, 0u };

                (void)d_field_span(_field, _row, index, &span);
                d_hash_u32(_state, span.offset);
                d_hash_u32(_state, span.length);
                break;
            }

            default:
                break;
        }
    }

    return;
}

// 5.2    d_record_hash, d_record_hash_rows, d_record_hash_table
//------------------------------------------------------------------------------

// d_record_hash
//   feeds the one record at _row: its fields in the order they lie.
D_RECORD_FN_RT void
d_record_hash(
    struct dj_hash*         _state,
    const struct dj_record* _record,
    const void*             _row
)
{
    uint32_t at = 0u;

    for (at = 0u; at < _record->field_count; ++at)
    {
        d_field_hash(_state, &_record->fields[at], _row);
    }

    return;
}

// d_record_hash_rows
//   feeds _count records that lie one after another from _rows, and
// nothing before them: for rows whose count is fixed, or is fed elsewhere.
D_RECORD_FN_RT void
d_record_hash_rows(
    struct dj_hash*         _state,
    const struct dj_record* _record,
    const void*             _rows,
    size_t                  _count
)
{
    const unsigned char* row = (const unsigned char*)_rows;
    size_t               i   = 0u;

    for (i = 0u; i < _count; ++i)
    {
        d_record_hash(_state, _record, row + (i * _record->size));
    }

    return;
}

// d_record_hash_table
//   feeds a table: its count as 64 bits, then its _count records. A table
// whose length varies is fed so, and two tables fed one after the other
// cannot then be mistaken for one.
D_RECORD_FN_RT void
d_record_hash_table(
    struct dj_hash*         _state,
    const struct dj_record* _record,
    const void*             _rows,
    size_t                  _count
)
{
    d_hash_u64(_state, (uint64_t)_count);
    d_record_hash_rows(_state, _record, _rows, _count);

    return;
}

// 5.3    d_record_refusal
//------------------------------------------------------------------------------

// d_record_refusal
//   whether any hashed real of _count records from _rows is a NaN. When
// one is, *_row and *_field (each if given) are the first: the record's
// place and the field's place in the list. It is what a refused hash is
// explained by.
D_RECORD_FN_RT bool
d_record_refusal(
    const struct dj_record* _record,
    const void*             _rows,
    size_t                  _count,
    size_t*                 _row,
    uint32_t*               _field
)
{
    const unsigned char* row = (const unsigned char*)_rows;
    size_t               i   = 0u;
    uint32_t             at  = 0u;
    uint32_t             e   = 0u;
    double               value = 0.0;

    for (i = 0u; i < _count; ++i)
    {
        for (at = 0u; at < _record->field_count; ++at)
        {
            const struct dj_field* field = &_record->fields[at];

            if ( ((field->flags & (uint32_t)D_FIELD_UNHASHED) != 0u) ||
                 ( (field->kind != D_FIELD_F32) &&
                   (field->kind != D_FIELD_F64) ) )
            {
                continue;
            }

            for (e = 0u; e < field->count; ++e)
            {
                (void)d_field_read_real(field, row + (i * _record->size), e,
                                        &value);

                if (value != value)
                {
                    if (_row != NULL)
                    {
                        *_row = i;
                    }

                    if (_field != NULL)
                    {
                        *_field = at;
                    }

                    return true;
                }
            }
        }
    }

    return false;
}

// 5.4    d_record_equal
//------------------------------------------------------------------------------

// d_record_equal
//   whether the records at _a and _b say the same: every hashed field the
// same, bit for bit, and text the same up to its end. It holds exactly
// when the two feed a hash the same bytes: -0.0 is not +0.0 here either.
D_RECORD_FN_RT bool
d_record_equal(
    const struct dj_record* _record,
    const void*             _a,
    const void*             _b
)
{
    uint32_t at = 0u;

    for (at = 0u; at < _record->field_count; ++at)
    {
        const struct dj_field* field = &_record->fields[at];

        if ((field->flags & (uint32_t)D_FIELD_UNHASHED) != 0u)
        {
            continue;
        }

        if (field->kind == D_FIELD_CHARS)
        {
            size_t      length_a = 0u;
            size_t      length_b = 0u;
            const char* text_a   = d_field_text(field, _a, &length_a);
            const char* text_b   = d_field_text(field, _b, &length_b);

            if ( (length_a != length_b) ||
                 (memcmp(text_a, text_b, length_a) != 0) )
            {
                return false;
            }
        }
        else if (memcmp(((const unsigned char*)_a) + field->offset,
                        ((const unsigned char*)_b) + field->offset,
                        d_field_bytes(field)) != 0)
        {
            // a truth value is one byte, and any nonzero byte is true
            uint32_t e     = 0u;
            uint64_t one   = 0u;
            uint64_t other = 0u;

            if (field->kind != D_FIELD_BOOL)
            {
                return false;
            }

            for (e = 0u; e < field->count; ++e)
            {
                (void)d_field_read_uint(field, _a, e, &one);
                (void)d_field_read_uint(field, _b, e, &other);

                if (one != other)
                {
                    return false;
                }
            }
        }
    }

    return true;
}


#endif  // GENTERP_C_KIT_RECORD_H
