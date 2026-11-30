/*******************************************************************************
* genterp [platform]                                                     errno.h
*
* errno, for a wasm32 build: one module, one thread, so a plain global.
*
* path:      /platform/wasm/libc/include/errno.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.11.10
*                                                            revised: 2026.11.30
*******************************************************************************/

#ifndef GENTERP_PLATFORM_WASM_LIBC_INCLUDE_ERRNO_H
#define GENTERP_PLATFORM_WASM_LIBC_INCLUDE_ERRNO_H 1

#ifdef __cplusplus
extern "C" {
#endif

extern int errno;

#define EDOM   33
#define ERANGE 34
#define EINVAL 22
#define ENOMEM 12
#define EBADF  9
#define ENOSPC 28
#define ENOSYS 38

#ifdef __cplusplus
}
#endif

#endif  // GENTERP_PLATFORM_WASM_LIBC_INCLUDE_ERRNO_H
