/*******************************************************************************
* genterp [c]                                                          gt_math.c
*
*   Portable exp, log, pow, sin and cos, after fdlibm (e_exp.c, e_log.c,
* k_sin.c, k_cos.c; Copyright (C) 1993 by Sun Microsystems, Inc.: "Permission
* to use, copy, modify, and distribute this software is freely granted,
* provided that this notice is preserved."). Only +, -, *, / and exact
* conversions are used, with the words of a double read and written through
* a union, so the result is the same on every IEEE 754 platform -- provided
* the compiler does not fuse a multiply and an add, which genterp's builds
* forbid (-ffp-contract=off).
*
*
* path:      /src/genterp/c/core/gt_math.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.11.10
*                                                            revised: 2026.11.10
*******************************************************************************/

#include "../../../../inc/genterp/c/core/gt_math.h"  // corresponding header

// std
#include <math.h>  // HUGE_VAL, and libm's own when not portable
// re_std
#include <re_std/c/cstdint/dstdint.h>  // uint32_t, uint64_t, int32_t


#if D_CFG_IS_ON(GT_CFG_MATH_PORTABLE)

//==============================================================================
// 1.  WORDS OF A DOUBLE
//==============================================================================

union gt_internal_math_bits
{
    double   d;
    uint64_t u;
};

static uint32_t
gt_internal_math_high(double _x)
{
    union gt_internal_math_bits b;

    b.d = _x;

    return (uint32_t)(b.u >> 32);
}

static double
gt_internal_math_with_high(double   _x,
                           uint32_t _high)
{
    union gt_internal_math_bits b;

    b.d = _x;
    b.u = ((uint64_t)_high << 32) | (b.u & 0xffffffffu);

    return b.d;
}

static double
gt_internal_math_from_words(uint32_t _high,
                            uint32_t _low)
{
    union gt_internal_math_bits b;

    b.u = ((uint64_t)_high << 32) | (uint64_t)_low;

    return b.d;
}

// 2^_k, for _k within the normal range [-1022, 1023]
static double
gt_internal_math_pow2(int32_t _k)
{
    return gt_internal_math_from_words((uint32_t)(_k + 1023) << 20, 0u);
}


//==============================================================================
// 2.  EXP AND LOG
//==============================================================================

static const double GT_EXP_O_THRESHOLD =  7.09782712893383973096e+02;
static const double GT_EXP_U_THRESHOLD = -7.45133219101941108420e+02;
static const double GT_LN2_HI          =  6.93147180369123816490e-01;
static const double GT_LN2_LO          =  1.90821492927058770002e-10;
static const double GT_INV_LN2         =  1.44269504088896338700e+00;
static const double GT_EXP_P1          =  1.66666666666666019037e-01;
static const double GT_EXP_P2          = -2.77777777770155933842e-03;
static const double GT_EXP_P3          =  6.61375632143793436117e-05;
static const double GT_EXP_P4          = -1.65339022054652515390e-06;
static const double GT_EXP_P5          =  4.13813679705723846039e-08;

/*
gt_math_exp
  fdlibm's: x = k ln2 + r with |r| <= ln2 / 2, e^r from a rational
approximation built to be exact at r = 0, then scaled by 2^k. A k below the
normal range scales in two steps so the result rounds once, to a subnormal.
*/
double
gt_math_exp(double _x)
{
    // NaN and the overflow and underflow thresholds
    if (_x != _x)
    {
        return _x;
    }

    if (_x > GT_EXP_O_THRESHOLD)
    {
        return HUGE_VAL;
    }

    if (_x < GT_EXP_U_THRESHOLD)
    {
        return 0.0;
    }

    const double  kd = gt_math_floor(_x * GT_INV_LN2 + 0.5);
    const int32_t k  = (int32_t)kd;
    const double  hi = _x - kd * GT_LN2_HI;
    const double  lo = kd * GT_LN2_LO;
    const double  r  = hi - lo;
    const double  t  = r * r;
    const double  c  = r - t * (GT_EXP_P1 +
                                t * (GT_EXP_P2 +
                                     t * (GT_EXP_P3 +
                                          t * (GT_EXP_P4 + t * GT_EXP_P5))));

    // k = 0 needs no scaling and keeps the extra digit
    if (k == 0)
    {
        return 1.0 - ((r * c) / (c - 2.0) - r);
    }

    const double y = 1.0 - ((lo - (r * c) / (2.0 - c)) - hi);

    if (k >= -1021)
    {
        // 2^1024 is not a normal double: scale by 2^1023 and then by 2
        return (k == 1024) ? y * 2.0 * gt_internal_math_pow2(1023)
                           : y * gt_internal_math_pow2(k);
    }

    return y * gt_internal_math_pow2(k + 1000) * gt_internal_math_pow2(-1000);
}

static const double GT_TWO54 = 1.80143985094819840000e+16;
static const double GT_LG1   = 6.666666666666735130e-01;
static const double GT_LG2   = 3.999999999940941908e-01;
static const double GT_LG3   = 2.857142874366239149e-01;
static const double GT_LG4   = 2.222219843214978396e-01;
static const double GT_LG5   = 1.818357216161805012e-01;
static const double GT_LG6   = 1.531383769920937332e-01;
static const double GT_LG7   = 1.479819860511658591e-01;

/*
gt_math_log
  fdlibm's: x = 2^k (1 + f) with sqrt(2)/2 < 1 + f < sqrt(2), then
log(1 + f) = 2s + 2/3 s^3 + ... with s = f / (2 + f), the series summed
as a polynomial in s^2 and the k ln2 term added in two parts so it stays
exact.
*/
double
gt_math_log(double _x)
{
    uint32_t hx = gt_internal_math_high(_x);
    int32_t  k  = 0;

    // zero, negative, subnormal, inf and NaN
    if (hx < 0x00100000u)
    {
        if (_x == 0.0)
        {
            return -HUGE_VAL;
        }

        if (_x < 0.0)
        {
            return (_x - _x) / 0.0;
        }

        k  -= 54;
        _x *= GT_TWO54;
        hx  = gt_internal_math_high(_x);
    }
    else if (hx >= 0x80000000u)
    {
        return (_x - _x) / 0.0;
    }

    if (hx >= 0x7ff00000u)
    {
        return _x + _x;
    }

    k  += (int32_t)(hx >> 20) - 1023;
    hx &= 0x000fffffu;

    const uint32_t i = (hx + 0x95f64u) & 0x100000u;

    // normalize x or x / 2 into [sqrt(2)/2, sqrt(2))
    _x  = gt_internal_math_with_high(_x, hx | (i ^ 0x3ff00000u));
    k  += (int32_t)(i >> 20);

    const double f  = _x - 1.0;
    const double dk = (double)k;

    // |f| < 2^-20: two terms of the series are enough
    if ((0x000fffffu & (2u + hx)) < 3u)
    {
        if (f == 0.0)
        {
            return (k == 0) ? 0.0 : dk * GT_LN2_HI + dk * GT_LN2_LO;
        }

        const double r = f * f * (0.5 - 0.33333333333333333 * f);

        return (k == 0) ? f - r : dk * GT_LN2_HI - ((r - dk * GT_LN2_LO) - f);
    }

    const double  s  = f / (2.0 + f);
    const double  z  = s * s;
    const double  w  = z * z;
    const double  t1 = w * (GT_LG2 + w * (GT_LG4 + w * GT_LG6));
    const double  t2 = z * (GT_LG1 + w * (GT_LG3 + w * (GT_LG5 + w * GT_LG7)));
    const double  r  = t2 + t1;
    const int32_t a  = (int32_t)hx - 0x6147a;
    const int32_t b  = 0x6b851 - (int32_t)hx;

    if ((a | b) > 0)
    {
        const double hfsq = 0.5 * f * f;

        return (k == 0)
                   ? f - (hfsq - s * (hfsq + r))
                   : dk * GT_LN2_HI -
                         ((hfsq - (s * (hfsq + r) + dk * GT_LN2_LO)) - f);
    }

    return (k == 0) ? f - s * (f - r)
                    : dk * GT_LN2_HI - ((s * (f - r) - dk * GT_LN2_LO) - f);
}

/*
gt_math_pow
  exp(y log x): portable, and good to a few units in the last place for the
exponents generation uses (height curves, falloffs). A negative base is
defined for an integer exponent only, as C's pow is.
*/
double
gt_math_pow(double _x,
            double _y)
{
    // the cases exp(y log x) gets wrong or cannot reach
    if (_y == 0.0)
    {
        return 1.0;
    }

    if (_x == 0.0)
    {
        return (_y > 0.0) ? 0.0 : HUGE_VAL;
    }

    // a small whole exponent by repeated squaring: exact where the result
    // is representable, as 2^10 is
    if ( (gt_math_floor(_y) == _y) &&
         (_y >= -1024.0) &&
         (_y <= 1024.0) )
    {
        double   result = 1.0;
        double   base   = _x;
        uint32_t n      = (uint32_t)((_y < 0.0) ? -_y : _y);

        while (n > 0u)
        {
            if (n & 1u)
            {
                result *= base;
            }

            base *= base;
            n   >>= 1;
        }

        return (_y < 0.0) ? 1.0 / result : result;
    }

    if (_x < 0.0)
    {
        const double yi = gt_math_floor(_y);

        if (yi != _y)
        {
            return (_x - _x) / 0.0;
        }

        const double m = gt_math_exp(_y * gt_math_log(-_x));

        // an odd integer exponent keeps the sign
        return (gt_math_floor(yi * 0.5) * 2.0 != yi) ? -m : m;
    }

    return gt_math_exp(_y * gt_math_log(_x));
}


//==============================================================================
// 3.  SIN AND COS
//==============================================================================

static const double GT_S1 = -1.66666666666666324348e-01;
static const double GT_S2 =  8.33333333332248946124e-03;
static const double GT_S3 = -1.98412698298579493134e-04;
static const double GT_S4 =  2.75573137070700676789e-06;
static const double GT_S5 = -2.50507602534068634195e-08;
static const double GT_S6 =  1.58969099521155010221e-10;
static const double GT_C1 =  4.16666666666666019037e-02;
static const double GT_C2 = -1.38888888888741095749e-03;
static const double GT_C3 =  2.48015872894767294178e-05;
static const double GT_C4 = -2.75573143513906633035e-07;
static const double GT_C5 =  2.08757232129817482790e-09;
static const double GT_C6 = -1.13596475577881948265e-11;

static const double GT_INV_PIO2 = 6.36619772367581382433e-01;
static const double GT_PIO2_1   = 1.57079632673412561417e+00;
static const double GT_PIO2_1T  = 6.07710050650619224932e-11;

// sin(x + y) for |x| <= pi/4, y the tail of x's reduction
static double
gt_internal_math_ksin(double _x,
                      double _y)
{
    const double z = _x * _x;
    const double v = z * _x;
    const double r = GT_S2 +
                     z * (GT_S3 + z * (GT_S4 + z * (GT_S5 + z * GT_S6)));

    return _x - ((z * (0.5 * _y - v * r) - _y) - v * GT_S1);
}

// cos(x + y) for |x| <= pi/4
static double
gt_internal_math_kcos(double _x,
                      double _y)
{
    const uint32_t ix = gt_internal_math_high(_x) & 0x7fffffffu;
    const double   z  = _x * _x;
    const double   r  = z * (GT_C1 +
                             z * (GT_C2 +
                                  z * (GT_C3 +
                                       z * (GT_C4 + z * (GT_C5 + z * GT_C6)))));

    if (ix < 0x3fd33333u)
    {
        return 1.0 - (0.5 * z - (z * r - _x * _y));
    }

    const double qx = (ix > 0x3fe90000u)
                          ? 0.28125
                          : gt_internal_math_from_words(ix - 0x00200000u, 0u);
    const double hz = 0.5 * z - qx;
    const double a  = 1.0 - qx;

    return a - (hz - (z * r - _x * _y));
}

/*
gt_internal_math_reduce
  x = n pi/2 + (y0 + y1) by Cody and Waite's method, pi/2 in two parts: good
to about 2^-60 relative for |x| below 2^20, far past any angle generation
asks for. Larger arguments still reduce deterministically, less exactly.
*/
static int32_t
gt_internal_math_reduce(double  _x,
                        double* _y0,
                        double* _y1)
{
    const double n = gt_math_floor(_x * GT_INV_PIO2 + 0.5);
    const double r = _x - n * GT_PIO2_1;
    const double w = n * GT_PIO2_1T;

    *_y0 = r - w;
    *_y1 = (r - *_y0) - w;

    return (int32_t)((int64_t)n & 3);
}

double
gt_math_sin(double _x)
{
    // NaN and inf
    if (_x != _x)
    {
        return _x;
    }

    if ( (_x > 1e300) ||
         (_x < -1e300) )
    {
        return (_x - _x) / 0.0;
    }

    double        y0 = 0.0;
    double        y1 = 0.0;
    const int32_t n  = gt_internal_math_reduce(_x, &y0, &y1);

    switch (n)
    {
        case 0:  return  gt_internal_math_ksin(y0, y1);
        case 1:  return  gt_internal_math_kcos(y0, y1);
        case 2:  return -gt_internal_math_ksin(y0, y1);
        default: return -gt_internal_math_kcos(y0, y1);
    }
}

double
gt_math_cos(double _x)
{
    // NaN and inf
    if (_x != _x)
    {
        return _x;
    }

    if ( (_x > 1e300) ||
         (_x < -1e300) )
    {
        return (_x - _x) / 0.0;
    }

    double        y0 = 0.0;
    double        y1 = 0.0;
    const int32_t n  = gt_internal_math_reduce(_x, &y0, &y1);

    switch (n)
    {
        case 0:  return  gt_internal_math_kcos(y0, y1);
        case 1:  return -gt_internal_math_ksin(y0, y1);
        case 2:  return -gt_internal_math_kcos(y0, y1);
        default: return  gt_internal_math_ksin(y0, y1);
    }
}

#else  // !GT_CFG_MATH_PORTABLE

double gt_math_exp(double _x)            { return exp(_x);     }
double gt_math_log(double _x)            { return log(_x);     }
double gt_math_pow(double _x, double _y) { return pow(_x, _y); }
double gt_math_sin(double _x)            { return sin(_x);     }
double gt_math_cos(double _x)            { return cos(_x);     }

#endif  // GT_CFG_MATH_PORTABLE


//==============================================================================
// 6.  INVERSE TRIGONOMETRY
//==============================================================================

/*
gt_math_atan
  fdlibm's s_atan.c: the argument is reduced to |x| < 0.4375 about one of
four breakpoints (atan(0.5), atan(1), atan(1.5), atan(inf)), each kept as a
high and a low part, and the rest is an odd polynomial of degree 23 split in
two for accuracy. Every step is an exact IEEE operation, so the result is
the same on every platform.
*/
static const double GT_ATAN_HI[] =
{
    4.63647609000806093515e-01,  // atan(0.5)
    7.85398163397448278999e-01,  // atan(1.0)
    9.82793723247329054082e-01,  // atan(1.5)
    1.57079632679489655800e+00   // atan(inf)
};

static const double GT_ATAN_LO[] =
{
    2.26987774529616870924e-17,
    3.06161699786838301793e-17,
    1.39033110312309984516e-17,
    6.12323399573676603587e-17
};

static const double GT_ATAN_T[] =
{
     3.33333333333329318027e-01,
    -1.99999999998764832476e-01,
     1.42857142725034663711e-01,
    -1.11111104054623557880e-01,
     9.09088713343650656196e-02,
    -7.69187620504482999495e-02,
     6.66107313738753120669e-02,
    -5.83357013379057348645e-02,
     4.97687799461593236017e-02,
    -3.65315727442169155270e-02,
     1.62858201153657823623e-02
};

double
gt_math_atan(double _x)
{
    const double ax = (_x < 0.0) ? -_x : _x;
    double       x  = ax;
    int32_t      id = -1;

    if (_x != _x)
    {
        return _x;
    }

    // beyond 2^66 the answer is pi/2
    if (ax >= 7.37869762948382064640e+19)
    {
        const double z = GT_ATAN_HI[3] + GT_ATAN_LO[3];

        return (_x < 0.0) ? -z : z;
    }

    if (ax < 0.4375)
    {
        // below 2^-27, atan(x) is x
        if (ax < 7.45058059692382812500e-09)
        {
            return _x;
        }
    }
    else if (ax < 1.1875)
    {
        if (ax < 0.6875)
        {
            id = 0;
            x  = (2.0 * ax - 1.0) / (2.0 + ax);
        }
        else
        {
            id = 1;
            x  = (ax - 1.0) / (ax + 1.0);
        }
    }
    else if (ax < 2.4375)
    {
        id = 2;
        x  = (ax - 1.5) / (1.0 + 1.5 * ax);
    }
    else
    {
        id = 3;
        x  = -1.0 / ax;
    }

    const double z  = x * x;
    const double w  = z * z;
    const double s1 = z * (GT_ATAN_T[0] + w * (GT_ATAN_T[2] + w *
                      (GT_ATAN_T[4] + w * (GT_ATAN_T[6] + w *
                      (GT_ATAN_T[8] + w * GT_ATAN_T[10])))));
    const double s2 = w * (GT_ATAN_T[1] + w * (GT_ATAN_T[3] + w *
                      (GT_ATAN_T[5] + w * (GT_ATAN_T[7] + w * GT_ATAN_T[9]))));

    if (id < 0)
    {
        return _x - _x * (s1 + s2);
    }

    const double r = GT_ATAN_HI[id] - ((x * (s1 + s2) - GT_ATAN_LO[id]) - x);

    return (_x < 0.0) ? -r : r;
}

double
gt_math_atan2(double _y,
              double _x)
{
    if (_x > 0.0)
    {
        return gt_math_atan(_y / _x);
    }

    if (_x < 0.0)
    {
        const double a = gt_math_atan(_y / _x);

        return (_y < 0.0) ? a - GT_MATH_PI : a + GT_MATH_PI;
    }

    return (_y > 0.0) ? GT_MATH_PI * 0.5
         : (_y < 0.0) ? -GT_MATH_PI * 0.5
                      : 0.0;
}

double
gt_math_acos(double _x)
{
    const double x = (_x < -1.0) ? -1.0 : (_x > 1.0) ? 1.0 : _x;

    return gt_math_atan2(gt_math_sqrt((1.0 - x) * (1.0 + x)), x);
}
