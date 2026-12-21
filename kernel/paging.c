/* paging.c - 2-level page tables, identity map the first 24 MB, enable CR0.PG.
 *
 * PDE at PDE_BASE; the six page tables live at PDE_BASE+0x1000 ... and map
 * 6 * 4 MB = 24 MB, covering the kernel, stack, heap and PMM-managed range.
 */

#include "paging.h"

#define PT_COUNT   6                          /* 6 PTs * 4 MB = 24 MB, covers kernel + heap */
#define PT_ADDR(n) (PDE_BASE + 0x1000u + (uint32_t)(n) * 0x1000u)

#define PTE_PRESENT 0x1u
#define PTE_RW      0x2u
#define PTE_FLAGS   (PTE_PRESENT | PTE_RW)

void paging_init(void)
{
    uint32_t *pde = (uint32_t *)PDE_BASE;
    int n, j;

    for (n = 0; n < 1024; n++) {
        pde[n] = 0;
    }

    for (n = 0; n < PT_COUNT; n++) {
        uint32_t pt_addr = PT_ADDR(n);
        uint32_t *ptab = (uint32_t *)pt_addr;
        pde[n] = pt_addr | PTE_FLAGS;
        for (j = 0; j < 1024; j++) {
            uint32_t vaddr = (uint32_t)n * 0x400000u + (uint32_t)j * PAGE_SIZE;
            ptab[j] = vaddr | PTE_FLAGS;
        }
    }

    asm volatile("mov %0, %%cr3" : : "r"(PDE_BASE));

    uint32_t cr0;
    asm volatile("mov %%cr0, %0" : "=r"(cr0));
    cr0 |= 0x80000000u;                        /* PG bit */
    asm volatile("mov %0, %%cr0" : : "r"(cr0));
}
