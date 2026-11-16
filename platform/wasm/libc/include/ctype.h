/*******************************************************************************
* genterp [platform]                                                     ctype.h
*
* ASCII character classes, as the C locale has them.
*
* path:      /platform/wasm/libc/include/ctype.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.11.10
*                                                            revised: 2026.11.10
*******************************************************************************/

#ifndef GENTERP_PLATFORM_WASM_LIBC_INCLUDE_CTYPE_H
#define GENTERP_PLATFORM_WASM_LIBC_INCLUDE_CTYPE_H 1

#ifdef __cplusplus
extern "C" {
#endif

int isdigit(int _c);
int isxdigit(int _c);
int isalpha(int _c);
int isalnum(int _c);
int isspace(int _c);
int isupper(int _c);
int islower(int _c);
int isprint(int _c);
int ispunct(int _c);
int toupper(int _c);
int tolower(int _c);

#ifdef __cplusplus
}
#endif

#endif  // GENTERP_PLATFORM_WASM_LIBC_INCLUDE_CTYPE_H
