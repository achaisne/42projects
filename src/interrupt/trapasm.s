BITS 32

section .text

global alltraps
extern interrupt_common_handler

alltraps:
    ; save ptr vector generated data
    mov ebx, esp
    ; save context
    pusha
    push ds
    push es
    push fs
    push gs
    ; selector = (index << 3) | (TI << 2) | RPL
    ; Index → which GDT/LDT entry (0-based).
    ; TI (Table Indicator) → 0 = GDT, 1 = LDT.
    ; RPL (Requested Privilege Level) → 0..3. (0 kernel 3 user)
    mov ax, 0x10
    ; set kernel mode for these segments
    mov ds, ax
    mov es, ax
    mov fs, ax
    mov gs, ax
    ; set arg of interrupt_common_handler
    push ebx
    call interrupt_common_handler
    ; restore all
    add esp, 4
    pop gs
    pop fs
    pop es
    pop ds
    popa
    add esp, 8
    iretd
