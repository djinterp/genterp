/*******************************************************************************
* genterp [c/kit]                                                        table.h
*
*   What something made, as a set a host reads with no parser: tables, each
* a count of records of one type (record.h), and texts, each a count of
* UTF-8 bytes. Nothing else is needed for a world, a body, a maze's graph, a
* paragraph or a syntax tree with its source, because a record's field may
* point: a link is a row's place in a named table, and a span is a stretch
* of a named text. A tree is a table whose rows link to their parents; a
* graph is a table of rows that link to two others; a document is a text
* and a table of spans in it.
*   THE SET IS CHECKED, NOT TRUSTED, and it is checked for every maker
* alike. d_tables_check_schema holds what can be held before anything is
* made: every name used once, every record's list sound, every link and
* span naming a thing of the right shape. d_tables_check_rows holds what
* was made: every link -1 or a row that is there; no link marked acyclic
* that, followed, comes back; every span inside its text and on a
* character's edge; every text UTF-8; no real a NaN.
*   THE HASH of a set is the kit's (hash.h), fed in the order of the names:
* a name, a mark of its shape, then a table as its count and its records,
* or a text as its length and its bytes. The order the set was written in
* is no part of it.
*   This file is a kit: written in djinterp's style and names, to move to
* djinterp, where genterp will forward to it.
*
*
* path:      /inc/genterp/c/kit/table.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.11.16
*******************************************************************************/

#ifndef GENTERP_C_KIT_TABLE_H
#define GENTERP_C_KIT_TABLE_H 1

/*
TABLE OF CONTENTS
=================
1.  A SET
    -----
    1.  dj_table, dj_text, dj_tables
    2.  d_tables_find_table, d_tables_find_text
2.  CHECKING
    --------
    1.  dj_tables_status, dj_tables_fault
    2.  d_text_is_utf8
    3.  d_tables_check_schema
    4.  d_tables_scratch
    5.  d_tables_check_rows
3.  THE HASH
    --------
    1.  d_tables_hash
*/

// std
#include <stdbool.h>  // bool
#include <stddef.h>   // size_t
#include <string.h>   // memset
// djinterp
#ifdef __cplusplus
    #include <djinterp/cpp/djinterp.hpp>  // framework root
#else
    #include <djinterp/c/djinterp.h>      // framework root
#endif  // __cplusplus
// re_std
#include <re_std/c/cstdint/dstdint.h>  // uint8_t ... uint64_t
// genterp
#include "hash.h"    // dj_hash, d_hash_*
#include "record.h"  // dj_record, dj_field, d_field_*


//==============================================================================
// 1.  A SET
//==============================================================================


// 1.1    dj_table, dj_text, dj_tables
//------------------------------------------------------------------------------

// dj_table
//   struct: a named count of records of one type, one after another.
struct dj_table
{
    const char*             name;
    const struct dj_record* record;
    const void*             rows;   // null where nothing is made yet
    size_t                  count;
};

// dj_text
//   struct: a named count of UTF-8 bytes. It needs no terminator.
struct dj_text
{
    const char* name;
    const char* bytes;  // null where nothing is made yet
    size_t      length;
};

// dj_tables
//   struct: a set of tables and texts that name each other.
struct dj_tables
{
    const struct dj_table* tables;
    uint32_t               table_count;
    const struct dj_text*  texts;
    uint32_t               text_count;
};

// 1.2    d_tables_find_table, d_tables_find_text
//------------------------------------------------------------------------------

// d_tables_find_table
//   the place of the table named _name in _set, or its count of tables.
D_RECORD_FN uint32_t
d_tables_find_table(
    const struct dj_tables* _set,
    const char*             _name
)
{
    uint32_t at = 0u;

    for (at = 0u; at < _set->table_count; ++at)
    {
        if (d_internal_record_same(_set->tables[at].name, _name))
        {
            break;
        }
    }

    return at;
}

// d_tables_find_text
//   the place of the text named _name in _set, or its count of texts.
D_RECORD_FN uint32_t
d_tables_find_text(
    const struct dj_tables* _set,
    const char*             _name
)
{
    uint32_t at = 0u;

    for (at = 0u; at < _set->text_count; ++at)
    {
        if (d_internal_record_same(_set->texts[at].name, _name))
        {
            break;
        }
    }

    return at;
}


//==============================================================================
// 2.  CHECKING
//==============================================================================


// 2.1    dj_tables_status, dj_tables_fault
//------------------------------------------------------------------------------

// dj_tables_status
//   enum: what a check of a set finds.
enum dj_tables_status
{
    D_TABLES_OK     = 0,
    D_TABLES_NAME   = 1,  // a thing with no name, or a name used twice
    D_TABLES_RECORD = 2,  // a table's field list at fault: the detail is
                          // its dj_record_status
    D_TABLES_TARGET = 3,  // a link or span that names nothing of the right
                          // shape; a link that is no integer; an acyclic
                          // link out of its own table, or of many elements
    D_TABLES_LINK   = 4,  // a link that is neither -1 nor a row there
    D_TABLES_RING   = 5,  // an acyclic link that comes back
    D_TABLES_SPAN   = 6,  // a span outside its text, or cutting a character
    D_TABLES_UTF8   = 7,  // a text that is not UTF-8
    D_TABLES_NAN    = 8   // a hashed real that is no number
};

// dj_tables_fault
//   struct: where a check failed. A member the fault does not use is 0.
struct dj_tables_fault
{
    uint32_t table;   // the table's place in the set
    uint32_t text;    // the text's place in the set
    uint32_t field;   // the field's place in its record's list
    int32_t  detail;  // D_TABLES_RECORD: the dj_record_status
    size_t   row;     // the row, or for a text the byte
};

// 2.2    d_text_is_utf8
//------------------------------------------------------------------------------

// d_text_is_utf8
//   whether _length bytes are well-formed UTF-8: no stray or missing
// continuation, no encoding longer than it need be, no surrogate, nothing
// past U+10FFFF. When they are not, *_at (if given) is the first byte at
// fault.
D_RECORD_FN bool
d_text_is_utf8(
    const char* _bytes,
    size_t      _length,
    size_t*     _at
)
{
    size_t i = 0u;

    while (i < _length)
    {
        const uint32_t lead   = (uint32_t)(unsigned char)_bytes[i];
        uint32_t       more   = 0u;
        uint32_t       code   = 0u;
        uint32_t       least  = 0u;
        uint32_t       k      = 0u;
        bool           broken = false;

        if (lead < 0x80u)
        {
            ++i;

            continue;
        }

        if ((lead & 0xe0u) == 0xc0u)
        {
            more  = 1u;
            code  = lead & 0x1fu;
            least = 0x80u;
        }
        else if ((lead & 0xf0u) == 0xe0u)
        {
            more  = 2u;
            code  = lead & 0x0fu;
            least = 0x800u;
        }
        else if ((lead & 0xf8u) == 0xf0u)
        {
            more  = 3u;
            code  = lead & 0x07u;
            least = 0x10000u;
        }
        else
        {
            broken = true;
        }

        if ( (!broken) &&
             ((_length - i) <= (size_t)more) )
        {
            broken = true;
        }

        for (k = 1u; (!broken) && (k <= more); ++k)
        {
            const uint32_t next = (uint32_t)(unsigned char)_bytes[i + k];

            if ((next & 0xc0u) != 0x80u)
            {
                broken = true;
            }
            else
            {
                code = (code << 6) | (next & 0x3fu);
            }
        }

        if ( broken                                  ||
             (code < least)                          ||
             (code > 0x10ffffu)                      ||
             ( (code >= 0xd800u) && (code <= 0xdfffu) ) )
        {
            if (_at != NULL)
            {
                *_at = i;
            }

            return false;
        }

        i += (size_t)more + 1u;
    }

    return true;
}

// 2.3    d_tables_check_schema
//------------------------------------------------------------------------------

// d_internal_tables_fault
//   fills *_fault, if given.
D_RECORD_FN void
d_internal_tables_fault(
    struct dj_tables_fault* _fault,
    uint32_t                _table,
    uint32_t                _text,
    uint32_t                _field,
    int32_t                 _detail,
    size_t                  _row
)
{
    if (_fault != NULL)
    {
        _fault->table  = _table;
        _fault->text   = _text;
        _fault->field  = _field;
        _fault->detail = _detail;
        _fault->row    = _row;
    }

    return;
}

// d_tables_check_schema
//   whether _set is a set a host can read, before any row is: every table
// and text named, and no name used twice among them all; every table's
// field list sound (d_record_check); every link an integer field naming a
// table of the set; every acyclic link one element, into its own table;
// every span naming a text of the set. It reads no row, and is a constant
// expression from C++14.
D_RECORD_FN enum dj_tables_status
d_tables_check_schema(
    const struct dj_tables* _set,
    struct dj_tables_fault* _fault
)
{
    uint32_t t = 0u;
    uint32_t x = 0u;
    uint32_t f = 0u;
    uint32_t o = 0u;

    for (t = 0u; t < _set->table_count; ++t)
    {
        const struct dj_table* table = &_set->tables[t];
        uint32_t               at    = 0u;

        if ( (table->name == NULL)    ||
             (table->name[0] == '\0') ||
             (table->record == NULL) )
        {
            d_internal_tables_fault(_fault, t, 0u, 0u, 0, 0u);

            return D_TABLES_NAME;
        }

        for (o = 0u; o < t; ++o)
        {
            if (d_internal_record_same(_set->tables[o].name, table->name))
            {
                d_internal_tables_fault(_fault, t, 0u, 0u, 0, 0u);

                return D_TABLES_NAME;
            }
        }

        if (d_record_check(table->record, &at) != D_RECORD_OK)
        {
            d_internal_tables_fault(
                _fault, t, 0u, at,
                (int32_t)d_record_check(table->record, NULL), 0u);

            return D_TABLES_RECORD;
        }

        for (f = 0u; f < table->record->field_count; ++f)
        {
            const struct dj_field* field  = &table->record->fields[f];
            const bool             link   =
                ((field->flags & (uint32_t)D_FIELD_LINK) != 0u);
            const bool             closed =
                ((field->flags & (uint32_t)D_FIELD_ACYCLIC) != 0u);
            bool                   sound  = true;

            if (link)
            {
                sound = ( (field->kind <= (uint32_t)D_FIELD_I64) &&
                          (field->target != NULL)                &&
                          (d_tables_find_table(_set, field->target) <
                           _set->table_count) );

                if ( sound &&
                     closed )
                {
                    sound = ( (field->count == 1u) &&
                              d_internal_record_same(field->target,
                                                     table->name) );
                }
            }
            else if (field->kind == (uint32_t)D_FIELD_SPAN)
            {
                sound = ( (field->target != NULL) &&
                          (d_tables_find_text(_set, field->target) <
                           _set->text_count) );
            }
            else
            {
                sound = ( (!closed) &&
                          (field->target == NULL) );
            }

            if (!sound)
            {
                d_internal_tables_fault(_fault, t, 0u, f, 0, 0u);

                return D_TABLES_TARGET;
            }
        }
    }

    for (x = 0u; x < _set->text_count; ++x)
    {
        const struct dj_text* text = &_set->texts[x];
        bool                  twice = false;

        if ( (text->name == NULL) ||
             (text->name[0] == '\0') )
        {
            d_internal_tables_fault(_fault, 0u, x, 0u, 0, 0u);

            return D_TABLES_NAME;
        }

        for (o = 0u; o < x; ++o)
        {
            if (d_internal_record_same(_set->texts[o].name, text->name))
            {
                twice = true;
            }
        }

        if ( twice ||
             (d_tables_find_table(_set, text->name) < _set->table_count) )
        {
            d_internal_tables_fault(_fault, 0u, x, 0u, 0, 0u);

            return D_TABLES_NAME;
        }
    }

    return D_TABLES_OK;
}

// 2.4    d_tables_scratch
//------------------------------------------------------------------------------

// d_tables_scratch
//   the bytes of scratch d_tables_check_rows needs for _set: a byte for
// each row of its largest table that has an acyclic link, or 0.
D_RECORD_FN size_t
d_tables_scratch(
    const struct dj_tables* _set
)
{
    size_t   most = 0u;
    uint32_t t    = 0u;
    uint32_t f    = 0u;

    for (t = 0u; t < _set->table_count; ++t)
    {
        const struct dj_table* table = &_set->tables[t];

        for (f = 0u; f < table->record->field_count; ++f)
        {
            if ( ((table->record->fields[f].flags &
                   (uint32_t)D_FIELD_ACYCLIC) != 0u) &&
                 (table->count > most) )
            {
                most = table->count;
            }
        }
    }

    return most;
}

// 2.5    d_tables_check_rows
//------------------------------------------------------------------------------

// d_internal_tables_row
//   the record at place _row of _table.
D_RECORD_FN_RT const void*
d_internal_tables_row(
    const struct dj_table* _table,
    size_t                 _row
)
{
    return ((const unsigned char*)_table->rows) +
           (_row * _table->record->size);
}

// d_internal_tables_ring
//   whether following the acyclic link _field from any row of _table comes
// back, by marking each row once: 1 while its walk is open, 2 when it is
// known to end. *_row is a row on the ring. _marks is a byte a row.
D_RECORD_FN_RT bool
d_internal_tables_ring(
    const struct dj_table* _table,
    const struct dj_field* _field,
    unsigned char*         _marks,
    size_t*                _row
)
{
    size_t start = 0u;

    memset(_marks, 0, _table->count);

    for (start = 0u; start < _table->count; ++start)
    {
        size_t  at   = start;
        int64_t next = 0;
        bool    ring = false;

        // walk until the end, or a row already settled, or one of this walk
        while (_marks[at] == 0u)
        {
            _marks[at] = 1u;
            (void)d_field_read_int(_field, d_internal_tables_row(_table, at),
                                   0u, &next);

            if (next < 0)
            {
                break;
            }

            at = (size_t)next;

            if (_marks[at] == 1u)
            {
                ring = true;
            }
        }

        if (ring)
        {
            *_row = at;

            return true;
        }

        // settle this walk
        at = start;

        while (_marks[at] == 1u)
        {
            _marks[at] = 2u;
            (void)d_field_read_int(_field, d_internal_tables_row(_table, at),
                                   0u, &next);

            if (next < 0)
            {
                break;
            }

            at = (size_t)next;
        }
    }

    return false;
}

// d_tables_check_rows
//   whether what _set holds is what its schema says, for a set that passes
// d_tables_check_schema: every text UTF-8; every link -1 or a row of its
// table; no acyclic link that comes back; every span inside its text, with
// neither end inside a character; no hashed real a NaN. _scratch is
// d_tables_scratch(_set) bytes, and may be null when that is 0.
D_RECORD_FN_RT enum dj_tables_status
d_tables_check_rows(
    const struct dj_tables* _set,
    unsigned char*          _scratch,
    struct dj_tables_fault* _fault
)
{
    uint32_t t   = 0u;
    uint32_t x   = 0u;
    uint32_t f   = 0u;
    uint32_t e   = 0u;
    size_t   row = 0u;

    for (x = 0u; x < _set->text_count; ++x)
    {
        size_t at = 0u;

        if (!d_text_is_utf8(_set->texts[x].bytes, _set->texts[x].length, &at))
        {
            d_internal_tables_fault(_fault, 0u, x, 0u, 0, at);

            return D_TABLES_UTF8;
        }
    }

    for (t = 0u; t < _set->table_count; ++t)
    {
        const struct dj_table* table = &_set->tables[t];
        uint32_t               nan_field = 0u;

        for (f = 0u; f < table->record->field_count; ++f)
        {
            const struct dj_field* field = &table->record->fields[f];

            if ((field->flags & (uint32_t)D_FIELD_LINK) != 0u)
            {
                const size_t rows =
                    _set->tables[d_tables_find_table(_set,
                                                     field->target)].count;

                for (row = 0u; row < table->count; ++row)
                {
                    for (e = 0u; e < field->count; ++e)
                    {
                        int64_t to = 0;

                        if ( (!d_field_read_int(
                                   field, d_internal_tables_row(table, row),
                                   e, &to))                         ||
                             (to < -1)                              ||
                             ( (to >= 0) && ((uint64_t)to >= rows) ) )
                        {
                            d_internal_tables_fault(_fault, t, 0u, f, 0,
                                                    row);

                            return D_TABLES_LINK;
                        }
                    }
                }

                if ( ((field->flags & (uint32_t)D_FIELD_ACYCLIC) != 0u) &&
                     (table->count > 0u)                               &&
                     d_internal_tables_ring(table, field, _scratch, &row) )
                {
                    d_internal_tables_fault(_fault, t, 0u, f, 0, row);

                    return D_TABLES_RING;
                }
            }
            else if (field->kind == (uint32_t)D_FIELD_SPAN)
            {
                const uint32_t        place =
                    d_tables_find_text(_set, field->target);
                const struct dj_text* text  = &_set->texts[place];

                for (row = 0u; row < table->count; ++row)
                {
                    for (e = 0u; e < field->count; ++e)
                    {
                        struct dj_span span  = { 0u, 0u };
                        uint64_t       end   = 0u;
                        bool           sound = true;

                        (void)d_field_span(
                            field, d_internal_tables_row(table, row), e,
                            &span);
                        end   = (uint64_t)span.offset + span.length;
                        sound = (end <= (uint64_t)text->length);

                        // neither end inside a character: a byte of the
                        // form 10xxxxxx continues one
                        if ( sound &&
                             (span.offset < text->length) &&
                             ( ((unsigned char)text->bytes[span.offset] &
                                0xc0u) == 0x80u ) )
                        {
                            sound = false;
                        }

                        if ( sound &&
                             (end < (uint64_t)text->length) &&
                             ( ((unsigned char)text->bytes[end] & 0xc0u) ==
                               0x80u ) )
                        {
                            sound = false;
                        }

                        if (!sound)
                        {
                            d_internal_tables_fault(_fault, t, place, f, 0,
                                                    row);

                            return D_TABLES_SPAN;
                        }
                    }
                }
            }
        }

        if (d_record_refusal(table->record, table->rows, table->count, &row,
                             &nan_field))
        {
            d_internal_tables_fault(_fault, t, 0u, nan_field, 0, row);

            return D_TABLES_NAN;
        }
    }

    return D_TABLES_OK;
}


//==============================================================================
// 3.  THE HASH
//==============================================================================


// 3.1    d_tables_hash
//------------------------------------------------------------------------------

// d_internal_tables_before
//   whether the name _a sorts before the name _b, byte by byte.
D_RECORD_FN bool
d_internal_tables_before(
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

// d_tables_hash
//   feeds a set: the count of its things, then each in the order of the
// names, tables and texts together: its name, a byte that is 0 for a table
// and 1 for a text, then the table as its count and its records or the
// text as its length and its bytes. Nothing is allocated; the things are
// walked in name order by search.
D_RECORD_FN_RT void
d_tables_hash(
    struct dj_hash*         _state,
    const struct dj_tables* _set
)
{
    const uint32_t total = _set->table_count + _set->text_count;
    const char*    last  = NULL;
    uint32_t       done  = 0u;
    uint32_t       at    = 0u;

    d_hash_u64(_state, (uint64_t)total);

    for (done = 0u; done < total; ++done)
    {
        const char* next  = NULL;
        uint32_t    place = 0u;
        size_t      length = 0u;

        for (at = 0u; at < total; ++at)
        {
            const char* name = (at < _set->table_count)
                                   ? _set->tables[at].name
                                   : _set->texts[at - _set->table_count].name;

            if ( ( (last == NULL) ||
                   d_internal_tables_before(last, name) ) &&
                 ( (next == NULL) ||
                   d_internal_tables_before(name, next) ) )
            {
                next  = name;
                place = at;
            }
        }

        if (next == NULL)
        {
            break;
        }

        last = next;

        while (next[length] != '\0')
        {
            ++length;
        }

        d_hash_text(_state, next, length);

        if (place < _set->table_count)
        {
            const struct dj_table* table = &_set->tables[place];

            d_hash_u8(_state, 0u);
            d_record_hash_table(_state, table->record, table->rows,
                                table->count);
        }
        else
        {
            const struct dj_text* text =
                &_set->texts[place - _set->table_count];

            d_hash_u8(_state, 1u);
            d_hash_text(_state, text->bytes, text->length);
        }
    }

    return;
}


#endif  // GENTERP_C_KIT_TABLE_H
