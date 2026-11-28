/*
    GOBLIN by Kacper Tucholski
    https://github.com/Nyjako/GOBLIN

    arena.h — simple bump/arena allocator: hand out pieces of growable
    blocks and free all of them at once, instead of tracking and freeing
    each allocation individually.
*/

#ifndef GOBLIN_ARENA_H
#define GOBLIN_ARENA_H

#include <stddef.h>
#include <stdlib.h>
#include <string.h>

#define GOBLIN_ARENA_DEFAULT_BLOCK_SIZE (64 * 1024)

#ifdef __cplusplus
extern "C" {
#endif

typedef struct goblin_arena_block goblin_arena_block;

typedef struct {
    goblin_arena_block *first;
    goblin_arena_block *current;
    size_t block_size;
} goblin_arena;

/* block_size is the size of each growth block; pass 0 for GOBLIN_ARENA_DEFAULT_BLOCK_SIZE. */
void goblin_arena_init(goblin_arena *arena, size_t block_size);

/* Frees every block. The arena can be reused after this (as if just init'd). */
void goblin_arena_free(goblin_arena *arena);

void *goblin_arena_alloc(goblin_arena *arena, size_t size);
void *goblin_arena_alloc_zero(goblin_arena *arena, size_t size);

char *goblin_arena_strdup(goblin_arena *arena, const char *s);
char *goblin_arena_strndup(goblin_arena *arena, const char *s, size_t n);

#ifdef __cplusplus
}
namespace goblin {
    static inline void arena_init(goblin_arena *arena, size_t block_size) { goblin_arena_init(arena, block_size); }
    static inline void arena_free(goblin_arena *arena) { goblin_arena_free(arena); }
    static inline void *arena_alloc(goblin_arena *arena, size_t size) { return goblin_arena_alloc(arena, size); }
    static inline void *arena_alloc_zero(goblin_arena *arena, size_t size) { return goblin_arena_alloc_zero(arena, size); }
    static inline char *arena_strdup(goblin_arena *arena, const char *s) { return goblin_arena_strdup(arena, s); }
    static inline char *arena_strndup(goblin_arena *arena, const char *s, size_t n) { return goblin_arena_strndup(arena, s, n); }
}
#endif

#ifdef GOBLIN_ARENA_IMPLEMENTATION

struct goblin_arena_block {
    goblin_arena_block *next;
    size_t size;
    size_t used;
    unsigned char *data;
};

static size_t goblin_arena_align_up(size_t n, size_t align)
{
    return (n + (align - 1)) & ~(align - 1);
}

static goblin_arena_block *goblin_arena_block_create(size_t size)
{
    goblin_arena_block *block = (goblin_arena_block *)malloc(sizeof(goblin_arena_block));
    if (!block) return NULL;

    block->data = (unsigned char *)malloc(size);
    if (!block->data) {
        free(block);
        return NULL;
    }

    block->next = NULL;
    block->size = size;
    block->used = 0;
    return block;
}

void goblin_arena_init(goblin_arena *arena, size_t block_size)
{
    arena->first = NULL;
    arena->current = NULL;
    arena->block_size = block_size ? block_size : GOBLIN_ARENA_DEFAULT_BLOCK_SIZE;
}

void goblin_arena_free(goblin_arena *arena)
{
    goblin_arena_block *block = arena->first;
    while (block) {
        goblin_arena_block *next = block->next;
        free(block->data);
        free(block);
        block = next;
    }
    arena->first = NULL;
    arena->current = NULL;
}

void *goblin_arena_alloc(goblin_arena *arena, size_t size)
{
    size_t aligned = goblin_arena_align_up(size, sizeof(void *));

    if (arena->current && arena->current->used + aligned <= arena->current->size) {
        void *ptr = arena->current->data + arena->current->used;
        arena->current->used += aligned;
        return ptr;
    }

    size_t block_size = aligned > arena->block_size ? aligned : arena->block_size;
    goblin_arena_block *block = goblin_arena_block_create(block_size);
    if (!block) return NULL;

    if (arena->current) arena->current->next = block;
    else arena->first = block;
    arena->current = block;

    block->used = aligned;
    return block->data;
}

void *goblin_arena_alloc_zero(goblin_arena *arena, size_t size)
{
    void *ptr = goblin_arena_alloc(arena, size);
    if (ptr) memset(ptr, 0, size);
    return ptr;
}

char *goblin_arena_strndup(goblin_arena *arena, const char *s, size_t n)
{
    char *copy = (char *)goblin_arena_alloc(arena, n + 1);
    if (!copy) return NULL;
    memcpy(copy, s, n);
    copy[n] = '\0';
    return copy;
}

char *goblin_arena_strdup(goblin_arena *arena, const char *s)
{
    return goblin_arena_strndup(arena, s, strlen(s));
}

#endif // GOBLIN_ARENA_IMPLEMENTATION
#endif // GOBLIN_ARENA_H
