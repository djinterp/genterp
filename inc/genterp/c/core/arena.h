/*******************************************************************************
* genterp [c]                                                            arena.h
*
*   The two ways genterp holds memory. An arena (gt_arena) for what lives as
* long as one template or one world: a pointer that moves forward through
* chained blocks, never moving what it handed out, reset all at once and
* keeping its blocks for the next world. A vector (gt_vec) for an array
* whose length is learned while it is built -- a world's cells, its props --
* grown by doubling and freed with the world.
*   djinterp has a fuller arena (c/memory/arena.h); genterp keeps its own two
* dozen lines so that its wasm32 build needs no more of djinterp than the
* option machine (DESIGN.md, D11).
*
*
* path:      /inc/genterp/c/core/arena.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.11.10
*                                                            revised: 2026.11.10
*******************************************************************************/

#ifndef GENTERP_C_CORE_ARENA_H
#define GENTERP_C_CORE_ARENA_H 1

/*
TABLE OF CONTENTS
=================
1.  THE ARENA
    ---------
    1.  gt_arena
    2.  Using it
2.  THE VECTOR
    ----------
    1.  gt_vec
    2.  Using it
*/

// std
#include <stddef.h>  // size_t
// genterp
#include "../genterp.h"  // framework root
// re_std
#include <re_std/c/cstdint/dstdint.h>  // uint32_t


D_EXTERN_C_BEGIN


//==============================================================================
// 1.  THE ARENA
//==============================================================================


// 1.1    gt_arena
//------------------------------------------------------------------------------
// 1.1.1
// gt_arena_block
//   struct: one block; its bytes follow it.
struct gt_arena_block
{
    struct gt_arena_block* next;
    size_t                 size;  // its bytes
    size_t                 used;
};

// 1.1.2
// gt_arena
//   struct: a chain of blocks, and the one being filled.
struct gt_arena
{
    struct gt_arena_block* head;
    struct gt_arena_block* current;
    size_t                 block_size;  // the least a new block holds
};

// 1.2    Using it
//------------------------------------------------------------------------------

// an empty arena whose blocks hold at least _block_size bytes
void  gt_arena_init(struct gt_arena* _arena,
                    size_t           _block_size);
// _size bytes aligned to 16, or null when memory ran out; never moved
void* gt_arena_alloc(struct gt_arena* _arena,
                     size_t           _size);
// the same, zeroed
void* gt_arena_zalloc(struct gt_arena* _arena,
                      size_t           _size);
// a NUL-terminated copy of _size bytes of _text, or null
char* gt_arena_strndup(struct gt_arena* _arena,
                       const char*      _text,
                       size_t           _size);
// a copy of a NUL-terminated text, or null
char* gt_arena_strdup(struct gt_arena* _arena,
                      const char*      _text);
// forgets everything handed out, keeping the blocks
void  gt_arena_reset(struct gt_arena* _arena);
// gives every block back
void  gt_arena_release(struct gt_arena* _arena);


//==============================================================================
// 2.  THE VECTOR
//==============================================================================


// 2.1    gt_vec
//------------------------------------------------------------------------------
// 2.1.1
// gt_vec
//   struct: a growable array of fixed-size elements.
struct gt_vec
{
    void*    data;
    uint32_t count;
    uint32_t capacity;
    uint32_t element;  // bytes per element
};

// 2.2    Using it
//------------------------------------------------------------------------------

// an empty vector of _element-byte elements
void  gt_vec_init(struct gt_vec* _vec,
                  uint32_t       _element);
// room for _count elements; GT_ERR_MEMORY
int32_t gt_vec_reserve(struct gt_vec* _vec,
                       uint32_t       _count);
// a new zeroed element at the end, or null when memory ran out
void* gt_vec_push(struct gt_vec* _vec);
// the element at _index
void* gt_vec_at(const struct gt_vec* _vec,
                uint32_t             _index);
// forgets the elements, keeping the room
void  gt_vec_clear(struct gt_vec* _vec);
// gives the room back
void  gt_vec_free(struct gt_vec* _vec);


D_EXTERN_C_END


#endif  // GENTERP_C_CORE_ARENA_H
