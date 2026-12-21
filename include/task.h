#ifndef TASK_H
#define TASK_H

#include "types.h"

#define TASK_MAX      8
#define TASK_NAME_LEN 16

typedef struct task {
    uint32_t pid;
    uint32_t esp;          /* 内核栈当前/初始栈顶 */
    uint32_t cr3;          /* 页目录物理地址 */
    uint32_t kstack_top;   /* 内核栈顶（TSS.esp0 用） */
    uint32_t state;        /* 0=ready/running, 1=exited 等 */
    char     name[TASK_NAME_LEN];
} task_t;

extern task_t tasks[TASK_MAX];
extern task_t *current_task;

void task_init(void);
int  task_create_user(uint32_t entry_eip, uint32_t user_esp);
void task_enter_user(void);

#endif
