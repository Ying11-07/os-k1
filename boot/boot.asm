; boot.asm - Boot sector (loaded at 0x7C00 by BIOS)
;
; A part boot chain:
;   16-bit real mode -> print banner -> collect E820 memory map
;   -> int13h LBA extended read of stub+kernel to 0x10000
;   -> enable A20 -> load GDT -> set CR0.PE -> far jump to 32-bit stub.
;
; Image layout (see Makefile):
;   sector 0 (LBA 0) : this boot sector
;   sector 1 (LBA 1) : stub.bin
;   sector 2..       : kernel.bin

BITS 16
ORG 0x7C00

; ---- constants (must match include/types.h) ----
E820_COUNT      equ 0x8000
E820_BASE       equ 0x8004
E820_MAX        equ 64

STUB_BASE       equ 0x10000
LOAD_SEG        equ 0x1000      ; physical 0x10000
LOAD_OFFSET     equ 0x0000
LOAD_LBA        equ 1           ; start at sector 1 (stub), not the boot sector
LOAD_SECTORS    equ 128         ; 64 KB: 1 stub sector + kernel image
KERNEL_SECTORS equ 127

start:
    cli
    xor ax, ax
    mov ds, ax
    mov es, ax
    mov ss, ax
    mov sp, 0x7C00

    mov [boot_drive], dl        ; BIOS boot drive (0x80 for HDD image)

    mov si, msg_boot
    call print_string

    call e820_collect

    ; int 13h AH=42h: extended (LBA) read via Disk Address Packet
    mov si, dap
    mov ah, 0x42
    mov dl, [boot_drive]
    int 0x13
    jc  disk_error

    mov si, msg_ok
    call print_string
    jmp enter_protected

disk_error:
    mov si, msg_err
    call print_string
.hang:
    hlt
    jmp .hang

; ----------------------------------------------------------------------
; print_string: DS:SI -> NUL-terminated string, BIOS teletype int10h AH=0Eh
; ----------------------------------------------------------------------
print_string:
    mov ah, 0x0E
.next:
    lodsb
    test al, al
    jz .done
    int 0x10
    jmp .next
.done:
    ret

; ----------------------------------------------------------------------
; e820_collect: BIOS int15h EAX=E820 memory map.
;   entry count stored at E820_COUNT (u32); entries at E820_BASE,
;   each 20 bytes: base u64, length u64, type u32.
; ----------------------------------------------------------------------
e820_collect:
    mov di, E820_BASE
    xor ebx, ebx
    mov dword [E820_COUNT], 0

.loop:
    mov eax, 0xE820
    mov ecx, 20
    mov edx, 0x534D4150          ; "SMAP"
    int 0x15
    jc  .done                   ; CF set: end of map or error

    ; Some BIOSes return a non-SMAP EAX on the first call; ignore strictly
    ; validating and just record the entry we received.
    add di, 20
    inc dword [E820_COUNT]

    cmp dword [E820_COUNT], E820_MAX
    jae .done

    test ebx, ebx               ; EBX == 0 means last entry
    jnz .loop
.done:
    ret

; ----------------------------------------------------------------------
; enter_protected: fast A20 gate -> GDT -> CR0.PE -> far jump to stub
; ----------------------------------------------------------------------
enter_protected:
    in  al, 0x92
    or  al, 0x02                ; A20 enable via fast gate
    out 0x92, al

    lgdt [gdt_desc]

    mov eax, cr0
    or  eax, 1                  ; PE
    mov cr0, eax

    ; flat data descriptor 0x10 for DS/ES/SS
    mov ax, 0x10
    mov ds, ax
    mov es, ax
    mov ss, ax

    ; Far jump loads code descriptor 0x08 and flushes the prefetch queue.
    ; `dword` is mandatory in BITS 16: STUB_BASE=0x10000 does not fit in a
    ; 16-bit offset, so without it NASM truncates the target (word overflow).
    jmp dword 0x08:STUB_BASE

; ----------------------------------------------------------------------
; Disk Address Packet for int13h AH=42h
; ----------------------------------------------------------------------
align 4
dap:
    db  0x10                    ; packet size = 16
    db  0x00                    ; reserved
    dw  LOAD_SECTORS            ; sectors to read
KERNEL_SECTORS equ 127
    dw  LOAD_OFFSET             ; buffer offset
    dw  LOAD_SEG                ; buffer segment
    dq  LOAD_LBA                ; starting LBA

boot_drive db 0x80

; ----------------------------------------------------------------------
; GDT: null / code32 / data32, flat 4 GB
; ----------------------------------------------------------------------
align 4
gdt_null:
    dd 0x00000000
    dd 0x00000000
gdt_code:
    dw 0xFFFF                  ; limit 0..15
    dw 0x0000                  ; base 0..15
    db 0x00                    ; base 16..23
    db 0x9A                    ; P=1 DPL=0 S=1 type=code RX
    db 0xCF                    ; G=1 D/B=1 limit 16..19
    db 0x00                    ; base 24..31
gdt_data:
    dw 0xFFFF
    dw 0x0000
    db 0x00
    db 0x92                    ; type=data RW
    db 0xCF
    db 0x00
gdt_len equ $ - gdt_null
gdt_desc:
    dw gdt_len - 1
    dd gdt_null

; ----------------------------------------------------------------------
msg_boot db 'Booting OS...', 13, 10, 0
msg_ok   db 'K', 13, 10, 0
msg_err  db 'E: disk read failed', 13, 10, 0

times 510 - ($ - $$) db 0
dw 0xAA55
