/*
 * linker.ld - Linker script for i386 multiboot kernel
 * Usage: used by ld to generate the kernel binary
 * Entry point: _start
 */
ENTRY(_start)
SECTIONS
{
  /* Kernel will be loaded at 1MB, standard for multiboot */
  . = 1M;

  /* Multiboot header section, required for GRUB and other multiboot bootloaders */
  .multiboot ALIGN(4K) : { *(.multiboot) }

  /* Code section: contains all executable instructions */
  .text ALIGN(4K) : { *(.text*) }

  /* Read-only data section: constants, string literals, etc. */
  .rodata ALIGN(4K) : { *(.rodata*) }

  /* Data section: initialized global and static variables */
  .data ALIGN(4K) : { *(.data*) }

  /* BSS section: uninitialized global and static variables */
  .bss ALIGN(4K) : { *(.bss*) *(COMMON) }
}