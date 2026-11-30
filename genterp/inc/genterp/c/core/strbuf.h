/*******************************************************************************
* genterp [c]                                                           strbuf.h
*
*   A growable text: what the console replies and the exports (a world's
* summary, a djin's schema as JSON) are written into. It is always
* NUL-terminated; a failed allocation marks it, and later appends are
* skipped, so a writer checks once at the end.
*
*
* path:      /inc/genterp/c/core/strbuf.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.11.10
*                                                            revised: 2026.11.10
*******************************************************************************/

#ifndef GENTERP_C_CORE_STRBUF_H
#define GENTERP_C_CORE_STRBUF_H 1

/*
TABLE OF CONTENTS
=================
1.  THE BUFFER
    ----------
    1.  gt_strbuf
    2.  Writing
*/

// std
#include <stdarg.h>  // va_list
#include <stddef.h>  // size_t
// genterp
#include "../genterp.h"  // framework root
// re_std
#include <re_std/c/cstdint/dstdint.h>  // int32_t


D_EXTERN_C_BEGIN


//==============================================================================
// 1.  THE BUFFER
//==============================================================================


// 1.1    gt_strbuf
//------------------------------------------------------------------------------
// 1.1.1
// gt_strbuf
//   struct: the text, its length and its room.
struct gt_strbuf
{
    char*   text;
    size_t  length;
    size_t  capacity;
    int32_t failed;  // 1 once an allocation failed
};

// 1.2    Writing
//------------------------------------------------------------------------------

// an empty buffer, its text ""
void        gt_strbuf_init(struct gt_strbuf* _buf);
// empties it, keeping its room
void        gt_strbuf_clear(struct gt_strbuf* _buf);
// gives its room back
void        gt_strbuf_free(struct gt_strbuf* _buf);
// appends _size bytes
void        gt_strbuf_append_n(struct gt_strbuf* _buf,
                               const char*       _text,
                               size_t            _size);
// appends a NUL-terminated text
void        gt_strbuf_append(struct gt_strbuf* _buf,
                             const char*       _text);
// appends as printf would
void        gt_strbuf_printf(struct gt_strbuf* _buf,
                             const char*       _format,
                             ...)
#if defined(__GNUC__)
    __attribute__((format(printf, 2, 3)))
#endif
    ;
// appends a text as a JSON string, quotes included; null as `null`
void        gt_strbuf_json_string(struct gt_strbuf* _buf,
                                  const char*       _text);
// appends a real as JSON: the shortest text that reads back the same, and
// `null` for NaN and the infinities, which JSON cannot write
void        gt_strbuf_json_real(struct gt_strbuf* _buf,
                                double            _value);
// the text; never null
const char* gt_strbuf_text(const struct gt_strbuf* _buf);

// the shortest text that reads back as _value, alike on every platform
// (kit/real.h); _capacity at least D_REAL_TEXT; "" for a NaN or an
// infinity
void        gt_format_real(char*  _out,
                           size_t _capacity,
                           double _value);


D_EXTERN_C_END


#endif  // GENTERP_C_CORE_STRBUF_H
