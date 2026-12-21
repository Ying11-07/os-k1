/* pmm.c - physical page frame allocator (bitmap based).
 *
 * The bitmap only covers the first PMM_LIMIT bytes, which is exactly the
 * range identity-mapped by paging_init(). E820 usable ranges are marked
 * free first; fixed kernel regions are then reserved on top.
 */

#include "pmm.h"
#include "e820.h"

#define PMM_PAGES   (PMM_LIMIT / PAGE_SIZE)
#define BITMAP_WORDS ((PMM_PAGES + 31u) / 32u)

static uint32_t bitmap[BITMAP_WORDS];

/* Exported for debugging / upper layers: 1 bit per physical page,
 * 1 = used/reserved, 0 = free. */
uint32_t *mem_map = bitmap;

static uint32_t total_pages;
static uint32_t free_pages;

static inline void bitmap_set(uint32_t pfn)
{
    bitmap[pfn / 32u] |= (1u << (pfn % 32u));
}

static inline void bitmap_clear(uint32_t pfn)
{
    bitmap[pfn / 32u] &= ~(1u << (pfn % 32u));
}

/* Mark every 4K page intersecting [start, end) as used. */
static void reserve_range(uint32_t start, uint32_t end)
{
    uint32_t first, last, pfn;

    if (end <= start) {
        return;
    }
    if (start >= PMM_LIMIT) {
        return;
    }
    if (end > PMM_LIMIT) {
        end = PMM_LIMIT;
    }

    first = start / PAGE_SIZE;
    last = (end + PAGE_SIZE - 1u) / PAGE_SIZE;   /* exclusive */
    if (last > total_pages) {
        last = total_pages;
    }

    for (pfn = first; pfn < last; pfn++) {
        bitmap_set(pfn);
    }
}

/* Mark every page fully/partially covered by [start, end) as free. */
static void free_range(uint64_t start64, uint64_t end64)
{
    uint32_t start, end, first, last, pfn;

    if (end64 <= start64 || start64 >= PMM_LIMIT) {
        return;
    }
    if (end64 > PMM_LIMIT) {
        end64 = PMM_LIMIT;
    }

    start = (uint32_t)start64;
    end = (uint32_t)end64;

    first = start / PAGE_SIZE;
    last = end / PAGE_SIZE;                    /* only full pages */
    if (last > total_pages) {
        last = total_pages;
    }

    for (pfn = first; pfn < last; pfn++) {
        bitmap_clear(pfn);
    }
}

void pmm_init(void)
{
    uint32_t top = e820_top_usable();
    uint32_t i;

    if (top > PMM_LIMIT) {
        top = PMM_LIMIT;
    }
    total_pages = top / PAGE_SIZE;

    /* Start with every page marked used. */
    for (i = 0; i < BITMAP_WORDS; i++) {
        bitmap[i] = 0xFFFFFFFFu;
    }

    /* Turn E820 usable regions into free pages. */
    for (i = 0; i < e820_entries; i++) {
        if (e820_map[i].type == E820_TYPE_USABLE) {
            uint64_t base = e820_map[i].base;
            uint64_t end = base + e820_map[i].length;
            free_range(base, end);
        }
    }

    /* Fixed reservations (see docs/iface.md). Order matters: these win
     * over the E820 "usable" bit. */
    reserve_range(0x00000000u, 0x00100000u);                 /* low 1 MB */
    reserve_range(KERNEL_VMA, KERNEL_VMA + KERNEL_RESERVE);  /* image+bss */
    reserve_range(PDE_BASE, PDE_BASE + PDE_RESERVE);          /* paging */
    reserve_range(KSTACK_TOP - KSTACK_SIZE, KSTACK_TOP);      /* stack */
    reserve_range(HEAP_BASE, HEAP_BASE + HEAP_SIZE);         /* heap */

    free_pages = 0;
    for (i = 0; i < total_pages; i++) {
        if ((bitmap[i / 32u] & (1u << (i % 32u))) == 0) {
            free_pages++;
        }
    }
}

uint32_t pmm_alloc(void)
{
    uint32_t words = (total_pages + 31u) / 32u;
    uint32_t w;

    for (w = 0; w < words; w++) {
        if (bitmap[w] != 0xFFFFFFFFu) {
            uint32_t free_bits = ~bitmap[w];
            int bit = __builtin_ctz(free_bits);
            uint32_t pfn = w * 32u + (uint32_t)bit;

            if (pfn >= total_pages) {
                continue;
            }
            bitmap_set(pfn);
            free_pages--;
            return pfn * PAGE_SIZE;
        }
    }
    return 0;
}

void pmm_free(uint32_t addr)
{
    uint32_t pfn = addr / PAGE_SIZE;

    if (pfn >= total_pages) {
        return;
    }
    if ((bitmap[pfn / 32u] & (1u << (pfn % 32u))) == 0) {
        return; /* double free or already free: ignore */
    }

    bitmap_clear(pfn);
    free_pages++;
}

uint32_t pmm_free_pages(void)  { return free_pages; }
uint32_t pmm_total_pages(void) { return total_pages; }
