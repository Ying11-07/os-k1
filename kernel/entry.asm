; entry.asm - 32-bit kernel entry (linked at 0x100000)
; Sets up the stack, clears .bss, then calls kmain().

BITS 32

EXTERN kmain
EXTERN __bss_start
EXTERN __bss_end

GLOBAL _start

KSTACK_TOP equ 0x300000

section .text
_start:
    mov esp, KSTACK_TOP
    mov ebp, esp

    ; clear .bss
    mov edi, __bss_start
    mov ecx, __bss_end
    sub ecx, edi
    xor al, al
    cld
    rep stosb

    call kmain

.hang:
    cli
    hlt
    jmp .hang
