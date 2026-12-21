/* console.c - VGA text mode (0xB8000) output, minimal printf. */

#include "console.h"

typedef __builtin_va_list va_list;
#define va_start(ap, last) __builtin_va_start(ap, last)
#define va_arg(ap, t)      __builtin_va_arg(ap, t)
#define va_end(ap)         __builtin_va_end(ap)

#define VGA_WIDTH  80
#define VGA_HEIGHT 25
#define VGA_ATTR   0x07                  /* light grey on black */

#define COM1       0x3F8

static inline uint8_t inb(uint16_t port)
{
    uint8_t v;
    asm volatile("inb %1, %0" : "=a"(v) : "d"(port));
    return v;
}
static inline void outb(uint16_t port, uint8_t v)
{
    asm volatile("outb %0, %1" : : "a"(v), "d"(port));
}

static void serial_init(void)
{
    outb(COM1 + 1, 0x00);
    outb(COM1 + 3, 0x80);                 /* DLAB */
    outb(COM1 + 0, 0x01);                 /* divisor 1 -> 115200 */
    outb(COM1 + 1, 0x00);
    outb(COM1 + 3, 0x03);
    outb(COM1 + 2, 0xC7);                 /* FIFO enable */
    outb(COM1 + 1, 0x01);
}

static void serial_putc(char c)
{
    while (!(inb(COM1 + 5) & 0x20)) { }
    outb(COM1, (uint8_t)c);
}

static volatile uint16_t *vga = (volatile uint16_t *)VGA_BASE;
static uint8_t cur_row = 0;
static uint8_t cur_col = 0;

static void scroll_up(void)
{
    uint8_t r, c;
    for (r = 1; r < VGA_HEIGHT; r++) {
        for (c = 0; c < VGA_WIDTH; c++) {
            vga[(r - 1) * VGA_WIDTH + c] = vga[r * VGA_WIDTH + c];
        }
    }
    for (c = 0; c < VGA_WIDTH; c++) {
        vga[(VGA_HEIGHT - 1) * VGA_WIDTH + c] = (uint16_t)(VGA_ATTR << 8);
    }
    cur_row = VGA_HEIGHT - 1;
}

void console_init(void)
{
    serial_init();
    uint16_t i;
    cur_row = 0;
    cur_col = 0;
    for (i = 0; i < VGA_WIDTH * VGA_HEIGHT; i++) {
        vga[i] = (uint16_t)(VGA_ATTR << 8);
    }
}

void console_putc(char c)
{
    serial_putc(c);
    if (c == '\n') {
        cur_col = 0;
        cur_row++;
    } else if (c == '\r') {
        cur_col = 0;
    } else if (c == '\t') {
        cur_col = (uint8_t)((cur_col + 8) & ~7);
        if (cur_col >= VGA_WIDTH) { cur_col = 0; cur_row++; }
    } else {
        vga[cur_row * VGA_WIDTH + cur_col] =
            (uint16_t)((VGA_ATTR << 8) | (uint8_t)c);
        cur_col++;
        if (cur_col >= VGA_WIDTH) {
            cur_col = 0;
            cur_row++;
        }
    }
    if (cur_row >= VGA_HEIGHT) {
        scroll_up();
    }
}

void console_puts(const char *s)
{
    while (*s) {
        console_putc(*s++);
    }
}

static void print_uint(uint32_t n, uint32_t base, int uppercase)
{
    char buf[32];
    int i = 0;
    const char *digits = uppercase ? "0123456789ABCDEF" : "0123456789abcdef";

    if (n == 0) {
        console_putc('0');
        return;
    }
    while (n > 0) {
        buf[i++] = digits[n % base];
        n /= base;
    }
    while (i > 0) {
        console_putc(buf[--i]);
    }
}

static void print_int(int32_t n)
{
    if (n < 0) {
        console_putc('-');
        print_uint((uint32_t)(-(int64_t)n), 10, 0);
    } else {
        print_uint((uint32_t)n, 10, 0);
    }
}

void console_printf(const char *fmt, ...)
{
    va_list ap;
    va_start(ap, fmt);

    while (*fmt) {
        if (*fmt != '%') {
            console_putc(*fmt++);
            continue;
        }
        fmt++;
        switch (*fmt) {
        case 'd':
            print_int(va_arg(ap, int32_t));
            break;
        case 'u':
            print_uint(va_arg(ap, uint32_t), 10, 0);
            break;
        case 'x':
            print_uint(va_arg(ap, uint32_t), 16, 0);
            break;
        case 'X':
            print_uint(va_arg(ap, uint32_t), 16, 1);
            break;
        case 's':
            console_puts(va_arg(ap, const char *));
            break;
        case 'c':
            console_putc((char)va_arg(ap, int32_t));
            break;
        case '%':
            console_putc('%');
            break;
        default:
            console_putc(*fmt);
            break;
        }
        fmt++;
    }
    va_end(ap);
}
