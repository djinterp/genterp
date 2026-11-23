/*******************************************************************************
* genterp [platform]                                                      libc.c
*
*   The C library a wasm32 build of djinterp's option machine and genterp
* needs, and no more. Memory functions lower to bulk-memory instructions;
* malloc is a first-fit free list over the module's linear memory; snprintf
* formats integers, text and characters itself and hands reals to the host,
* as strtod and getenv do: the host's number formatting and reading are
* exact (ECMAScript's), and its environment is whatever the page gives it.
*
* path:      /platform/wasm/libc/libc.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.11.10
*                                                            revised: 2026.11.23
*******************************************************************************/

// std (this library's own headers)
#include <ctype.h>      // the classes it defines
#include <errno.h>      // errno, ERANGE
#include <locale.h>     // struct lconv
#include <math.h>       // sqrt, floor, ...
#include <stdarg.h>     // va_list
#include <stddef.h>     // size_t, NULL
#include <stdio.h>      // snprintf, vsnprintf, sprintf, sscanf
#include <stdlib.h>     // malloc, strtod, getenv, ...
#include <string.h>     // memcpy, strlen, ...
#include <sys/types.h>  // ssize_t


//==============================================================================
// 1.  THE HOST
//==============================================================================
//   Four imports from the module "env". genterp's glue (glue.js) provides
// them in a browser and in node. A module imports only those it reaches.

#define GT_HOST_IMPORT(name)                                                   \
    __attribute__((import_module("env"), import_name(#name)))

// writes a real as printf's conversion `_conv` would, with `_precision` (-1
// for the default) and the flags '+' (1), ' ' (2) and '#' (4); returns the
// length it would have written
GT_HOST_IMPORT(gt_host_format_real)
int    gt_host_format_real(double _value,
                           int    _conv,
                           int    _precision,
                           int    _flags,
                           char*  _out,
                           int    _capacity);

// reads a real as strtod does; `_consumed` gets the characters read, 0 for
// none, and `_range` 1 when the value overflowed or underflowed
GT_HOST_IMPORT(gt_host_strtod)
double gt_host_strtod(const char* _text,
                      int*        _consumed,
                      int*        _range);

// copies an environment variable's value; -1 when it is unset
GT_HOST_IMPORT(gt_host_getenv)
int    gt_host_getenv(const char* _name,
                      char*       _out,
                      int         _capacity);

// writes bytes to the host's output: the two streams of section 7
GT_HOST_IMPORT(gt_host_write)
void   gt_host_write(const char* _text,
                     int         _length);


//==============================================================================
// 2.  ERRNO, LOCALE, CTYPE
//==============================================================================

int errno = 0;

static char         g_point[]    = ".";
static char         g_empty[]    = "";
static struct lconv g_c_locale   = { g_point, g_empty, g_empty };

struct lconv*
localeconv(void)
{
    return &g_c_locale;
}

int isdigit(int _c)  { return (_c >= '0') && (_c <= '9'); }
int isupper(int _c)  { return (_c >= 'A') && (_c <= 'Z'); }
int islower(int _c)  { return (_c >= 'a') && (_c <= 'z'); }
int isalpha(int _c)  { return isupper(_c) || islower(_c); }
int isalnum(int _c)  { return isalpha(_c) || isdigit(_c); }
int isprint(int _c)  { return (_c >= 0x20) && (_c < 0x7f); }
int toupper(int _c)  { return islower(_c) ? (_c - 'a' + 'A') : _c; }
int tolower(int _c)  { return isupper(_c) ? (_c - 'A' + 'a') : _c; }

int
isxdigit(int _c)
{
    return isdigit(_c)                   ||
           ( (_c >= 'a') && (_c <= 'f') ) ||
           ( (_c >= 'A') && (_c <= 'F') );
}

int
isspace(int _c)
{
    return (_c == ' ')  ||
           (_c == '\t') ||
           (_c == '\n') ||
           (_c == '\v') ||
           (_c == '\f') ||
           (_c == '\r');
}

int
ispunct(int _c)
{
    return isprint(_c) && !isalnum(_c) && (_c != ' ');
}


//==============================================================================
// 3.  STRINGS
//==============================================================================

void*
memcpy(void* _dst, const void* _src, size_t _size)
{
    __builtin_memcpy(_dst, _src, _size);

    return _dst;
}

void*
memmove(void* _dst, const void* _src, size_t _size)
{
    __builtin_memmove(_dst, _src, _size);

    return _dst;
}

void*
memset(void* _dst, int _byte, size_t _size)
{
    __builtin_memset(_dst, _byte, _size);

    return _dst;
}

int
memcmp(const void* _a, const void* _b, size_t _size)
{
    const unsigned char* a = (const unsigned char*)_a;
    const unsigned char* b = (const unsigned char*)_b;

    for (size_t i = 0; i < _size; ++i)
    {
        if (a[i] != b[i])
        {
            return (int)a[i] - (int)b[i];
        }
    }

    return 0;
}

void*
memchr(const void* _block, int _byte, size_t _size)
{
    const unsigned char* p = (const unsigned char*)_block;

    for (size_t i = 0; i < _size; ++i)
    {
        if (p[i] == (unsigned char)_byte)
        {
            return (void*)(p + i);
        }
    }

    return NULL;
}

size_t
strlen(const char* _text)
{
    size_t n = 0;

    while (_text[n] != '\0')
    {
        ++n;
    }

    return n;
}

int
strcmp(const char* _a, const char* _b)
{
    while ( (*_a != '\0') &&
            (*_a == *_b) )
    {
        ++_a;
        ++_b;
    }

    return (int)(unsigned char)*_a - (int)(unsigned char)*_b;
}

int
strncmp(const char* _a, const char* _b, size_t _size)
{
    for (size_t i = 0; i < _size; ++i)
    {
        if ( (_a[i] != _b[i]) ||
             (_a[i] == '\0') )
        {
            return (int)(unsigned char)_a[i] - (int)(unsigned char)_b[i];
        }
    }

    return 0;
}

char*
strchr(const char* _text, int _c)
{
    for (;; ++_text)
    {
        if (*_text == (char)_c)
        {
            return (char*)_text;
        }

        if (*_text == '\0')
        {
            return NULL;
        }
    }
}

char*
strrchr(const char* _text, int _c)
{
    const char* found = NULL;

    for (;; ++_text)
    {
        if (*_text == (char)_c)
        {
            found = _text;
        }

        if (*_text == '\0')
        {
            return (char*)found;
        }
    }
}

char*
strstr(const char* _text, const char* _part)
{
    const size_t n = strlen(_part);

    for (; *_text != '\0'; ++_text)
    {
        if (strncmp(_text, _part, n) == 0)
        {
            return (char*)_text;
        }
    }

    return (n == 0) ? (char*)_text : NULL;
}

size_t
strspn(const char* _text, const char* _set)
{
    size_t n = 0;

    while ( (_text[n] != '\0') &&
            (strchr(_set, _text[n]) != NULL) )
    {
        ++n;
    }

    return n;
}

size_t
strcspn(const char* _text, const char* _set)
{
    size_t n = 0;

    while ( (_text[n] != '\0') &&
            (strchr(_set, _text[n]) == NULL) )
    {
        ++n;
    }

    return n;
}

char*
strcpy(char* _dst, const char* _src)
{
    memcpy(_dst, _src, strlen(_src) + 1u);

    return _dst;
}

char*
strncpy(char* _dst, const char* _src, size_t _size)
{
    size_t i = 0;

    for (; (i < _size) && (_src[i] != '\0'); ++i)
    {
        _dst[i] = _src[i];
    }

    for (; i < _size; ++i)
    {
        _dst[i] = '\0';
    }

    return _dst;
}


//==============================================================================
// 4.  MEMORY
//==============================================================================
//   A first-fit list of free blocks, kept in address order so a freed block
// merges with its neighbours. Blocks are 16-aligned with a 16-byte header;
// the heap starts at the linker's __heap_base and grows a page at a time.
// genterp allocates in arenas that keep their blocks, so this list stays
// short.

#define GT_LIBC_ALIGN  16u
#define GT_LIBC_HEADER 16u
#define GT_LIBC_PAGE   65536u

struct gt_libc_block
{
    size_t                size;  // the whole block, header included
    struct gt_libc_block* next;  // the next free block, by address
};

extern unsigned char __heap_base;

static unsigned char*        g_heap_end = NULL;
static struct gt_libc_block* g_free     = NULL;

static size_t
gt_libc_round(size_t _size)
{
    return (_size + (GT_LIBC_ALIGN - 1u)) & ~(size_t)(GT_LIBC_ALIGN - 1u);
}

static void
gt_libc_release(struct gt_libc_block* _block)
{
    struct gt_libc_block* prev = NULL;
    struct gt_libc_block* at   = g_free;

    // find its place by address
    while ( (at != NULL) &&
            (at < _block) )
    {
        prev = at;
        at   = at->next;
    }

    _block->next = at;

    if (prev != NULL)
    {
        prev->next = _block;
    }
    else
    {
        g_free = _block;
    }

    // merge with the next block when they touch
    if ( (at != NULL) &&
         ((unsigned char*)_block + _block->size == (unsigned char*)at) )
    {
        _block->size += at->size;
        _block->next  = at->next;
    }

    // and with the previous one
    if ( (prev != NULL) &&
         ((unsigned char*)prev + prev->size == (unsigned char*)_block) )
    {
        prev->size += _block->size;
        prev->next  = _block->next;
    }

    return;
}

static int
gt_libc_grow(size_t _need)
{
    if (g_heap_end == NULL)
    {
        g_heap_end = (unsigned char*)gt_libc_round((size_t)&__heap_base);
    }

    const size_t have  = (size_t)__builtin_wasm_memory_size(0) * GT_LIBC_PAGE;
    const size_t want  = (size_t)g_heap_end + _need;
    size_t       pages = 0u;

    // grow the memory when the new block passes its end
    if (want > have)
    {
        pages = (want - have + GT_LIBC_PAGE - 1u) / GT_LIBC_PAGE;

        if (__builtin_wasm_memory_grow(0, pages) == (size_t)-1)
        {
            return 0;
        }
    }

    struct gt_libc_block* block = (struct gt_libc_block*)g_heap_end;

    block->size  = _need;
    g_heap_end  += _need;
    gt_libc_release(block);

    return 1;
}

void*
malloc(size_t _size)
{
    if (_size == 0u)
    {
        _size = 1u;
    }

    const size_t need = gt_libc_round(_size) + GT_LIBC_HEADER;

    for (int attempt = 0; attempt < 2; ++attempt)
    {
        struct gt_libc_block* prev = NULL;

        for (struct gt_libc_block* b = g_free; b != NULL; b = b->next)
        {
            if (b->size >= need)
            {
                // split off what is left when it can hold a block
                if (b->size - need >= GT_LIBC_HEADER + GT_LIBC_ALIGN)
                {
                    struct gt_libc_block* rest =
                        (struct gt_libc_block*)((unsigned char*)b + need);

                    rest->size = b->size - need;
                    rest->next = b->next;
                    b->size    = need;

                    if (prev != NULL)
                    {
                        prev->next = rest;
                    }
                    else
                    {
                        g_free = rest;
                    }
                }
                else if (prev != NULL)
                {
                    prev->next = b->next;
                }
                else
                {
                    g_free = b->next;
                }

                return (unsigned char*)b + GT_LIBC_HEADER;
            }

            prev = b;
        }

        if ( (attempt == 1) ||
             (!gt_libc_grow((need > 4u * GT_LIBC_PAGE) ? need
                                                       : 4u * GT_LIBC_PAGE)) )
        {
            break;
        }
    }

    errno = ENOMEM;

    return NULL;
}

void
free(void* _block)
{
    if (_block != NULL)
    {
        gt_libc_release((struct gt_libc_block*)((unsigned char*)_block -
                                                GT_LIBC_HEADER));
    }

    return;
}

void*
calloc(size_t _count, size_t _size)
{
    if ( (_size != 0u) &&
         (_count > (size_t)-1 / _size) )
    {
        return NULL;
    }

    void* block = malloc(_count * _size);

    if (block != NULL)
    {
        memset(block, 0, _count * _size);
    }

    return block;
}

void*
realloc(void* _block, size_t _size)
{
    if (_block == NULL)
    {
        return malloc(_size);
    }

    const struct gt_libc_block* old =
        (const struct gt_libc_block*)((unsigned char*)_block - GT_LIBC_HEADER);
    const size_t have = old->size - GT_LIBC_HEADER;

    if (have >= _size)
    {
        return _block;
    }

    void* fresh = malloc(_size);

    if (fresh != NULL)
    {
        memcpy(fresh, _block, have);
        free(_block);
    }

    return fresh;
}

__attribute__((noreturn)) void
abort(void)
{
    __builtin_trap();
}

int  abs(int _value)   { return (_value < 0) ? -_value : _value; }
long labs(long _value) { return (_value < 0) ? -_value : _value; }


//==============================================================================
// 5.  NUMBERS
//==============================================================================

double sqrt(double _x)  { return __builtin_sqrt(_x); }
double floor(double _x) { return __builtin_floor(_x); }
double ceil(double _x)  { return __builtin_ceil(_x); }
double trunc(double _x) { return __builtin_trunc(_x); }
double fabs(double _x)  { return __builtin_fabs(_x); }

double
fmod(double _x, double _y)
{
    if ( (_y == 0.0)          ||
         (__builtin_isinf(_x)) ||
         (__builtin_isnan(_x)) ||
         (__builtin_isnan(_y)) )
    {
        return __builtin_nan("");
    }

    if (__builtin_isinf(_y))
    {
        return _x;
    }

    // exact for |x / y| below 2^53, which is all genterp asks
    return _x - __builtin_trunc(_x / _y) * _y;
}

double
strtod(const char* _text, char** _end)
{
    int          consumed = 0;
    int          range    = 0;
    const double value    = gt_host_strtod(_text, &consumed, &range);

    if (_end != NULL)
    {
        *_end = (char*)(_text + consumed);
    }

    if (range)
    {
        errno = ERANGE;
    }

    return value;
}

static int
gt_libc_digit(int _c)
{
    if (isdigit(_c))
    {
        return _c - '0';
    }

    if (islower(_c))
    {
        return _c - 'a' + 10;
    }

    if (isupper(_c))
    {
        return _c - 'A' + 10;
    }

    return 99;
}

/*
gt_libc_strtoull
  The one reader under the four strto*l: it reads a magnitude and a sign, and
says whether the magnitude overflowed; each caller clamps to its own type.
*/
static unsigned long long
gt_libc_strtoull(const char* _text,
                 char**      _end,
                 int         _base,
                 int*        _negative,
                 int*        _overflow)
{
    const char*        p     = _text;
    unsigned long long value = 0u;
    int                any   = 0;

    *_negative = 0;
    *_overflow = 0;

    while (isspace((unsigned char)*p))
    {
        ++p;
    }

    if ( (*p == '+') ||
         (*p == '-') )
    {
        *_negative = (*p == '-');
        ++p;
    }

    if ( ( (_base == 0) ||
           (_base == 16) ) &&
         (p[0] == '0')     &&
         ( (p[1] == 'x') ||
           (p[1] == 'X') ) &&
         (gt_libc_digit((unsigned char)p[2]) < 16) )
    {
        p     += 2;
        _base  = 16;
    }
    else if (_base == 0)
    {
        _base = (p[0] == '0') ? 8 : 10;
    }

    for (;; ++p)
    {
        const int d = gt_libc_digit((unsigned char)*p);

        if (d >= _base)
        {
            break;
        }

        if (value > (~0ull - (unsigned long long)d) / (unsigned)_base)
        {
            *_overflow = 1;
        }

        value = value * (unsigned)_base + (unsigned)d;
        any   = 1;
    }

    if (_end != NULL)
    {
        *_end = (char*)(any ? p : _text);
    }

    return any ? value : 0u;
}

long long
strtoll(const char* _text, char** _end, int _base)
{
    int                      negative = 0;
    int                      overflow = 0;
    const unsigned long long m        = gt_libc_strtoull(_text, _end, _base,
                                                         &negative, &overflow);
    const unsigned long long limit    = negative ? 0x8000000000000000ull
                                                 : 0x7fffffffffffffffull;

    if ( overflow ||
         (m > limit) )
    {
        errno = ERANGE;

        return negative ? (-0x7fffffffffffffffll - 1) : 0x7fffffffffffffffll;
    }

    return negative ? (long long)(0u - m) : (long long)m;
}

long
strtol(const char* _text, char** _end, int _base)
{
    const long long value = strtoll(_text, _end, _base);

    if (value > 0x7fffffffll)
    {
        errno = ERANGE;

        return 0x7fffffffl;
    }

    if (value < -0x7fffffffll - 1)
    {
        errno = ERANGE;

        return -0x7fffffffl - 1;
    }

    return (long)value;
}

unsigned long long
strtoull(const char* _text, char** _end, int _base)
{
    int                      negative = 0;
    int                      overflow = 0;
    const unsigned long long m        = gt_libc_strtoull(_text, _end, _base,
                                                         &negative, &overflow);

    if (overflow)
    {
        errno = ERANGE;

        return ~0ull;
    }

    return negative ? (0u - m) : m;
}

unsigned long
strtoul(const char* _text, char** _end, int _base)
{
    const unsigned long long value = strtoull(_text, _end, _base);

    if (value > 0xffffffffull)
    {
        errno = ERANGE;

        return 0xfffffffful;
    }

    return (unsigned long)value;
}

char*
getenv(const char* _name)
{
    static char value[4096];
    const int   n = gt_host_getenv(_name, value, (int)sizeof(value));

    return ( (n < 0) ||
             (n >= (int)sizeof(value)) ) ? NULL : value;
}


//==============================================================================
// 6.  FORMATTING, AND READING NUMBERS BACK
//==============================================================================

struct gt_libc_out
{
    char*  buffer;
    size_t capacity;
    size_t length;  // what would have been written
};

static void
gt_libc_put(struct gt_libc_out* _out, char _c)
{
    if (_out->length + 1u < _out->capacity)
    {
        _out->buffer[_out->length] = _c;
    }

    ++_out->length;

    return;
}

static void
gt_libc_put_n(struct gt_libc_out* _out, char _c, int _count)
{
    for (int i = 0; i < _count; ++i)
    {
        gt_libc_put(_out, _c);
    }

    return;
}

/*
gt_libc_emit
  Writes one converted field: its sign or prefix, then zeros or spaces to the
width, then its digits. A '0' flag pads between the prefix and the digits, as
printf does, and '-' pads on the right instead.
*/
static void
gt_libc_emit(struct gt_libc_out* _out,
             const char*         _prefix,
             const char*         _body,
             int                 _body_length,
             int                 _width,
             int                 _left,
             int                 _zero)
{
    const int prefix_length = (int)strlen(_prefix);
    const int pad           = (_width > prefix_length + _body_length)
                                  ? _width - prefix_length - _body_length
                                  : 0;

    if ( (!_left) &&
         (!_zero) )
    {
        gt_libc_put_n(_out, ' ', pad);
    }

    for (int i = 0; i < prefix_length; ++i)
    {
        gt_libc_put(_out, _prefix[i]);
    }

    if ( (!_left) &&
         _zero )
    {
        gt_libc_put_n(_out, '0', pad);
    }

    for (int i = 0; i < _body_length; ++i)
    {
        gt_libc_put(_out, _body[i]);
    }

    if (_left)
    {
        gt_libc_put_n(_out, ' ', pad);
    }

    return;
}

int
vsnprintf(char* _buffer, size_t _capacity, const char* _format, va_list _args)
{
    struct gt_libc_out out = { _buffer, _capacity, 0u };

    for (const char* f = _format; *f != '\0'; ++f)
    {
        if (*f != '%')
        {
            gt_libc_put(&out, *f);

            continue;
        }

        ++f;

        int left = 0, plus = 0, space = 0, alt = 0, zero = 0;

        // flags
        for (;; ++f)
        {
            if (*f == '-')      { left  = 1; }
            else if (*f == '+') { plus  = 1; }
            else if (*f == ' ') { space = 1; }
            else if (*f == '#') { alt   = 1; }
            else if (*f == '0') { zero  = 1; }
            else                { break; }
        }

        int width = 0;

        if (*f == '*')
        {
            width = va_arg(_args, int);

            if (width < 0)
            {
                left  = 1;
                width = -width;
            }

            ++f;
        }
        else
        {
            while (isdigit((unsigned char)*f))
            {
                width = width * 10 + (*f++ - '0');
            }
        }

        int precision = -1;

        if (*f == '.')
        {
            ++f;
            precision = 0;

            if (*f == '*')
            {
                precision = va_arg(_args, int);
                ++f;
            }
            else
            {
                while (isdigit((unsigned char)*f))
                {
                    precision = precision * 10 + (*f++ - '0');
                }
            }
        }

        // length: 0 int, 1 long, 2 long long, 3 size_t
        int length = 0;

        if ( (f[0] == 'h') &&
             (f[1] == 'h') )
        {
            f += 2;
        }
        else if (f[0] == 'h')
        {
            f += 1;
        }
        else if ( (f[0] == 'l') &&
                  (f[1] == 'l') )
        {
            length  = 2;
            f      += 2;
        }
        else if ( (f[0] == 'l') ||
                  (f[0] == 'L') )
        {
            length  = 1;
            f      += 1;
        }
        else if ( (f[0] == 'z') ||
                  (f[0] == 't') )
        {
            length  = 3;
            f      += 1;
        }
        else if (f[0] == 'j')
        {
            length  = 2;
            f      += 1;
        }

        const char conv = *f;

        if (conv == '\0')
        {
            break;
        }

        char        digits[80];
        int         n      = 0;
        const char* prefix = "";

        switch (conv)
        {
            case '%':
                gt_libc_put(&out, '%');
                break;

            case 'c':
            {
                const char c = (char)va_arg(_args, int);

                gt_libc_emit(&out, "", &c, 1, width, left, 0);
                break;
            }

            case 's':
            {
                const char* s = va_arg(_args, const char*);

                if (s == NULL)
                {
                    s = "(null)";
                }

                int sl = 0;

                while ( (s[sl] != '\0') &&
                        ( (precision < 0) ||
                          (sl < precision) ) )
                {
                    ++sl;
                }

                gt_libc_emit(&out, "", s, sl, width, left, 0);
                break;
            }

            case 'd':
            case 'i':
            {
                long long v = (length == 2) ? va_arg(_args, long long)
                            : (length == 1) ? (long long)va_arg(_args, long)
                            : (length == 3) ? (long long)va_arg(_args, ssize_t)
                                            : (long long)va_arg(_args, int);
                unsigned long long m = (v < 0) ? (0u - (unsigned long long)v)
                                               : (unsigned long long)v;

                prefix = (v < 0) ? "-" : plus ? "+" : space ? " " : "";

                char tmp[24];
                int  t = 0;

                do
                {
                    tmp[t++] = (char)('0' + (int)(m % 10u));
                    m       /= 10u;
                } while (m != 0u);

                for (int k = t; k < precision; ++k)
                {
                    digits[n++] = '0';
                }

                while (t > 0)
                {
                    digits[n++] = tmp[--t];
                }

                gt_libc_emit(&out, prefix, digits, n, width, left,
                             zero && (precision < 0));
                break;
            }

            case 'u':
            case 'x':
            case 'X':
            case 'o':
            case 'p':
            {
                unsigned long long m =
                    (conv == 'p')   ? (unsigned long long)(size_t)
                                          va_arg(_args, void*)
                  : (length == 2)   ? va_arg(_args, unsigned long long)
                  : (length == 1)   ? (unsigned long long)
                                          va_arg(_args, unsigned long)
                  : (length == 3)   ? (unsigned long long)
                                          va_arg(_args, size_t)
                                    : (unsigned long long)
                                          va_arg(_args, unsigned int);
                const unsigned base = ( (conv == 'u') )             ? 10u
                                    : ( (conv == 'o') )             ? 8u
                                                                    : 16u;
                const char*    set  = (conv == 'X') ? "0123456789ABCDEF"
                                                    : "0123456789abcdef";

                if ( (conv == 'p') ||
                     ( alt &&
                       (m != 0u) &&
                       (base == 16u) ) )
                {
                    prefix = (conv == 'X') ? "0X" : "0x";
                }

                char tmp[24];
                int  t = 0;

                do
                {
                    tmp[t++] = set[m % base];
                    m       /= base;
                } while (m != 0u);

                for (int k = t; k < precision; ++k)
                {
                    digits[n++] = '0';
                }

                while (t > 0)
                {
                    digits[n++] = tmp[--t];
                }

                gt_libc_emit(&out, prefix, digits, n, width, left,
                             zero && (precision < 0));
                break;
            }

            case 'f':
            case 'F':
            case 'e':
            case 'E':
            case 'g':
            case 'G':
            case 'a':
            case 'A':
            {
                const double v     = va_arg(_args, double);
                const int    flags = (plus ? 1 : 0) | (space ? 2 : 0) |
                                     (alt ? 4 : 0);
                int          made  = gt_host_format_real(v, conv, precision,
                                                         flags, digits,
                                                         (int)sizeof(digits));

                if (made > (int)sizeof(digits))
                {
                    made = (int)sizeof(digits);
                }

                // the sign is the prefix, so zeros go after it
                int skip = 0;

                if ( (made > 0) &&
                     ( (digits[0] == '-') ||
                       (digits[0] == '+') ||
                       (digits[0] == ' ') ) )
                {
                    prefix = (digits[0] == '-') ? "-"
                           : (digits[0] == '+') ? "+"
                                                : " ";
                    skip   = 1;
                }

                gt_libc_emit(&out, prefix, digits + skip, made - skip, width,
                             left,
                             zero && __builtin_isfinite(v));
                break;
            }

            default:
                // an unknown conversion is written as it stands
                gt_libc_put(&out, '%');
                gt_libc_put(&out, conv);
                break;
        }
    }

    if (_capacity > 0u)
    {
        _buffer[(out.length < _capacity) ? out.length : _capacity - 1u] =
            '\0';
    }

    return (int)out.length;
}

int
snprintf(char* _buffer, size_t _capacity, const char* _format, ...)
{
    va_list args;

    va_start(args, _format);

    const int n = vsnprintf(_buffer, _capacity, _format, args);

    va_end(args);

    return n;
}

// sprintf: as snprintf with no bound, for djinterp's math headers
// (interval_float.h writes a real into a buffer of its own sizing); nothing
// of genterp's calls it. vsnprintf compares its length with the capacity
// and never forms a pointer from it, so the largest size_t is safe.
int
sprintf(char* _buffer, const char* _format, ...)
{
    va_list args;

    va_start(args, _format);

    const int n = vsnprintf(_buffer, (size_t)-1, _format, args);

    va_end(args);

    return n;
}

/*
gt_libc_scan_space
  Past any white space of _text.
*/
static const char*
gt_libc_scan_space(const char* _text)
{
    while (isspace((unsigned char)*_text))
    {
        ++_text;
    }

    return _text;
}

/*
sscanf
  Reads numbers out of text, as C's sscanf does, for what djinterp's math
headers ask of it (interval_float.h reads a real back to check it): white
space in the format matches any white space; other characters match
themselves; `%%` a percent sign; conversions d, i, u, x, X (an integer:
none, l, ll, j, z) and e, E, f, F, g, G, a, A (a real: none a float, l a
double, each read by the host's strtod), with `*` to read and not store. A
width, h, L, n, s, c and [ are not taken: the scan stops there (a long
double is wasm32's 128-bit float, which needs a runtime this library does
not have; djinterp's long double intervals are not built on it). The count
of values stored; EOF where the text ends before any conversion is done.
*/
int
sscanf(const char* _text, const char* _format, ...)
{
    va_list     args;
    const char* t      = _text;
    const char* f      = _format;
    int         stored = 0;
    int         done   = 0;  // conversions done, stored or not
    int         ended  = 0;  // the text ended where more was asked

    va_start(args, _format);

    while (*f != '\0')
    {
        // white space matches any, none included
        if (isspace((unsigned char)*f))
        {
            t = gt_libc_scan_space(t);
            ++f;
            continue;
        }

        // a character, or `%%`, matches itself
        if ( (*f != '%') ||
             (f[1] == '%') )
        {
            if (*f == '%')
            {
                t = gt_libc_scan_space(t);
            }

            if (*t == '\0')
            {
                ended = 1;
                break;
            }

            if (*t != *f)
            {
                break;
            }

            ++t;
            f += (*f == '%') ? 2 : 1;
            continue;
        }

        ++f;

        const int skip = (*f == '*');

        if (skip)
        {
            ++f;
        }

        // length: 0 int (or float), 1 long (or double), 2 long long,
        // 3 size_t
        int length = 0;

        if ( (f[0] == 'h') ||
             (f[0] == 'L') ||
             (isdigit((unsigned char)f[0])) )
        {
            break;
        }
        else if ( (f[0] == 'l') &&
                  (f[1] == 'l') )
        {
            length  = 2;
            f      += 2;
        }
        else if (f[0] == 'l')
        {
            length  = 1;
            f      += 1;
        }
        else if (f[0] == 'j')
        {
            length  = 2;
            f      += 1;
        }
        else if (f[0] == 'z')
        {
            length  = 3;
            f      += 1;
        }

        const char conv = *f;

        if (conv == '\0')
        {
            break;
        }

        ++f;
        t = gt_libc_scan_space(t);

        if (*t == '\0')
        {
            ended = 1;
            break;
        }

        if ( (conv == 'd') ||
             (conv == 'i') ||
             (conv == 'u') ||
             (conv == 'x') ||
             (conv == 'X') )
        {
            char*           end   = NULL;
            const int       hex   = ( (conv == 'x') || (conv == 'X') );
            const int       base  = (conv == 'i') ? 0 : (hex ? 16 : 10);
            const int       whole = ( (conv == 'u') || hex );
            const long long v     =
                whole ? (long long)strtoull(t, &end, base)
                      : strtoll(t, &end, base);

            if (end == t)
            {
                break;
            }

            t = end;
            ++done;

            if (!skip)
            {
                if (length == 0)
                {
                    *va_arg(args, int*) = (int)v;
                }
                else if (length == 1)
                {
                    *va_arg(args, long*) = (long)v;
                }
                else if (length == 2)
                {
                    *va_arg(args, long long*) = v;
                }
                else
                {
                    *va_arg(args, size_t*) = (size_t)v;
                }

                ++stored;
            }
        }
        else if ( (conv == 'e') || (conv == 'E') ||
                  (conv == 'f') || (conv == 'F') ||
                  (conv == 'g') || (conv == 'G') ||
                  (conv == 'a') || (conv == 'A') )
        {
            char*        end = NULL;
            const double v   = strtod(t, &end);

            if ( (end == t) ||
                 (length == 2) ||
                 (length == 3) )
            {
                break;
            }

            t = end;
            ++done;

            if (!skip)
            {
                if (length == 0)
                {
                    *va_arg(args, float*) = (float)v;
                }
                else
                {
                    *va_arg(args, double*) = v;
                }

                ++stored;
            }
        }
        else
        {
            break;
        }
    }

    va_end(args);

    return ( (ended) &&
             (done == 0) ) ? EOF
                           : stored;
}


//==============================================================================
// 7.  STREAMS
//==============================================================================
//   stdout and stderr, both to the host's output, unbuffered. djinterp's
// option machine prints a binding's report to a stream (option_env.c, since
// 2026.11.19); nothing of genterp's does. No printf, puts or putchar: a
// program over this library that prints gives its own, as the suites'
// harness does.

static FILE g_stdout = { 1 };
static FILE g_stderr = { 2 };

FILE* const stdout = &g_stdout;
FILE* const stderr = &g_stderr;

size_t
fwrite(const void* _data, size_t _size, size_t _count, FILE* _stream)
{
    const size_t total = _size * _count;

    if ( (_stream == NULL) ||
         (_data == NULL) ||
         (_size == 0u) ||
         (total / _size != _count) )
    {
        return 0u;
    }

    // the host takes an int's worth at a time
    const char* at   = (const char*)_data;
    size_t      left = total;

    while (left > 0u)
    {
        const int part = (left > 0x40000000u) ? 0x40000000 : (int)left;

        gt_host_write(at, part);
        at   += part;
        left -= (size_t)part;
    }

    return _count;
}

int
fputc(int _c, FILE* _stream)
{
    const char c = (char)(unsigned char)_c;

    return (fwrite(&c, 1u, 1u, _stream) == 1u) ? (int)(unsigned char)_c
                                                : EOF;
}

int
putc(int _c, FILE* _stream)
{
    return fputc(_c, _stream);
}

int
fputs(const char* _text, FILE* _stream)
{
    const size_t length = (_text != NULL) ? strlen(_text) : 0u;

    if ( (_text == NULL) ||
         (_stream == NULL) )
    {
        return EOF;
    }

    return ( (length == 0u) ||
             (fwrite(_text, 1u, length, _stream) == length) ) ? 0 : EOF;
}

/*
vfprintf
  Formats as vsnprintf does, into a buffer on the stack when it fits and one
from malloc when it does not, then writes it.
*/
int
vfprintf(FILE* _stream, const char* _format, va_list _args)
{
    char    small[256];
    va_list again;

    if (_stream == NULL)
    {
        return -1;
    }

    va_copy(again, _args);

    const int n = vsnprintf(small, sizeof(small), _format, _args);

    if (n < 0)
    {
        va_end(again);

        return n;
    }

    if ((size_t)n < sizeof(small))
    {
        va_end(again);
        (void)fwrite(small, 1u, (size_t)n, _stream);

        return n;
    }

    char* const big = (char*)malloc((size_t)n + 1u);

    if (big == NULL)
    {
        va_end(again);

        return -1;
    }

    (void)vsnprintf(big, (size_t)n + 1u, _format, again);
    va_end(again);
    (void)fwrite(big, 1u, (size_t)n, _stream);
    free(big);

    return n;
}

int
fprintf(FILE* _stream, const char* _format, ...)
{
    va_list args;

    va_start(args, _format);

    const int n = vfprintf(_stream, _format, args);

    va_end(args);

    return n;
}

int
fflush(FILE* _stream)
{
    (void)_stream;

    return 0;
}
