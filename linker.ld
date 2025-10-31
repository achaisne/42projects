/*
 * linker.ld - Linker script for i386 multiboot kernel
 * Usage: used by ld to generate the kernel binary
 * Entry point: _start
 */
ENTRY(_start)
SECTIONS
{
  . = 1M;
  kernel_start = .;
  .multiboot ALIGN(4K) : { *(.multiboot) }
  .text ALIGN(4K) : { *(.text*) }
  .rodata ALIGN(4K) : { *(.rodata*) }
  .data ALIGN(4K) : { *(.data*) }
  .bss ALIGN(4K) : { *(.bss*) *(COMMON) }
  kernel_end = .;
}
