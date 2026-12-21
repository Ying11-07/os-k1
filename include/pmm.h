#ifndef PMM_H
#define PMM_H

#include "types.h"

void     pmm_init(void);
uint32_t pmm_alloc(void);          /* returns physical address, 0 on OOM */
void     pmm_free(uint32_t addr);
uint32_t pmm_free_pages(void);
uint32_t pmm_total_pages(void);

extern uint32_t *mem_map;

#endif /* PMM_H */
