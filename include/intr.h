#ifndef INTR_H
#define INTR_H
#include "types.h"

typedef void (*irq_handler_t)(uint32_t vec);

// 初始化 IDT、重映射 8259A、注册默认异常
void intr_init(void);
void register_interrupt_handler(uint32_t vec, irq_handler_t handler);
void irq_enable(void);
void irq_disable(void);
#endif
