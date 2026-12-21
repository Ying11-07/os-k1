#include "types.h"
#include "console.h"
#include "task.h"

#define SYS_write  1
#define SYS_exit   2
#define SYS_getpid 3

int sys_write(int fd, const char *buf, uint32_t len)
{
    uint32_t i;
    (void)fd;
    if (!buf) return -1;
    for (i = 0; i < len && buf[i]; i++) {
        console_putc(buf[i]);
    }
    return (int)i;
}

void sys_exit(int code)
{
    if (current_task) current_task->state = 1;
    /* 标记退出，后续 task_enter_user 返回内核 */
}

int sys_getpid(void)
{
    return current_task ? (int)current_task->pid : -1;
}

/* 内核态直调入口（D4-1 验收用） */
int syscall_dispatch(uint32_t no, uint32_t a1, uint32_t a2, uint32_t a3)
{
    (void)a3;
    switch (no) {
    case SYS_write:   return sys_write((int)a1, (const char *)a2, (uint32_t)a2 /* 调整按约定 */);
    case SYS_exit:    sys_exit((int)a1); return 0;
    case SYS_getpid:  return sys_getpid();
    default:          return -1;
    }
}
