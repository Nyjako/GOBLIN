#include <assert.h>
#include <stdio.h>
#include <string.h>

#define GOBLIN_ARENA_IMPLEMENTATION
#include "../include/goblin/arena.h"

static void test_init_and_free(void)
{
    goblin_arena arena;
    goblin_arena_init(&arena, 0);
    assert(arena.first == NULL);
    assert(arena.current == NULL);
    assert(arena.block_size == GOBLIN_ARENA_DEFAULT_BLOCK_SIZE);

    goblin_arena_free(&arena);
    assert(arena.first == NULL);
    assert(arena.current == NULL);
}

static void test_alloc_returns_usable_memory(void)
{
    goblin_arena arena;
    goblin_arena_init(&arena, 64);

    int *a = (int *)goblin_arena_alloc(&arena, sizeof(int));
    assert(a != NULL);
    *a = 42;
    assert(*a == 42);

    goblin_arena_free(&arena);
}

static void test_alloc_zero_clears_memory(void)
{
    goblin_arena arena;
    goblin_arena_init(&arena, 64);

    unsigned char *buf = (unsigned char *)goblin_arena_alloc(&arena, 16);
    assert(buf != NULL);
    memset(buf, 0xAB, 16);

    unsigned char *zeroed = (unsigned char *)goblin_arena_alloc_zero(&arena, 16);
    assert(zeroed != NULL);
    for (size_t i = 0; i < 16; i++) {
        assert(zeroed[i] == 0);
    }

    goblin_arena_free(&arena);
}

static void test_alloc_across_block_boundary_keeps_old_pointers_valid(void)
{
    /* A small block_size forces the second allocation into a brand-new
     * block instead of the first one - data written into the first
     * allocation must survive that, since the arena never moves or
     * reallocs memory it has already handed out. */
    goblin_arena arena;
    goblin_arena_init(&arena, 32);

    char *first = (char *)goblin_arena_alloc(&arena, 24);
    assert(first != NULL);
    strcpy(first, "first block");

    char *second = (char *)goblin_arena_alloc(&arena, 24);
    assert(second != NULL);
    strcpy(second, "second block");

    assert(strcmp(first, "first block") == 0);
    assert(strcmp(second, "second block") == 0);
    assert(arena.first != arena.current); /* did actually grow to a 2nd block */

    goblin_arena_free(&arena);
}

static void test_alloc_larger_than_block_size(void)
{
    /* A single allocation bigger than block_size should still succeed, by
     * growing that one block to fit instead of failing or truncating. */
    goblin_arena arena;
    goblin_arena_init(&arena, 16);

    size_t big = 256;
    unsigned char *buf = (unsigned char *)goblin_arena_alloc(&arena, big);
    assert(buf != NULL);

    memset(buf, 0x7F, big);
    for (size_t i = 0; i < big; i++) {
        assert(buf[i] == 0x7F);
    }

    goblin_arena_free(&arena);
}

static void test_strdup_and_strndup(void)
{
    goblin_arena arena;
    goblin_arena_init(&arena, 64);

    char *s = goblin_arena_strdup(&arena, "hello");
    assert(s != NULL);
    assert(strcmp(s, "hello") == 0);

    char *n = goblin_arena_strndup(&arena, "hello world", 5);
    assert(n != NULL);
    assert(strcmp(n, "hello") == 0);

    goblin_arena_free(&arena);
}

static void test_free_allows_reuse(void)
{
    goblin_arena arena;
    goblin_arena_init(&arena, 64);

    assert(goblin_arena_alloc(&arena, 16) != NULL);
    goblin_arena_free(&arena);

    assert(arena.first == NULL);
    assert(arena.current == NULL);

    void *p = goblin_arena_alloc(&arena, 16);
    assert(p != NULL);

    goblin_arena_free(&arena);
}

int main(void)
{
    test_init_and_free();
    test_alloc_returns_usable_memory();
    test_alloc_zero_clears_memory();
    test_alloc_across_block_boundary_keeps_old_pointers_valid();
    test_alloc_larger_than_block_size();
    test_strdup_and_strndup();
    test_free_allows_reuse();

    puts("arena tests passed");
    return 0;
}
