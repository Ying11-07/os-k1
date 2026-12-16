.section .text
.global _start
_start:
    mov $0x300000, %esp
    call kmain
1:  hlt
    jmp 1b
