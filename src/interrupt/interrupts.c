#include "interrupts.h"

void init_interupt()
{
    init_idt();
    init_pic(0x20, 0x28);
    __asm__ volatile("sti" ::: "memory");
}