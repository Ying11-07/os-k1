#ifndef CONSOLE_H
#define CONSOLE_H
#include "types.h"

void console_init(void);
void putchar(char c);
void puts(const char *s);
int  printf(const char *fmt, ...);
void clear_screen(void);

// B 在 D5 提供实现；C 的 shell 只调用此接口，禁止直接读端口 0x60
int kbd_getchar(void);

// 可选：底层键盘环形缓冲（中断写入 / 主循环读取）
void console_push_key(char c);
int  console_get_key(void);
#endif
