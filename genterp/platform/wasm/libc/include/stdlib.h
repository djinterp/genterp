/*******************************************************************************
* genterp [platform]                                                    stdlib.h
*
* Memory, number reading and the environment for a wasm32 build. strtod and
* getenv ask the host: its number reading is exact, and its environment is
* whatever the page gives it.
*
* path:      /platform/wasm/libc/include/stdlib.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.11.10
*                                                            revised: 2026.11.10
*******************************************************************************/

#ifndef GENTERP_PLATFORM_WASM_LIBC_INCLUDE_STDLIB_H
#define GENTERP_PLATFORM_WASM_LIBC_INCLUDE_STDLIB_H 1

#include <stddef.h>  // size_t, NULL

#ifdef __cplusplus
extern "C" {
#endif

void*              malloc(size_t _size);
void*              calloc(size_t _count, size_t _size);
void*              realloc(void* _block, size_t _size);
void               free(void* _block);
double             strtod(const char* _text, char** _end);
long               strtol(const char* _text, char** _end, int _base);
long long          strtoll(const char* _text, char** _end, int _base);
unsigned long      strtoul(const char* _text, char** _end, int _base);
unsigned long long strtoull(const char* _text, char** _end, int _base);
char*              getenv(const char* _name);
int                abs(int _value);
long               labs(long _value);
__attribute__((noreturn)) void abort(void);

#ifdef __cplusplus
}
#endif

#endif  // GENTERP_PLATFORM_WASM_LIBC_INCLUDE_STDLIB_H
