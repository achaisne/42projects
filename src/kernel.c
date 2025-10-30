#include <stddef.h>
#include "kernel.h"
#include "memory/memory.h"
#include "tty.h"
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
    // Initialize interrupts BEFORE paging to ensure IDT and handlers are set up
    init_interupt();

    // Now it's safe to enable paging (interrupts can handle page faults if needed)
    memory_init();

    timer_init(10); // 10 Hz refresh (curseur plus lent)
    keyboard_init();
    tty_init();
    tty_switch(0);
    tty_refresh();
    shell_run();
}
