#ifndef TYPES_H
#define TYPES_H

typedef unsigned char       uint8_t;
typedef unsigned short      uint16_t;
typedef unsigned int        uint32_t;
typedef unsigned long long  uint64_t;

typedef signed char         int8_t;
typedef short               int16_t;
typedef int                 int32_t;
typedef long long           int64_t;

typedef uint32_t            size_t;
typedef uint32_t            bool_t;

#define TRUE  1
#define FALSE 0
#define NULL  ((void *)0)

/*
 * 物理地址布局（与 docs/iface.md、C 角色约定保持一致）
 *
 *   0x00007C00  boot 引导扇区
 *   0x00008000  E820 结果：前 4 字节为条目数，其后为 e820_entry[]
 *   0x00010000  实模式读盘临时区：stub 在 0x10000（镜像扇区 1），
 *               内核映像从 0x10200（镜像扇区 2）开始
 *   0x00100000  内核最终链接 / 运行地址（VMA）
 *   0x00200000  页目录 PDE，其后紧跟页表
 *   0x00300000  内核栈顶（向下增长）
 *   0x00400000  内核堆起始，预留 16 MB
 *   0x000B8000  VGA 文本缓冲
 */
#define BOOT_BASE       0x7C00

#define E820_COUNT      0x8000
#define E820_BASE       0x8004
#define E820_MAX        64

#define TEMP_BASE       0x10000
#define STUB_BASE       0x10000
#define KERNEL_TEMP     0x10200

#define KERNEL_VMA      0x100000
#define KERNEL_RESERVE  0x100000   /* 内核映像 + bss + 位图预留 1 MB */

#define PDE_BASE        0x200000
#define PDE_RESERVE     0x10000    /* 页目录 + 6 个页表预留 64 KB */

#define KSTACK_TOP      0x300000
#define KSTACK_SIZE     0x10000    /* 64 KB */

#define HEAP_BASE       0x400000
#define HEAP_SIZE       (16u * 1024u * 1024u)

#define VGA_BASE        0xB8000

#define PAGE_SIZE       4096

/* 分页当前只恒等映射前 24 MB（6 个页表），PMM 也只管理该范围，
 * 保证 pmm_alloc 返回的页在开启分页后可直接访问。 */
#define PMM_LIMIT       (24u * 1024u * 1024u)

#endif /* TYPES_H */
