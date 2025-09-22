#include "kernel.h"
#include "tty.h"
#include "printk.h"
#include "keyboard.h"
#include "shell.h"
#include "UART.h"

void kernel_main(void)
{
    init_idt();
    uart_init();
    keyboard_init();
    tty_init();
    tty_switch(0);
    __asm__ volatile("sti" ::: "memory");
    shell_run();
}
