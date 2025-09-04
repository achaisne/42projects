

; boot.s - Assembly entry for i386 multiboot kernel
; Build with: nasm -f elf32 boot.s -o boot.o
; This file provides the Multiboot header and the entry point for the kernel.
; It sets up a basic stack and jumps to the C kernel main function.


section .multiboot
    align 4
    dd 0x1BADB002        ; Multiboot magic number (required by Multiboot spec)
    dd 0x0               ; Multiboot flags (no flags set)
    dd -(0x1BADB002+0x0) ; Checksum: magic + flags + checksum == 0


section .text
    global _start        ; Make _start visible to the linker as the entry point
    extern main          ; main is defined in C code (kernel main function)


_start:
    cli                 ; Disable hardware interrupts for safe initialization
    mov esp, 0x9FC00    ; Set up the stack pointer to a safe memory address
    call main           ; Call the kernel's main() function (written in C)
    
.hang:
    hlt                 ; Halt the CPU (wait for the next interrupt)
    jmp .hang           ; Infinite loop to prevent returning from main
