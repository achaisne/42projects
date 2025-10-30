#include "interrupts.h"

#include "handlers.h"
#include "exceptions.h"
#include "syscall.h"
#include "signal.h"

void init_interrupt()
{
    init_idt();
    init_exceptions();
    init_syscall();
    init_signal();
    init_pic(0x20, 0x28);
    // Register timer interrupt handler (IRQ0 = vector 32)
    set_idt_handler(32, timer_interrupt_handler);
    __asm__ volatile("sti" ::: "memory");
}