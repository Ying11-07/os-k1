/* heap.c - kernel heap, first-fit allocation with block splitting/coalescing. */

#include "heap.h"

#define HEAP_MAGIC 0x1A2B3C4Du

typedef struct block {
    uint32_t magic;
    uint32_t size;          /* payload bytes, 4-byte aligned */
    uint32_t free;
    struct block *next;
} block_t;

static block_t *heap_head;

static uint32_t align4(uint32_t s)
{
    return (s + 3u) & ~3u;
}

void heap_init(void)
{
    block_t *b = (block_t *)HEAP_BASE;
    b->magic = HEAP_MAGIC;
    b->size = HEAP_SIZE - sizeof(block_t);
    b->free = 1;
    b->next = 0;
    heap_head = b;
}

void *kmalloc(uint32_t size)
{
    uint32_t need = align4(size);
    block_t *b = heap_head;

    while (b) {
        if (b->free && b->size >= need) {
            /* split the block if there is room for a smaller leftover block */
            if (b->size >= need + sizeof(block_t) + 16u) {
                block_t *nb = (block_t *)((char *)b + sizeof(block_t) + need);
                nb->magic = HEAP_MAGIC;
                nb->size = b->size - need - sizeof(block_t);
                nb->free = 1;
                nb->next = b->next;
                b->size = need;
                b->next = nb;
            }
            b->free = 0;
            return (char *)b + sizeof(block_t);
        }
        b = b->next;
    }
    return 0;
}

void kfree(void *ptr)
{
    block_t *b;
    if (!ptr) return;
    b = (block_t *)((char *)ptr - sizeof(block_t));
    if (b->magic != HEAP_MAGIC) return;

    b->free = 1;

    /* coalesce with the following free block */
    if (b->next && b->next->free) {
        b->size += sizeof(block_t) + b->next->size;
        b->next = b->next->next;
    }
}
