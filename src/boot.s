
; boot.s - Assembly entry for i386 multiboot kernel
; Build with: nasm -f elf32 boot.s -o boot.o

section .multiboot       ; A spec that standardizes how a bootloader (like GRUB) loads and starts an OS kernel
    align 4
    dd 0x1BADB002        ; magic
    dd 0x0               ; flags
    dd -(0x1BADB002+0x0) ; checksum

section .text            ; Code section
    global _start
    extern main

    _start:
        cli                 ; Disable interrupts
        mov esp, 0x9FC00    ; Initialize stack at a safe address
        call main
    .hang:
        hlt
        jmp .hang

section .rodata ; Read-only data

section .data ; Writable initialized data

section .bss ; Uninitialized data (BSS) and “common” symbols (uninitialized globals some compilers put in COMMON).
