#include "task.h"
#include "console.h"
#include "types.h"

task_t tasks[TASK_MAX];
task_t *current_task = 0;

void task_init(void)
{
    uint32_t i;

    for (i = 0; i < TASK_MAX; i++) {
        tasks[i].pid = i;
        tasks[i].esp = 0;
        tasks[i].cr3 = PDE_BASE;
        tasks[i].kstack_top = KSTACK_TOP;
        tasks[i].state = 0;
        tasks[i].name[0] = '\0';
    }

    /* idle task: pid 0 */
    tasks[0].pid = 0;
    tasks[0].esp = KSTACK_TOP;
    tasks[0].cr3 = PDE_BASE;
    tasks[0].kstack_top = KSTACK_TOP;
    tasks[0].state = 0;

    tasks[0].name[0] = 'i';
    tasks[0].name[1] = 'd';
    tasks[0].name[2] = 'l';
    tasks[0].name[3] = 'e';
    tasks[0].name[4] = '\0';

    current_task = &tasks[0];

    console_printf("task0: esp=0x%x cr3=0x%x\n",
                   tasks[0].esp, tasks[0].cr3);
}

/* ---------- D4-3 / D4-4 占位（等 A/B 接口） ---------- */

int task_create_user(uint32_t entry_eip, uint32_t user_esp)
{
    (void)entry_eip;
    (void)user_esp;
    console_printf("[TODO] task_create_user: 等 A 的 PG_USER/paging_alloc_user_page\n");
    return -1;
}

void task_enter_user(void)
{
    console_printf("[TODO] task_enter_user: 等 D4-3 iret 帧 + B 的 isr128/syscall_entry\n");
}
