#ifndef PAGING_H
#define PAGING_H
#include "types.h"

#define PAGE_DIR_PHYS 0x200000u

#define PTE_P   0x001u
#define PTE_RW  0x002u
#define PTE_US  0x004u
#define PG_USER 0x004u

// A 确认最终签名；当前占位
int paging_map(uint32_t virt, uint32_t phys, uint32_t flags);
int map_page(uint32_t virt, uint32_t phys, uint32_t flags);
int unmap_page(uint32_t virt);
uint32_t virt_to_phys(uint32_t virt);
void paging_init(void);
#endif
