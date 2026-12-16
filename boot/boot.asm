BITS 16
ORG 0x7C00
start:
    mov si, msg
.loop:
    lodsb
    or al, al
    jz $
    mov ah, 0x0E
    int 0x10
    jmp .loop
msg db 'K1 boot placeholder', 0
times 510-($-$$) db 0
dw 0xAA55
