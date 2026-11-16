/*******************************************************************************
* genterp [c]                                                          gt_math.h
*
*   The math genterp generates with: exp, log, pow, sin and cos computed from
* IEEE 754's exactly-rounded operations alone, so they give the same bits on
* every platform -- x86-64 with any C library, wasm32 with none. The
* algorithms are fdlibm's (Sun's freely distributable libm), whose error is
* under one unit in the last place; what matters here is less the error than
* that it is the same everywhere.
*   With GT_CFG_MATH_PORTABLE set to 0 the C library's own functions are used
* instead, for a native build that wants speed over reproducibility.
*   sqrt, floor, ceil and fabs are exact by IEEE 754's definition wherever
* they come from, so they are the C library's.
*   The small helpers -- clamp, lerp, smoothstep -- are inline.
*
*
* path:      /inc/genterp/c/core/gt_math.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.11.10
*                                                            revised: 2026.11.10
*******************************************************************************/

#ifndef GENTERP_C_CORE_GT_MATH_H
#define GENTERP_C_CORE_GT_MATH_H 1

/*
TABLE OF CONTENTS
=================
1.  CONSTANTS
    ---------
    1.  GT_MATH_PI
    2.  GT_MATH_TAU
    3.  GT_MATH_SQRT3
2.  FUNCTIONS
    ---------
    1.  Transcendental
    2.  Exact
    3.  Helpers
*/

// std
#include <math.h>  // sqrt, floor, ceil, fabs: exact everywhere
// genterp
#include "../genterp.h"  // framework root


D_EXTERN_C_BEGIN


//==============================================================================
// 1.  CONSTANTS
//==============================================================================

// 1.1.1
// GT_MATH_PI
//   constant: pi, to the nearest double.
#define GT_MATH_PI     3.14159265358979311600e+00

// 1.1.2
// GT_MATH_TAU
//   constant: two pi, to the nearest double.
#define GT_MATH_TAU    6.28318530717958623200e+00

// 1.1.3
// GT_MATH_SQRT3
//   constant: the square root of three, to the nearest double: a hex cell's
// width over its circumradius.
#define GT_MATH_SQRT3  1.73205080756887719318e+00


//==============================================================================
// 2.  FUNCTIONS
//==============================================================================


// 2.1    Transcendental
//------------------------------------------------------------------------------
//   Each is portable (the same bits everywhere) with GT_CFG_MATH_PORTABLE on.
// Special values behave as C's do: exp(-inf) is 0, log(0) is -inf, log of a
// negative is NaN.

double gt_math_exp(double _x);
double gt_math_log(double _x);
double gt_math_pow(double _x,
                   double _y);
double gt_math_sin(double _x);
double gt_math_cos(double _x);
// fdlibm's arctangent, from exact operations; atan2's quadrants; the arc
// cosine through them, its argument held to [-1, 1]
double gt_math_atan(double _x);
double gt_math_atan2(double _y,
                     double _x);
double gt_math_acos(double _x);

// 2.2    Exact
//------------------------------------------------------------------------------
//   IEEE 754 defines these exactly, so any implementation gives the same bits.

D_STATIC_INLINE double gt_math_sqrt(double _x)  { return sqrt(_x);  }
D_STATIC_INLINE double gt_math_floor(double _x) { return floor(_x); }
D_STATIC_INLINE double gt_math_ceil(double _x)  { return ceil(_x);  }
D_STATIC_INLINE double gt_math_abs(double _x)   { return fabs(_x);  }

// 2.3    Helpers
//------------------------------------------------------------------------------

D_STATIC_INLINE double
gt_math_min(double _a, double _b)
{
    return (_a < _b) ? _a : _b;
}

D_STATIC_INLINE double
gt_math_max(double _a, double _b)
{
    return (_a > _b) ? _a : _b;
}

D_STATIC_INLINE double
gt_math_clamp(double _x, double _lo, double _hi)
{
    return (_x < _lo) ? _lo : (_x > _hi) ? _hi : _x;
}

D_STATIC_INLINE double
gt_math_clamp01(double _x)
{
    return gt_math_clamp(_x, 0.0, 1.0);
}

D_STATIC_INLINE double
gt_math_lerp(double _a, double _b, double _t)
{
    return _a + (_b - _a) * _t;
}

// Hermite smoothstep: 0 below _e0, 1 above _e1, smooth between
D_STATIC_INLINE double
gt_math_smoothstep(double _e0, double _e1, double _x)
{
    const double t = gt_math_clamp01((_x - _e0) / (_e1 - _e0));

    return t * t * (3.0 - 2.0 * t);
}

// rounds half away from zero, as an int
D_STATIC_INLINE int
gt_math_round(double _x)
{
    return (int)((_x < 0.0) ? (_x - 0.5) : (_x + 0.5));
}

// _x quantized to multiples of _step; _step 0 leaves it as it is
D_STATIC_INLINE double
gt_math_quantize(double _x, double _step)
{
    return (_step > 0.0) ? gt_math_floor(_x / _step + 0.5) * _step : _x;
}


D_EXTERN_C_END


#endif  // GENTERP_C_CORE_GT_MATH_H
