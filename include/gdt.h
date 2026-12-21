#ifndef GDT_H
#define GDT_H

#include "types.h"

#define SEL_KCODE 0x08u
#define SEL_KDATA 0x10u
#define SEL_UCODE 0x1Bu
#define SEL_UDATA 0x23u
#define SEL_TSS   0x28u

void gdt_init(void);
void tss_set_esp0(uint32_t esp0);

#endif
