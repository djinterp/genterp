/*******************************************************************************
* genterp [platform]                                                    string.h
*
* The few <string.h> functions djinterp's option machine and genterp use, for
* a wasm32 build that has no C library of its own.
*
* path:      /platform/wasm/libc/include/string.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.11.10
*                                                            revised: 2026.11.10
*******************************************************************************/

#ifndef GENTERP_PLATFORM_WASM_LIBC_INCLUDE_STRING_H
#define GENTERP_PLATFORM_WASM_LIBC_INCLUDE_STRING_H 1

#include <stddef.h>  // size_t, NULL

#ifdef __cplusplus
extern "C" {
#endif

void*  memcpy(void* _dst, const void* _src, size_t _size);
void*  memmove(void* _dst, const void* _src, size_t _size);
void*  memset(void* _dst, int _byte, size_t _size);
int    memcmp(const void* _a, const void* _b, size_t _size);
void*  memchr(const void* _block, int _byte, size_t _size);
size_t strlen(const char* _text);
int    strcmp(const char* _a, const char* _b);
int    strncmp(const char* _a, const char* _b, size_t _size);
char*  strchr(const char* _text, int _c);
char*  strrchr(const char* _text, int _c);
char*  strstr(const char* _text, const char* _part);
size_t strspn(const char* _text, const char* _set);
size_t strcspn(const char* _text, const char* _set);
char*  strcpy(char* _dst, const char* _src);
char*  strncpy(char* _dst, const char* _src, size_t _size);

#ifdef __cplusplus
}
#endif

#endif  // GENTERP_PLATFORM_WASM_LIBC_INCLUDE_STRING_H
