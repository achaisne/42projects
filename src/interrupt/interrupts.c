#include "interrupts.h"

#include "handlers.h"
#include "exceptions.h"

void init_interrupt()
{
    init_idt();
    init_exceptions();
    init_pic(0x20, 0x28);
    // Register timer interrupt handler (IRQ0 = vector 32)
    set_idt_handler(32, timer_interrupt_handler);
    __asm__ volatile("sti" ::: "memory");
}