/*******************************************************************************
* genterp [c]                                                            arena.c
*
*   The arena and the vector.
*
*
* path:      /src/genterp/c/core/arena.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.11.10
*                                                            revised: 2026.11.10
*******************************************************************************/

#include "../../../../inc/genterp/c/core/arena.h"  // corresponding header

// std
#include <stdlib.h>  // malloc, realloc, free
#include <string.h>  // memcpy, memset, strlen


//==============================================================================
// 1.  THE ARENA
//==============================================================================

#define GT_INTERNAL_ARENA_ALIGN  16u
#define GT_INTERNAL_ARENA_HEAD                                                 \
    ((sizeof(struct gt_arena_block) + GT_INTERNAL_ARENA_ALIGN - 1u) &          \
     ~(size_t)(GT_INTERNAL_ARENA_ALIGN - 1u))

void
gt_arena_init(struct gt_arena* _arena,
              size_t           _block_size)
{
    _arena->head       = NULL;
    _arena->current    = NULL;
    _arena->block_size = (_block_size < 1024u) ? 1024u : _block_size;

    return;
}

/*
gt_arena_alloc
  Fills the current block, then the next one kept from before a reset, and
only then asks malloc for a block -- big enough for a request larger than
the usual block, which then sits in the chain like any other.
*/
void*
gt_arena_alloc(struct gt_arena* _arena,
               size_t           _size)
{
    const size_t size = (_size + GT_INTERNAL_ARENA_ALIGN - 1u) &
                        ~(size_t)(GT_INTERNAL_ARENA_ALIGN - 1u);

    for (struct gt_arena_block* b = _arena->current; b != NULL; b = b->next)
    {
        if (b->size - b->used >= size)
        {
            unsigned char* at = (unsigned char*)b + GT_INTERNAL_ARENA_HEAD +
                                b->used;

            b->used         += size;
            _arena->current  = b;

            return at;
        }
    }

    const size_t bytes = (size > _arena->block_size) ? size
                                                     : _arena->block_size;
    struct gt_arena_block* block =
        (struct gt_arena_block*)malloc(GT_INTERNAL_ARENA_HEAD + bytes);

    if (block == NULL)
    {
        return NULL;
    }

    block->size = bytes;
    block->used = size;
    block->next = NULL;

    // append, so a reset walks blocks in the order they were made
    if (_arena->head == NULL)
    {
        _arena->head = block;
    }
    else
    {
        struct gt_arena_block* last = _arena->head;

        while (last->next != NULL)
        {
            last = last->next;
        }

        last->next = block;
    }

    _arena->current = block;

    return (unsigned char*)block + GT_INTERNAL_ARENA_HEAD;
}

void*
gt_arena_zalloc(struct gt_arena* _arena,
                size_t           _size)
{
    void* at = gt_arena_alloc(_arena, _size);

    if (at != NULL)
    {
        memset(at, 0, _size);
    }

    return at;
}

char*
gt_arena_strndup(struct gt_arena* _arena,
                 const char*      _text,
                 size_t           _size)
{
    char* at = (char*)gt_arena_alloc(_arena, _size + 1u);

    if (at != NULL)
    {
        memcpy(at, _text, _size);
        at[_size] = '\0';
    }

    return at;
}

char*
gt_arena_strdup(struct gt_arena* _arena,
                const char*      _text)
{
    return (_text == NULL) ? NULL
                           : gt_arena_strndup(_arena, _text, strlen(_text));
}

void
gt_arena_reset(struct gt_arena* _arena)
{
    for (struct gt_arena_block* b = _arena->head; b != NULL; b = b->next)
    {
        b->used = 0u;
    }

    _arena->current = _arena->head;

    return;
}

void
gt_arena_release(struct gt_arena* _arena)
{
    struct gt_arena_block* b = _arena->head;

    while (b != NULL)
    {
        struct gt_arena_block* next = b->next;

        free(b);
        b = next;
    }

    _arena->head    = NULL;
    _arena->current = NULL;

    return;
}


//==============================================================================
// 2.  THE VECTOR
//==============================================================================

void
gt_vec_init(struct gt_vec* _vec,
            uint32_t       _element)
{
    _vec->data     = NULL;
    _vec->count    = 0u;
    _vec->capacity = 0u;
    _vec->element  = _element;

    return;
}

int32_t
gt_vec_reserve(struct gt_vec* _vec,
               uint32_t       _count)
{
    if (_count <= _vec->capacity)
    {
        return GT_OK;
    }

    uint32_t capacity = (_vec->capacity == 0u) ? 16u : _vec->capacity;

    while (capacity < _count)
    {
        capacity *= 2u;
    }

    void* data = realloc(_vec->data, (size_t)capacity * _vec->element);

    if (data == NULL)
    {
        return GT_ERR_MEMORY;
    }

    _vec->data     = data;
    _vec->capacity = capacity;

    return GT_OK;
}

void*
gt_vec_push(struct gt_vec* _vec)
{
    if (gt_vec_reserve(_vec, _vec->count + 1u) != GT_OK)
    {
        return NULL;
    }

    unsigned char* at = (unsigned char*)_vec->data +
                        (size_t)_vec->count * _vec->element;

    memset(at, 0, _vec->element);
    ++_vec->count;

    return at;
}

void*
gt_vec_at(const struct gt_vec* _vec,
          uint32_t             _index)
{
    return (unsigned char*)_vec->data + (size_t)_index * _vec->element;
}

void
gt_vec_clear(struct gt_vec* _vec)
{
    _vec->count = 0u;

    return;
}

void
gt_vec_free(struct gt_vec* _vec)
{
    free(_vec->data);
    _vec->data     = NULL;
    _vec->count    = 0u;
    _vec->capacity = 0u;

    return;
}
