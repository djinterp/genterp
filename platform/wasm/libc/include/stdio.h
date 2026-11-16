/*******************************************************************************
* genterp [platform]                                                     stdio.h
*
* snprintf and vsnprintf for a wasm32 build: integers, text and characters
* are formatted here; reals go to the host, whose formatting is exact.
*
* path:      /platform/wasm/libc/include/stdio.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.11.10
*                                                            revised: 2026.11.10
*******************************************************************************/

#ifndef GENTERP_PLATFORM_WASM_LIBC_INCLUDE_STDIO_H
#define GENTERP_PLATFORM_WASM_LIBC_INCLUDE_STDIO_H 1

#include <stdarg.h>  // va_list
#include <stddef.h>  // size_t, NULL

#ifdef __cplusplus
extern "C" {
#endif

#define EOF (-1)

int snprintf(char* _buffer, size_t _capacity, const char* _format, ...);
int vsnprintf(char*       _buffer,
              size_t      _capacity,
              const char* _format,
              va_list     _args);

#ifdef __cplusplus
}
#endif

#endif  // GENTERP_PLATFORM_WASM_LIBC_INCLUDE_STDIO_H
