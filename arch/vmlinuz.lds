/* vmlinuz.lds - kernel link script, fixed load address 0x100000 */
ENTRY(_start)

SECTIONS
{
    . = 0x100000;

    .text ALIGN(4) : {
        *(.text)
    }

    .rodata ALIGN(4) : {
        *(.rodata)
    }

    .data ALIGN(4) : {
        *(.data)
    }

    .bss ALIGN(4) : {
        __bss_start = .;
        *(.bss)
        *(COMMON)
        __bss_end = .;
    }
}
