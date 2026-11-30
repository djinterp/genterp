/*******************************************************************************
* genterp [platform]                                                    locale.h
*
* The C locale, and only it: localeconv's decimal point is always '.'.
*
* path:      /platform/wasm/libc/include/locale.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.11.10
*                                                            revised: 2026.11.10
*******************************************************************************/

#ifndef GENTERP_PLATFORM_WASM_LIBC_INCLUDE_LOCALE_H
#define GENTERP_PLATFORM_WASM_LIBC_INCLUDE_LOCALE_H 1

#ifdef __cplusplus
extern "C" {
#endif

struct lconv
{
    char* decimal_point;
    char* thousands_sep;
    char* grouping;
};

struct lconv* localeconv(void);

#ifdef __cplusplus
}
#endif

#endif  // GENTERP_PLATFORM_WASM_LIBC_INCLUDE_LOCALE_H
