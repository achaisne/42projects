#include "kernel.h"
#include "tty.h"
#include "printk.h"
#include "PS2.h"
#include "shell.h"
#include "UART.h"

void kernel_main(void)
{
    init_idt();
    uart_init();
    tty_init();
    tty_switch(0);
    shell_run();
}
