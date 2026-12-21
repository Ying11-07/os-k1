/* e820.c - read the memory map collected by the boot sector via BIOS int 15h. */

#include "e820.h"

struct e820_entry *e820_map = (struct e820_entry *)E820_BASE;
uint32_t e820_entries = 0;

#define E820_MAX_ENTRIES 64

void e820_init(void)
{
    uint32_t n = *(volatile uint32_t *)E820_COUNT;
    if (n > E820_MAX_ENTRIES) {
        n = E820_MAX_ENTRIES;
    }
    e820_entries = n;
}

uint32_t e820_usable_bytes(void)
{
    uint32_t total = 0;
    uint32_t i;
    for (i = 0; i < e820_entries; i++) {
        if (e820_map[i].type == E820_TYPE_USABLE) {
            uint64_t len = e820_map[i].length;
            if (len > 0xFFFFFFFFULL) {
                len = 0xFFFFFFFFULL;
            }
            total += (uint32_t)len;
        }
    }
    return total;
}

uint32_t e820_top_usable(void)
{
    uint32_t top = 0;
    uint32_t i;
    for (i = 0; i < e820_entries; i++) {
        if (e820_map[i].type == E820_TYPE_USABLE) {
            uint64_t end = e820_map[i].base + e820_map[i].length;
            if (end > (uint64_t)top) {
                top = (uint32_t)end;
            }
        }
    }
    if (top == 0) {
        top = 16 * 1024 * 1024;      /* fallback: 16 MB */
    }
    if (top > 512u * 1024 * 1024) {
        top = 512u * 1024 * 1024;
    }
    return top;
}
