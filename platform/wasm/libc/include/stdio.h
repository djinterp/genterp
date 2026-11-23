/*******************************************************************************
* genterp [platform]                                                     stdio.h
*
* snprintf and vsnprintf for a wasm32 build: integers, text and characters
* are formatted here; reals go to the host, whose formatting is exact.
* sprintf and sscanf, numbers only, for djinterp's math headers.
*
* Two streams, stdout and stderr, for djinterp's option machine, which
* prints a binding's report to one (option_env.c, since 2026.11.19). Both
* go to the host's output, `gt_host_write`; nothing is buffered, so fflush
* has nothing to do. A module that never prints imports nothing for them.
*
* path:      /platform/wasm/libc/include/stdio.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.11.10
*                                                            revised: 2026.11.23
*******************************************************************************/

#ifndef GENTERP_PLATFORM_WASM_LIBC_INCLUDE_STDIO_H
#define GENTERP_PLATFORM_WASM_LIBC_INCLUDE_STDIO_H 1

#include <stdarg.h>  // va_list
#include <stddef.h>  // size_t, NULL

#ifdef __cplusplus
extern "C" {
#endif

#define EOF (-1)

// a stream: which of the two it is
typedef struct gt_libc_file
{
    int which;  // 1 stdout, 2 stderr
} FILE;

extern FILE* const stdout;
extern FILE* const stderr;

int snprintf(char* _buffer, size_t _capacity, const char* _format, ...);
int vsnprintf(char*       _buffer,
              size_t      _capacity,
              const char* _format,
              va_list     _args);

// for djinterp's math headers (interval_float.h writes a real and reads it
// back); nothing of genterp's calls them. sscanf reads numbers only
// (libc.c, section 6)
int sprintf(char* _buffer, const char* _format, ...);
int sscanf(const char* _text, const char* _format, ...);

int    fprintf(FILE* _stream, const char* _format, ...);
int    vfprintf(FILE* _stream, const char* _format, va_list _args);
int    fputc(int _c, FILE* _stream);
int    putc(int _c, FILE* _stream);
int    fputs(const char* _text, FILE* _stream);
size_t fwrite(const void* _data, size_t _size, size_t _count, FILE* _stream);
int    fflush(FILE* _stream);

#ifdef __cplusplus
}
#endif

#endif  // GENTERP_PLATFORM_WASM_LIBC_INCLUDE_STDIO_H
