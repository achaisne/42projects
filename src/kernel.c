#include <stddef.h>
#include "kernel.h"
#include "memory/memory.h"
#include "driver/screen/tty.h"
#include "printk.h"
#include "keyboard.h"
#include "shell.h"
#include "UART.h"
#include "interrupt/timer.h"

/**
 * @brief Kernel panic handler
 * @param msg Error message
 * @param fatal true = stop kernel, false = only print
 */
void kernel_panic(const char *msg, bool fatal)
{
    printk("[KERNEL PANIC] %s\n", msg);
    if (fatal)
    {
        __asm__ volatile("cli; hlt");
        while (1)
        {
        }
    }
}

/**
 * @brief Main entry point for the kernel
 */
void kernel_main()
{
    // Initialize memory and paging FIRST (before enabling interrupts)
    // This ensures page tables are ready if an interrupt triggers a page fault
    memory_init();

    // Initialize interrupts AFTER paging is enabled
    // IDT, PIC, and exception handlers are now set up
    init_interrupt();

    timer_init(10); // 10 Hz refresh rate
    keyboard_init();
    tty_init();
    tty_switch(0);
    tty_refresh();
    shell_run();
}
