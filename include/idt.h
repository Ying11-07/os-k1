#ifndef IDT_H
#define IDT_H
#include "types.h"

typedef void (*irq_handler_t)(uint32_t vec);

void idt_init(void);
void register_interrupt_handler(uint32_t vec, irq_handler_t handler);
void irq_enable(void);
void irq_disable(void);
#endif
