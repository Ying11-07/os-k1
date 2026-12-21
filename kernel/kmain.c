/* kmain.c - kernel main entry (A part: boot chain + memory management). */

#include "types.h"
#include "console.h"
#include "e820.h"
#include "pmm.h"
#include "paging.h"
#include "heap.h"

void kmain(void)
{
    console_init();
    console_printf("=== A part: boot + memory ===\n");

    e820_init();
    console_printf("E820 entries: %d, usable memory: %u KB\n",
                   e820_entries, e820_usable_bytes() / 1024u);

    pmm_init();
    console_printf("PMM: %u total pages, %u free pages (%u KB)\n",
                   pmm_total_pages(), pmm_free_pages(),
                   pmm_free_pages() * (PAGE_SIZE / 1024u));

    paging_init();
    console_printf("Paging enabled: identity map 24 MB.\n");

    heap_init();
    void *p = kmalloc(128);
    if (p) {
        console_printf("kmalloc(128) OK at 0x%x\n", (uint32_t)p);
        kfree(p);
    } else {
        console_printf("kmalloc(128) FAILED\n");
    }

    uint32_t pg = pmm_alloc();
    console_printf("pmm_alloc -> 0x%x\n", pg);
    pmm_free(pg);
    console_printf("PMM free pages after round-trip: %u\n", pmm_free_pages());

    console_printf("=== A part OK, halting ===\n");

    for (;;) {
        asm volatile("hlt");
    }
}
