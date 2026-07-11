/*
 * allocator.c - custom malloc/free on a static heap
 *
 * Uses a linked list of block headers to track allocated and free
 * regions inside a fixed-size byte array. Supports splitting,
 * coalescing, and realloc.
 */

#include "allocator.h"
#include <stdio.h>
#include <string.h>
#include <stdint.h>

#define HEAP_SIZE  4096
#define ALIGNMENT  8

/* round up to nearest multiple of ALIGNMENT */
#define ALIGN(x) (((x) + (ALIGNMENT - 1)) & ~(ALIGNMENT - 1))

/* each block (free or allocated) has one of these at the front */
typedef struct block_header {
    size_t size;                 /* usable bytes (not counting the header) */
    int    is_free;
    struct block_header *next;
} block_header_t;

#define HEADER_SIZE (ALIGN(sizeof(block_header_t)))

/* the heap itself */
static unsigned char heap[HEAP_SIZE];
static block_header_t *head = NULL;
static int heap_ready = 0;

/* basic stats tracking */
static size_t total_allocated = 0;
static size_t total_freed = 0;
static int    num_allocs = 0;
static int    num_frees = 0;

void my_init(void) {
    head = (block_header_t *)heap;
    head->size    = HEAP_SIZE - HEADER_SIZE;
    head->is_free = 1;
    head->next    = NULL;
    heap_ready = 1;

    /* reset stats */
    total_allocated = 0;
    total_freed = 0;
    num_allocs = 0;
    num_frees = 0;
}

/*
 * first-fit search. walks the list and returns the first
 * block that's free and big enough.
 */
static block_header_t *find_free_block(size_t size) {
    block_header_t *cur = head;
    while (cur) {
        if (cur->is_free && cur->size >= size)
            return cur;
        cur = cur->next;
    }
    return NULL;
}

/*
 * if a block is bigger than what we need, chop it into two.
 * only do it if the leftover is actually big enough to be useful,
 * otherwise we'd just waste space on a tiny header for nothing.
 */
static void split_block(block_header_t *blk, size_t size) {
    size_t leftover = blk->size - size;

    if (leftover > HEADER_SIZE + ALIGNMENT) {
        unsigned char *raw = (unsigned char *)blk + HEADER_SIZE + size;
        block_header_t *new_blk = (block_header_t *)raw;

        new_blk->size    = leftover - HEADER_SIZE;
        new_blk->is_free = 1;
        new_blk->next    = blk->next;

        blk->size = size;
        blk->next = new_blk;
    }
    /* else: just give the whole block, small leftover is wasted */
}

void *my_malloc(size_t size) {
    if (!heap_ready) my_init();
    if (size == 0) return NULL;

    size_t aligned = ALIGN(size);
    block_header_t *blk = find_free_block(aligned);

    if (!blk) {
        /* no space left */
        return NULL;
    }

    split_block(blk, aligned);
    blk->is_free = 0;

    total_allocated += blk->size;
    num_allocs++;

    /* return pointer past the header */
    return (void *)((unsigned char *)blk + HEADER_SIZE);
}

/*
 * merge adjacent free blocks. without this, freeing a bunch
 * of small blocks would fragment the heap badly.
 */
static void coalesce(void) {
    block_header_t *cur = head;
    while (cur && cur->next) {
        if (cur->is_free && cur->next->is_free) {
            /* absorb next block */
            cur->size += HEADER_SIZE + cur->next->size;
            cur->next  = cur->next->next;
            /* don't advance - might be 3+ free blocks in a row */
        } else {
            cur = cur->next;
        }
    }
}

void my_free(void *ptr) {
    if (!ptr) return;

    /* sanity check: make sure ptr is actually inside our heap */
    if ((unsigned char *)ptr < heap ||
        (unsigned char *)ptr >= heap + HEAP_SIZE) {
        printf("my_free: bad pointer %p (not in heap), ignoring\n", ptr);
        return;
    }

    block_header_t *blk =
        (block_header_t *)((unsigned char *)ptr - HEADER_SIZE);

    /* TODO: could add a magic number check here to catch double-frees */
    blk->is_free = 1;
    total_freed += blk->size;
    num_frees++;
    coalesce();
}

/*
 * my_realloc - resize an existing allocation.
 * tries to do it in-place if the current block is big enough,
 * otherwise allocates new space, copies data, frees old.
 */
void *my_realloc(void *ptr, size_t new_size) {
    if (!ptr) return my_malloc(new_size);
    if (new_size == 0) {
        my_free(ptr);
        return NULL;
    }

    block_header_t *blk =
        (block_header_t *)((unsigned char *)ptr - HEADER_SIZE);

    size_t aligned_new = ALIGN(new_size);

    /* if current block is already big enough, just reuse it */
    if (blk->size >= aligned_new) {
        /* could split here but keeping it simple for now */
        return ptr;
    }

    /* need to move - alloc new, copy old data, free old */
    void *new_ptr = my_malloc(new_size);
    if (!new_ptr) return NULL;

    /* copy the smaller of old size and new size */
    size_t copy_size = blk->size < new_size ? blk->size : new_size;
    memcpy(new_ptr, ptr, copy_size);
    my_free(ptr);

    return new_ptr;
}

/* print out every block in the heap - useful for debugging */
void my_heap_dump(void) {
    block_header_t *cur = head;
    int i = 0;
    printf("\nHeap blocks:\n");
    while (cur) {
        printf("  %d: [%p] %zu bytes, %s\n",
               i++, (void *)cur, cur->size,
               cur->is_free ? "free" : "used");
        cur = cur->next;
    }
    printf("\n");
}

void my_print_stats(void) {
    printf("\nStats:\n");
    printf("  %d allocs, %d frees\n", num_allocs, num_frees);
    printf("  allocated %zu bytes, freed %zu bytes\n", total_allocated, total_freed);
    if (num_allocs != num_frees)
        printf("  warning: %d blocks not freed\n", num_allocs - num_frees);
}
