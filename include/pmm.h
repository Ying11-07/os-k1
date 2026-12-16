#ifndef PMM_H
#define PMM_H
#include "types.h"

#define PAGE_SIZE 4096u

void pmm_init(void);
uint32_t pmm_alloc_frame(void);
void pmm_free_frame(uint32_t phys_addr);
uint32_t pmm_free_count(void);
uint32_t pmm_total_count(void);
#endif
