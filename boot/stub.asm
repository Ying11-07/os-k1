; stub.asm - 32-bit relocation stub (loaded at physical 0x10000, image sector 1)
;
; The boot sector reads sector 1 (this stub) and the kernel image that
; follows into 0x10000. The kernel is linked for 0x100000, so copy it from
; KERNEL_TEMP (0x10200, right after this 512-byte sector) to KERNEL_VMA and
; jump to its entry symbol _start.

BITS 32
ORG 0x10000

KERNEL_TEMP  equ 0x10200
KERNEL_VMA   equ 0x100000
LOAD_SECTORS equ 128
COPY_BYTES   equ (LOAD_SECTORS - 1) * 512   ; sectors after the stub

section .text
start:
    cld
    mov esi, KERNEL_TEMP
    mov edi, KERNEL_VMA
    mov ecx, COPY_BYTES / 4
.copy:
    lodsd
    stosd
    dec ecx
    jnz .copy

    jmp KERNEL_VMA
