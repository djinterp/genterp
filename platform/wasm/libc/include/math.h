/*******************************************************************************
* genterp [platform]                                                      math.h
*
* What IEEE 754 itself defines exactly -- sqrt, floor, ceil, trunc, fabs --
* and the classifying macros. Nothing transcendental is declared: genterp
* computes exp, log, sin and the rest itself (gt_math.h), so a world is the
* same on every platform, and a build that reaches for libm's fails here.
*
* path:      /platform/wasm/libc/include/math.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.11.10
*                                                            revised: 2026.11.10
*******************************************************************************/

#ifndef GENTERP_PLATFORM_WASM_LIBC_INCLUDE_MATH_H
#define GENTERP_PLATFORM_WASM_LIBC_INCLUDE_MATH_H 1

#ifdef __cplusplus
extern "C" {
#endif

#define HUGE_VAL  (__builtin_huge_val())
#define INFINITY  (__builtin_inff())
#define NAN       (__builtin_nanf(""))

#define isnan(x)    (__builtin_isnan(x))
#define isinf(x)    (__builtin_isinf(x))
#define isfinite(x) (__builtin_isfinite(x))
#define signbit(x)  (__builtin_signbit(x))

double sqrt(double _x);
double floor(double _x);
double ceil(double _x);
double trunc(double _x);
double fabs(double _x);
double fmod(double _x, double _y);

#ifdef __cplusplus
}
#endif

#endif  // GENTERP_PLATFORM_WASM_LIBC_INCLUDE_MATH_H
