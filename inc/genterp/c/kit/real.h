/*******************************************************************************
* genterp [c/kit]                                                         real.h
*
*   A real written as text: the fewest digits that read back to the same
* double, on every platform, with no C library's printf (ruling 20). The
* reader beside it is djinterp's d_math_decimal_to_d, which is exact; a
* real written here and read there is the same double, bit for bit.
*   THE DIGITS are found by Steele and White's free-format method, as
* Burger and Dybvig give it, in integers wide enough for every double: the
* shortest string of digits inside the interval of decimals that round to
* the double (its ends belong to it when the double's significand is even,
* as round-to-nearest-even reads them), and of those the nearest to the
* double, ties to an even last digit.
*   THE FORM is ECMAScript's Number::toString for base 10, so that C and
* JavaScript write the same text: plain from 1e-6 up to 1e21, exponent form
* outside (`1e+21`, `5e-324`, `1.5e-7`). Two things differ from it, both
* on purpose: -0 is written `-0`, since the hash tells it from 0; and
* D_REAL_POINT gives a whole number written plainly a `.0` (`420.0`), for
* a form that tells a real from an integer by its text. A NaN and an
* infinity are not written: a document holds neither.
*   D_REAL_G gives C's form instead: the layout of `%g` at the precision
* of the shortest digits, an exponent of two digits at least (`1e+15`,
* `1.5e-07`). With D_REAL_POINT as well it is the form djinterp's
* option_env and uxoxo write (uxoxo's decision 32, genterp's HX15): a
* whole number below 1e15 written plainly with `.0`, and any other text
* with neither a point nor an exponent given one. Its digits are still
* this kit's, made from the double's exact value, so no C library decides
* a tie.
*   This file is a kit: written in djinterp's style and names, to move to
* djinterp, beside decimal.h, where genterp will forward to it.
*
*
* path:      /inc/genterp/c/kit/real.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.11.17
*******************************************************************************/

#ifndef GENTERP_C_KIT_REAL_H
#define GENTERP_C_KIT_REAL_H 1

/*
TABLE OF CONTENTS
=================
1.  QUALIFIERS AND LIMITS
    ---------------------
    1.  D_REAL_FN_RT
    2.  D_REAL_DIGITS, D_REAL_TEXT
    3.  dj_real_flag
2.  WIDE INTEGERS
    -------------
    1.  dj_internal_real_wide
    2.  the operations
3.  THE DIGITS
    ----------
    1.  d_real_shortest
4.  THE TEXT
    --------
    1.  d_real_write
*/

// std
#include <stdbool.h>  // bool
#include <stddef.h>   // size_t
#include <string.h>   // memcpy
// djinterp
#ifdef __cplusplus
    #include <djinterp/cpp/djinterp.hpp>  // framework root
#else
    #include <djinterp/c/djinterp.h>      // framework root
#endif  // __cplusplus
// re_std
#include <re_std/c/cstdint/dstdint.h>  // uint32_t, uint64_t, int32_t


//==============================================================================
// 1.  QUALIFIERS AND LIMITS
//==============================================================================


// 1.1    D_REAL_FN_RT
//------------------------------------------------------------------------------

// D_REAL_FN_RT
//   qualifier: a kernel that reads a double's bits, and so is never
// constexpr; a header inline in both languages.
#define D_REAL_FN_RT                D_INLINE

// 1.2    D_REAL_DIGITS, D_REAL_TEXT
//------------------------------------------------------------------------------

// D_REAL_DIGITS
//   constant: the most digits a double's shortest form has.
#define D_REAL_DIGITS               17

// D_REAL_TEXT
//   constant: room enough for any double's text and its terminator:
// `-1.2345678901234567e-308` and a `.0` would not need more.
#define D_REAL_TEXT                 32

// 1.3    dj_real_flag
//------------------------------------------------------------------------------

// dj_real_flag
//   enum: how d_real_write writes.
enum dj_real_flag
{
    D_REAL_POINT = 1, // a whole number written plainly ends in `.0`
    D_REAL_G     = 2  // C's `%g` layout, an exponent of two digits at least
};


//==============================================================================
// 2.  WIDE INTEGERS
//==============================================================================
// Unsigned integers of D_INTERNAL_REAL_WORDS 32-bit words, low word first:
// 1,280 bits, past the 1,130 or so the largest and the smallest double ask
// of the method. Each operation is plain and exact.

#define D_INTERNAL_REAL_WORDS 40

// 2.1    dj_internal_real_wide
//------------------------------------------------------------------------------

struct dj_internal_real_wide
{
    uint32_t word[D_INTERNAL_REAL_WORDS];
};

// 2.2    the operations
//------------------------------------------------------------------------------

// d_internal_real_set
//   *_a = _value.
D_REAL_FN_RT void
d_internal_real_set(
    struct dj_internal_real_wide* _a,
    uint64_t                      _value
)
{
    int i = 0;

    for (i = 0; i < D_INTERNAL_REAL_WORDS; ++i)
    {
        _a->word[i] = 0u;
    }

    _a->word[0] = (uint32_t)(_value & 0xffffffffu);
    _a->word[1] = (uint32_t)(_value >> 32);

    return;
}

// d_internal_real_shift
//   *_a <<= _bits.
D_REAL_FN_RT void
d_internal_real_shift(
    struct dj_internal_real_wide* _a,
    int32_t                       _bits
)
{
    const int32_t words = _bits / 32;
    const int32_t bits  = _bits % 32;
    int32_t       i     = 0;

    for (i = D_INTERNAL_REAL_WORDS - 1; i >= 0; --i)
    {
        const int32_t from = i - words;
        uint32_t      high = 0u;
        uint32_t      low  = 0u;

        if (from >= 0)
        {
            high = _a->word[from] << bits;
        }

        if ( (bits != 0) &&
             ((from - 1) >= 0) )
        {
            low = _a->word[from - 1] >> (32 - bits);
        }

        _a->word[i] = high | low;
    }

    return;
}

// d_internal_real_times
//   *_a *= _small.
D_REAL_FN_RT void
d_internal_real_times(
    struct dj_internal_real_wide* _a,
    uint32_t                      _small
)
{
    uint64_t carry = 0u;
    int      i     = 0;

    for (i = 0; i < D_INTERNAL_REAL_WORDS; ++i)
    {
        const uint64_t product = ((uint64_t)_a->word[i] * _small) + carry;

        _a->word[i] = (uint32_t)(product & 0xffffffffu);
        carry       = product >> 32;
    }

    return;
}

// d_internal_real_compare
//   -1, 0 or 1 as _a is less than, equal to or greater than _b.
D_REAL_FN_RT int
d_internal_real_compare(
    const struct dj_internal_real_wide* _a,
    const struct dj_internal_real_wide* _b
)
{
    int i = 0;

    for (i = D_INTERNAL_REAL_WORDS - 1; i >= 0; --i)
    {
        if (_a->word[i] != _b->word[i])
        {
            return (_a->word[i] < _b->word[i]) ? -1 : 1;
        }
    }

    return 0;
}

// d_internal_real_add
//   *_sum = _a + _b.
D_REAL_FN_RT void
d_internal_real_add(
    struct dj_internal_real_wide*       _sum,
    const struct dj_internal_real_wide* _a,
    const struct dj_internal_real_wide* _b
)
{
    uint64_t carry = 0u;
    int      i     = 0;

    for (i = 0; i < D_INTERNAL_REAL_WORDS; ++i)
    {
        const uint64_t total = (uint64_t)_a->word[i] + _b->word[i] + carry;

        _sum->word[i] = (uint32_t)(total & 0xffffffffu);
        carry         = total >> 32;
    }

    return;
}

// d_internal_real_subtract
//   *_a -= _b, where _b is not greater than *_a.
D_REAL_FN_RT void
d_internal_real_subtract(
    struct dj_internal_real_wide*       _a,
    const struct dj_internal_real_wide* _b
)
{
    uint32_t borrow = 0u;
    int      i      = 0;

    for (i = 0; i < D_INTERNAL_REAL_WORDS; ++i)
    {
        const uint64_t take = (uint64_t)_b->word[i] + borrow;

        borrow      = ((uint64_t)_a->word[i] < take) ? 1u : 0u;
        _a->word[i] = (uint32_t)(((uint64_t)_a->word[i] +
                                  ((uint64_t)borrow << 32)) - take);
    }

    return;
}


//==============================================================================
// 3.  THE DIGITS
//==============================================================================


// 3.1    d_real_shortest
//------------------------------------------------------------------------------

// d_real_shortest
//   the fewest decimal digits that read back to _value, ignoring its sign,
// into _digits (no terminator), with *_point the place of the decimal
// point: the value is 0.d1d2...dn times 10 to the *_point. 0 is one digit,
// `0`, with *_point 1. It gives the count of digits, from 1 to
// D_REAL_DIGITS, or 0 for a NaN or an infinity.
D_REAL_FN_RT size_t
d_real_shortest(
    double   _value,
    char     _digits[D_REAL_DIGITS],
    int32_t* _point
)
{
    struct dj_internal_real_wide r;
    struct dj_internal_real_wide s;
    struct dj_internal_real_wide high;   // m+
    struct dj_internal_real_wide low;    // m-
    struct dj_internal_real_wide sum;
    uint64_t                     bits     = 0u;
    uint64_t                     fraction = 0u;
    int32_t                      exponent = 0;
    int32_t                      k        = 0;
    int32_t                      length   = 0;
    int32_t                      i        = 0;
    bool                         even     = false;
    bool                         wider    = false;

    memcpy(&bits, &_value, sizeof(bits));
    fraction = bits & ((UINT64_C(1) << 52) - 1u);
    exponent = (int32_t)((bits >> 52) & 0x7ffu);

    if (exponent == 0x7ff)
    {
        return 0u;
    }

    if ( (exponent == 0) &&
         (fraction == 0u) )
    {
        _digits[0] = '0';
        *_point    = 1;

        return 1u;
    }

    if (exponent == 0)
    {
        exponent = -1074;
    }
    else
    {
        fraction |= (UINT64_C(1) << 52);
        exponent -= 1075;
    }

    // the interval's ends: half the gap to each neighbour. Below a power
    // of two the gap beneath is half the gap above.
    even  = ((fraction & 1u) == 0u);
    wider = ( (fraction == (UINT64_C(1) << 52)) &&
              (exponent > -1074) );

    d_internal_real_set(&r, fraction);
    d_internal_real_set(&s, 1u);
    d_internal_real_set(&high, 1u);
    d_internal_real_set(&low, 1u);

    if (exponent >= 0)
    {
        d_internal_real_shift(&r, exponent + (wider ? 2 : 1));
        d_internal_real_set(&s, wider ? 4u : 2u);
        d_internal_real_shift(&high, exponent + (wider ? 1 : 0));
        d_internal_real_shift(&low, exponent);
    }
    else
    {
        d_internal_real_shift(&r, wider ? 2 : 1);
        d_internal_real_shift(&s, (wider ? 2 : 1) - exponent);
        d_internal_real_set(&high, wider ? 2u : 1u);
    }

    // k, the place of the point, estimated low from the double's bit
    // length (log10 2 is a little above 1233 / 4096) and then raised
    {
        int32_t  bit_length = 0;
        uint64_t f          = fraction;

        while (f != 0u)
        {
            ++bit_length;
            f >>= 1;
        }

        k = ((exponent + bit_length - 1) * 1233) / 4096;

        if (((exponent + bit_length - 1) * 1233) % 4096 < 0)
        {
            --k;
        }
    }

    if (k >= 0)
    {
        for (i = 0; i < k; ++i)
        {
            d_internal_real_times(&s, 10u);
        }
    }
    else
    {
        for (i = 0; i < -k; ++i)
        {
            d_internal_real_times(&r, 10u);
            d_internal_real_times(&high, 10u);
            d_internal_real_times(&low, 10u);
        }
    }

    for (;;)
    {
        d_internal_real_add(&sum, &r, &high);

        if ( (d_internal_real_compare(&sum, &s) > 0) ||
             ( even && (d_internal_real_compare(&sum, &s) == 0) ) )
        {
            d_internal_real_times(&s, 10u);
            ++k;
        }
        else
        {
            break;
        }
    }

    // the digits
    for (;;)
    {
        int  digit   = 0;
        bool at_low  = false;
        bool at_high = false;

        d_internal_real_times(&r, 10u);
        d_internal_real_times(&high, 10u);
        d_internal_real_times(&low, 10u);

        while (d_internal_real_compare(&r, &s) >= 0)
        {
            d_internal_real_subtract(&r, &s);
            ++digit;
        }

        d_internal_real_add(&sum, &r, &high);
        at_low  = (d_internal_real_compare(&r, &low) < 0) ||
                  ( even && (d_internal_real_compare(&r, &low) == 0) );
        at_high = (d_internal_real_compare(&sum, &s) > 0) ||
                  ( even && (d_internal_real_compare(&sum, &s) == 0) );

        if ( at_low &&
             at_high )
        {
            // both ends reached: the nearer, ties to an even digit
            int c = 0;

            d_internal_real_add(&sum, &r, &r);
            c = d_internal_real_compare(&sum, &s);

            if ( (c > 0) ||
                 ( (c == 0) && ((digit & 1) != 0) ) )
            {
                ++digit;
            }
        }
        else if (at_high)
        {
            ++digit;
        }

        _digits[length++] = (char)('0' + digit);

        if ( at_low  ||
             at_high ||
             (length == D_REAL_DIGITS) )
        {
            break;
        }
    }

    // a last digit carried to ten: carry it up
    for (i = length - 1; (i > 0) && (_digits[i] > '9'); --i)
    {
        _digits[i] = '0';
        ++_digits[i - 1];
    }

    if (_digits[0] > '9')
    {
        _digits[0] = '1';
        length     = 1;
        ++k;
    }

    // trailing zeros say nothing
    while ( (length > 1) &&
            (_digits[length - 1] == '0') )
    {
        --length;
    }

    *_point = k;

    return (size_t)length;
}


//==============================================================================
// 4.  THE TEXT
//==============================================================================


// 4.1    d_real_write
//------------------------------------------------------------------------------

// d_real_write
//   _value as text into _out, terminated: the shortest that reads back to
// it, in ECMAScript's form with the two differences of the header, or in
// C's form under D_REAL_G. It gives the length written, or 0, with nothing
// written, for a NaN, an infinity, or room under D_REAL_TEXT.
D_REAL_FN_RT size_t
d_real_write(
    double   _value,
    uint32_t _flags,
    char*    _out,
    size_t   _capacity
)
{
    char     digits[D_REAL_DIGITS];
    int32_t  point = 0;
    size_t   n     = 0u;
    size_t   at    = 0u;
    size_t   i     = 0u;
    uint64_t bits  = 0u;
    int      whole = 0;
    int      among = 0;
    int      lead  = 0;
    const int point_flag = ((_flags & (uint32_t)D_REAL_POINT) != 0u);

    if ( (_out == NULL) ||
         (_capacity < (size_t)D_REAL_TEXT) )
    {
        return 0u;
    }

    n = d_real_shortest(_value, digits, &point);

    if (n == 0u)
    {
        return 0u;
    }

    memcpy(&bits, &_value, sizeof(bits));

    if ((bits >> 63) != 0u)
    {
        _out[at++] = '-';
    }

    // which layout: ECMAScript's ends, or %g's at a precision of n
    if ((_flags & (uint32_t)D_REAL_G) == 0u)
    {
        whole = ( (point >= (int32_t)n) && (point <= 21) );
        among = ( (point > 0) && (point <= 21) );
        lead  = ( (point > -6) && (point <= 0) );
    }
    else
    {
        whole = ( ( point_flag &&
                    (point >= (int32_t)n) &&
                    (point <= 15) ) ||
                  (point == (int32_t)n) );
        among = ( (point > 0) && (point < (int32_t)n) );
        lead  = ( (point >= -3) && (point <= 0) );
    }

    if (whole)
    {
        // a whole number: its digits, then zeros
        for (i = 0u; i < n; ++i)
        {
            _out[at++] = digits[i];
        }

        for (i = n; i < (size_t)point; ++i)
        {
            _out[at++] = '0';
        }

        if (point_flag)
        {
            _out[at++] = '.';
            _out[at++] = '0';
        }
    }
    else if (among)
    {
        // a point among the digits
        for (i = 0u; i < n; ++i)
        {
            if (i == (size_t)point)
            {
                _out[at++] = '.';
            }

            _out[at++] = digits[i];
        }
    }
    else if (lead)
    {
        // a point, then zeros, then the digits
        _out[at++] = '0';
        _out[at++] = '.';

        for (i = 0u; i < (size_t)(-point); ++i)
        {
            _out[at++] = '0';
        }

        for (i = 0u; i < n; ++i)
        {
            _out[at++] = digits[i];
        }
    }
    else
    {
        // a digit, the rest after a point, and the exponent
        const int32_t power = point - 1;
        uint32_t      size  = (uint32_t)((power < 0) ? -power : power);
        char          text[4];
        int           used  = 0;

        _out[at++] = digits[0];

        if (n > 1u)
        {
            _out[at++] = '.';

            for (i = 1u; i < n; ++i)
            {
                _out[at++] = digits[i];
            }
        }

        _out[at++] = 'e';
        _out[at++] = (power < 0) ? '-' : '+';

        do
        {
            text[used++] = (char)('0' + (size % 10u));
            size        /= 10u;
        } while (size != 0u);

        // %g writes two digits of an exponent at least
        if ( ((_flags & (uint32_t)D_REAL_G) != 0u) &&
             (used < 2) )
        {
            text[used++] = '0';
        }

        while (used > 0)
        {
            _out[at++] = text[--used];
        }
    }

    _out[at] = '\0';

    return at;
}


#endif  // GENTERP_C_KIT_REAL_H
