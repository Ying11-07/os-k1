#ifndef CONSOLE_H
#define CONSOLE_H
#include "types.h"

void console_init(void);
void putchar(char c);
void puts(const char *s);
int  printf(const char *fmt, ...);
void clear_screen(void);
void console_push_key(char c);
int  console_get_key(void);
#endif
