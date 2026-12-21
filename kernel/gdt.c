#include "gdt.h"
#include "types.h"

typedef struct {
    uint16_t limit_low;
    uint16_t base_low;
    uint8_t  base_mid;
    uint8_t  access;
    uint8_t  gran;
    uint8_t  base_high;
} __attribute__((packed)) gdt_entry_t;

typedef struct {
    uint16_t limit;
    uint32_t base;
} __attribute__((packed)) gdt_ptr_t;

typedef struct {
    uint32_t prev_tss;
    uint32_t esp0;
    uint32_t ss0;
    uint32_t esp1, ss1;
    uint32_t esp2, ss2;
    uint32_t cr3, eip, eflags;
    uint32_t eax, ecx, edx, ebx, esp, ebp, esi, edi;
    uint32_t es, cs, ss, ds, fs, gs;
    uint32_t ldt;
    uint16_t trap;
    uint16_t iomap_base;
} __attribute__((packed)) tss_t;

static gdt_entry_t gdt[6];
static gdt_ptr_t   gdt_ptr;
static tss_t       tss;

static void set_gdt(int idx, uint32_t base, uint32_t limit,
                    uint8_t access, uint8_t gran)
{
    gdt[idx].limit_low = limit & 0xFFFF;
    gdt[idx].base_low  = base & 0xFFFF;
    gdt[idx].base_mid  = (base >> 16) & 0xFF;
    gdt[idx].access    = access;
    gdt[idx].gran      = ((limit >> 16) & 0x0F) | (gran & 0xF0);
    gdt[idx].base_high = (base >> 24) & 0xFF;
}

void gdt_init(void)
{
    uint32_t tss_base = (uint32_t)&tss;
    uint32_t tss_limit = sizeof(tss) - 1;

    /* 0: null */
    set_gdt(0, 0, 0, 0, 0);
    /* 1: kernel code 0x08 */
    set_gdt(1, 0, 0xFFFFF, 0x9A, 0xCF);
    /* 2: kernel data 0x10 */
    set_gdt(2, 0, 0xFFFFF, 0x92, 0xCF);
    /* 3: user code 0x18 -> selector 0x1B */
    set_gdt(3, 0, 0xFFFFF, 0xFA, 0xCF);
    /* 4: user data 0x20 -> selector 0x23 */
    set_gdt(4, 0, 0xFFFFF, 0xF2, 0xCF);
    /* 5: TSS 0x28 */
    set_gdt(5, tss_base, tss_limit, 0x89, 0x00);

    tss.ss0 = SEL_KDATA;
    tss.esp0 = KSTACK_TOP;
    tss.iomap_base = sizeof(tss);

    gdt_ptr.limit = sizeof(gdt) - 1;
    gdt_ptr.base  = (uint32_t)&gdt;

    asm volatile("lgdt %0" : : "m"(gdt_ptr));
    asm volatile("mov %0, %%ax; mov %%ax, %%ds; mov %%ax, %%es; mov %%ax, %%fs; mov %%ax, %%gs"
                 : : "i"(SEL_KDATA));

    asm volatile("ltr %0" : : "r"((uint16_t)SEL_TSS));

    uint16_t tr;
    asm volatile("str %0" : "=r"(tr));
    /* 打印验收：tr 应为 0x28 */
    extern int console_printf(const char *fmt, ...);
    console_printf("gdt: tr=0x%x\n", (uint32_t)tr);
}

void tss_set_esp0(uint32_t esp0)
{
    tss.esp0 = esp0;
}
