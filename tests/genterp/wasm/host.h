/*******************************************************************************
* genterp [tests]                                                         host.h
*
*   What the suites ask of a C library and genterp's wasm32 build has none
* of: printf and nan. harness.c defines both. A suite's own file is built
* for wasm32 with this header included before it.
*
*
* path:      /tests/genterp/wasm/host.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.11.16
*******************************************************************************/

#ifndef GENTERP_TESTS_GENTERP_WASM_HOST_H
#define GENTERP_TESTS_GENTERP_WASM_HOST_H 1

int    printf(const char* _format, ...);
double nan(const char* _tag);

#endif  // GENTERP_TESTS_GENTERP_WASM_HOST_H
