/*******************************************************************************
* genterp [platform]                                                    assert.h
*
* assert, for a wasm32 build: a failed one traps.
*
* path:      /platform/wasm/libc/include/assert.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.11.10
*                                                            revised: 2026.11.10
*******************************************************************************/

#ifndef GENTERP_PLATFORM_WASM_LIBC_INCLUDE_ASSERT_H
#define GENTERP_PLATFORM_WASM_LIBC_INCLUDE_ASSERT_H 1

#ifdef NDEBUG
    #define assert(x) ((void)0)
#else
    #define assert(x) ((x) ? (void)0 : __builtin_trap())
#endif

#endif  // GENTERP_PLATFORM_WASM_LIBC_INCLUDE_ASSERT_H
