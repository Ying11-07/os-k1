#ifndef E820_H
#define E820_H

#include "types.h"

#define E820_TYPE_USABLE 1

struct e820_entry {
    uint64_t base;
    uint64_t length;
    uint32_t type;
} __attribute__((packed));

extern struct e820_entry *e820_map;
extern uint32_t e820_entries;

void     e820_init(void);
uint32_t e820_usable_bytes(void);
uint32_t e820_top_usable(void);

#endif /* E820_H */
