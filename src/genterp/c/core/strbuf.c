/*******************************************************************************
* genterp [c]                                                           strbuf.c
*
*   The growable text.
*
*
* path:      /src/genterp/c/core/strbuf.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.11.10
*                                                            revised: 2026.11.10
*******************************************************************************/

#include "../../../../inc/genterp/c/core/strbuf.h"  // corresponding header

// std
#include <stdarg.h>  // va_list, va_start, va_end
#include <stdio.h>   // snprintf, vsnprintf
#include <stdlib.h>  // realloc, free
#include <string.h>  // memcpy, strlen
// genterp
#include "../../../../inc/genterp/c/kit/real.h"  // d_real_write


static const char g_empty[1] = { '\0' };

void
gt_strbuf_init(struct gt_strbuf* _buf)
{
    _buf->text     = NULL;
    _buf->length   = 0u;
    _buf->capacity = 0u;
    _buf->failed   = 0;

    return;
}

void
gt_strbuf_clear(struct gt_strbuf* _buf)
{
    _buf->length = 0u;
    _buf->failed = 0;

    if (_buf->text != NULL)
    {
        _buf->text[0] = '\0';
    }

    return;
}

void
gt_strbuf_free(struct gt_strbuf* _buf)
{
    free(_buf->text);
    gt_strbuf_init(_buf);

    return;
}

static int
gt_internal_strbuf_room(struct gt_strbuf* _buf,
                        size_t            _more)
{
    if (_buf->failed)
    {
        return 0;
    }

    if (_buf->length + _more + 1u <= _buf->capacity)
    {
        return 1;
    }

    size_t capacity = (_buf->capacity == 0u) ? 256u : _buf->capacity;

    while (capacity < _buf->length + _more + 1u)
    {
        capacity *= 2u;
    }

    char* text = (char*)realloc(_buf->text, capacity);

    if (text == NULL)
    {
        _buf->failed = 1;

        return 0;
    }

    _buf->text     = text;
    _buf->capacity = capacity;

    return 1;
}

void
gt_strbuf_append_n(struct gt_strbuf* _buf,
                   const char*       _text,
                   size_t            _size)
{
    if (gt_internal_strbuf_room(_buf, _size))
    {
        memcpy(_buf->text + _buf->length, _text, _size);
        _buf->length              += _size;
        _buf->text[_buf->length]   = '\0';
    }

    return;
}

void
gt_strbuf_append(struct gt_strbuf* _buf,
                 const char*       _text)
{
    if (_text != NULL)
    {
        gt_strbuf_append_n(_buf, _text, strlen(_text));
    }

    return;
}

void
gt_strbuf_printf(struct gt_strbuf* _buf,
                 const char*       _format,
                 ...)
{
    va_list args;
    char    small[256];

    va_start(args, _format);

    const int n = vsnprintf(small, sizeof(small), _format, args);

    va_end(args);

    if (n < 0)
    {
        return;
    }

    if ((size_t)n < sizeof(small))
    {
        gt_strbuf_append_n(_buf, small, (size_t)n);

        return;
    }

    // too long for the small buffer: format straight into the room
    if (gt_internal_strbuf_room(_buf, (size_t)n))
    {
        va_start(args, _format);
        vsnprintf(_buf->text + _buf->length, (size_t)n + 1u, _format, args);
        va_end(args);
        _buf->length += (size_t)n;
    }

    return;
}

void
gt_strbuf_json_string(struct gt_strbuf* _buf,
                      const char*       _text)
{
    if (_text == NULL)
    {
        gt_strbuf_append(_buf, "null");

        return;
    }

    gt_strbuf_append_n(_buf, "\"", 1u);

    for (const unsigned char* p = (const unsigned char*)_text; *p != 0u; ++p)
    {
        switch (*p)
        {
            case '"':  gt_strbuf_append_n(_buf, "\\\"", 2u); break;
            case '\\': gt_strbuf_append_n(_buf, "\\\\", 2u); break;
            case '\n': gt_strbuf_append_n(_buf, "\\n", 2u);  break;
            case '\r': gt_strbuf_append_n(_buf, "\\r", 2u);  break;
            case '\t': gt_strbuf_append_n(_buf, "\\t", 2u);  break;
            default:
                if (*p < 0x20u)
                {
                    gt_strbuf_printf(_buf, "\\u%04x", (unsigned)*p);
                }
                else
                {
                    gt_strbuf_append_n(_buf, (const char*)p, 1u);
                }
                break;
        }
    }

    gt_strbuf_append_n(_buf, "\"", 1u);

    return;
}

void
gt_format_real(char*  _out,
               size_t _capacity,
               double _value)
{
    // the shortest text that reads back to the value, alike on every
    // platform (kit/real.h, ruling 20), in the form djinterp's option_env
    // and uxoxo write: C's %g layout, a whole number with `.0` (HX15 C).
    // Nothing for a NaN or an infinity
    if ( (d_real_write(_value,
                       (uint32_t)(D_REAL_G | D_REAL_POINT),
                       _out,
                       _capacity) == 0u) &&
         (_capacity > 0u) )
    {
        _out[0] = '\0';
    }

    return;
}

void
gt_strbuf_json_real(struct gt_strbuf* _buf,
                    double            _value)
{
    char number[40];

    // NaN and the infinities have no JSON
    if ( (_value != _value)  ||
         (_value > 1.7976931348623157e308) ||
         (_value < -1.7976931348623157e308) )
    {
        gt_strbuf_append(_buf, "null");

        return;
    }

    gt_format_real(number, sizeof(number), _value);
    gt_strbuf_append(_buf, number);

    return;
}

const char*
gt_strbuf_text(const struct gt_strbuf* _buf)
{
    return (_buf->text != NULL) ? _buf->text : g_empty;
}
