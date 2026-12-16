#ifndef TASK_H
#define TASK_H
#include "types.h"

#define TASK_NAME_MAX 32

typedef struct task {
    uint32_t pid;
    uint32_t esp;
    uint32_t cr3;
    uint32_t state;
    char name[TASK_NAME_MAX];
} task_t;

void task_init(void);
void schedule(void);
int sys_write(int fd, const char *buf, size_t len);
void sys_exit(int code);
int sys_getpid(void);
#endif
